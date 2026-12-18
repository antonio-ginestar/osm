/**
 *  OSM
 *  Copyright (C) 2022  Pavel Smokotnin

 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.

 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.

 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "network.h"
#include <QPointer>
#include <qsysinfo.h>
#include <QVector>
#include <memory>
#include "tcpreciever.h"

namespace remote {

const QString Network::MULTICAST_IP = "239.255.42.42";
const QHostAddress Network::MULTICAST_ADDRESS = QHostAddress{Network::MULTICAST_IP};

Network::Network(QObject *parent)
    : QObject(parent), m_udpSocket(nullptr), m_tcpServer(nullptr), m_tcpCallback(nullptr),
      m_tcpPort(DEFAULT_PORT)
{
    m_udpSocket = new QUdpSocket(this);
    m_udpSocket->setSocketOption(QAbstractSocket::MulticastTtlOption, 1);
    connect(m_udpSocket, &QUdpSocket::readyRead, this, &Network::readUDP);
    qRegisterMetaType<QHostAddress>("QHostAddress");
    qRegisterMetaType<remote::Network::responseErrorCallbacks>("remote::Network::responseErrorCallbacks");
}

Network::~Network()
{
    unbindUDP();
    stopTCPServer();
}

void Network::setTcpCallback(Network::tcpCallback callback) noexcept
{
    m_tcpCallback = callback;
}

bool Network::startTCPServer(quint16 port)
{
    stopTCPServer();
    if (!m_tcpServer) {
        m_tcpServer = new QTcpServer(this);
        connect(m_tcpServer, &QTcpServer::newConnection, this, &Network::newTCPConnection);
    }
    const bool listening = m_tcpServer->listen(QHostAddress::AnyIPv4, port);
    m_tcpPort.store(listening ? m_tcpServer->serverPort() : DEFAULT_PORT, std::memory_order_relaxed);
    return listening;
}

void Network::stopTCPServer()
{
    if (m_tcpServer) {
        m_tcpServer->close();
    }
    m_tcpPort.store(DEFAULT_PORT, std::memory_order_relaxed);
}

bool Network::bindUDP()
{
    auto connected = m_udpSocket->bind(QHostAddress::AnyIPv4, DEFAULT_PORT);
    if (!connected) {
        qWarning() << "couldn't bind AnyIPv4 at port" << DEFAULT_PORT;
        return false;
    }
    joinMulticast();
    return true;
}

void Network::joinMulticast()
{
    m_udpSocket->joinMulticastGroup(Network::MULTICAST_ADDRESS);
}

void Network::unbindUDP()
{
    if (m_udpSocket) {
        m_udpSocket->close();
    }
}

void Network::readUDP() noexcept
{
    while (m_udpSocket->hasPendingDatagrams()) {
        QNetworkDatagram datagram = m_udpSocket->receiveDatagram();
        emit datagramRecieved(datagram.senderAddress(), datagram.senderPort(), datagram.data());
    }
}

bool Network::sendUDP(const QByteArray &data, const QString &host, quint16 port) const noexcept
{
    QHostAddress destination = (!host.isNull() ? QHostAddress(host) : QHostAddress(QHostAddress::Broadcast));

    qint64 sent = m_udpSocket->writeDatagram(data, destination, port);
    return (sent == data.size());
}

void Network::newTCPConnection()
{
    QTcpSocket *clientConnection = m_tcpServer->nextPendingConnection();
    if (!clientConnection) {
        return;
    }

    clientConnection->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    clientConnection->setSocketOption(QAbstractSocket::KeepAliveOption, 1);
    auto reciever = new TCPReciever(clientConnection);

    connect(reciever, &TCPReciever::readyRead, this, [ = ]() {
        if (!clientConnection->isWritable()) {
            return;
        }
        if (m_tcpCallback) {
            auto answer = qCompress(m_tcpCallback(std::move(clientConnection->peerAddress()), std::move(reciever->data())));
            auto header = TCPReciever::makeHeader(answer);
            clientConnection->write(header.data(), header.size());

            const auto *data_ptr = answer.constData();
            qsizetype sent = 0;
            while (sent < answer.size() && clientConnection->isWritable()) {
                const auto len = std::min(answer.size() - sent, qsizetype {32767});
                clientConnection->write(data_ptr + sent, len);
                sent += len;
            }
            clientConnection->flush();
        }
        clientConnection->disconnectFromHost();
    });

    connect(reciever, &TCPReciever::timeOut, this, [client = QPointer<QTcpSocket>(clientConnection)]() {
        if (client) {
            client->close();
        }
    });

    connect(reciever, &TCPReciever::protocolError, this, [client = QPointer<QTcpSocket>(clientConnection)]() {
        if (client) {
            client->abort();
        }
    });

    connect(clientConnection, &QTcpSocket::disconnected, this, [clientConnection, reciever]() {
        reciever->deleteLater();
        clientConnection->deleteLater();
    });
}

void Network::sendTCP(const QByteArray &data, const QString host, quint16 port,
                      responseErrorCallbacks callbacks)
{
    auto context = std::get<0>(callbacks);
    auto callback = std::get<1>(callbacks);
    auto onError = std::get<2>(callbacks);

    auto *socket = new QTcpSocket(this);
    socket->setProxy(QNetworkProxy::NoProxy);
    socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    socket->setSocketOption(QAbstractSocket::KeepAliveOption, 1);

    auto *reciever = new TCPReciever(socket);
    auto finished = std::make_shared<bool>(false);
    auto header = TCPReciever::makeHeader(data);

    auto failOnce = [finished, onError, socket = QPointer<QTcpSocket>(socket)]() {
        if (*finished) {
            return;
        }
        *finished = true;
        if (onError) {
            onError();
        }
        if (socket) {
            socket->abort();
            socket->deleteLater();
        }
    };

    connect(socket, &QTcpSocket::connected, this, [socket, header, data]() {
        socket->write(header.data(), header.size());
        socket->write(data);
        socket->flush();
    });

    connect(reciever, &TCPReciever::readyRead, this, [finished, context, callback, reciever, socket]() {
        if (*finished) {
            return;
        }
        *finished = true;
        if (context && callback) {
            callback(qUncompress(reciever->data()));
        }
        socket->disconnectFromHost();
        if (socket->state() == QAbstractSocket::UnconnectedState) {
            socket->deleteLater();
        }
    });

    connect(reciever, &TCPReciever::timeOut, this, [failOnce, host, port]() {
        qInfo() << "Can't connect to the device" << host << port << ". timeout expired.";
        failOnce();
    });

    connect(reciever, &TCPReciever::protocolError, this, failOnce);

    connect(socket, &QTcpSocket::errorOccurred, this, [finished, failOnce](QAbstractSocket::SocketError socketError) {
        if (*finished && socketError == QAbstractSocket::RemoteHostClosedError) {
            return;
        }
        qDebug() << socketError;
        failOnce();
    });

    connect(socket, &QTcpSocket::disconnected, this, [finished, onError, socket]() {
        if (!*finished) {
            *finished = true;
            if (onError) {
                onError();
            }
        }
        socket->deleteLater();
    });

    socket->connectToHost(host, port);
}

} // namespace remote

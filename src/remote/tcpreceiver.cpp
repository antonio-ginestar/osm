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
#include "tcpreceiver.h"
#include <QTimer>
#include <QtEndian>
#include <algorithm>
#include <array>
#include <cstring>

namespace remote {

namespace {
constexpr qint32 kMaxInitialReserve = 1024 * 1024;
}

TCPReciever::TCPReciever(QTcpSocket *socket)
    : QObject(socket), m_expectedSize(0), m_headerRead(false), m_complete(false), m_data(), m_timer(this)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(TIMEOUT);
    connect(&m_timer, &QTimer::timeout, this, &TCPReciever::timeOut);

    if (socket) {
        setSocket(socket);
    }
}

void TCPReciever::setSocket(QTcpSocket *socket)
{
    setParent(socket);
    if (!socket) {
        return;
    }
    connect(socket, &QTcpSocket::readyRead, this, &TCPReciever::socketReadyRead);

    m_timer.start();
}

const QByteArray &TCPReciever::data() const noexcept
{
    return m_data;
}

std::array<char, 4> TCPReciever::makeHeader(const QByteArray &data)
{
    qint32 size = qToLittleEndian<qint32>(static_cast<qint32>(data.size()));
    std::array<char, 4> a;
    std::memmove(a.data(), &size, 4);
    return a;
}

void TCPReciever::socketReadyRead()
{
    if (!socket() || !socket()->isReadable() || m_complete) {
        return;
    }
    if (!m_headerRead) {
        if (socket()->bytesAvailable() < 4) {
            return;
        }
        const auto sizeData = socket()->read(4);
        if (sizeData.size() < 4) {
            return;
        }
        const qint32 size = qFromLittleEndian<qint32>(sizeData.constData());
        if (size < 0 || size > MAX_PACKET_SIZE) {
            m_complete = true;
            m_timer.stop();
            emit protocolError();
            return;
        }
        m_expectedSize = size;
        m_headerRead = true;
        m_data.reserve(std::min(m_expectedSize, kMaxInitialReserve));
    }

    if (m_expectedSize > m_data.size()) {
        const auto data = socket()->read(m_expectedSize - m_data.size());
        m_data.push_back(data);
    }

    if (m_data.size() >= m_expectedSize) {
        m_complete = true;
        m_timer.stop();
        emit readyRead();
    }
}

QTcpSocket *TCPReciever::socket() const noexcept
{
    return static_cast<QTcpSocket *>(parent());
}

} // namespace remote

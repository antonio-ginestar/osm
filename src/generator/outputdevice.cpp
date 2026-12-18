/**
 *  OSM
 *  Copyright (C) 2018  Pavel Smokotnin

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
#include "outputdevice.h"
#include <cmath>
#include <cstring>
#include "generatorthread.h"

OutputDevice::OutputDevice(QObject *parent) : QIODevice(parent),
    m_name("Silent"),
    m_sampleRate(0),
    m_chanelCount(1),
    m_gain(1.f)
{
    if (auto *generator = qobject_cast<GeneratorThread *>(parent)) {
        connect(generator, &GeneratorThread::gainChanged, this, &OutputDevice::setGain);
    }
}

OutputDevice::~OutputDevice()
{
    close();
}
qint64 OutputDevice::readData(char *data, qint64 maxlen)
{
    if (maxlen <= 0 || m_chanelCount <= 0) {
        return 0;
    }

    qint64 total = 0;
    int chanel = m_chanelCount;
    Sample src = {0.f}, inv = src;
    std::memset(data, 0, static_cast<std::size_t>(maxlen));

    auto *generator = static_cast<GeneratorThread *>(parent());
    const uint64_t channelMask = generator ? generator->channelMask() : 0;
    const bool invertEven = generator ? generator->evenPolarity() : false;

    constexpr std::size_t kLoopbackBatch = 256;
    float loopback[kLoopbackBatch];
    std::size_t loopbackCount = 0;

    while (maxlen - total >= static_cast<qint64>(sizeof(float))) {
        if (chanel >= m_chanelCount) {
            chanel = 0;
            src = this->sample();
            inv.f = -src.f;
            if (std::isnan(src.f)) {
                if (loopbackCount > 0) {
                    emit samplesOut(loopback, loopbackCount);
                }
                emit sampleError();
                return 0;
            }
            loopback[loopbackCount++] = src.f;
            if (loopbackCount == kLoopbackBatch) {
                emit samplesOut(loopback, loopbackCount);
                loopbackCount = 0;
            }
        }

        if (chanel < 64 && (channelMask & (uint64_t(1) << chanel))) {
            std::memcpy(data + total, ((chanel % 2) && invertEven ? &inv.f : &src.f), sizeof(float));
        }

        total += static_cast<qint64>(sizeof(float));
        ++chanel;
    }

    if (loopbackCount > 0) {
        emit samplesOut(loopback, loopbackCount);
    }
    return total;
}
Sample OutputDevice::sample()
{
    Sample output = {0.f};
    return output;
}

QString OutputDevice::name() const
{
    return m_name;
}

void OutputDevice::close()
{
    QIODevice::close();
}

void OutputDevice::setSamplerate(int sampleRate)
{
    m_sampleRate = sampleRate;
}
qint64 OutputDevice::writeData(const char *data, qint64 len)
{
    Q_UNUSED(data);
    Q_UNUSED(len);

    return -1;
}
void OutputDevice::setGain(float gaindB)
{
    m_gain = powf(10.f, gaindB / 20.f);
}

void OutputDevice::setChanelCount(int count)
{
    m_chanelCount = count;
}

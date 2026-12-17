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
#include "wavfile.h"
#include <QtEndian>
#include <QtMath>
#include <QDebug>
#include <cmath>
#include <cstring>
#include <limits>

namespace {
constexpr unsigned int kWavPcm = 1;
constexpr unsigned int kWavFloat = 3;

bool decodeSample(const char *frame, unsigned int sampleType, unsigned int bitsPerSample, float &out) noexcept
{
    switch (sampleType) {
    case kWavPcm:
        switch (bitsPerSample) {
        case 16: {
            qint16 raw = 0;
            std::memcpy(&raw, frame, 2);
            out = static_cast<float>(qFromLittleEndian(raw)) / std::numeric_limits<qint16>::max();
            return true;
        }
        case 24: {
            qint32 raw = 0;
            std::memcpy(reinterpret_cast<char *>(&raw) + 1, frame, 3);
            out = static_cast<float>(static_cast<double>(qFromLittleEndian(raw)) / std::numeric_limits<qint32>::max());
            return true;
        }
        case 32: {
            qint32 raw = 0;
            std::memcpy(&raw, frame, 4);
            out = static_cast<float>(static_cast<double>(qFromLittleEndian(raw)) / std::numeric_limits<qint32>::max());
            return true;
        }
        default:
            return false;
        }

    case kWavFloat:
        if (bitsPerSample != 32) {
            return false;
        }
        {
            quint32 rawBits = 0;
            std::memcpy(&rawBits, frame, 4);
            rawBits = qFromLittleEndian(rawBits);
            std::memcpy(&out, &rawBits, 4);
            return true;
        }

    default:
        return false;
    }
}
}

WavFile::WavFile() : m_header(), m_samples(), m_cursor(0)
{
}

WavFile::~WavFile()
{
    m_file.close();
}

bool WavFile::load(const QString &fileName)
{
    m_file.close();
    m_samples.clear();
    m_cursor = 0;
    m_header = WaveHeader();

    m_file.setFileName(fileName);
    if (!m_file.open(QFile::ReadOnly)) {
        qDebug() << m_file.error() << "str:" << m_file.errorString();
        return false;
    }

    const auto read = m_file.read(reinterpret_cast<char *>(&m_header.wave), sizeof(m_header.wave));
    if (read != sizeof(m_header.wave)) {
        m_file.close();
        return false;
    }

    bool hasFmt = false;
    bool hasData = false;
    QByteArray rawData;

    char chunkId[4];
    quint32 chunkSizeRaw = 0;
    while (m_file.read(chunkId, 4) == 4 &&
           m_file.read(reinterpret_cast<char *>(&chunkSizeRaw), 4) == 4) {
        const quint32 chunkSize = qFromLittleEndian(chunkSizeRaw);
        const qint64 chunkDataStart = m_file.pos();
        const qint64 nextChunkPos = chunkDataStart + static_cast<qint64>(chunkSize) + (chunkSize & 1u);

        if (std::memcmp(chunkId, "fmt ", 4) == 0) {
            constexpr qint64 kBaseFmtSize = 16;
            if (chunkSize < kBaseFmtSize) {
                m_file.close();
                return false;
            }
            std::memcpy(m_header.format.chunk.id, chunkId, 4);
            m_header.format.chunk.size = qToLittleEndian(static_cast<qint32>(chunkSize));
            if (m_file.read(reinterpret_cast<char *>(&m_header.format.audioFormat), kBaseFmtSize) != kBaseFmtSize) {
                m_file.close();
                return false;
            }
            // Support WAVE_FORMAT_EXTENSIBLE (0xFFFE) by resolving its 2-byte SubFormat code.
            if (qFromLittleEndian(m_header.format.audioFormat) == WaveHeader::AudioFormat::EXTENSIBLE &&
                chunkSize >= 40) {
                if (!m_file.seek(chunkDataStart + 24)) {
                    m_file.close();
                    return false;
                }
                qint16 subFormat = 0;
                if (m_file.read(reinterpret_cast<char *>(&subFormat), sizeof(subFormat)) != sizeof(subFormat)) {
                    m_file.close();
                    return false;
                }
                m_header.format.audioFormat = subFormat;
            }
            hasFmt = true;
            if (!m_file.seek(nextChunkPos)) {
                break;
            }
        } else if (std::memcmp(chunkId, "data", 4) == 0) {
            std::memcpy(m_header.data.id, chunkId, 4);
            m_header.data.size = qToLittleEndian(static_cast<qint32>(chunkSize));
            rawData = m_file.read(static_cast<qint64>(chunkSize));
            hasData = true;
            break;
        } else {
            if (!m_file.seek(nextChunkPos)) {
                break;
            }
        }
    }

    m_file.close();

    if (!hasFmt || !hasData || !m_header.valid()) {
        return false;
    }

    const unsigned int align = blockAlign();
    const unsigned int bps = bitsPerSample();
    const unsigned int type = sampleType();
    const unsigned int bytesPerSample = bps / 8;
    if (align == 0 || bytesPerSample == 0 || align < bytesPerSample) {
        return false;
    }

    const std::size_t frameCount = static_cast<std::size_t>(rawData.size()) / align;
    if (frameCount == 0) {
        return false;
    }

    m_samples.resize(frameCount);
    const char *ptr = rawData.constData();
    for (std::size_t i = 0; i < frameCount; ++i) {
        if (!decodeSample(ptr + i * align, type, bps, m_samples[i])) {
            m_samples.clear();
            return false;
        }
    }
    return true;
}

bool WavFile::save(const QString &fileName, int sampleRate, const QByteArray &data)
{
    m_file.close();
    m_file.setFileName(fileName);
    if (!m_file.open(QFile::WriteOnly)) {
        return false;
    }
    prepareHeader(sampleRate);
    m_header.wave.chunk.size = qToLittleEndian(static_cast<qint32>(36 + data.size()));
    m_header.data.size = qToLittleEndian(static_cast<qint32>(data.size()));
    m_file.write(reinterpret_cast<char *>(&m_header), sizeof(m_header));
    m_file.write(data.data(), data.size());
    m_file.close();

    return true;
}

void WavFile::prepareHeader(int sampleRate)
{
    std::memcpy(m_header.wave.chunk.id, "RIFF", 4);
    std::memcpy(m_header.wave.format, "WAVE", 4);
    std::memcpy(m_header.format.chunk.id, "fmt ", 4);
    std::memcpy(m_header.data.id, "data", 4);

    m_header.format.chunk.size      = qToLittleEndian(16);
    m_header.format.audioFormat     = qToLittleEndian(WaveHeader::AudioFormat::FLOAT);
    m_header.format.channels        = qToLittleEndian(static_cast<qint16>(1));
    m_header.format.bitsPerSample   = qToLittleEndian(static_cast<qint16>(32));
    m_header.format.sampleRate      = qToLittleEndian(static_cast<qint32>(sampleRate));
    const qint16 align = static_cast<qint16>(1 * 32 / 8);
    m_header.format.blockAlign      = qToLittleEndian(align);
    m_header.format.byteRate        = qToLittleEndian(static_cast<qint32>(sampleRate * align));
}

int WavFile::sampleRate() const noexcept
{
    return qFromLittleEndian(m_header.format.sampleRate);
}

unsigned int WavFile::blockAlign() const noexcept
{
    return static_cast<unsigned int>(qFromLittleEndian(m_header.format.blockAlign));
}

unsigned int WavFile::bitsPerSample() const noexcept
{
    return static_cast<unsigned int>(qFromLittleEndian(m_header.format.bitsPerSample));
}

unsigned int WavFile::sampleType() const noexcept
{
    return static_cast<unsigned int>(qFromLittleEndian(m_header.format.audioFormat));
}

unsigned int WavFile::dataSize() const noexcept
{
    return static_cast<unsigned int>(qFromLittleEndian(m_header.data.size));
}

float WavFile::nextSample(bool loop, bool *finished) noexcept
{
    if (m_samples.empty()) {
        if (finished) {
            *finished = true;
        }
        return NAN;
    }

    if (m_cursor >= m_samples.size()) {
        if (loop) {
            m_cursor = 0;
        } else {
            if (finished) {
                *finished = true;
            }
            return NAN;
        }
    }

    return m_samples[m_cursor++];
}

QDebug operator << (QDebug dbg, const WavFile::WaveHeader &header)
{
    dbg.nospace() << "Wave file header: {:"
                  << header.wave.format             << " "
                  << header.format.channels         << " "
                  << header.format.audioFormat      << " "
                  << header.format.bitsPerSample    << " "
                  << header.format.blockAlign       << " "
                  << header.format.byteRate         << " "
                  << header.format.sampleRate       << " "
                  << "}";

    return dbg.maybeSpace();
}

bool WavFile::WaveHeader::valid() const noexcept
{
    const qint16 fmt = qFromLittleEndian(format.audioFormat);
    const qint16 ch = qFromLittleEndian(format.channels);
    const qint32 rate = qFromLittleEndian(format.sampleRate);
    return
        std::memcmp(wave.chunk.id,   "RIFF", 4) == 0 &&
        std::memcmp(wave.format,     "WAVE", 4) == 0 &&

        std::memcmp(format.chunk.id, "fmt ", 4) == 0 &&
        (fmt == AudioFormat::PCM || fmt == AudioFormat::FLOAT) &&
        ch >= 1 &&
        rate > 0 &&

        std::memcmp(data.id, "data", 4) == 0;
}

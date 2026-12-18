#include <QByteArray>
#include <QDataStream>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>
#include <cmath>
#include <cstring>
#include <vector>

#include "common/wavfile.h"

namespace {
QByteArray makeChunk(const char id[4], const QByteArray &payload)
{
    QByteArray out;
    out.append(id, 4);
    quint32 size = qToLittleEndian(static_cast<quint32>(payload.size()));
    out.append(reinterpret_cast<const char *>(&size), 4);
    out.append(payload);
    if (payload.size() & 1) {
        out.append('\0');
    }
    return out;
}

QByteArray makeWave(const QByteArray &chunks)
{
    QByteArray out;
    out.append("RIFF", 4);
    quint32 size = qToLittleEndian(static_cast<quint32>(4 + chunks.size()));
    out.append(reinterpret_cast<const char *>(&size), 4);
    out.append("WAVE", 4);
    out.append(chunks);
    return out;
}

QByteArray makeFmtPayload(quint16 format, quint16 channels, quint32 sampleRate, quint16 bitsPerSample)
{
    QByteArray fmt;
    const quint16 blockAlign = static_cast<quint16>(channels * (bitsPerSample / 8));
    const quint32 byteRate = sampleRate * blockAlign;
    auto appendLe = [&fmt](auto val) {
        auto le = qToLittleEndian(val);
        fmt.append(reinterpret_cast<const char *>(&le), sizeof(le));
    };
    appendLe(format);
    appendLe(channels);
    appendLe(sampleRate);
    appendLe(byteRate);
    appendLe(blockAlign);
    appendLe(bitsPerSample);
    return fmt;
}
}

class WavFileTest : public QObject
{
    Q_OBJECT

private slots:
    void floatRoundTripAndLoopPreservesSampleZero()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("float.wav");

        const float input[] = { 0.25f, -0.5f, 0.75f };
        QByteArray raw(reinterpret_cast<const char *>(input), sizeof(input));

        WavFile writer;
        QVERIFY(writer.save(path, 48000, raw));

        WavFile reader;
        QVERIFY(reader.load(path));
        QCOMPARE(reader.sampleRate(), 48000);

        // First pass + wraparound must repeat sample 0 (0.25f), never skip it.
        QCOMPARE(reader.nextSample(true), 0.25f);
        QCOMPARE(reader.nextSample(true), -0.5f);
        QCOMPARE(reader.nextSample(true), 0.75f);
        QCOMPARE(reader.nextSample(true), 0.25f);
        QCOMPARE(reader.nextSample(true), -0.5f);

        // Non-looping reaches finished cleanly.
        bool finished = false;
        QCOMPARE(reader.nextSample(false, &finished), 0.75f);
        QVERIFY(!finished);
        const float eof = reader.nextSample(false, &finished);
        QVERIFY(finished);
        QVERIFY(std::isnan(eof));
    }

    void decodesPcm16And24AndExtensibleWithExtraChunks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // 16-bit PCM with odd-sized JUNK metadata chunk before data.
        {
            const QString path = dir.filePath("pcm16.wav");
            QByteArray data;
            const qint16 samples[] = { 16384, -16384 };
            for (qint16 s : samples) {
                qint16 le = qToLittleEndian(s);
                data.append(reinterpret_cast<const char *>(&le), 2);
            }
            QByteArray wavBytes = makeWave(
                makeChunk("fmt ", makeFmtPayload(1, 1, 48000, 16)) +
                makeChunk("JUNK", QByteArray("abc")) +
                makeChunk("data", data)
            );
            QFile f(path);
            QVERIFY(f.open(QFile::WriteOnly));
            f.write(wavBytes);
            f.close();

            WavFile wav;
            QVERIFY(wav.load(path));
            QVERIFY(std::abs(wav.nextSample(false) - 0.5f) < 1e-4f);
            QVERIFY(std::abs(wav.nextSample(false) + 0.5f) < 1e-4f);
        }

        // 24-bit PCM wrapped in Windows WAVE_FORMAT_EXTENSIBLE (40-byte fmt chunk).
        {
            const QString path = dir.filePath("ext24.wav");
            QByteArray fmt = makeFmtPayload(0xFFFE, 2, 96000, 24);
            // Append 24 bytes of WAVEFORMATEXTENSIBLE extension (cbSize=22, validBits=24, channelMask=3, SubFormat=PCM).
            QByteArray ext(24, '\0');
            quint16 cbSize = qToLittleEndian(static_cast<quint16>(22));
            quint16 validBits = qToLittleEndian(static_cast<quint16>(24));
            quint32 channelMask = qToLittleEndian(static_cast<quint32>(3));
            quint16 subFormatPcm = qToLittleEndian(static_cast<quint16>(1));
            std::memcpy(ext.data() + 0, &cbSize, 2);
            std::memcpy(ext.data() + 2, &validBits, 2);
            std::memcpy(ext.data() + 4, &channelMask, 4);
            std::memcpy(ext.data() + 8, &subFormatPcm, 2);
            fmt.append(ext);
            QCOMPARE(fmt.size(), 40);

            // 1 stereo frame: ch0 = +0.5 (0x400000), ch1 = 0.
            QByteArray data;
            data.append('\x00').append('\x00').append('\x40');
            data.append('\x00').append('\x00').append('\x00');

            QFile f(path);
            QVERIFY(f.open(QFile::WriteOnly));
            f.write(makeWave(makeChunk("fmt ", fmt) + makeChunk("data", data)));
            f.close();

            WavFile wav;
            QVERIFY(wav.load(path));
            QCOMPARE(wav.sampleRate(), 96000);
            QVERIFY(std::abs(wav.nextSample(false) - 0.5f) < 1e-5f);
        }
    }

    void rejectsUnsupportedBitDepthWithoutCrashing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("pcm8.wav");

        QFile f(path);
        QVERIFY(f.open(QFile::WriteOnly));
        f.write(makeWave(
            makeChunk("fmt ", makeFmtPayload(1, 1, 48000, 8)) +
            makeChunk("data", QByteArray(4, '\x80'))
        ));
        f.close();

        WavFile wav;
        QVERIFY(!wav.load(path));
        bool finished = false;
        QVERIFY(std::isnan(wav.nextSample(false, &finished)));
        QVERIFY(finished);
    }
};

QTEST_GUILESS_MAIN(WavFileTest)
#include "wavfile_test.moc"

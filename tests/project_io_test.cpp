#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <cmath>
#include <memory>
#include <vector>

#include "common/wavfile.h"
#include "source/equalizer.h"
#include "source/filtersource.h"
#include "source/standardline.h"
#include "source/stored.h"
#include "source/union.h"
#include "sourcelist.h"

namespace {

std::shared_ptr<Stored> makeStored(const QString &name, float magValue, float impulsePeak)
{
    auto stored = std::make_shared<Stored>();
    stored->setName(name);
    stored->setActive(true);
    stored->setSampleRate(48000);

    std::vector<Abstract::Source::FTData> ft;
    for (int i = 0; i < 8; ++i) {
        const float freq = 100.f * static_cast<float>(i + 1);
        ft.push_back({freq, magValue, magValue, Complex{1.f, 0.f}, 0.95f, magValue * magValue, magValue * magValue});
    }
    stored->setFrequencyDomainData(std::move(ft));

    std::vector<Abstract::Source::TimeData> td;
    const float dtMs = 1000.f / 48000.f;
    for (int i = 0; i < 16; ++i) {
        td.push_back({static_cast<float>(i) * dtMs, Complex{i == 4 ? impulsePeak : 0.f, 0.f}});
    }
    stored->setTimeDomainData(std::move(td));
    return stored;
}

} // namespace

class ProjectIoTest : public QObject
{
    Q_OBJECT

private slots:
    void osmSaveLoadRoundTripPreservesSourcesAndUnionLinks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SourceList writer(nullptr, false);
        auto storedA = makeStored("Trace A", 2.0f, 0.5f);
        storedA->setColor(QColor("#FF5722"));
        storedA->setNotes("Front array");
        storedA->setGain(3.0f);
        storedA->setDelay(1.25f);
        storedA->setPolarity(true);

        auto storedB = makeStored("Trace B", 4.0f, 0.25f);
        storedB->setColor(QColor("#2196F3"));

        auto line = std::make_shared<StandardLine>();
        line->setName("Target Flat");

        auto filter = std::make_shared<FilterSource>();
        filter->setName("HPF 80");
        filter->setCornerFrequency(80.f);

        auto unionSrc = std::make_shared<Union>();
        unionSrc->setAutoName(false);
        unionSrc->setName("A + B");
        unionSrc->setOperation(Union::Summation);
        unionSrc->setType(Union::Vector);
        unionSrc->setCount(2);
        unionSrc->setSource(0, Shared::Source{storedA});
        unionSrc->setSource(1, Shared::Source{storedB});
        unionSrc->setActive(true);

        writer.appendItem(Shared::Source{storedA});
        writer.appendItem(Shared::Source{storedB});
        writer.appendItem(Shared::Source{line});
        writer.appendItem(Shared::Source{filter});
        writer.appendItem(Shared::Source{unionSrc});

        // Omit suffix to verify SourceList::save appends ".osm".
        const QString basePath = dir.filePath("session");
        QVERIFY(writer.save(QUrl::fromLocalFile(basePath)));
        const QString savedPath = basePath + ".osm";
        QVERIFY(QFile::exists(savedPath));

        SourceList reader(nullptr, false);
        QVERIFY(reader.load(QUrl::fromLocalFile(savedPath)));
        QCOMPARE(reader.count(), 5);

        auto loadedA = std::dynamic_pointer_cast<Stored>(reader.getByUUid(storedA->uuid()));
        QVERIFY(loadedA != nullptr);
        QCOMPARE(loadedA->name(), QString("Trace A"));
        QCOMPARE(loadedA->notes(), QString("Front array"));
        QCOMPARE(loadedA->polarity(), true);
        QVERIFY(std::abs(loadedA->gain() - 3.0f) < 1e-4f);
        QVERIFY(std::abs(loadedA->delay() - 1.25f) < 1e-4f);
        QCOMPARE(loadedA->frequencyDomainSize(), storedA->frequencyDomainSize());
        QCOMPARE(loadedA->timeDomainSize(), storedA->timeDomainSize());
        QVERIFY(std::abs(loadedA->frequency(3) - 400.f) < 1e-3f);

        auto loadedUnion = std::dynamic_pointer_cast<Union>(reader.getByUUid(unionSrc->uuid()));
        QVERIFY(loadedUnion != nullptr);
        QCOMPARE(loadedUnion->name(), QString("A + B"));
        QCOMPARE(loadedUnion->count(), 2);
        QCOMPARE(loadedUnion->getSourceId(0), storedA->uuid());
        QCOMPARE(loadedUnion->getSourceId(1), storedB->uuid());
    }

    void unionVectorOperationsComputeExpectedValues()
    {
        auto storedA = makeStored("A", 2.0f, 0.5f);
        auto storedB = makeStored("B", 6.0f, 0.25f);

        Union u;
        u.setType(Union::Vector);
        u.setOperation(Union::Avg);
        u.setCount(2);
        u.setSource(0, Shared::Source{storedA});
        u.setSource(1, Shared::Source{storedB});

        QSignalSpy ready(&u, &Abstract::Source::readyRead);
        u.setActive(true);
        QVERIFY(ready.wait(2000));
        QCOMPARE(u.frequencyDomainSize(), storedA->frequencyDomainSize());
        QVERIFY2(std::abs(u.magnitudeRaw(0) - 4.0f) < 1e-3f,
                 qPrintable(QString("expected average 4.0, got %1").arg(u.magnitudeRaw(0))));

        ready.clear();
        u.setOperation(Union::Summation);
        QVERIFY(ready.wait(2000));
        QVERIFY2(std::abs(u.magnitudeRaw(0) - 8.0f) < 1e-3f,
                 qPrintable(QString("expected sum 8.0, got %1").arg(u.magnitudeRaw(0))));

        ready.clear();
        u.setOperation(Union::Max);
        QVERIFY(ready.wait(2000));
        QVERIFY2(std::abs(u.magnitudeRaw(0) - 6.0f) < 1e-3f,
                 qPrintable(QString("expected max 6.0, got %1").arg(u.magnitudeRaw(0))));

        ready.clear();
        u.setOperation(Union::Min);
        QVERIFY(ready.wait(2000));
        QVERIFY2(std::abs(u.magnitudeRaw(0) - 2.0f) < 1e-3f,
                 qPrintable(QString("expected min 2.0, got %1").arg(u.magnitudeRaw(0))));
    }

    void importTransferTxtAndStoredWavRoundTripAndEmptyGuard()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString txtPath = dir.filePath("curve.txt");
        {
            QFile f(txtPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            f.write("Freq\tMag\tPhase\tCoh\n");
            f.write("100\t0.0\t0.0\t0.99\n");
            f.write("1000\t-6.0\t90.0\t0.95\n");
            f.write("10000\t-12.0\t-45.0\t0.90\n");
        }

        SourceList list(nullptr, false);
        QVERIFY(list.import(QUrl::fromLocalFile(txtPath), SourceList::TRANSFER_TXT));
        QCOMPARE(list.count(), 1);
        auto imported = std::dynamic_pointer_cast<Stored>(list.get_ref(0));
        QVERIFY(imported != nullptr);
        QCOMPARE(imported->frequencyDomainSize(), 3u);
        QVERIFY(std::abs(imported->frequency(1) - 1000.f) < 1e-3f);
        QVERIFY(std::abs(imported->coherence(1) - 0.95f) < 1e-3f);

        // Stored::saveWAV must reject impulses with < 2 samples instead of reading OOB.
        Stored emptyStored;
        emptyStored.setTimeDomainSize(1);
        QVERIFY(!emptyStored.saveWAV(QUrl::fromLocalFile(dir.filePath("empty.wav"))));

        // Valid impulse round-trips through Stored::saveWAV -> WavFile::load.
        auto validStored = makeStored("Impulse", 1.0f, 0.75f);
        const QString wavPath = dir.filePath("impulse.wav");
        QVERIFY(validStored->saveWAV(QUrl::fromLocalFile(wavPath)));

        WavFile reloaded;
        QVERIFY(reloaded.load(wavPath));
        QCOMPARE(reloaded.sampleRate(), 48000u);
        float peak = 0.f;
        for (int i = 0; i < 16; ++i) {
            peak = std::max(peak, std::abs(reloaded.nextSample(false)));
        }
        QVERIFY(std::abs(peak - 0.75f) < 1e-4f);
    }

    void emptyEqualizerUpdateDoesNotCrash()
    {
        Source::Equalizer eq;
        eq.setActive(true);
        QVERIFY(QMetaObject::invokeMethod(&eq, "doUpdate", Qt::DirectConnection));
        QCOMPARE(eq.frequencyDomainSize(), 1u);
        QCOMPARE(eq.timeDomainSize(), 1u);
    }
};

QTEST_GUILESS_MAIN(ProjectIoTest)

#include "project_io_test.moc"

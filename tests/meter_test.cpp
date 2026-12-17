#include <atomic>
#include <algorithm>
#include <cmath>
#include <deque>
#include <QTest>

#include "math/meter.h"

class MeterTest : public QObject
{
    Q_OBJECT

private slots:
    void resetStartsWithEmptyHistory()
    {
        Meter meter(3);
        for (int i = 0; i < 3; ++i) {
            meter.add(1.0);
        }
        meter.reset();
        for (int i = 0; i < 3; ++i) {
            meter.add(0.5);
        }

        QCOMPARE(meter.value(), 0.25);
        QCOMPARE(meter.peakSquared(), 0.25);
    }

    void peakUsesLargestRemainingSample()
    {
        Meter meter(3);
        meter.add(1.0);
        meter.add(0.9);
        meter.add(0.8);
        meter.add(0.1);

        QVERIFY(std::abs(meter.peakSquared() - 0.81) < 1e-6);
        meter.add(0.1);
        QVERIFY(std::abs(meter.peakSquared() - 0.64) < 1e-6);
        meter.add(0.1);
        QVERIFY(std::abs(meter.peakSquared() - 0.01) < 1e-6);
    }

    void peakMatchesSlidingWindowAcrossWrapsAndTies()
    {
        Meter meter(7);
        std::deque<double> samples;
        for (int i = 0; i < 200; ++i) {
            const float sample = (i % 13 < 4) ? 0.75f : float((i * 17) % 23) / 23;
            const double squared = double(sample) * sample;
            samples.push_back(squared);
            if (samples.size() > 7) {
                samples.pop_front();
            }
            meter.add(sample);
            QVERIFY(std::abs(meter.peakSquared() - *std::max_element(samples.begin(), samples.end())) < 1e-6);
        }
    }

    void sampleRateChangeClearsPreviousWindow()
    {
        Meter meter(3);
        meter.add(1.0);
        meter.setSampleRate(32); // Fast window: four samples.
        for (int i = 0; i < 4; ++i) {
            meter.add(0.5);
        }
        QCOMPARE(meter.value(), 0.25);
        QCOMPARE(meter.peakSquared(), 0.25);
        for (int i = 0; i < 4; ++i) {
            meter.add(0.25);
        }
        QCOMPARE(meter.value(), 0.0625);
        QCOMPARE(meter.peakSquared(), 0.0625);
    }
};

QTEST_GUILESS_MAIN(MeterTest)
#include "meter_test.moc"

#include <QTest>
#include <cmath>
#include <limits>

#include "math/averaging.h"

class AveragingTest : public QObject
{
    Q_OBJECT

private slots:
    void rollingAverageWrapsWithoutDriftOrLeaks()
    {
        Averaging<float> avg;
        avg.setSize(2);
        avg.setDepth(3);

        avg.append(0, 1.f);
        avg.append(0, 2.f);
        avg.append(0, 3.f);
        QVERIFY(std::abs(avg.value(0) - 2.f) < 1e-6f);

        // Overwrites 1.f -> window is [2, 3, 4].
        avg.append(0, 4.f);
        QVERIFY(std::abs(avg.value(0) - 3.f) < 1e-6f);

        // Bin 1 remains independent.
        QCOMPARE(avg.value(1), 0.f);
        avg.append(1, 10.f);
        QCOMPARE(avg.value(1), 10.f);
    }

    void depthOneWorksCleanly()
    {
        Averaging<Complex> avg;
        avg.setSize(1);
        avg.setDepth(1);

        avg.append(0, Complex(1.f, 2.f));
        QCOMPARE(avg.value(0).real, 1.f);
        QCOMPARE(avg.value(0).imag, 2.f);

        avg.append(0, Complex(3.f, -4.f));
        QCOMPARE(avg.value(0).real, 3.f);
        QCOMPARE(avg.value(0).imag, -4.f);
    }

    void ignoresNonFiniteFloatSamplesAcrossWraparound()
    {
        Averaging<float> avg;
        avg.setSize(1);
        avg.setDepth(3);

        avg.append(0, 2.f);
        avg.append(0, std::numeric_limits<float>::quiet_NaN());
        avg.append(0, 4.f);
        QVERIFY(std::abs(avg.value(0) - 3.f) < 1e-6f);

        // Overwrite 2.f with +inf -> window is [NaN, 4, +inf] -> only 4 is valid.
        avg.append(0, std::numeric_limits<float>::infinity());
        QVERIFY(std::abs(avg.value(0) - 4.f) < 1e-6f);

        // Overwrite NaN with 6.f -> window is [6, 4, +inf] -> avg = 5.
        avg.append(0, 6.f);
        QVERIFY(std::abs(avg.value(0) - 5.f) < 1e-6f);
    }

    void liveDepthResizePreservesMostRecentSamples()
    {
        Averaging<float> avg;
        avg.setSize(1);
        avg.setDepth(5);

        for (int i = 1; i <= 5; ++i) {
            avg.append(0, static_cast<float>(i));
        }
        QVERIFY(std::abs(avg.value(0) - 3.f) < 1e-6f);

        // Shrink 5 -> 2: keeps [4, 5] -> avg = 4.5.
        avg.setDepth(2);
        QVERIFY(std::abs(avg.value(0) - 4.5f) < 1e-6f);

        // Append 7 -> replaces 4, window is [5, 7] -> avg = 6.
        avg.append(0, 7.f);
        QVERIFY(std::abs(avg.value(0) - 6.f) < 1e-6f);

        // Grow 2 -> 4: keeps [5, 7], then append 8 -> [5, 7, 8] -> avg = 20/3.
        avg.setDepth(4);
        QVERIFY(std::abs(avg.value(0) - 6.f) < 1e-6f);
        avg.append(0, 8.f);
        QVERIFY(std::abs(avg.value(0) - (20.f / 3.f)) < 1e-5f);

        avg.reset();
        QCOMPARE(avg.value(0), 0.f);
    }
};

QTEST_GUILESS_MAIN(AveragingTest)
#include "averaging_test.moc"

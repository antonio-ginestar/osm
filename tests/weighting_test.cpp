#include <QTest>
#include <cmath>

#include "math/weighting.h"

namespace {

float measureGainDb(Weighting::Curve curve, unsigned int sampleRate, float freqHz)
{
    Weighting filter(curve, sampleRate);
    const unsigned int settleSamples = sampleRate / 2;
    const unsigned int measureSamples = sampleRate / 2;
    const double omega = 2.0 * M_PI * freqHz / static_cast<double>(sampleRate);

    for (unsigned int i = 0; i < settleSamples; ++i) {
        filter(static_cast<float>(std::sin(omega * i)));
    }

    double sumSq = 0.0;
    for (unsigned int i = settleSamples; i < settleSamples + measureSamples; ++i) {
        const float y = filter(static_cast<float>(std::sin(omega * i)));
        sumSq += static_cast<double>(y) * y;
    }
    const double rms = std::sqrt(sumSq / measureSamples);
    const double inputRms = 1.0 / std::sqrt(2.0);
    return static_cast<float>(20.0 * std::log10(rms / inputRms));
}

} // namespace

class WeightingTest : public QObject
{
    Q_OBJECT

private slots:
    void zCurveIsUnityAcrossSpectrum()
    {
        for (float freq : {100.f, 1000.f, 10000.f}) {
            const float gainDb = measureGainDb(Weighting::Z, 48000, freq);
            QVERIFY2(std::abs(gainDb) < 0.05f, qPrintable(QString("Z @ %1Hz = %2 dB").arg(freq).arg(gainDb)));
        }
    }

    void aCurveAttenuatesLowFrequenciesAndNormalizesNear1kHz()
    {
        const float g100 = measureGainDb(Weighting::A, 48000, 100.f);
        const float g1k = measureGainDb(Weighting::A, 48000, 1000.f);
        const float g10k = measureGainDb(Weighting::A, 48000, 10000.f);

        QVERIFY2(std::isfinite(g100) && std::isfinite(g1k) && std::isfinite(g10k), "non-finite A-weighting gain");
        QVERIFY2(std::abs(g1k) < 1.5f, qPrintable(QString("A @ 1kHz = %1 dB").arg(g1k)));
        QVERIFY2(g100 < -15.0f && g100 > -24.0f, qPrintable(QString("A @ 100Hz = %1 dB").arg(g100)));
        QVERIFY2(g100 < g1k, "A-weighting must attenuate 100Hz relative to 1kHz");
        QVERIFY2(g10k < g1k + 1.0f, qPrintable(QString("A @ 10kHz = %1 dB").arg(g10k)));
    }

    void bAndCCurvesOrderedBetweenAAndZAtLowFrequency()
    {
        const float a100 = measureGainDb(Weighting::A, 48000, 100.f);
        const float b100 = measureGainDb(Weighting::B, 48000, 100.f);
        const float c100 = measureGainDb(Weighting::C, 48000, 100.f);
        const float c1k = measureGainDb(Weighting::C, 48000, 1000.f);

        QVERIFY2(std::abs(c1k) < 1.5f, qPrintable(QString("C @ 1kHz = %1 dB").arg(c1k)));
        QVERIFY2(a100 < b100 && b100 < c100,
                 qPrintable(QString("expected A(%1) < B(%2) < C(%3) @ 100Hz").arg(a100).arg(b100).arg(c100)));
    }

    void sampleRateChangeAndNameRoundTrip()
    {
        QCOMPARE(Weighting::curveName(Weighting::A), QString("A"));
        QCOMPARE(Weighting::curveName(Weighting::B), QString("B"));
        QCOMPARE(Weighting::curveName(Weighting::C), QString("C"));
        QCOMPARE(Weighting::curveName(Weighting::Z), QString("Z"));
        QCOMPARE(Weighting::curveByName("A"), Weighting::A);
        QCOMPARE(Weighting::curveByName("C"), Weighting::C);
        QCOMPARE(Weighting::curveByName("Z"), Weighting::Z);

        const float g96k = measureGainDb(Weighting::A, 96000, 1000.f);
        QVERIFY(std::isfinite(g96k));
        QVERIFY2(std::abs(g96k) < 1.5f, qPrintable(QString("A @ 1kHz/96k = %1 dB").arg(g96k)));
    }
};

QTEST_GUILESS_MAIN(WeightingTest)

#include "weighting_test.moc"

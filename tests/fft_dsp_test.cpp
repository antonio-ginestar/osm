#include <QTest>
#include <cmath>
#include <vector>

#include "abstract/data.h"
#include "math/coherence.h"
#include "math/deconvolution.h"
#include "math/fouriertransform.h"

namespace {
constexpr float kTwoPi = 6.28318530717958647692f;
}

class FftDspTest : public QObject
{
    Q_OBJECT

private slots:
    void fastFftRemovesMeanDcOffsetInsteadOfAmplifyingSum()
    {
        constexpr unsigned int N = 256;
        constexpr unsigned int kBin = 16;
        constexpr float kDc = 0.25f;

        FourierTransform ft(N);
        ft.setWindowFunctionType(WindowFunction::Type::Rectangular);
        ft.prepareFast();

        for (unsigned int i = 0; i < N; ++i) {
            const float tone = std::sin(kTwoPi * static_cast<float>(kBin * i) / static_cast<float>(N));
            ft.add(kDc + tone, kDc);
        }
        ft.transform();

        // Pure DC on channel B and DC+tone on channel A should have near-zero DC bin.
        QVERIFY2(ft.af(0).abs() < 1e-4f, qPrintable(QString("DC bin A=%1").arg(ft.af(0).abs())));
        QVERIFY2(ft.bf(0).abs() < 1e-4f, qPrintable(QString("DC bin B=%1").arg(ft.bf(0).abs())));
        // Tone bin should remain intact (~0.5 amplitude for unit sine).
        QVERIFY2(std::abs(ft.af(kBin).abs() - 0.5f) < 1e-3f,
                 qPrintable(QString("Tone bin A=%1").arg(ft.af(kBin).abs())));
    }

    void deconvolutionRecoversDelayWithDcBias()
    {
        constexpr unsigned int N = 256;
        constexpr unsigned int kDelay = 12;
        constexpr float kDc = 0.2f;

        std::vector<float> ref(N, 0.f);
        // Deterministic pseudo-random excitation.
        unsigned int state = 0x12345678u;
        for (unsigned int i = 0; i < N; ++i) {
            state = state * 1664525u + 1013904223u;
            ref[i] = (static_cast<float>((state >> 8) & 0xFFFFu) / 32768.f) - 1.f;
        }

        Deconvolution deconv(N);
        deconv.setWindowFunctionType(WindowFunction::Type::Rectangular);
        for (unsigned int i = 0; i < N; ++i) {
            const float delayed = ref[(i + N - kDelay) % N];
            deconv.add(delayed + kDc, ref[i] - kDc);
        }
        deconv.transform(nullptr);

        QCOMPARE(deconv.maxIndex(), kDelay);
        QVERIFY(std::isfinite(deconv.get(kDelay)));
    }

    void logTransformRunsAlignedWithoutNaN()
    {
        constexpr unsigned int N = 1024;
        FourierTransform ft(N);
        ft.setSampleRate(48000);
        ft.setType(FourierTransform::Log);
        ft.setLogWindowDenominator(25);
        ft.prepare();

        const auto freqs = ft.getFrequencies();
        QVERIFY(!freqs.empty());
        for (unsigned int i = 0; i < N; ++i) {
            const float s = std::sin(kTwoPi * 1000.f * static_cast<float>(i) / 48000.f);
            ft.add(s, s);
        }
        ft.transform();

        for (unsigned int i = 0; i < freqs.size(); ++i) {
            QVERIFY(std::isfinite(ft.af(i).abs()));
            QVERIFY(std::isfinite(ft.bf(i).abs()));
        }
    }

    void coherenceHandlesIdenticalAndSilentSignalsWithoutNaN()
    {
        constexpr unsigned int N = 64;
        FourierTransform ft(N);
        ft.setWindowFunctionType(WindowFunction::Type::Rectangular);
        ft.prepareFast();

        Coherence coh;
        coh.setDepth(4);
        coh.setSize(N / 2);

        std::vector<Abstract::Data::FTData> dst(N / 2);

        // Silent frames must yield 0.0, never NaN.
        for (unsigned int i = 0; i < N; ++i) {
            ft.add(0.f, 0.f);
        }
        ft.transform();
        coh.calculate(dst.data(), &ft);
        for (unsigned int i = 0; i < N / 2; ++i) {
            QVERIFY(std::isfinite(dst[i].coherence));
            QCOMPARE(dst[i].coherence, 0.f);
        }

        // Identical non-zero tone on both channels must yield ~1.0 at tone bin.
        constexpr unsigned int kBin = 8;
        for (unsigned int i = 0; i < N; ++i) {
            const float tone = std::sin(kTwoPi * static_cast<float>(kBin * i) / static_cast<float>(N));
            ft.add(tone, tone);
        }
        ft.transform();
        coh.calculate(dst.data(), &ft);
        QVERIFY(std::isfinite(dst[kBin].coherence));
        QVERIFY2(dst[kBin].coherence > 0.99f && dst[kBin].coherence <= 1.01f,
                 qPrintable(QString("Coherence=%1").arg(dst[kBin].coherence)));
    }
};

QTEST_GUILESS_MAIN(FftDspTest)
#include "fft_dsp_test.moc"

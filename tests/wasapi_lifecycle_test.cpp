#include <QBuffer>
#include <QElapsedTimer>
#include <QTest>
#include <atomic>
#include <cstring>
#include <deque>
#include <mutex>
#include <vector>

#include <audioclient.h>
#include <mmdeviceapi.h>
#include <mmreg.h>
#include <objbase.h>

#include "audio/plugins/wasapi.h"
#include "audio/stream.h"

namespace {

template <typename Interface>
class ComBase : public Interface
{
public:
    virtual ~ComBase() = default;

    ULONG STDMETHODCALLTYPE AddRef() override
    {
        return ++m_refCount;
    }

    ULONG STDMETHODCALLTYPE Release() override
    {
        return --m_refCount;
    }

    ULONG refCount() const
    {
        return m_refCount.load();
    }

private:
    std::atomic<ULONG> m_refCount{1};
};

class FakeAudioCaptureClient final : public ComBase<IAudioCaptureClient>
{
public:
    struct Packet {
        std::vector<BYTE> bytes;
        UINT32 frames = 0;
        DWORD flags = 0;
    };

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override
    {
        if (!ppv) {
            return E_POINTER;
        }
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IAudioCaptureClient)) {
            *ppv = static_cast<IAudioCaptureClient *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    void pushPacket(Packet packet)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_packets.push_back(std::move(packet));
    }

    void setNextPacketError(HRESULT hr)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_nextError = hr;
    }

    HRESULT STDMETHODCALLTYPE GetNextPacketSize(UINT32 *pNumFramesInNextPacket) override
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (FAILED(m_nextError)) {
            return m_nextError;
        }
        *pNumFramesInNextPacket = m_packets.empty() ? 0u : m_packets.front().frames;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetBuffer(BYTE **ppData, UINT32 *pNumFramesToRead, DWORD *pdwFlags,
                                        UINT64 *, UINT64 *) override
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_packets.empty()) {
            *ppData = nullptr;
            *pNumFramesToRead = 0;
            *pdwFlags = 0;
            return AUDCLNT_S_BUFFER_EMPTY;
        }
        m_inFlight = std::move(m_packets.front());
        m_packets.pop_front();
        *ppData = m_inFlight.bytes.empty() ? nullptr : m_inFlight.bytes.data();
        *pNumFramesToRead = m_inFlight.frames;
        *pdwFlags = m_inFlight.flags;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE ReleaseBuffer(UINT32) override
    {
        ++releasedPackets;
        return S_OK;
    }

    std::atomic<int> releasedPackets{0};

private:
    std::mutex m_mutex;
    std::deque<Packet> m_packets;
    Packet m_inFlight;
    HRESULT m_nextError = S_OK;
};

class FakeAudioRenderClient final : public ComBase<IAudioRenderClient>
{
public:
    explicit FakeAudioRenderClient(UINT32 bytesPerFrame) : m_bytesPerFrame(bytesPerFrame) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override
    {
        if (!ppv) {
            return E_POINTER;
        }
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IAudioRenderClient)) {
            *ppv = static_cast<IAudioRenderClient *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE GetBuffer(UINT32 numFramesRequested, BYTE **ppData) override
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        // Pre-fill with non-zero sentinel so short-read zero-padding is observable.
        m_buffer.assign(static_cast<std::size_t>(numFramesRequested) * m_bytesPerFrame, 0xAA);
        *ppData = m_buffer.data();
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE ReleaseBuffer(UINT32 numFramesWritten, DWORD) override
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        const std::size_t bytes = static_cast<std::size_t>(numFramesWritten) * m_bytesPerFrame;
        m_written.insert(m_written.end(), m_buffer.begin(), m_buffer.begin() + static_cast<std::ptrdiff_t>(bytes));
        ++releaseCount;
        return S_OK;
    }

    std::vector<BYTE> writtenBytes()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_written;
    }

    std::atomic<int> releaseCount{0};

private:
    UINT32 m_bytesPerFrame;
    std::mutex m_mutex;
    std::vector<BYTE> m_buffer;
    std::vector<BYTE> m_written;
};

class FakeAudioClient final : public ComBase<IAudioClient>
{
public:
    FakeAudioClient(FakeAudioCaptureClient *capture, FakeAudioRenderClient *render)
        : m_capture(capture), m_render(render)
    {
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override
    {
        if (!ppv) {
            return E_POINTER;
        }
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IAudioClient)) {
            *ppv = static_cast<IAudioClient *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE Initialize(AUDCLNT_SHAREMODE, DWORD, REFERENCE_TIME, REFERENCE_TIME,
                                         const WAVEFORMATEX *, LPCGUID) override
    {
        return initializeResult;
    }

    HRESULT STDMETHODCALLTYPE GetBufferSize(UINT32 *pNumBufferFrames) override
    {
        *pNumBufferFrames = bufferFrames;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetStreamLatency(REFERENCE_TIME *phnsLatency) override
    {
        *phnsLatency = 100000;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetCurrentPadding(UINT32 *pNumPaddingFrames) override
    {
        std::lock_guard<std::mutex> lock(m_paddingMutex);
        if (!m_paddingQueue.empty()) {
            *pNumPaddingFrames = m_paddingQueue.front();
            m_paddingQueue.pop_front();
        } else {
            *pNumPaddingFrames = 0;
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE IsFormatSupported(AUDCLNT_SHAREMODE, const WAVEFORMATEX *, WAVEFORMATEX **) override
    {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetMixFormat(WAVEFORMATEX **ppDeviceFormat) override
    {
        auto *fmt = static_cast<WAVEFORMATEX *>(CoTaskMemAlloc(sizeof(WAVEFORMATEX)));
        if (!fmt) {
            return E_OUTOFMEMORY;
        }
        std::memset(fmt, 0, sizeof(WAVEFORMATEX));
        fmt->wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
        fmt->nChannels = 2;
        fmt->nSamplesPerSec = 48000;
        fmt->wBitsPerSample = 32;
        fmt->nBlockAlign = 8;
        fmt->nAvgBytesPerSec = 48000 * 8;
        *ppDeviceFormat = fmt;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetDevicePeriod(REFERENCE_TIME *phnsDefaultDevicePeriod,
                                              REFERENCE_TIME *phnsMinimumDevicePeriod) override
    {
        if (phnsDefaultDevicePeriod) {
            *phnsDefaultDevicePeriod = 100000;
        }
        if (phnsMinimumDevicePeriod) {
            *phnsMinimumDevicePeriod = 30000;
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Start() override
    {
        ++startCount;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Stop() override
    {
        ++stopCount;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Reset() override
    {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE SetEventHandle(HANDLE eventHandle) override
    {
        m_eventHandle.store(eventHandle);
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetService(REFIID riid, void **ppv) override
    {
        if (riid == __uuidof(IAudioCaptureClient) && m_capture) {
            *ppv = static_cast<IAudioCaptureClient *>(m_capture);
            m_capture->AddRef();
            return S_OK;
        }
        if (riid == __uuidof(IAudioRenderClient) && m_render) {
            *ppv = static_cast<IAudioRenderClient *>(m_render);
            m_render->AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    void pushPadding(UINT32 frames)
    {
        std::lock_guard<std::mutex> lock(m_paddingMutex);
        m_paddingQueue.push_back(frames);
    }

    void signalEvent() const
    {
        HANDLE h = m_eventHandle.load();
        if (h) {
            SetEvent(h);
        }
    }

    HRESULT initializeResult = S_OK;
    UINT32 bufferFrames = 16;
    std::atomic<int> startCount{0};
    std::atomic<int> stopCount{0};

private:
    FakeAudioCaptureClient *m_capture;
    FakeAudioRenderClient *m_render;
    std::atomic<HANDLE> m_eventHandle{nullptr};
    std::mutex m_paddingMutex;
    std::deque<UINT32> m_paddingQueue;
};

class FakeMMDevice final : public ComBase<IMMDevice>
{
public:
    explicit FakeMMDevice(FakeAudioClient *client) : m_client(client) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override
    {
        if (!ppv) {
            return E_POINTER;
        }
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IMMDevice)) {
            *ppv = static_cast<IMMDevice *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE Activate(REFIID iid, DWORD, PROPVARIANT *, void **ppInterface) override
    {
        if (iid == __uuidof(IAudioClient) && m_client) {
            *ppInterface = static_cast<IAudioClient *>(m_client);
            m_client->AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE OpenPropertyStore(DWORD, IPropertyStore **) override
    {
        return E_NOTIMPL;
    }

    HRESULT STDMETHODCALLTYPE GetId(LPWSTR *) override
    {
        return E_NOTIMPL;
    }

    HRESULT STDMETHODCALLTYPE GetState(DWORD *pdwState) override
    {
        *pdwState = DEVICE_STATE_ACTIVE;
        return S_OK;
    }

private:
    FakeAudioClient *m_client;
};

class FakeMMDeviceEnumerator final : public ComBase<IMMDeviceEnumerator>
{
public:
    explicit FakeMMDeviceEnumerator(FakeMMDevice *device) : m_device(device) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override
    {
        if (!ppv) {
            return E_POINTER;
        }
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IMMDeviceEnumerator)) {
            *ppv = static_cast<IMMDeviceEnumerator *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE EnumAudioEndpoints(EDataFlow, DWORD, IMMDeviceCollection **) override
    {
        return E_NOTIMPL;
    }

    HRESULT STDMETHODCALLTYPE GetDefaultAudioEndpoint(EDataFlow, ERole, IMMDevice **) override
    {
        return E_NOTIMPL;
    }

    HRESULT STDMETHODCALLTYPE GetDevice(LPCWSTR, IMMDevice **ppDevice) override
    {
        if (FAILED(getDeviceResult) || !m_device) {
            *ppDevice = nullptr;
            return FAILED(getDeviceResult) ? getDeviceResult : E_FAIL;
        }
        *ppDevice = static_cast<IMMDevice *>(m_device);
        m_device->AddRef();
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE RegisterEndpointNotificationCallback(IMMNotificationClient *) override
    {
        return E_NOTIMPL;
    }

    HRESULT STDMETHODCALLTYPE UnregisterEndpointNotificationCallback(IMMNotificationClient *) override
    {
        return E_NOTIMPL;
    }

    HRESULT getDeviceResult = S_OK;

private:
    FakeMMDevice *m_device;
};

} // namespace

class WasapiLifecycleTest : public QObject
{
    Q_OBJECT

private slots:
    void openRejectsInvalidInputsAndCleansUpOnFailure()
    {
        FakeAudioCaptureClient capture;
        FakeAudioRenderClient render(8);
        FakeAudioClient client(&capture, &render);
        FakeMMDevice device(&client);
        FakeMMDeviceEnumerator enumerator(&device);

        {
            audio::WasapiPlugin plugin(&enumerator);
            QBuffer endpoint;
            QCOMPARE(plugin.open("", audio::Plugin::Input, {48000, 2}, &endpoint), nullptr);
            QCOMPARE(plugin.open("fake-id", audio::Plugin::Input, {48000, 2}, nullptr), nullptr);

            client.initializeResult = AUDCLNT_E_UNSUPPORTED_FORMAT;
            QCOMPARE(plugin.open("fake-id", audio::Plugin::Input, {48000, 2}, &endpoint), nullptr);
        }

        QCOMPARE(enumerator.refCount(), ULONG{1});
        QCOMPARE(device.refCount(), ULONG{1});
        QCOMPARE(client.refCount(), ULONG{1});
        QCOMPARE(capture.refCount(), ULONG{1});
        QCOMPARE(render.refCount(), ULONG{1});
    }

    void captureDrainsMultiPacketBurstWritesSilenceAndClosesFast()
    {
        FakeAudioCaptureClient capture;
        FakeAudioClient client(&capture, nullptr);
        FakeMMDevice device(&client);
        FakeMMDeviceEnumerator enumerator(&device);

        // Queue a normal packet (2 frames, 2ch float = 16 bytes) followed by a SILENT packet (2 frames).
        const float samples[4] = {0.25f, -0.5f, 0.75f, -1.0f};
        FakeAudioCaptureClient::Packet audioPacket;
        audioPacket.frames = 2;
        audioPacket.bytes.resize(sizeof(samples));
        std::memcpy(audioPacket.bytes.data(), samples, sizeof(samples));
        capture.pushPacket(std::move(audioPacket));

        FakeAudioCaptureClient::Packet silentPacket;
        silentPacket.frames = 2;
        silentPacket.flags = AUDCLNT_BUFFERFLAGS_SILENT;
        capture.pushPacket(std::move(silentPacket));

        QBuffer endpoint;
        {
            audio::WasapiPlugin plugin(&enumerator);
            audio::Stream *stream = plugin.open("fake-capture", audio::Plugin::Input, {48000, 2}, &endpoint);
            QVERIFY(stream != nullptr);

            client.signalEvent();
            QTRY_COMPARE_WITH_TIMEOUT(capture.releasedPackets.load(), 2, 2000);

            QElapsedTimer closeTimer;
            closeTimer.start();
            stream->close();
            QCoreApplication::processEvents();
            QVERIFY2(closeTimer.elapsed() < 500,
                     qPrintable(QString("close stalled %1 ms").arg(closeTimer.elapsed())));
        }

        QCOMPARE(client.stopCount.load(), 1);
        QCOMPARE(endpoint.buffer().size(), 32);

        float received[8] = {};
        std::memcpy(received, endpoint.buffer().constData(), sizeof(received));
        for (int i = 0; i < 4; ++i) {
            QCOMPARE(received[i], samples[i]);
        }
        for (int i = 4; i < 8; ++i) {
            QCOMPARE(received[i], 0.0f);
        }

        QCOMPARE(enumerator.refCount(), ULONG{1});
        QCOMPARE(device.refCount(), ULONG{1});
        QCOMPARE(client.refCount(), ULONG{1});
        QCOMPARE(capture.refCount(), ULONG{1});
    }

    void renderZeroPadsShortReadAndSkipsFullBuffer()
    {
        FakeAudioRenderClient render(8);
        FakeAudioClient client(nullptr, &render);
        client.bufferFrames = 4; // 32 bytes total
        client.pushPadding(4);   // full buffer -> must skip
        client.pushPadding(0);   // 4 frames available
        FakeMMDevice device(&client);
        FakeMMDeviceEnumerator enumerator(&device);

        // Supply only 2 frames (16 bytes); remaining 16 bytes must be zero-padded.
        const float samples[4] = {0.1f, 0.2f, 0.3f, 0.4f};
        QByteArray input(reinterpret_cast<const char *>(samples), sizeof(samples));
        QBuffer endpoint(&input);

        {
            audio::WasapiPlugin plugin(&enumerator);
            audio::Stream *stream = plugin.open("fake-render", audio::Plugin::Output, {48000, 2}, &endpoint);
            QVERIFY(stream != nullptr);

            client.signalEvent(); // sees padding == bufferFrames -> skips
            QTest::qWait(20);
            QCOMPARE(render.releaseCount.load(), 0);

            client.signalEvent(); // sees padding == 0 -> reads 16 bytes + zero-pads 16 bytes
            QTRY_COMPARE_WITH_TIMEOUT(render.releaseCount.load(), 1, 2000);

            stream->close();
            QCoreApplication::processEvents();
        }

        const auto written = render.writtenBytes();
        QCOMPARE(written.size(), std::size_t{32});
        float rendered[8] = {};
        std::memcpy(rendered, written.data(), sizeof(rendered));
        for (int i = 0; i < 4; ++i) {
            QCOMPARE(rendered[i], samples[i]);
        }
        for (int i = 4; i < 8; ++i) {
            QCOMPARE(rendered[i], 0.0f);
        }

        QCOMPARE(client.stopCount.load(), 1);
        QCOMPARE(client.refCount(), ULONG{1});
        QCOMPARE(render.refCount(), ULONG{1});
    }

    void captureExitsCleanlyOnDeviceInvalidated()
    {
        FakeAudioCaptureClient capture;
        capture.setNextPacketError(AUDCLNT_E_DEVICE_INVALIDATED);
        FakeAudioClient client(&capture, nullptr);
        FakeMMDevice device(&client);
        FakeMMDeviceEnumerator enumerator(&device);

        QBuffer endpoint;
        {
            audio::WasapiPlugin plugin(&enumerator);
            audio::Stream *stream = plugin.open("fake-capture", audio::Plugin::Input, {48000, 2}, &endpoint);
            QVERIFY(stream != nullptr);

            client.signalEvent();
            QTRY_COMPARE_WITH_TIMEOUT(client.stopCount.load(), 1, 2000);

            stream->close();
            QCoreApplication::processEvents();
        }

        QCOMPARE(client.refCount(), ULONG{1});
        QCOMPARE(capture.refCount(), ULONG{1});
    }
};

QTEST_GUILESS_MAIN(WasapiLifecycleTest)

#include "wasapi_lifecycle_test.moc"

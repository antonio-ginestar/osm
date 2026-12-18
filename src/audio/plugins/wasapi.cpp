/**
 *  OSM
 *  Copyright (C) 2021  Pavel Smokotnin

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

#include <initguid.h>
#include "wasapi.h"
#include <comdef.h>
#include <Audioclient.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys.h>
#include <QMap>
#include <QThread>
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <list>
#include <string>
#include <vector>

namespace audio {

namespace {

template<typename T>
class ComPtr
{
public:
    ComPtr() = default;
    explicit ComPtr(T *p) : m_ptr(p) {}
    ~ComPtr() { reset(); }

    ComPtr(const ComPtr &) = delete;
    ComPtr &operator=(const ComPtr &) = delete;

    T *get() const noexcept { return m_ptr; }
    T *operator->() const noexcept { return m_ptr; }
    explicit operator bool() const noexcept { return m_ptr != nullptr; }

    T **put() noexcept
    {
        reset();
        return &m_ptr;
    }

    T *release() noexcept
    {
        T *p = m_ptr;
        m_ptr = nullptr;
        return p;
    }

    void reset(T *p = nullptr) noexcept
    {
        if (m_ptr) {
            m_ptr->Release();
        }
        m_ptr = p;
    }

private:
    T *m_ptr = nullptr;
};

template<typename T>
class CoTaskMemPtr
{
public:
    CoTaskMemPtr() = default;
    ~CoTaskMemPtr() { reset(); }

    CoTaskMemPtr(const CoTaskMemPtr &) = delete;
    CoTaskMemPtr &operator=(const CoTaskMemPtr &) = delete;

    T *get() const noexcept { return m_ptr; }
    T *operator->() const noexcept { return m_ptr; }
    explicit operator bool() const noexcept { return m_ptr != nullptr; }

    T **put() noexcept
    {
        reset();
        return &m_ptr;
    }

    void reset() noexcept
    {
        if (m_ptr) {
            CoTaskMemFree(m_ptr);
            m_ptr = nullptr;
        }
    }

private:
    T *m_ptr = nullptr;
};

class PropVariantGuard
{
public:
    PropVariantGuard() { PropVariantInit(&m_value); }
    ~PropVariantGuard() { clear(); }

    PropVariantGuard(const PropVariantGuard &) = delete;
    PropVariantGuard &operator=(const PropVariantGuard &) = delete;

    PROPVARIANT *get() noexcept { return &m_value; }
    const PROPVARIANT &value() const noexcept { return m_value; }

    void clear() noexcept
    {
        PropVariantClear(&m_value);
        PropVariantInit(&m_value);
    }

private:
    PROPVARIANT m_value{};
};

class HandleGuard
{
public:
    explicit HandleGuard(HANDLE h = nullptr) : m_handle(h) {}
    ~HandleGuard()
    {
        if (m_handle) {
            CloseHandle(m_handle);
        }
    }

    HandleGuard(const HandleGuard &) = delete;
    HandleGuard &operator=(const HandleGuard &) = delete;

    HANDLE get() const noexcept { return m_handle; }
    explicit operator bool() const noexcept { return m_handle != nullptr; }

    HANDLE release() noexcept
    {
        HANDLE h = m_handle;
        m_handle = nullptr;
        return h;
    }

private:
    HANDLE m_handle = nullptr;
};

class ComScope
{
public:
    explicit ComScope(DWORD coInit)
    {
        const HRESULT hr = CoInitializeEx(nullptr, coInit);
        m_initialized = SUCCEEDED(hr);
    }
    ~ComScope()
    {
        if (m_initialized) {
            CoUninitialize();
        }
    }

    ComScope(const ComScope &) = delete;
    ComScope &operator=(const ComScope &) = delete;

private:
    bool m_initialized = false;
};

} // namespace

bool checkStatus(HRESULT result, QString message = "", std::list<HRESULT> goodStatuses = {S_OK});
#define checkCall(foo, returnval, message)                                               \
    do {                                                                                 \
        if (!checkStatus(foo, QString(message) + " " + QString::number(__LINE__))) {     \
            return returnval;                                                            \
        }                                                                                \
    } while (false)

#define checkEnumerator(returnval)        \
    do {                                  \
        if (!m_enumerator) {              \
            qCritical() << "no enumerator"; \
            return returnval;             \
        }                                 \
    } while (false)

WasapiPlugin::WasapiPlugin(IMMDeviceEnumerator *enumerator)
    : m_enumerator(enumerator)
{
    if (m_enumerator) {
        m_enumerator->AddRef();
        return;
    }
    checkStatus(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr,
                                 CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
                                 reinterpret_cast<LPVOID *>(&m_enumerator)),
                "CoCreateInstance");
}

WasapiPlugin::~WasapiPlugin()
{
    if (m_enumerator) {
        m_enumerator->Release();
        m_enumerator = nullptr;
    }
}

QString WasapiPlugin::name() const
{
    return "WASAPI";
}

DeviceInfo::List WasapiPlugin::getDeviceInfoList() const
{
    checkEnumerator({});
    UINT count = 0;
    DeviceInfo::List list = {};
    ComPtr<IMMDeviceCollection> devices;

    checkCall(m_enumerator->EnumAudioEndpoints(
                  EDataFlow::eAll,
                  DEVICE_STATE_ACTIVE,
                  devices.put()),
              list,
              "EnumAudioEndpoints");

    checkCall(devices->GetCount(&count), {}, "GetCount");

    // PKEY_Device_FriendlyName
    static constexpr PROPERTYKEY kDeviceFriendlyName = {
        { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } },
        14
    };

    for (ULONG i = 0; i < count; ++i) {
        ComPtr<IMMDevice> device;
        ComPtr<IMMEndpoint> endpoint;
        ComPtr<IPropertyStore> properties;
        CoTaskMemPtr<WCHAR> deviceID;
        PropVariantGuard propertyValue;
        EDataFlow deviceFlow = eAll;
        UINT channelCount = 0;

        if (!checkStatus(devices->Item(i, device.put()), "GetDevice")) {
            continue;
        }
        if (!checkStatus(device->GetId(deviceID.put()), "GetId")) {
            continue;
        }
        if (!checkStatus(device->QueryInterface(__uuidof(IMMEndpoint), reinterpret_cast<void **>(endpoint.put())),
                         "IMMEndpoint")) {
            continue;
        }
        if (!checkStatus(endpoint->GetDataFlow(&deviceFlow), "GetDataFlow")) {
            continue;
        }

        DeviceInfo info(QString::fromWCharArray(deviceID.get()), name());
        if (list.indexOf(info) != -1) {
            continue;
        }
        if (!checkStatus(device->OpenPropertyStore(STGM_READ, properties.put()), "OpenPropertyStore")) {
            continue;
        }

        if (!checkStatus(properties->GetValue(kDeviceFriendlyName, propertyValue.get()), "PKEY_Device_FriendlyName")) {
            continue;
        }
        if (propertyValue.value().vt == VT_LPWSTR && propertyValue.value().pwszVal) {
            info.setName(QString::fromWCharArray(propertyValue.value().pwszVal));
        }
        propertyValue.clear();

        if (!checkStatus(properties->GetValue(PKEY_AudioEngine_DeviceFormat, propertyValue.get()),
                         "PKEY_AudioEngine_DeviceFormat")) {
            continue;
        }
        if (propertyValue.value().vt == VT_BLOB &&
            propertyValue.value().blob.cbSize >= sizeof(WAVEFORMATEX) &&
            propertyValue.value().blob.pBlobData) {
            const auto *deviceFormat = reinterpret_cast<const WAVEFORMATEX *>(propertyValue.value().blob.pBlobData);
            info.setDefaultSampleRate(deviceFormat->nSamplesPerSec);
            channelCount = deviceFormat->nChannels;
        }

        //TODO: FIX it! More than 2 outputs don't work in system
        if (deviceFlow == EDataFlow::eRender && channelCount > 2) {
            channelCount = 2;
        }

        QStringList channelNames = {};
        channelNames.reserve(static_cast<qsizetype>(channelCount));
        for (UINT currentChannel = 1; currentChannel <= channelCount; ++currentChannel) {
            channelNames.push_back(QString::number(currentChannel));
        }
        switch (deviceFlow) {
        case EDataFlow::eRender:
            info.setOutputChannels(channelNames);
            break;
        case EDataFlow::eCapture:
            info.setInputChannels(channelNames);
            break;
        default:
            break;
        }
        list.push_back(info);
    }
    return list;
}

DeviceInfo::Id WasapiPlugin::defaultDeviceId(const Plugin::Direction &mode) const
{
    checkEnumerator({});
    DeviceInfo::Id id = {};
    ComPtr<IMMDevice> device;
    CoTaskMemPtr<WCHAR> deviceID;
    EDataFlow flow = (mode == Direction::Input ? eCapture : eRender);

    checkCall(m_enumerator->GetDefaultAudioEndpoint(flow, ERole::eMultimedia, device.put()),
              id,
              "GetDefaultAudioEndpoint");

    checkCall(device->GetId(deviceID.put()), id, "GetId");
    id = QString::fromWCharArray(deviceID.get());
    return id;
}

Format WasapiPlugin::deviceFormat(const DeviceInfo::Id &id, const Plugin::Direction &mode) const
{
    checkEnumerator({});
    auto list = getDeviceInfoList();
    auto it = std::find_if(list.begin(), list.end(), [&id](auto &e) {
        return e.id() == id;
    });

    if (it == list.end()) {
        return {};
    }
    auto device = *it;
    unsigned int channelCount = static_cast<unsigned int>(
        mode == Direction::Input ? device.inputChannels().count() : device.outputChannels().count());

    return {
        device.defaultSampleRate(),
        channelCount
    };
}

QDebug operator << (QDebug dbg, const WAVEFORMATEX &format)
{
    dbg.nospace() << "\nWAVEFORMATEX: {"
                  << "nChannels: "        << format.nChannels << " "
                  << "nAvgBytesPerSec: "  << format.nAvgBytesPerSec << " "
                  << "nBlockAlign: "      << format.nBlockAlign << " "
                  << "nSamplesPerSec: "   << format.nSamplesPerSec << " "
                  << "wBitsPerSample: "   << format.wBitsPerSample << " "
                  << "wFormatTag: "       << format.wFormatTag << " "
                  << "cbSize: "           << format.cbSize << " "
                  << "} \n";

    return dbg.maybeSpace();
}

QDebug operator << (QDebug dbg, const _GUID &guid)
{
    dbg.nospace() << "{"
                  << guid.Data1 << ":"
                  << guid.Data2 << ":"
                  << guid.Data3 << ":"
                  << guid.Data4[0] << guid.Data4[1] << guid.Data4[2] << guid.Data4[3]
                  << guid.Data4[4] << guid.Data4[5] << guid.Data4[6] << guid.Data4[7]
                  << "}";

    return dbg.maybeSpace();
}

Stream *WasapiPlugin::open(const DeviceInfo::Id &id, const Plugin::Direction &mode, const Format &format,
                           QIODevice *endpoint)
{
    checkEnumerator(nullptr);
    if (id.isEmpty() || !endpoint) {
        return nullptr;
    }

    HandleGuard streamReadyEvent(CreateEvent(nullptr, FALSE, FALSE, nullptr));
    if (!streamReadyEvent) {
        qCritical() << "can't start stream without event handle";
        return nullptr;
    }

    ComScope com(COINIT_APARTMENTTHREADED);
    const std::wstring deviceID = id.toStdWString();

    ComPtr<IMMDevice> device;
    ComPtr<IAudioClient> client;
    checkCall(m_enumerator->GetDevice(deviceID.c_str(), device.put()), nullptr, "GetDevice");
    checkCall(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void **>(client.put())),
              nullptr,
              "Activate IAudioClient");

    CoTaskMemPtr<WAVEFORMATEX> waveFormat;
    Format streamFormat = format;
    checkCall(client->GetMixFormat(waveFormat.put()), nullptr, "GetMixFormat");

    streamFormat.sampleRate = waveFormat->nSamplesPerSec;
    const WORD channels = static_cast<WORD>(streamFormat.channelCount);
    const WORD blockAlign = static_cast<WORD>(channels * sizeof(float));
    const DWORD byteRate = static_cast<DWORD>(streamFormat.sampleRate) * blockAlign;

    if (waveFormat->wFormatTag != WAVE_FORMAT_EXTENSIBLE) {
        waveFormat->wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
        waveFormat->nChannels = channels;
        waveFormat->nSamplesPerSec = streamFormat.sampleRate;
        waveFormat->wBitsPerSample = static_cast<WORD>(sizeof(float) * 8);
        waveFormat->nAvgBytesPerSec = byteRate;
        waveFormat->nBlockAlign = blockAlign;
        waveFormat->cbSize = 0;
    } else {
        auto *formatEx = reinterpret_cast<WAVEFORMATEXTENSIBLE *>(waveFormat.get());
        formatEx->Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
        formatEx->Format.nChannels = channels;
        formatEx->dwChannelMask = (streamFormat.channelCount >= 32)
                                      ? 0xFFFFFFFFu
                                      : ((1u << streamFormat.channelCount) - 1u);
        formatEx->Format.nSamplesPerSec = streamFormat.sampleRate;
        formatEx->Format.wBitsPerSample = static_cast<WORD>(sizeof(float) * 8);
        formatEx->Format.nAvgBytesPerSec = byteRate;
        formatEx->Format.nBlockAlign = blockAlign;
        formatEx->Samples.wValidBitsPerSample = 32;
        formatEx->SubFormat = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;
    }

    REFERENCE_TIME defaultPeriod = 0;
    checkCall(client->GetDevicePeriod(&defaultPeriod, nullptr), nullptr, "GetDevicePeriod");

    checkCall(client->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                 AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM,
                                 defaultPeriod * 10, 0, waveFormat.get(), nullptr),
              nullptr,
              "Initialize audio client");

    checkCall(client->SetEventHandle(streamReadyEvent.get()), nullptr, "SetEventHandle");

    UINT32 bufferSizeInFrames = 0;
    checkCall(client->GetBufferSize(&bufferSizeInFrames), nullptr, "GetBufferSize");
    const UINT32 bytesPerFrame = waveFormat->nBlockAlign;
    waveFormat.reset();

    Stream *stream = nullptr;
    switch (mode) {
    case Output: {
        ComPtr<IAudioRenderClient> renderClient;
        checkCall(client->GetService(__uuidof(IAudioRenderClient), reinterpret_cast<void **>(renderClient.put())),
                  nullptr,
                  "GetService IAudioRenderClient");

        checkCall(client->Start(), nullptr, "start client");

        endpoint->open(QIODevice::ReadOnly);

        stream = new Stream(streamFormat);
        IAudioClient *rawClient = client.release();
        IAudioRenderClient *rawRenderClient = renderClient.release();
        HANDLE rawEvent = streamReadyEvent.release();

        QThread *audioEndpointThread = QThread::create(
        [stream, rawRenderClient, endpoint, rawEvent, rawClient, bufferSizeInFrames, bytesPerFrame]() {
            ComScope workerCom(COINIT_MULTITHREADED);
            BYTE *data = nullptr;
            UINT32 padding = 0;

            while (stream->active() && endpoint->isOpen()) {
                const DWORD waitResult = WaitForSingleObject(rawEvent, 1000);
                if (waitResult == WAIT_TIMEOUT) {
                    continue;
                }
                if (waitResult != WAIT_OBJECT_0 || !stream->active() || !endpoint->isOpen()) {
                    break;
                }
                if (!checkStatus(rawClient->GetCurrentPadding(&padding), "GetCurrentPadding")) {
                    break;
                }
                if (padding >= bufferSizeInFrames) {
                    continue;
                }
                const UINT32 framesAvailable = bufferSizeInFrames - padding;
                if (!checkStatus(rawRenderClient->GetBuffer(framesAvailable, &data), "GetBuffer")) {
                    break;
                }
                const qint64 expectedBytes = static_cast<qint64>(framesAvailable) * bytesPerFrame;
                const qint64 bytesRead = endpoint->read(reinterpret_cast<char *>(data), expectedBytes);
                if (bytesRead < expectedBytes) {
                    const qint64 validBytes = std::max<qint64>(0, bytesRead);
                    std::memset(data + validBytes, 0, static_cast<std::size_t>(expectedBytes - validBytes));
                }
                if (!checkStatus(rawRenderClient->ReleaseBuffer(framesAvailable, 0x00), "ReleaseBuffer")) {
                    break;
                }
            }
            checkStatus(rawClient->Stop(), "stop client");
        });
        audioEndpointThread->start();

        connect(stream, &Stream::closeMe, this, [stream, endpoint, rawClient, audioEndpointThread, rawRenderClient,
                rawEvent]() {
            // Wake WaitForSingleObject immediately instead of stalling up to 1000 ms on close.
            SetEvent(rawEvent);
            audioEndpointThread->wait();
            delete audioEndpointThread;
            endpoint->close();
            CloseHandle(rawEvent);
            rawRenderClient->Release();
            rawClient->Release();
            stream->deleteLater();
        }, Qt::DirectConnection);
        break;
    }

    case Input: {
        ComPtr<IAudioCaptureClient> captureClient;
        checkCall(client->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void **>(captureClient.put())),
                  nullptr,
                  "GetService IAudioCaptureClient");

        checkCall(client->Start(), nullptr, "start client");

        endpoint->open(QIODevice::WriteOnly);
        stream = new Stream(streamFormat);
        IAudioClient *rawClient = client.release();
        IAudioCaptureClient *rawCaptureClient = captureClient.release();
        HANDLE rawEvent = streamReadyEvent.release();

        QThread *audioEndpointThread = QThread::create(
        [stream, rawCaptureClient, endpoint, rawEvent, rawClient, bytesPerFrame]() {
            ComScope workerCom(COINIT_MULTITHREADED);
            BYTE *data = nullptr;
            UINT32 availableFramesCount = 0;
            DWORD flags = 0;
            std::vector<char> silenceBuffer;

            while (stream->active() && endpoint->isOpen()) {
                const DWORD waitResult = WaitForSingleObject(rawEvent, 1000);
                if (waitResult == WAIT_TIMEOUT) {
                    continue;
                }
                if (waitResult != WAIT_OBJECT_0 || !stream->active() || !endpoint->isOpen()) {
                    break;
                }

                // Drain every queued capture packet so multi-packet bursts never fall behind.
                bool deviceFailed = false;
                while (stream->active() && endpoint->isOpen()) {
                    if (!checkStatus(rawCaptureClient->GetNextPacketSize(&availableFramesCount), "GetNextPacketSize")) {
                        deviceFailed = true;
                        break;
                    }
                    if (availableFramesCount == 0) {
                        break;
                    }
                    if (!checkStatus(rawCaptureClient->GetBuffer(&data, &availableFramesCount, &flags, nullptr, nullptr),
                                     "GetBuffer")) {
                        deviceFailed = true;
                        break;
                    }
                    const qint64 byteCount = static_cast<qint64>(availableFramesCount) * bytesPerFrame;
                    if (byteCount > 0) {
                        if (flags & AUDCLNT_BUFFERFLAGS_SILENT) {
                            // Keep sample timing and phase aligned when Windows flags silent packets.
                            if (silenceBuffer.size() < static_cast<std::size_t>(byteCount)) {
                                silenceBuffer.assign(static_cast<std::size_t>(byteCount), 0);
                            }
                            endpoint->write(silenceBuffer.data(), byteCount);
                        } else if (data) {
                            endpoint->write(reinterpret_cast<char *>(data), byteCount);
                        }
                    }
                    if (!checkStatus(rawCaptureClient->ReleaseBuffer(availableFramesCount), "ReleaseBuffer")) {
                        deviceFailed = true;
                        break;
                    }
                }
                if (deviceFailed) {
                    break;
                }
            }
            checkStatus(rawClient->Stop(), "stop client");
        });

        connect(stream, &Stream::closeMe, this, [stream, endpoint, rawClient, audioEndpointThread, rawCaptureClient,
                rawEvent]() {
            SetEvent(rawEvent);
            audioEndpointThread->wait();
            delete audioEndpointThread;
            endpoint->close();
            CloseHandle(rawEvent);
            rawCaptureClient->Release();
            rawClient->Release();
            stream->deleteLater();
        }, Qt::DirectConnection);
        audioEndpointThread->start();
        break;
    }
    }

    return stream;
}

bool checkStatus(HRESULT result, QString message, std::list<HRESULT> goodStatuses)
{
    if (std::find(goodStatuses.begin(), goodStatuses.end(), result) != goodStatuses.end()) {
        return true;
    }

    _com_error error(result);
    LPCTSTR errorMessage = error.ErrorMessage();
    static const QMap<HRESULT, QString> errorDesc = {
        {AUDCLNT_E_ALREADY_INITIALIZED, "AUDCLNT_E_ALREADY_INITIALIZED"},
        {AUDCLNT_E_BUFFER_SIZE_NOT_ALIGNED, "AUDCLNT_E_BUFFER_SIZE_NOT_ALIGNED"},
        {AUDCLNT_E_BUFFER_SIZE_ERROR, "AUDCLNT_E_BUFFER_SIZE_ERROR"},
        {AUDCLNT_E_CPUUSAGE_EXCEEDED, "AUDCLNT_E_CPUUSAGE_EXCEEDED"},
        {AUDCLNT_E_DEVICE_INVALIDATED, "AUDCLNT_E_DEVICE_INVALIDATED"},
        {AUDCLNT_E_DEVICE_IN_USE, "AUDCLNT_E_DEVICE_IN_USE"},
        {AUDCLNT_E_ENDPOINT_CREATE_FAILED, "AUDCLNT_E_ENDPOINT_CREATE_FAILED"},
        {AUDCLNT_E_INVALID_DEVICE_PERIOD, "AUDCLNT_E_INVALID_DEVICE_PERIOD"},
        {AUDCLNT_E_UNSUPPORTED_FORMAT, "AUDCLNT_E_UNSUPPORTED_FORMAT"},
        {AUDCLNT_E_EXCLUSIVE_MODE_NOT_ALLOWED, "AUDCLNT_E_EXCLUSIVE_MODE_NOT_ALLOWED"},
        {AUDCLNT_E_BUFDURATION_PERIOD_NOT_EQUAL, "AUDCLNT_E_BUFDURATION_PERIOD_NOT_EQUAL"},
        {AUDCLNT_E_SERVICE_NOT_RUNNING, "AUDCLNT_E_SERVICE_NOT_RUNNING"},
        {E_INVALIDARG, "E_INVALIDARG"}
    };
    qDebug() << message << Qt::hex << result << QString::fromWCharArray(errorMessage) << errorDesc.value(result, "unknown");

    return false;
}

} // namespace audio

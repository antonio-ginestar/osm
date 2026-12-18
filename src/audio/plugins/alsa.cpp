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
#include "alsa.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <QPointer>
#include <unistd.h>
#define ALSA_BUFFER_SIZE 1024
#define ALSA_PERIOD_SIZE 64

struct pcm_guard {
    explicit pcm_guard() {}

    int open(const char *name, snd_pcm_stream_t stream, int mode)
    {
        return snd_pcm_open(&handle, name, stream, mode);
    }

    void release()
    {
        handle = nullptr;
    }

    ~pcm_guard()
    {
        if (handle) {
            snd_pcm_close(handle);
        }
    }
    snd_pcm_t *handle = nullptr;
};

struct CStringGuard {
    char *ptr = nullptr;
    ~CStringGuard()
    {
        std::free(ptr);
    }
};

namespace audio {

bool checkStatus(int errorCode, QString message = "", std::list<int> goodStatuses = {0});

# define checkCall(foo, returnval) \
    if (!checkStatus(foo, QString::number(__LINE__))) {\
        return returnval;\
    }

# define checkContinue(foo) \
    if (!checkStatus(foo, QString::number(__LINE__))) {\
        continue;\
    }

AlsaPlugin::AlsaPlugin() : m_list()
{
    m_default[Direction::Input] = DeviceInfo::Id();
    m_default[Direction::Output] = DeviceInfo::Id();
}

QString AlsaPlugin::name() const
{
    return "ALSA";
}

DeviceInfo::List AlsaPlugin::getDeviceInfoList() const
{
    DeviceInfo::List list = {};
    int cardIndex = -1, deviceIndex = -1;
    snd_pcm_t *pcm = nullptr;
    snd_ctl_t *ctl = nullptr;

    while (checkStatus(snd_card_next(&cardIndex), "snd_ctl_open") && (cardIndex > -1)) {
        char cardId[127];
        snprintf(cardId, sizeof(cardId), "hw:%d", cardIndex);
        CStringGuard cardName;
        checkContinue(snd_card_get_name(cardIndex, &cardName.ptr));
        checkContinue(snd_ctl_open(&ctl, cardId, 0));

        deviceIndex = -1;
        while (checkStatus(snd_ctl_pcm_next_device(ctl, &deviceIndex), "snd_ctl_pcm_next_device") && (deviceIndex > -1)) {
            char plugId[127], hwId[127];
            snprintf(hwId, sizeof(hwId), "hw:%d,%d", cardIndex, deviceIndex);
            snprintf(plugId, sizeof(plugId), "plughw:%d,%d", cardIndex, deviceIndex);

            DeviceInfo deviceInfo(plugId, name());
            QString deviceName(cardName.ptr);
            deviceName += " #" + QString::number(deviceIndex);
            deviceInfo.setName(deviceName);

            if (snd_pcm_open(&pcm, plugId, SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK) == 0) {
                snd_pcm_hw_params_t *hw;
                snd_pcm_hw_params_alloca(&hw);
                snd_pcm_hw_params_any(pcm, hw);
                if (snd_pcm_hw_params_test_rate(pcm, hw, 48000, 0) == 0) {
                    deviceInfo.setDefaultSampleRate(48000);
                } else {
                    unsigned int sampleRate = 1;
                    snd_pcm_hw_params_get_rate(hw, &sampleRate, 0);
                    deviceInfo.setDefaultSampleRate(sampleRate);
                }
                snd_pcm_close(pcm);
            }

            if (snd_pcm_open(&pcm, hwId, SND_PCM_STREAM_CAPTURE, SND_PCM_NONBLOCK) == 0) {
                snd_pcm_hw_params_t *hw;
                snd_pcm_hw_params_alloca(&hw);
                snd_pcm_hw_params_any(pcm, hw);
                unsigned int channels = 0;
                snd_pcm_hw_params_get_channels_max(hw, &channels);
                QStringList channelNames = {};
                channelNames.reserve(channels);
                for (unsigned int currentChannel = 1; currentChannel <= channels; ++currentChannel) {
                    channelNames.push_back(QString::number(currentChannel));
                }
                deviceInfo.setInputChannels(channelNames);
                if (m_default[Direction::Input].isNull()) {
                    m_default[Direction::Input] = QString(plugId);
                }
                snd_pcm_close(pcm);
            }

            if (snd_pcm_open(&pcm, hwId, SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK) == 0) {
                snd_pcm_hw_params_t *hw;
                snd_pcm_hw_params_alloca(&hw);
                snd_pcm_hw_params_any(pcm, hw);
                unsigned int channels = 0;
                snd_pcm_hw_params_get_channels_max(hw, &channels);
                QStringList channelNames = {};
                channelNames.reserve(channels);
                for (unsigned int currentChannel = 1; currentChannel <= channels; ++currentChannel) {
                    channelNames.push_back(QString::number(currentChannel));
                }
                deviceInfo.setOutputChannels(channelNames);
                if (m_default[Direction::Output].isNull()) {
                    m_default[Direction::Output] = QString(plugId);
                }
                snd_pcm_close(pcm);
            }

            list << deviceInfo;
        }
        snd_ctl_close(ctl);
    }
    m_list = list;
    return m_list;
}

DeviceInfo::Id AlsaPlugin::defaultDeviceId(const Plugin::Direction &mode) const
{
    return m_default[mode];
}

Format AlsaPlugin::deviceFormat(const DeviceInfo::Id &id, const Plugin::Direction &mode) const
{
    auto deviceIt = std::find_if(m_list.cbegin(), m_list.cend(), [&id](auto d) {
        return d.id() == id;
    });
    if (deviceIt == m_list.cend()) {
        return {1, 0};
    }
    auto device = *deviceIt;
    unsigned int count = (mode == Input ? device.inputChannels().count() : device.outputChannels().count());
    return {
        device.defaultSampleRate(),
        count
    };
}

Stream *AlsaPlugin::open(const DeviceInfo::Id &id, const Plugin::Direction &mode, const Format &format,
                         QIODevice *endpoint)
{
    std::lock_guard<std::mutex> lock(m_deviceListMutex);
    if (id.isNull() || !endpoint || format.channelCount == 0) {
        return nullptr;
    }

    const auto key = std::make_pair(mode, id);
    AlsaPCMDevice *device = m_devices.value(key, nullptr);
    bool created = false;
    if (!device) {
        device = new AlsaPCMDevice(id, mode, format, m_deviceListMutex, [this, key]() {
            m_devices.remove(key);
        });
        created = true;
    }

    auto stream = new Stream(device->format());
    endpoint->open(mode == Input ? QIODevice::WriteOnly : QIODevice::ReadOnly);

    AlsaPCMDevice::Callback endpointCallback;
    switch (mode) {
    case Input:
        endpointCallback = [endpoint](float *buffer, size_t sampleCount) {
            if (endpoint->isWritable()) {
                endpoint->write(reinterpret_cast<char *>(buffer),
                                static_cast<qint64>(sampleCount * sizeof(float)));
            }
        };
        break;
    case Output:
        endpointCallback = [endpoint](float *buffer, size_t sampleCount) {
            const qint64 byteCount = static_cast<qint64>(sampleCount * sizeof(float));
            qint64 readBytes = 0;
            if (endpoint->isReadable()) {
                readBytes = endpoint->read(reinterpret_cast<char *>(buffer), byteCount);
                if (readBytes < 0) {
                    readBytes = 0;
                }
            }
            if (readBytes < byteCount) {
                std::memset(reinterpret_cast<char *>(buffer) + readBytes, 0,
                            static_cast<size_t>(byteCount - readBytes));
            }
        };
        break;
    }

    device->addCallback(stream, std::move(endpointCallback));
    if (!device->start()) {
        device->removeCallback(stream);
        if (endpoint->isOpen()) {
            endpoint->close();
        }
        delete stream;
        if (created) {
            delete device;
        }
        return nullptr;
    }
    if (created) {
        m_devices.insert(key, device);
    }
    stream->setSampleRate(device->format().sampleRate);

    connect(stream, &Stream::closeMe, this, [endpoint, stream, device = QPointer<AlsaPCMDevice>(device)]() {
        if (device) {
            device->removeCallback(stream);
        }
        if (endpoint->isOpen()) {
            endpoint->close();
        }
        stream->deleteLater();
    }, Qt::DirectConnection);

    return stream;
}

bool checkStatus(int errorCode, QString message, std::list<int> goodCodes)
{
    if (std::find(goodCodes.begin(), goodCodes.end(), errorCode) != goodCodes.end()) {
        return true;
    }
    qCritical() << "ALSA error: " << errorCode << snd_strerror(errorCode) << message;
    return false;
}

AlsaPCMDevice::AlsaPCMDevice(const DeviceInfo::Id &id, const Plugin::Direction &mode,
                             const Format &format, std::mutex &deviceListMutex,
                             std::function<void()> onDetach)
    : QObject(), m_thread(nullptr), m_callbacks(), m_buffer(), m_id(id), m_mode(mode),
      m_format(format), m_deviceListMutex(deviceListMutex), m_onDetach(std::move(onDetach)),
      m_threadActive(false)
{
    m_buffer.resize(ALSA_BUFFER_SIZE * format.channelCount);
}

AlsaPCMDevice::~AlsaPCMDevice()
{
    if (m_thread) {
        if (m_thread->isRunning()) {
            m_thread->quit();
            m_thread->wait();
        }
        delete m_thread;
        m_thread = nullptr;
    }
    stop();
}

bool AlsaPCMDevice::start()
{
    if (m_handle) {
        return true;
    }
    unsigned int sr = m_format.sampleRate;
    pcm_guard pcm;
    snd_pcm_hw_params_t *hw;
    snd_pcm_stream_t direction = (m_mode == Plugin::Input ? SND_PCM_STREAM_CAPTURE : SND_PCM_STREAM_PLAYBACK);
    snd_pcm_hw_params_alloca(&hw);
    checkCall(pcm.open(m_id.toLocal8Bit().data(), direction, 0), false);

    checkCall(snd_pcm_hw_params_any(pcm.handle, hw), false);
    checkCall(snd_pcm_hw_params_set_rate_resample(pcm.handle, hw, 1), false);
    checkCall(snd_pcm_hw_params_set_access(pcm.handle, hw, SND_PCM_ACCESS_RW_INTERLEAVED), false);
    checkCall(snd_pcm_hw_params_set_format(pcm.handle, hw, SND_PCM_FORMAT_FLOAT_LE), false);
    checkCall(snd_pcm_hw_params_set_channels(pcm.handle, hw, m_format.channelCount), false);
    checkCall(snd_pcm_hw_params_set_rate_near(pcm.handle, hw, &sr, 0), false);

    snd_pcm_uframes_t bufferSize = ALSA_BUFFER_SIZE;
    snd_pcm_uframes_t periodSize = ALSA_PERIOD_SIZE;
    checkCall(snd_pcm_hw_params_set_buffer_size_near(pcm.handle, hw, &bufferSize), false);
    checkCall(snd_pcm_hw_params_set_period_size_near(pcm.handle, hw, &periodSize, 0), false);

    checkCall(snd_pcm_hw_params_get_buffer_size(hw, &bufferSize), false);
    checkCall(snd_pcm_hw_params_get_period_size(hw, &periodSize, 0), false);

    checkCall(snd_pcm_hw_params(pcm.handle, hw), false);

    m_format.sampleRate = sr;
    snd_pcm_sw_params_t *sw;
    snd_pcm_sw_params_alloca(&sw);
    checkCall(snd_pcm_sw_params_current(pcm.handle, sw), false);
    checkCall(snd_pcm_sw_params_set_avail_min(pcm.handle, sw, periodSize), false);
    checkCall(snd_pcm_sw_params_set_start_threshold(pcm.handle, sw, periodSize), false);
    checkCall(snd_pcm_sw_params(pcm.handle, sw), false);

    m_thread = QThread::create(
    [handle = pcm.handle, samples = m_buffer.data(), this]() {
        m_threadActive.store(true, std::memory_order_release);
        bool fatalError = false;
        while (!fatalError) {
            snd_pcm_sframes_t frameCount = 0;
            if (m_mode == Plugin::Input) {
                frameCount = snd_pcm_readi(handle, samples, ALSA_BUFFER_SIZE);
                if (frameCount > 0) {
                    const size_t sampleCount = static_cast<size_t>(frameCount) * m_format.channelCount;
                    std::lock_guard<std::mutex> cbLock(m_callbacksMutex);
                    for (auto &callback : m_callbacks) {
                        callback(m_buffer.data(), sampleCount);
                    }
                }
            } else {
                std::fill(m_buffer.begin(), m_buffer.end(), 0.0f);
                {
                    std::lock_guard<std::mutex> cbLock(m_callbacksMutex);
                    for (auto &callback : m_callbacks) {
                        callback(m_buffer.data(), m_buffer.size());
                    }
                }
                frameCount = snd_pcm_writei(handle, samples, ALSA_BUFFER_SIZE);
            }

            if (frameCount < 0) {
                switch (-frameCount) {
                case EPIPE:
                    if (snd_pcm_prepare(handle) < 0) {
                        fatalError = true;
                    }
                    break;
                case ESTRPIPE: {
                    int err = 0;
                    while ((err = snd_pcm_resume(handle)) == -EAGAIN) {
                        usleep(100'000);
                    }
                    if (err < 0 && snd_pcm_prepare(handle) < 0) {
                        qCritical("ALSA: can't resume stream");
                        fatalError = true;
                    }
                    break;
                }
                default:
                    qCritical() << "ALSA I/O error:" << frameCount << snd_strerror(static_cast<int>(frameCount));
                    fatalError = true;
                    break;
                }
            }

            bool empty = false;
            {
                std::lock_guard<std::mutex> cbLock(m_callbacksMutex);
                empty = m_callbacks.isEmpty();
            }
            if (empty || fatalError) {
                std::lock_guard<std::mutex> listLock(m_deviceListMutex);
                std::lock_guard<std::mutex> cbLock(m_callbacksMutex);
                if (m_callbacks.isEmpty() || fatalError) {
                    if (m_onDetach) {
                        m_onDetach();
                    }
                    m_threadActive.store(false, std::memory_order_release);
                    break;
                }
            }
        }
        snd_pcm_drain(handle);
        snd_pcm_close(handle);
        m_handle = nullptr;
    });

    if (!m_thread) {
        return false;
    }
    m_handle = pcm.handle;
    pcm.release();

    connect(m_thread, &QThread::finished, this, &QObject::deleteLater);
    m_thread->start(QThread::TimeCriticalPriority);

    return true;
}

void AlsaPCMDevice::stop()
{
    if (m_handle) {
        snd_pcm_drain(m_handle);
        snd_pcm_close(m_handle);
        m_handle = nullptr;
    }
}

Format AlsaPCMDevice::format() const
{
    return m_format;
}

bool AlsaPCMDevice::active() const
{
    return m_threadActive.load(std::memory_order_acquire);
}

void AlsaPCMDevice::addCallback(Stream *stream, Callback callback)
{
    std::lock_guard<std::mutex> lock(m_callbacksMutex);
    m_callbacks.insert(stream, std::move(callback));
}

void AlsaPCMDevice::removeCallback(Stream *stream)
{
    std::lock_guard<std::mutex> lock(m_callbacksMutex);
    m_callbacks.remove(stream);
}

} // namespace audio

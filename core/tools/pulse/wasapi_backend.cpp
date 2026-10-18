#include "wasapi_backend.h"
#ifdef USE_PLATFORM_WIN32
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#  define _WIN32_WINNT 0x0600
#endif
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <combaseapi.h>
#include <vector>

namespace
{
bool ensure_com(bool *flag)
{
    if (*flag)
    {
        return true;
    }
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr))
    {
        *flag = true;
        return true;
    }
    return false;
}
bool is_float_format(const WAVEFORMATEX *fmt)
{
    if (fmt->wFormatTag == WAVE_FORMAT_IEEE_FLOAT)
    {
        return true;
    }
    if (fmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE)
    {
        const WAVEFORMATEXTENSIBLE *ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE *>(fmt);
        return IsEqualGUID(ext->SubFormat, KSDATAFORMAT_SUBTYPE_IEEE_FLOAT) != 0;
    }
    return false;
}
bool is_s16_format(const WAVEFORMATEX *fmt)
{
    if (fmt->wFormatTag == WAVE_FORMAT_PCM && fmt->wBitsPerSample == 16)
    {
        return true;
    }
    if (fmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE)
    {
        const WAVEFORMATEXTENSIBLE *ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE *>(fmt);
        return IsEqualGUID(ext->SubFormat, KSDATAFORMAT_SUBTYPE_PCM) != 0 && fmt->wBitsPerSample == 16;
    }
    return false;
}
}

Wasapi_Backend::Wasapi_Backend()
{
    backend_id = 3;
}
Wasapi_Backend::~Wasapi_Backend()
{
    shutdown();
}
void Wasapi_Backend::initialize()
{
    m_sampleRate = 48000;
    m_channels = 2;
}
void Wasapi_Backend::shutdown()
{
    stopCapture();
    if (m_comInit)
    {
        CoUninitialize();
        m_comInit = false;
    }
}
void Wasapi_Backend::setDataCallback(DataCallback cb)
{
    m_callback = cb;
}
unsigned int Wasapi_Backend::sampleRate() const
{
    return m_sampleRate;
}
int Wasapi_Backend::channels() const
{
    return m_channels;
}
void Wasapi_Backend::stopCapture()
{
    if (m_audioClient != nullptr)
    {
        IAudioClient *client = static_cast<IAudioClient *>(m_audioClient);
        client->Stop();
    }
    if (m_captureClient != nullptr)
    {
        IAudioCaptureClient *cap = static_cast<IAudioCaptureClient *>(m_captureClient);
        cap->Release();
        m_captureClient = nullptr;
    }
    if (m_audioClient != nullptr)
    {
        IAudioClient *client = static_cast<IAudioClient *>(m_audioClient);
        client->Release();
        m_audioClient = nullptr;
    }
    if (m_mixFormat != nullptr)
    {
        CoTaskMemFree(m_mixFormat);
        m_mixFormat = nullptr;
    }
    if (m_device != nullptr)
    {
        IMMDevice *dev = static_cast<IMMDevice *>(m_device);
        dev->Release();
        m_device = nullptr;
    }
    if (m_enumerator != nullptr)
    {
        IMMDeviceEnumerator *enu = static_cast<IMMDeviceEnumerator *>(m_enumerator);
        enu->Release();
        m_enumerator = nullptr;
    }
    m_bufferFrameCount = 0;
    m_isFloat = false;
    m_isS16 = false;
    m_isLoopback = false;
    m_running = false;
}
void Wasapi_Backend::startCapture(bool input)
{
    stopCapture();
    if (!ensure_com(&m_comInit))
    {
        return;
    }
    m_isLoopback = !input;
    HRESULT hr = S_OK;
    IMMDeviceEnumerator *enumerator = nullptr;
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                          __uuidof(IMMDeviceEnumerator), (void **)&enumerator);
    if (FAILED(hr) || enumerator == nullptr)
    {
        return;
    }
    m_enumerator = enumerator;
    EDataFlow flow = m_isLoopback ? eRender : eCapture;
    IMMDevice *device = nullptr;
    hr = enumerator->GetDefaultAudioEndpoint(flow, eConsole, &device);
    if (FAILED(hr) || device == nullptr)
    {
        stopCapture();
        return;
    }
    m_device = device;
    IAudioClient *audioClient = nullptr;
    hr = device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&audioClient);
    if (FAILED(hr) || audioClient == nullptr)
    {
        stopCapture();
        return;
    }
    m_audioClient = audioClient;
    WAVEFORMATEX *mixFormat = nullptr;
    hr = audioClient->GetMixFormat(&mixFormat);
    if (FAILED(hr) || mixFormat == nullptr)
    {
        stopCapture();
        return;
    }
    m_mixFormat = mixFormat;
    m_channels = static_cast<int>(mixFormat->nChannels);
    m_sampleRate = static_cast<unsigned int>(mixFormat->nSamplesPerSec);
    m_isFloat = is_float_format(mixFormat);
    m_isS16 = is_s16_format(mixFormat);
    if (!m_isFloat && !m_isS16)
    {
        stopCapture();
        return;
    }
    DWORD flags = m_isLoopback ? AUDCLNT_STREAMFLAGS_LOOPBACK : 0;
    REFERENCE_TIME bufferDuration = 10000000; // 1s
    hr = audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, flags,
                                  bufferDuration, 0, mixFormat, nullptr);
    if (FAILED(hr))
    {
        stopCapture();
        return;
    }
    hr = audioClient->GetBufferSize(&m_bufferFrameCount);
    if (FAILED(hr))
    {
        stopCapture();
        return;
    }
    IAudioCaptureClient *captureClient = nullptr;
    hr = audioClient->GetService(__uuidof(IAudioCaptureClient), (void **)&captureClient);
    if (FAILED(hr) || captureClient == nullptr)
    {
        stopCapture();
        return;
    }
    m_captureClient = captureClient;
    hr = audioClient->Start();
    if (FAILED(hr))
    {
        stopCapture();
        return;
    }
    m_running = true;
    connecting = false;
    pa_now_process = 0;
}
void Wasapi_Backend::timer_update()
{
    if (!m_running || m_captureClient == nullptr || m_callback == nullptr)
    {
        return;
    }
    IAudioCaptureClient *cap = static_cast<IAudioCaptureClient *>(m_captureClient);
    while (true)
    {
        UINT32 packetFrames = 0;
        HRESULT hr = cap->GetNextPacketSize(&packetFrames);
        if (FAILED(hr) || packetFrames == 0)
        {
            break;
        }
        BYTE *data = nullptr;
        UINT32 numFrames = 0;
        DWORD flags = 0;
        hr = cap->GetBuffer(&data, &numFrames, &flags, nullptr, nullptr);
        if (FAILED(hr))
        {
            break;
        }
        if (numFrames > 0)
        {
            std::vector<float> left(numFrames, 0.0f);
            std::vector<float> right(numFrames, 0.0f);
            if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) == 0 && data != nullptr)
            {
                if (m_isFloat)
                {
                    const float *src = reinterpret_cast<const float *>(data);
                    for (UINT32 i = 0; i < numFrames; ++i)
                    {
                        if (m_channels >= 1)
                        {
                            left[i] = src[i * m_channels];
                        }
                        if (m_channels >= 2)
                        {
                            right[i] = src[i * m_channels + 1];
                        }
                    }
                }
                else if (m_isS16)
                {
                    const int16_t *src = reinterpret_cast<const int16_t *>(data);
                    for (UINT32 i = 0; i < numFrames; ++i)
                    {
                        if (m_channels >= 1)
                        {
                            left[i] = src[i * m_channels] / 32768.0f;
                        }
                        if (m_channels >= 2)
                        {
                            right[i] = src[i * m_channels + 1] / 32768.0f;
                        }
                    }
                }
            }
            m_callback(left.data(), right.data(), numFrames, m_channels);
        }
        cap->ReleaseBuffer(numFrames);
    }
    pa_now_process++;
}
#endif // USE_PLATFORM_WIN32

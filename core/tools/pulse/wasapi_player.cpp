#include "wasapi_player.h"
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
#include <thread>
#include <chrono>
#include <cstring>

#include "core/libraryload/compile_header/ffmpeg_player.h"

namespace
{
struct WasapiPlayerContext
{
    IMMDeviceEnumerator *enumerator = nullptr;
    IMMDevice *device = nullptr;
    IAudioClient *audioClient = nullptr;
    IAudioRenderClient *renderClient = nullptr;
    WAVEFORMATEX *mixFormat = nullptr;
    UINT32 bufferFrameCount = 0;
    bool isFloat = false;
    bool isS16 = false;
    int channels = 2;
    int sampleRate = 48000;
    bool started = false;
};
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
void release_ctx(WasapiPlayerContext *ctx)
{
    if (ctx == nullptr)
    {
        return;
    }
    if (ctx->audioClient != nullptr)
    {
        ctx->audioClient->Stop();
    }
    if (ctx->renderClient != nullptr)
    {
        ctx->renderClient->Release();
        ctx->renderClient = nullptr;
    }
    if (ctx->audioClient != nullptr)
    {
        ctx->audioClient->Release();
        ctx->audioClient = nullptr;
    }
    if (ctx->mixFormat != nullptr)
    {
        CoTaskMemFree(ctx->mixFormat);
        ctx->mixFormat = nullptr;
    }
    if (ctx->device != nullptr)
    {
        ctx->device->Release();
        ctx->device = nullptr;
    }
    if (ctx->enumerator != nullptr)
    {
        ctx->enumerator->Release();
        ctx->enumerator = nullptr;
    }
    delete ctx;
}
}

bool Wasapi_Player::open(Ffmpeg_Player *p, int sampleRate, int channels)
{
    if (p == nullptr)
    {
        return false;
    }
    // decode 线程首次使用 COM，初始化 MTA。线程退出时 OS 自动清理。
    HRESULT comHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(comHr) && comHr != S_FALSE)
    {
        return false;
    }
    WasapiPlayerContext *ctx = new WasapiPlayerContext();
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                  __uuidof(IMMDeviceEnumerator), (void **)&ctx->enumerator);
    if (FAILED(hr) || ctx->enumerator == nullptr)
    {
        release_ctx(ctx);
        return false;
    }
    hr = ctx->enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &ctx->device);
    if (FAILED(hr) || ctx->device == nullptr)
    {
        release_ctx(ctx);
        return false;
    }
    hr = ctx->device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&ctx->audioClient);
    if (FAILED(hr) || ctx->audioClient == nullptr)
    {
        release_ctx(ctx);
        return false;
    }
    hr = ctx->audioClient->GetMixFormat(&ctx->mixFormat);
    if (FAILED(hr) || ctx->mixFormat == nullptr)
    {
        release_ctx(ctx);
        return false;
    }
    ctx->channels = static_cast<int>(ctx->mixFormat->nChannels);
    ctx->sampleRate = static_cast<int>(ctx->mixFormat->nSamplesPerSec);
    ctx->isFloat = is_float_format(ctx->mixFormat);
    ctx->isS16 = is_s16_format(ctx->mixFormat);
    if (!ctx->isFloat && !ctx->isS16)
    {
        release_ctx(ctx);
        return false;
    }
    REFERENCE_TIME bufferDuration = 10000000; // 1s
    hr = ctx->audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, 0,
                                       bufferDuration, 0, ctx->mixFormat, nullptr);
    if (FAILED(hr))
    {
        release_ctx(ctx);
        return false;
    }
    hr = ctx->audioClient->GetBufferSize(&ctx->bufferFrameCount);
    if (FAILED(hr))
    {
        release_ctx(ctx);
        return false;
    }
    hr = ctx->audioClient->GetService(__uuidof(IAudioRenderClient), (void **)&ctx->renderClient);
    if (FAILED(hr) || ctx->renderClient == nullptr)
    {
        release_ctx(ctx);
        return false;
    }
    // 启动前填静音，避免首帧爆音
    BYTE *silenceBuf = nullptr;
    hr = ctx->renderClient->GetBuffer(ctx->bufferFrameCount, &silenceBuf);
    if (SUCCEEDED(hr) && silenceBuf != nullptr)
    {
        ctx->renderClient->ReleaseBuffer(ctx->bufferFrameCount, AUDCLNT_BUFFERFLAGS_SILENT);
    }
    hr = ctx->audioClient->Start();
    if (FAILED(hr))
    {
        release_ctx(ctx);
        return false;
    }
    ctx->started = true;
    p->pulseSimple = reinterpret_cast<pa_simple *>(ctx);
    (void)sampleRate;
    (void)channels;
    return true;
}
void Wasapi_Player::write(Ffmpeg_Player *p, const void *data, size_t frames)
{
    if (p == nullptr || p->pulseSimple == nullptr || data == nullptr || frames == 0)
    {
        return;
    }
    WasapiPlayerContext *ctx = reinterpret_cast<WasapiPlayerContext *>(p->pulseSimple);
    if (ctx->renderClient == nullptr || !ctx->started)
    {
        return;
    }
    const int16_t *src = reinterpret_cast<const int16_t *>(data);
    size_t remain = frames;
    const size_t chunkFrames = 480; // 10ms @ 48kHz，单次最多写这么多
    while (remain > 0 && ctx->started)
    {
        UINT32 padding = 0;
        HRESULT hr = ctx->audioClient->GetCurrentPadding(&padding);
        if (FAILED(hr))
        {
            break;
        }
        UINT32 available = ctx->bufferFrameCount - padding;
        if (available == 0)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            continue;
        }
        size_t toWrite = remain < available ? remain : available;
        if (toWrite > chunkFrames)
        {
            toWrite = chunkFrames;
        }
        BYTE *buf = nullptr;
        hr = ctx->renderClient->GetBuffer(static_cast<UINT32>(toWrite), &buf);
        if (FAILED(hr) || buf == nullptr)
        {
            break;
        }
        if (ctx->isFloat)
        {
            float *dst = reinterpret_cast<float *>(buf);
            int ch = ctx->channels;
            for (size_t i = 0; i < toWrite; ++i)
            {
                if (ch >= 1)
                {
                    dst[i * ch] = src[i * ch] / 32768.0f;
                }
                if (ch >= 2)
                {
                    dst[i * ch + 1] = src[i * ch + 1] / 32768.0f;
                }
            }
        }
        else if (ctx->isS16)
        {
            std::memcpy(buf, src, toWrite * ctx->channels * sizeof(int16_t));
        }
        ctx->renderClient->ReleaseBuffer(static_cast<UINT32>(toWrite), 0);
        src += toWrite * ctx->channels;
        remain -= toWrite;
    }
}
void Wasapi_Player::close(Ffmpeg_Player *p)
{
    if (p == nullptr || p->pulseSimple == nullptr)
    {
        return;
    }
    WasapiPlayerContext *ctx = reinterpret_cast<WasapiPlayerContext *>(p->pulseSimple);
    p->pulseSimple = nullptr;
    release_ctx(ctx);
}
#endif // USE_PLATFORM_WIN32

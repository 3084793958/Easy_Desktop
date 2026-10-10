#include "alsa_backend.h"
#include <iostream>
#include <cmath>

Alsa_Backend::Alsa_Backend()
{
    backend_id = 2;
}
Alsa_Backend::~Alsa_Backend()
{
    shutdown();
}
void Alsa_Backend::initialize()
{
    sample_rate_ = 44100;
    channels_ = 2;
}
void Alsa_Backend::shutdown()
{
    stopCapture();
    if (pcm_handle_)
    {
        Alsa_Loader::instance()->snd_pcm_close(pcm_handle_);
        pcm_handle_ = nullptr;
    }
    is_running_ = false;
}
void Alsa_Backend::startCapture(bool input)
{
    if (is_running_)
    {
        stopCapture();
    }
    is_input_mode_ = input;
    const char* device = getDeviceName(input);
    int err = Alsa_Loader::instance()->snd_pcm_open(&pcm_handle_, device, SND_PCM_STREAM_CAPTURE, 0);
    if (err < 0)
    {
        pcm_handle_ = nullptr;
        return;
    }
    err = setPcmParams(sample_rate_, channels_);
    if (err < 0)
    {
        Alsa_Loader::instance()->snd_pcm_close(pcm_handle_);
        pcm_handle_ = nullptr;
        return;
    }
    err = Alsa_Loader::instance()->snd_pcm_prepare(pcm_handle_);
    if (err < 0)
    {
        Alsa_Loader::instance()->snd_pcm_close(pcm_handle_);
        pcm_handle_ = nullptr;
        return;
    }
    is_running_ = true;
    connecting = false;
    pa_now_process = 0;
}
void Alsa_Backend::stopCapture()
{
    if (pcm_handle_)
    {
        Alsa_Loader::instance()->snd_pcm_drop(pcm_handle_);
        Alsa_Loader::instance()->snd_pcm_close(pcm_handle_);
        pcm_handle_ = nullptr;
    }
    is_running_ = false;
}
void Alsa_Backend::setDataCallback(DataCallback callback)
{
    callback_ = callback;
}
unsigned int Alsa_Backend::sampleRate() const
{
    return sample_rate_;
}
int Alsa_Backend::channels() const
{
    return channels_;
}
void Alsa_Backend::timer_update()
{
    if (!is_running_ || !pcm_handle_)
    {
        return;
    }
    if (pa_now_process >= pa_can_process)
    {
        return;
    }
    readAndProcess();
}
const char* Alsa_Backend::getDeviceName(bool input) const
{
    if (input)
    {
        return "default";
    }
    else
    {
        return "hw:Loopback,0,0";
    }
}
int Alsa_Backend::setPcmParams(unsigned int rate, int channels)
{
    auto *loader = Alsa_Loader::instance();
    snd_pcm_hw_params_t* params = nullptr;
    int err = loader->snd_pcm_hw_params_malloc(&params);
    if (err < 0)
    {
        return err;
    }

    err = loader->snd_pcm_hw_params_any(pcm_handle_, params);
    if (err < 0)
    {
        loader->snd_pcm_hw_params_free(params);
        return err;
    }

    err = loader->snd_pcm_hw_params_set_access(pcm_handle_, params, SND_PCM_ACCESS_RW_INTERLEAVED);
    if (err < 0)
    {
        loader->snd_pcm_hw_params_free(params);
        return err;
    }

    err = loader->snd_pcm_hw_params_set_format(pcm_handle_, params, SND_PCM_FORMAT_S16_LE);
    if (err < 0)
    {
        loader->snd_pcm_hw_params_free(params);
        return err;
    }

    err = loader->snd_pcm_hw_params_set_channels(pcm_handle_, params, static_cast<unsigned int>(channels));
    if (err < 0)
    {
        loader->snd_pcm_hw_params_free(params);
        return err;
    }

    unsigned int actual_rate = rate;
    err = loader->snd_pcm_hw_params_set_rate_near(pcm_handle_, params, &actual_rate, nullptr);
    if (err < 0)
    {
        loader->snd_pcm_hw_params_free(params);
        return err;
    }

    err = loader->snd_pcm_hw_params(pcm_handle_, params);
    if (err < 0)
    {
        loader->snd_pcm_hw_params_free(params);
        return err;
    }

    sample_rate_ = actual_rate;
    channels_ = channels;
    loader->snd_pcm_hw_params_free(params);
    return 0;
}
void Alsa_Backend::readAndProcess()
{
    const int frames = 1024;
    int16_t buffer[1024 * 2];
    auto* loader = Alsa_Loader::instance();
    snd_pcm_sframes_t frames_read = loader->snd_pcm_readi(pcm_handle_, buffer, frames);

    if (frames_read < 0)
    {
        if (frames_read == -32)
        {
            loader->snd_pcm_prepare(pcm_handle_);
        }
        return;
    }
    if (frames_read == 0)
    {
        return;
    }

    size_t sample_count = static_cast<unsigned long>(frames_read);
    int ch = channels_;
    float left_channel[1024];
    float right_channel[1024];

    for (size_t i = 0; i < sample_count; ++i)
    {
        if (ch >= 1)
        {
            left_channel[i] = buffer[i * static_cast<unsigned long>(ch)] / 32768.0f;
        }
        if (ch >= 2)
        {
            right_channel[i] = buffer[i * static_cast<unsigned long>(ch) + 1] / 32768.0f;
        }
    }

    if (callback_)
    {
        callback_(left_channel, right_channel, sample_count, ch);
    }

    pa_now_process++;
}

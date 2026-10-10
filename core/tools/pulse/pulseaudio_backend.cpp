#include "pulseaudio_backend.h"
#include <cmath>
#include <cstring>

PulseAudioBackend::PulseAudioBackend()
{
    backend_id = 1;

    input_spec.format = PA_SAMPLE_S16LE;
    input_spec.rate = 44100;
    input_spec.channels = 1;
    output_spec.format = PA_SAMPLE_S16LE;
    output_spec.rate = 44100;
    output_spec.channels = 2;
}
PulseAudioBackend::~PulseAudioBackend()
{
    shutdown();
}
void PulseAudioBackend::initialize()
{
    pa_init();
}
void PulseAudioBackend::shutdown()
{
    pa_delete();
}
void PulseAudioBackend::startCapture(bool input)
{
    is_input_mode = input;
    pa_start_monitor();
}
void PulseAudioBackend::stopCapture()
{
    auto loader = Pulse_Loader::instance();
    if (loader->isLoaded() && main_stream)
    {
        loader->pa_stream_disconnect(main_stream);
        loader->pa_stream_unref(main_stream);
        main_stream = nullptr;
    }
}
void PulseAudioBackend::setDataCallback(DataCallback callback)
{
    callback_ = callback;
}
unsigned int PulseAudioBackend::sampleRate() const
{
    return input_spec.rate;
}
int PulseAudioBackend::channels() const
{
    return input_spec.channels;
}
void PulseAudioBackend::timer_update()
{
    auto loader = Pulse_Loader::instance();
    if (loader->isLoaded() && mainloop)
    {
        loader->pa_mainloop_iterate(mainloop, 0, nullptr);
    }
}
void PulseAudioBackend::pa_init()
{
    auto loader = Pulse_Loader::instance();
    if (!loader->isLoaded())
    {
        return;
    }

    mainloop = loader->pa_mainloop_new();
    mainloop_api = loader->pa_mainloop_get_api(mainloop);
    context = loader->pa_context_new(mainloop_api, "Easy_Desktop_Audio_Monitor");
    loader->pa_context_connect(context, nullptr, PA_CONTEXT_NOFLAGS, nullptr);
    loader->pa_context_set_state_callback(context, [](pa_context *c, void *userdata)
    {
        if (Pulse_Loader::instance()->pa_context_get_state(c) == pa_context_state::PA_CONTEXT_READY)
        {
            PulseAudioBackend *pulseaudio_backend = static_cast<PulseAudioBackend *>(userdata);
            pulseaudio_backend->pa_start_monitor();
        }
    }, this);
}
void PulseAudioBackend::pa_delete()
{
    auto loader = Pulse_Loader::instance();
    if (loader->isLoaded() && context)
    {
        loader->pa_context_disconnect(context);
        loader->pa_context_unref(context);
        context = nullptr;
    }
    mainloop_api = nullptr;
    if (loader->isLoaded() && mainloop)
    {
        loader->pa_mainloop_free(mainloop);
        mainloop = nullptr;
    }
    if (loader->isLoaded() && main_stream)
    {
        loader->pa_stream_disconnect(main_stream);
        loader->pa_stream_unref(main_stream);
        main_stream = nullptr;
    }
}
void PulseAudioBackend::pa_start_monitor()
{
    input_name = nullptr;
    output_name = nullptr;

    auto loader = Pulse_Loader::instance();
    if (!loader->isLoaded() || !context)
    {
        return;
    }

    pa_operation *op0 = loader->pa_context_get_server_info(context, [](pa_context *c, const pa_server_info *i, void *userdata)
    {
        if (!i)
        {
            return;
        }
        PulseAudioBackend *pulseaudio_backend = static_cast<PulseAudioBackend *>(userdata);
        pulseaudio_backend->input_spec = i->sample_spec;
        pulseaudio_backend->output_spec = i->sample_spec;
        pa_operation *op1 = Pulse_Loader::instance()->pa_context_get_sink_info_by_name(c, i->default_sink_name, [](pa_context *c, const pa_sink_info *i, int eol, void *userdata)
        {
            (void)c;
            if (eol)
            {
                return;
            }
            if (!i)
            {
                return;
            }
            PulseAudioBackend *pulseaudio_backend = static_cast<PulseAudioBackend *>(userdata);
            pulseaudio_backend->output_spec = i->sample_spec;
            pulseaudio_backend->output_name = const_cast<char *>(i->monitor_source_name);
            pulseaudio_backend->pa_start_main_finished(Stream_Type::Output);
        }, userdata);
        if (op1) Pulse_Loader::instance()->pa_operation_unref(op1);
        pa_operation *op2 = Pulse_Loader::instance()->pa_context_get_source_info_by_name(c, i->default_source_name, [](pa_context *c, const pa_source_info *i, int eol, void *userdata)
        {
            (void)c;
            if (eol)
            {
                return;
            }
            if (!i)
            {
                return;
            }
            PulseAudioBackend *pulseaudio_backend = static_cast<PulseAudioBackend *>(userdata);
            pulseaudio_backend->input_spec = i->sample_spec;
            pulseaudio_backend->input_name = const_cast<char *>(i->monitor_of_sink_name);
            pulseaudio_backend->pa_start_main_finished(Stream_Type::Input);
        }, userdata);
        if (op2) Pulse_Loader::instance()->pa_operation_unref(op2);
    }, this);
    if (op0) loader->pa_operation_unref(op0);
}
void PulseAudioBackend::pa_start_main_finished(Stream_Type type)
{
    pa_buffer_attr buffer_attr;
    buffer_attr.maxlength = static_cast<uint32_t>(-1);
    buffer_attr.tlength = static_cast<uint32_t>(-1);
    buffer_attr.prebuf = static_cast<uint32_t>(-1);
    buffer_attr.minreq = static_cast<uint32_t>(-1);
    buffer_attr.fragsize = static_cast<uint32_t>(-1);

    auto loader = Pulse_Loader::instance();
    if (!loader->isLoaded())
    {
        return;
    }

    //用 is_input_mode替代get_input
    if (type == Stream_Type::Input && is_input_mode)
    {
        if (main_stream)
        {
            loader->pa_stream_disconnect(main_stream);
            loader->pa_stream_unref(main_stream);
        }
        main_stream = loader->pa_stream_new(context, "Easy_Desktop_Mic_Stream", &input_spec, nullptr);
        loader->pa_stream_set_state_callback(main_stream, nullptr, nullptr);
        loader->pa_stream_set_read_callback(main_stream, stream_main_read_callback, this);
        loader->pa_stream_connect_record(main_stream, input_name, &buffer_attr, PA_STREAM_NOFLAGS);
    }
    else if (type == Stream_Type::Output && !is_input_mode)
    {
        if (!output_name) return;
        if (main_stream)
        {
            loader->pa_stream_disconnect(main_stream);
            loader->pa_stream_unref(main_stream);
        }
        main_stream = loader->pa_stream_new(context, "Easy_Desktop_Monitor_Stream", &output_spec, nullptr);
        loader->pa_stream_set_state_callback(main_stream, nullptr, nullptr);
        loader->pa_stream_set_read_callback(main_stream, stream_main_read_callback, this);
        loader->pa_stream_connect_record(main_stream, output_name, &buffer_attr, PA_STREAM_NOFLAGS);
    }
}
void PulseAudioBackend::stream_main_read_callback(pa_stream *p, size_t nbytes, void *userdata)
{
    auto loader = Pulse_Loader::instance();
    if (!loader->isLoaded())
    {
        return;
    }
    PulseAudioBackend *pulseaudio_backend = static_cast<PulseAudioBackend *>(userdata);
    if (pulseaudio_backend->connecting) pulseaudio_backend->connecting = false;
    if (pulseaudio_backend->pa_now_process >= pulseaudio_backend->pa_can_process)
    {
        const void *buffer;
        loader->pa_stream_peek(p, &buffer, &nbytes);
        loader->pa_stream_drop(p);
        return;
    }
    const void *buffer;
    loader->pa_stream_peek(p, &buffer, &nbytes);
    if (buffer == nullptr && nbytes == 0)
    {
        return;
    }
    if (buffer == nullptr)
    {
        loader->pa_stream_drop(p);
        return;
    }
    const pa_stream_state_t state = loader->pa_stream_get_state(p);
    if (state != PA_STREAM_READY)
    {
        loader->pa_stream_drop(p);
        return;
    }
    const pa_sample_spec *spec = loader->pa_stream_get_sample_spec(p);
    size_t sample_count = 0;
    uint8_t channels;
    channels = spec->channels;
    size_t samples = nbytes / loader->pa_frame_size(spec);
    float left_channel[1024];
    float right_channel[1024];
    if (channels == 0)
    {
        samples = 0;
        channels = 1;
    }
    switch (spec->format)
    {
    case PA_SAMPLE_S16LE:
    {
        const int16_t *samples_ptr = static_cast<const int16_t *>(buffer);
        size_t sample_index = 0;
        sample_count = samples / channels;
        for (size_t i = 0; i < samples; i += channels)
        {
            if (sample_index >= 1024)
            {
                break;
            }
            if (channels >= 1)
            {
                left_channel[sample_index] = samples_ptr[i] / 32768.0f;
            }
            if (channels >= 2)
            {
                right_channel[sample_index] = samples_ptr[i + 1] / 32768.0f;
            }
            sample_index++;
        }
        break;
    }
    case PA_SAMPLE_FLOAT32LE:
    {
        const float *samples_ptr = static_cast<const float*>(buffer);
        size_t sample_index = 0;
        sample_count = samples / channels;
        for (size_t i = 0; i < samples; i += channels)
        {
            if (sample_index >= 1024)
            {
                break;
            }
            if (channels >= 1)
            {
                left_channel[sample_index] = samples_ptr[i];
            }
            if (channels >= 2)
            {
                right_channel[sample_index] = samples_ptr[i + 1];
            }
            sample_index++;
        }
        break;
    }
    default:
    {
        break;
    }

    }
    if (sample_count == 0)
    {
        loader->pa_stream_drop(p);
        return;
    }
    if (sample_count >= 1024) sample_count = 1023;

    if (pulseaudio_backend->callback_)
    {
        pulseaudio_backend->callback_(left_channel, right_channel, sample_count, channels);//原始数据
    }

    pulseaudio_backend->pa_now_process++;
    loader->pa_stream_drop(p);
}

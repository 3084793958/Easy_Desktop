#ifndef PULSEAUDIO_BACKEND_H
#define PULSEAUDIO_BACKEND_H

#include "pulse_audio_backend.h"
#include "core/libraryload/pulse_loader.h"
#include <stddef.h>

class PulseAudioBackend : public AudioBackend
{
public:
    PulseAudioBackend();
    ~PulseAudioBackend() override;

    void initialize() override;
    void shutdown() override;
    void startCapture(bool input) override;
    void stopCapture() override;
    void setDataCallback(DataCallback callback) override;

    unsigned int sampleRate() const override;
    int channels() const override;

    void timer_update() override;

private:
    pa_mainloop *mainloop = nullptr;
    pa_mainloop_api *mainloop_api = nullptr;
    pa_context *context = nullptr;
    pa_stream *main_stream = nullptr;
    pa_sample_spec input_spec;
    pa_sample_spec output_spec;
    char *input_name = nullptr;
    char *output_name = nullptr;

    bool is_input_mode = false;


    DataCallback callback_;

    enum class Stream_Type
    {
        Input,
        Output
    };

    void pa_init();
    void pa_delete();
    void pa_start_monitor();
    void pa_start_main_finished(Stream_Type type);
    static void stream_main_read_callback(pa_stream *p, size_t nbytes, void *userdata);
};

#endif // PULSEAUDIO_BACKEND_H

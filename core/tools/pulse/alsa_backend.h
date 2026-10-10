#ifndef ALSA_BACKEND_H
#define ALSA_BACKEND_H

#include "pulse_audio_backend.h"
#include "core/libraryload/alsa_loader.h"

class Alsa_Backend : public AudioBackend
{
public:
    Alsa_Backend();
    ~Alsa_Backend() override;

    void initialize() override;
    void shutdown() override;
    void startCapture(bool input) override;
    void stopCapture() override;
    void setDataCallback(DataCallback callback) override;

    unsigned int sampleRate() const override;
    int channels() const override;

    void timer_update() override;

private:
    snd_pcm_t *pcm_handle_ = nullptr;
    unsigned int sample_rate_ = 44100;
    int channels_ = 2;
    bool is_input_mode_ = false;
    bool is_running_ = false;
    DataCallback callback_;

    const char* getDeviceName(bool input) const;
    int setPcmParams(unsigned int rate, int channels);
    void readAndProcess();
};

#endif // ALSA_BACKEND_H

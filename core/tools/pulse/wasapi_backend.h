#ifndef WASAPI_BACKEND_H
#define WASAPI_BACKEND_H
#ifdef USE_PLATFORM_WIN32
#include "pulse_audio_backend.h"
class Wasapi_Backend : public AudioBackend
{
public:
    Wasapi_Backend();
    ~Wasapi_Backend() override;
    void initialize() override;
    void shutdown() override;
    void startCapture(bool input) override;
    void stopCapture() override;
    void setDataCallback(DataCallback callback) override;
    unsigned int sampleRate() const override;
    int channels() const override;
    void timer_update() override;
private:
    void *m_captureClient = nullptr;
    void *m_audioClient = nullptr;
    void *m_device = nullptr;
    void *m_enumerator = nullptr;
    void *m_mixFormat = nullptr;
    unsigned int m_bufferFrameCount = 0;
    bool m_isFloat = false;
    bool m_isS16 = false;
    bool m_isLoopback = false;
    unsigned int m_sampleRate = 48000;
    int m_channels = 2;
    DataCallback m_callback;
    bool m_running = false;
    bool m_comInit = false;
};
#endif // USE_PLATFORM_WIN32
#endif // WASAPI_BACKEND_H

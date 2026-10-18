#ifndef PULSE_AUDIO_BACKEND_H
#define PULSE_AUDIO_BACKEND_H

#include <functional>
#include <cstddef>
#include <stddef.h>

//这是个接口文件

///
/// \brief The AudioBackend class
/// 这是个接口
///
class AudioBackend
{
public:
    virtual ~AudioBackend() = default;

    virtual void initialize() = 0;

    //释放资源
    virtual void shutdown() = 0;

    //true=麦克风,false=扬声器
    virtual void startCapture(bool input) = 0;

    // 停止采集
    virtual void stopCapture() = 0;

    // 设置回调
    using DataCallback = std::function<void(const float *left_channel, const float *right_channel, size_t sample_count, int channels)>;
    virtual void setDataCallback(DataCallback callback) = 0;

    //获取采样率和通道数
    virtual unsigned int sampleRate() const = 0;
    virtual int channels() const = 0;

    int pa_can_process = 2;
    int pa_now_process = 0;//限流用的
    bool connecting = true;//内部使用
    virtual void timer_update() = 0;

    int backend_id = 0;
};

#endif // PULSE_AUDIO_BACKEND_H

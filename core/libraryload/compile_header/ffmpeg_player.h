#ifndef FFMPEG_PLAYER_H
#define FFMPEG_PLAYER_H

#include <QObject>
#include <QString>
#include <QUrl>
#include <QList>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>
#include <chrono>

#include "ffmpeg_internal_types.h"
#include "ffmpeg_video_item.h"

struct pa_simple;
typedef struct _snd_pcm snd_pcm_t;

enum class Ffmpeg_Audio_Backend
{
    None,
    Pulse,
    Alsa
};

class Ffmpeg_Player
{
public:
    enum State
    {
        StoppedState = 0,
        PlayingState = 1,
        PausedState  = 2
    };
    enum MediaStatus
    {
        UnknownMediaStatus = 0,
        NoMedia            = 1,
        LoadingMedia       = 2,
        LoadedMedia        = 3,
        StalledMedia       = 4,
        BufferingMedia     = 5,
        BufferedMedia      = 6,
        EndOfMedia         = 7,
        InvalidMedia       = 8
    };

    QObject *parent = nullptr;

    // ============================================================
    // 播放列表（由 playlistMutex 保护；解码线程运行期间不改动）
    //   playbackOption 含义：
    //     0 = 播完暂停
    //     1 = 播完播放列表下一项（到列表尽头停止）
    //     2 = 播完播放列表下一项（到列表尽头回到列表开头）
    //     3 = 单曲循环
    //     4 = 使用 nextIndexController 控制，传入当前 index，返回目标 index；
    //         返回值超出 [0, size-1] 会被自动钳制
    // ============================================================
    std::mutex playlistMutex;
    QList<QUrl> playlist;
    std::atomic<int> currentIndex{0};
    std::atomic<int> playbackOption{0};
    std::function<int(int)> nextIndexController;

    // 所有 FFmpeg 上下文都用 void *, 因Ffmpeg_Loader 的接口跨 ABI
    void *fmtCtx = nullptr;
    void *videoCtx = nullptr;
    void *audioCtx = nullptr;
    int videoStream = -1;
    int audioStream = -1;

    void *audioCodec = nullptr;

    std::thread decodeThread;
    std::atomic<bool> abort{false};
    std::atomic<bool> paused{false};
    std::atomic<int> state{StoppedState};
    std::atomic<int> mediaStatus{NoMedia};
    std::atomic<qint64> position{0};
    std::atomic<int> volume{100};
    std::atomic<qreal> playbackRate{1.0};
    std::atomic<qreal> pitch{1.0};

    Ffmpeg_Video_Item *videoItem = nullptr;

    Ffmpeg_Audio_Backend backend = Ffmpeg_Audio_Backend::None;
    pa_simple *pulseSimple = nullptr;
    snd_pcm_t *alsaPcm = nullptr;
    int audioSampleRate = 44100;
    int audioChannels = 2;
    std::atomic<qint64> audioClock{0};

    // avfilter 上下文全部 void *，只在 decode 线程访问
    void *filterGraph = nullptr;
    void *srcCtx = nullptr;
    void *sinkCtx = nullptr;
    std::mutex filterMutex;

    // rebuild 请求：GUI 线程置 true，decode 线程消费
    std::atomic<bool> filterRebuildRequested{false};
    std::chrono::steady_clock::time_point lastRebuildTime;

    // rebuild 需要的源参数（建图时保存，rebuild 直接复用）
    int inSampleRate = 44100;
    int inChannels = 2;
    int abufferFmt = 8;   // AV_SAMPLE_FMT_FLTP
    int inChannelLayout = 0;

    std::atomic<bool> seekRequested{false};
    std::atomic<qint64> seekTargetMs{0};
    std::atomic<bool> restartSameEntryPending{false};

    std::atomic<bool> firstFrameDecoded{false};
    std::atomic<bool> videoClockReset{true};

    std::atomic<qint64> maxPositionSeen{0};
    std::atomic<qint64> measuredDurationMs{0};
    std::chrono::steady_clock::time_point lastPositionCbTime;

    std::function<void(qint64)> positionCb;
    std::function<void(int)> stateCb;
    std::function<void(int)> mediaStatusCb;
    std::function<void(int)> currentIndexCb;

    std::atomic<int> retryCount{0};
    static constexpr int kMaxRetries = 10;
    static constexpr int kRetryDelaySec = 5;
};

#endif // FFMPEG_PLAYER_H

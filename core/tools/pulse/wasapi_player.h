#ifndef WASAPI_PLAYER_H
#define WASAPI_PLAYER_H

#include <stddef.h>

#ifdef USE_PLATFORM_WIN32
struct Ffmpeg_Player;
struct Wasapi_Player
{
    static bool open(Ffmpeg_Player *p, int sampleRate, int channels);
    static void write(Ffmpeg_Player *p, const void *data, size_t frames);
    static void close(Ffmpeg_Player *p);
};
#endif // USE_PLATFORM_WIN32
#endif // WASAPI_PLAYER_H

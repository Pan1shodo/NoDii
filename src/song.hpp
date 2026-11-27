#pragma once

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

struct Song
{
    MIX_Mixer* mixer;   // the audio device
    MIX_Audio* audio;   // the loaded song file
    MIX_Track* track;   // a "player" that plays the audio

    double time;        // seconds, read once per frame
    Uint64 sampled_ns;  // SDL_GetTicksNS() when `time` was read
    double length;      // seconds
};

bool song_init    (Song* song, const char* path);
void song_play    (Song* song);
void song_stop    (Song* song);
bool song_is_playing(const Song* song);
void song_set_time(Song* song, double time);
void song_update  (Song* song);
double song_time_at(const Song* song, Uint64 time_ns);
void song_shutdown(Song* song);

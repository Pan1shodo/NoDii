#pragma once

#include "lanes.hpp"

// one horizontal row per quarter note, timed by the MIDI tempo map
struct Beats
{
    double* times;   // seconds, sorted
    int     count;
};

bool beats_load    (const char* path, Beats* beats);
void beats_render  (EngineContext* context, const Beats* beats, const Lane* lanes, double song_time);
void beats_shutdown(Beats* beats);

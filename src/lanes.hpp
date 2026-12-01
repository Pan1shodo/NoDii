#pragma once

#include <SDL3/SDL.h>
#include <itu_lib_context.hpp>

const int LANE_COUNT = 4;

struct Lane
{
    BtnType   button;  // engine button for this lane
    SDL_FRect rect;    // box at the hit row, screen pixels
    bool      held;    // written by update, read by render

    double*   hit_times;  // seconds, sorted (filled by chart_load)
    int       count;      // number of hit times
    int       next;       // index of the next note not yet judged
};

void lanes_init    (EngineContext* context, Lane* lanes);
void lanes_update  (EngineContext* context, Lane* lanes);
void lanes_render  (EngineContext* context, const Lane* lanes);
SDL_FRect lanes_area(const Lane* lanes);   // game area box around all lanes
void lanes_reset   (Lane* lanes);
void lanes_shutdown(Lane* lanes);

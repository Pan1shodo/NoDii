#pragma once

#include "lanes.hpp"

const float SCROLL_SPEED = 400.0f;  // pixels per second (notes and beat rows)

void notes_render(EngineContext* context, const Lane* lanes, double song_time);

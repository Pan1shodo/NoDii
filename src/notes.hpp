#pragma once

#include "lanes.hpp"

void notes_init    (EngineContext* context);
void notes_render  (EngineContext* context, const Lane* lanes, double song_time);
void notes_shutdown();

#pragma once

#include "lanes.hpp"

const float SCROLL_SPEED = 400.0f;  // pixels per second (notes and beat rows)

void notes_init    (EngineContext* context);
void notes_render  (EngineContext* context, const Lane* lanes, double song_time);
SDL_FRect    notes_rect   (const Lane* lane, double hit_time, double song_time);
SDL_Texture* notes_texture();
void notes_shutdown();

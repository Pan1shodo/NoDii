#pragma once

#include <SDL3/SDL.h>
#include <itu_lib_context.hpp>

enum HitKind
{
    HIT_NONE,
    HIT_PERFECT,
    HIT_GOOD,
    HIT_MISS,
};

// "PERFECT" / "GOOD" / "MISS" on the left side, near the top; only the latest one is shown
struct Hit_Text
{
    HitKind kind;
    float   age;   // seconds since it appeared
};

void hit_text_show  (Hit_Text* text, HitKind kind);
void hit_text_update(Hit_Text* text, float delta);
void hit_text_render(EngineContext* context, const Hit_Text* text);

#pragma once

#include <itu_lib_context.hpp>
#include "judge.hpp"

// combo counter and multiplier on the right side
struct Combo_Hud
{
    int   multiplier;   // last one seen, to notice when it goes up
    float punch_age;    // seconds since the last level-up
};

void combo_hud_update(Combo_Hud* hud, const Score* score, float delta);
void combo_hud_render(EngineContext* context, const Combo_Hud* hud, const Score* score);

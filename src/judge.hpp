#pragma once

#include <itu_lib_context.hpp>
#include "lanes.hpp"
#include "song.hpp"
#include "particles.hpp"

struct Score
{
    int points;
    int perfect;
    int good;
    int miss;
    int combo;   // hits in a row, a miss resets it
};

int score_multiplier(const Score* score);   // 1x, then +1 every 5 hits in a row, up to 4x

void judge_update(EngineContext* context, Lane* lanes, const Song* song, Score* score, Particles* particles);
void judge_finish(Lane* lanes, Score* score);

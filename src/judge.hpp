#pragma once

#include <itu_lib_context.hpp>
#include "lanes.hpp"
#include "song.hpp"

struct Score
{
    int points;
    int perfect;
    int good;
    int miss;
};

void judge_update(EngineContext* context, Lane* lanes, const Song* song, Score* score);
void judge_finish(Lane* lanes, Score* score);

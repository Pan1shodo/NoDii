#pragma once

#include <itu_lib_context.hpp>
#include "lanes.hpp"
#include "song.hpp"
#include "particles.hpp"

enum Judgement
{
    JUDGE_PERFECT,
    JUDGE_GOOD,
    JUDGE_MISS,
};

const int JUDGE_EVENTS_MAX = 32;   // judgements stored per frame

struct JudgeEvent
{
    Judgement judgement;
    int       lane;
    double    hit_time;   // the note's time, seconds
};

// everything judged this frame (for effects: the pile, later popups)
struct JudgeEvents
{
    JudgeEvent list[JUDGE_EVENTS_MAX];
    int        count;
};

struct Score
{
    int points;
    int perfect;
    int good;
    int miss;
    int combo;   // hits in a row, a miss resets it
};

int score_multiplier(const Score* score);   // 1x, then +1 every 5 hits in a row, up to 4x

void judge_update(EngineContext* context, Lane* lanes, const Song* song, Score* score, Particles* particles, JudgeEvents* events);
void judge_finish(Lane* lanes, Score* score, JudgeEvents* events);
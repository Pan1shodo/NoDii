#include "judge.hpp"

// timing windows (seconds, either side of the note)
const double WINDOW_PERFECT = 0.050;
const double WINDOW_GOOD    = 0.100;

// points per judgement
const int POINTS_PERFECT = 300;
const int POINTS_GOOD    = 100;

// remember a judgement for this frame (dropped if the list is full)
static void record(JudgeEvents* events, Judgement judgement, int lane, double hit_time)
{
    if(events->count >= JUDGE_EVENTS_MAX)
        return;

    JudgeEvent* e = &events->list[events->count];
    e->judgement = judgement;
    e->lane      = lane;
    e->hit_time  = hit_time;
    ++events->count;
}

// every note more than WINDOW_GOOD before `time` is a miss
static void expire_misses(Lane* lanes, int l, double time, Score* score, JudgeEvents* events)
{
    Lane* lane = &lanes[l];
    while(lane->next < lane->count && time - lane->hit_times[lane->next] > WINDOW_GOOD)
    {
        record(events, JUDGE_MISS, l, lane->hit_times[lane->next]);
        ++score->miss;
        ++lane->next;
    }
}

static void judge_press(Lane* lanes, int l, double press_time, Score* score, JudgeEvents* events)
{
    Lane* lane = &lanes[l];

    // notes that were already too late when the key was pressed
    expire_misses(lanes, l, press_time, score, events);

    if(lane->next >= lane->count)
        return;

    // negative = early, positive = late
    double offset = press_time - lane->hit_times[lane->next];

    // too early: ignore the press
    if(offset < -WINDOW_GOOD)
        return;

    if(SDL_fabs(offset) <= WINDOW_PERFECT)
    {
        record(events, JUDGE_PERFECT, l, lane->hit_times[lane->next]);
        ++score->perfect;
        score->points += POINTS_PERFECT;
    }
    else
    {
        record(events, JUDGE_GOOD, l, lane->hit_times[lane->next]);
        ++score->good;
        score->points += POINTS_GOOD;
    }
    ++lane->next;
}

void judge_update(EngineContext* context, Lane* lanes, const Song* song, Score* score, JudgeEvents* events)
{
    // presses first
    for(int i = 0; i < LANE_COUNT; ++i)
    {
        BtnType button = lanes[i].button;
        if(!context->btn_isjustpressed[button])
            continue;

        double press_time = song_time_at(song, context->btn_justpressed_time_ns[button]);
        judge_press(lanes, i, press_time, score, events);
    }

    // then notes nobody hit in time
    for(int i = 0; i < LANE_COUNT; ++i)
        expire_misses(lanes, i, song->time, score, events);
}

// song is over: every note not judged yet is a miss
void judge_finish(Lane* lanes, Score* score, JudgeEvents* events)
{
    for(int i = 0; i < LANE_COUNT; ++i)
    {
        Lane* lane = &lanes[i];
        while(lane->next < lane->count)
        {
            record(events, JUDGE_MISS, i, lane->hit_times[lane->next]);
            ++score->miss;
            ++lane->next;
        }
    }
}

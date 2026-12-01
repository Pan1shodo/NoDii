#include "judge.hpp"

// timing windows (seconds, either side of the note)
const double WINDOW_PERFECT = 0.050;
const double WINDOW_GOOD    = 0.100;

// points per judgement
const int POINTS_PERFECT = 300;
const int POINTS_GOOD    = 100;

// multiplier goes up by one every COMBO_STEP hits in a row
const int COMBO_STEP     = 5;
const int MAX_MULTIPLIER = 4;

int score_multiplier(const Score* score)
{
    return SDL_min(1 + score->combo / COMBO_STEP, MAX_MULTIPLIER);
}

// every note more than WINDOW_GOOD before `time` is a miss
static void expire_misses(Lane* lane, double time, Score* score)
{
    while(lane->next < lane->count && time - lane->hit_times[lane->next] > WINDOW_GOOD)
    {
        ++score->miss;
        score->combo = 0;
        ++lane->next;
    }
}

static void judge_press(Lane* lane, double press_time, Score* score, Particles* particles)
{
    // notes that were already too late when the key was pressed
    expire_misses(lane, press_time, score);

    if(lane->next >= lane->count)
        return;

    // negative = early, positive = late
    double offset = press_time - lane->hit_times[lane->next];

    // too early: ignore the press
    if(offset < -WINDOW_GOOD)
        return;

    bool perfect = SDL_fabs(offset) <= WINDOW_PERFECT;
    if(perfect)
    {
        ++score->perfect;
        score->points += POINTS_PERFECT * score_multiplier(score);
    }
    else
    {
        ++score->good;
        score->points += POINTS_GOOD * score_multiplier(score);
    }
    ++score->combo;   // after scoring: the 5th hit still counts at the old multiplier
    particles_hit(particles, lane, perfect);
    ++lane->next;
}

void judge_update(EngineContext* context, Lane* lanes, const Song* song, Score* score, Particles* particles)
{
    // presses first
    for(int i = 0; i < LANE_COUNT; ++i)
    {
        BtnType button = lanes[i].button;
        if(!context->btn_isjustpressed[button])
            continue;

        double press_time = song_time_at(song, context->btn_justpressed_time_ns[button]);
        judge_press(&lanes[i], press_time, score, particles);
    }

    // then notes nobody hit in time
    for(int i = 0; i < LANE_COUNT; ++i)
        expire_misses(&lanes[i], song->time, score);
}

// song is over: every note not judged yet is a miss
void judge_finish(Lane* lanes, Score* score)
{
    for(int i = 0; i < LANE_COUNT; ++i)
    {
        Lane* lane = &lanes[i];
        score->miss += lane->count - lane->next;
        lane->next   = lane->count;
    }
}

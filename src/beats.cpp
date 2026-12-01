#include "beats.hpp"
#include "notes.hpp"
#include <MidiFile.h>

// ponytail: fixed 4/4, read the MIDI time signature if songs use other meters
const int BEATS_PER_BAR = 4;

bool beats_load(const char* path, Beats* beats)
{
    beats->times = NULL;
    beats->count = 0;

    smf::MidiFile midi;
    if(!midi.read(path))
    {
        SDL_Log("could not read MIDI '%s'", path);
        return false;
    }

    // ticks + tempo -> seconds (handles tempo changes)
    midi.doTimeAnalysis();

    int tpq      = midi.getTicksPerQuarterNote();
    int end_tick = midi.getFileDurationInTicks();

    beats->count = end_tick / tpq + 1;
    beats->times = (double*)SDL_calloc(beats->count, sizeof(double));
    for(int b = 0; b < beats->count; ++b)
        beats->times[b] = midi.getTimeInSeconds(b * tpq);

    SDL_Log("beats: %d", beats->count);
    return true;
}

// same scroll as notes_render
void beats_render(EngineContext* context, const Beats* beats, const Lane* lanes, double song_time)
{
    const Lane* first = &lanes[0];
    const Lane* last  = &lanes[LANE_COUNT - 1];

    float x0    = first->rect.x;
    float x1    = last->rect.x + last->rect.w;
    float hit_y = first->rect.y + first->rect.h / 2;

    for(int b = 0; b < beats->count; ++b)
    {
        double time_left = beats->times[b] - song_time;
        float  y         = hit_y - (float)(time_left * SCROLL_SPEED);

        // above the screen: this and all later beats aren't visible yet
        if(y < 0)
            break;

        // below the screen: already passed
        if(y > context->sdl_window_h)
            continue;

        // bar lines bright, other beats dim
        if(b % BEATS_PER_BAR == 0)
            SDL_SetRenderDrawColor(context->renderer, 0x90, 0x90, 0xB0, 0xFF);
        else
            SDL_SetRenderDrawColor(context->renderer, 0x40, 0x40, 0x60, 0xFF);

        SDL_RenderLine(context->renderer, x0, y, x1, y);
    }
}

void beats_shutdown(Beats* beats)
{
    SDL_free(beats->times);
    beats->times = NULL;
    beats->count = 0;
}

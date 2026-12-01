#include "notes.hpp"

const float SCROLL_SPEED = 400.0f;  // pixels per second
const float NOTE_INSET   = 8.0f;    // gap to each side of the lane box (80 - 2*8 = 64, the sprite's size)

// note sprite, shared by all notes
static SDL_Texture* tex_note = NULL;

void notes_init(EngineContext* context)
{
    tex_note = itu_resources_texture_create(context, "data/note.png", SDL_SCALEMODE_NEAREST);
}

void notes_render(EngineContext* context, const Lane* lanes, double song_time)
{
    for(int i = 0; i < LANE_COUNT; ++i)
    {
        const Lane* lane = &lanes[i];

        for(int n = lane->next; n < lane->count; ++n)
        {
            // seconds until this note must be hit
            double time_left = lane->hit_times[n] - song_time;

            // square, centered on the lane box at hit time
            SDL_FRect note;
            note.w = lane->rect.w - 2 * NOTE_INSET;
            note.h = note.w;
            note.x = lane->rect.x + NOTE_INSET;
            note.y = lane->rect.y + (lane->rect.h - note.h) / 2 - (float)(time_left * SCROLL_SPEED);

            // above the screen: this and all later notes aren't visible yet
            if(note.y + note.h < 0)
                break;

            // below the screen: already passed
            if(note.y > context->sdl_window_h)
                continue;

            SDL_RenderTexture(context->renderer, tex_note, NULL, &note);   // NULL = whole image
        }
    }
}

void notes_shutdown()
{
    SDL_DestroyTexture(tex_note);
    tex_note = NULL;
}

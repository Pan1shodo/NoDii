#include "notes.hpp"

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
            SDL_FRect note = notes_rect(lane, lane->hit_times[n], song_time);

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

// where a note is drawn: square, centered on the lane box at its hit time
SDL_FRect notes_rect(const Lane* lane, double hit_time, double song_time)
{
    // seconds until this note must be hit
    double time_left = hit_time - song_time;

    SDL_FRect note;
    note.w = lane->rect.w - 2 * NOTE_INSET;
    note.h = note.w;
    note.x = lane->rect.x + NOTE_INSET;
    note.y = lane->rect.y + (lane->rect.h - note.h) / 2 - (float)(time_left * SCROLL_SPEED);
    return note;
}

// shared with the pile, so the sprite is only loaded once
SDL_Texture* notes_texture()
{
    return tex_note;
}

void notes_shutdown()
{
    SDL_DestroyTexture(tex_note);
    tex_note = NULL;
}

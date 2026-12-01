#include "hit_text.hpp"
#include "particles.hpp"   // rainbow()

// placement (screen pixels): centered left of the lanes, near the top
const float TEXT_X     = 112.0f;
const float TEXT_Y     = 150.0f;
const float TEXT_SCALE = 2.0f;   // resting size (debug font is 8 px)

const float TEXT_HOLD  = 0.4f;   // seconds fully visible
const float TEXT_FADE  = 0.3f;   // seconds fading out after that

// impact: text starts (1 + PUNCH) times bigger and wobbles down to resting size
const float PUNCH_PERFECT = 0.6f;
const float PUNCH_GOOD    = 0.4f;
const float PUNCH_DECAY   = 8.0f;    // how fast the wobble dies down
const float PUNCH_WOBBLE  = 20.0f;   // radians per second

// miss: shake sideways instead of punching
const float SHAKE_PIXELS = 10.0f;
const float SHAKE_DECAY  = 6.0f;
const float SHAKE_SPEED  = 60.0f;    // radians per second

const float RAINBOW_SPEED = 2.0f;    // color cycles per second

void hit_text_show(Hit_Text* text, HitKind kind)
{
    text->kind = kind;
    text->age  = 0;
}

void hit_text_update(Hit_Text* text, float delta)
{
    if(text->kind == HIT_NONE)
        return;

    text->age += delta;
    if(text->age > TEXT_HOLD + TEXT_FADE)
        text->kind = HIT_NONE;
}

void hit_text_render(EngineContext* context, const Hit_Text* text)
{
    if(text->kind == HIT_NONE)
        return;

    const char* label;
    float       punch = 0;
    SDL_FColor  color;
    switch(text->kind)
    {
        case HIT_PERFECT: label = "PERFECT"; punch = PUNCH_PERFECT; break;
        case HIT_GOOD:    label = "GOOD";    punch = PUNCH_GOOD;    color = { 0.25f, 1.0f, 0.35f, 1.0f }; break;
        default:          label = "MISS";                           color = { 1.0f, 0.2f, 0.2f, 1.0f };   break;
    }

    float t = text->age;

    // big at first, overshoots, settles at TEXT_SCALE
    float scale = TEXT_SCALE * (1 + punch * SDL_expf(-PUNCH_DECAY * t) * SDL_cosf(PUNCH_WOBBLE * t));

    // miss: sideways shake
    float shake = 0;
    if(text->kind == HIT_MISS)
        shake = SHAKE_PIXELS * SDL_expf(-SHAKE_DECAY * t) * SDL_sinf(SHAKE_SPEED * t);

    // fade out at the end
    float alpha = 1;
    if(t > TEXT_HOLD)
        alpha = 1 - (t - TEXT_HOLD) / TEXT_FADE;

    // centered on TEXT_X, TEXT_Y, so the punch grows from the middle
    int   len    = (int)SDL_strlen(label);
    float char_w = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale;
    float x0     = TEXT_X - len * char_w / 2 + shake;
    float y0     = TEXT_Y - char_w / 2;

    // coordinates are divided by scale, because the renderer multiplies them back
    SDL_SetRenderScale(context->renderer, scale, scale);
    for(int i = 0; i < len; ++i)
    {
        // perfect: each letter its own hue, cycling over time
        if(text->kind == HIT_PERFECT)
            color = rainbow(SDL_fmodf(t * RAINBOW_SPEED + (float)i / len, 1.0f));

        SDL_SetRenderDrawColorFloat(context->renderer, color.r, color.g, color.b, alpha);
        char letter[2] = { label[i], 0 };
        SDL_RenderDebugText(context->renderer, (x0 + i * char_w) / scale, y0 / scale, letter);
    }
    SDL_SetRenderScale(context->renderer, context->zoom, context->zoom);
}

#include "combo_hud.hpp"

// placement (screen pixels): mirrors the hit text, right of the lanes
const float HUD_RIGHT_MARGIN = 112.0f;   // center x, from the right edge
const float HUD_Y            = 120.0f;

// score: left side, under the hit text (which is centered at 112, 150 and punches up to ~40 px tall)
const float SCORE_X = 112.0f;
const float SCORE_Y = 220.0f;

// level-up punch: starts (1 + LEVEL_PUNCH) times bigger and wobbles down
const float LEVEL_PUNCH        = 1.0f;
const float LEVEL_PUNCH_DECAY  = 8.0f;
const float LEVEL_PUNCH_WOBBLE = 20.0f;   // radians per second
const float LEVEL_PUNCH_TIME   = 1.0f;    // seconds, after that it's negligible

// constant shake per multiplier (pixels), 1x .. 4x
const float LEVEL_SHAKE[] = { 0.0f, 1.0f, 2.5f, 4.5f };

// color per multiplier: white, yellow, orange, red
const SDL_Color LEVEL_COLORS[] = {
    { 0xFF, 0xFF, 0xFF, 0xFF },
    { 0xFF, 0xE0, 0x30, 0xFF },
    { 0xFF, 0x90, 0x20, 0xFF },
    { 0xFF, 0x30, 0x30, 0xFF },
};

void combo_hud_update(Combo_Hud* hud, const Score* score, float delta)
{
    int multiplier = score_multiplier(score);
    if(multiplier > hud->multiplier)
        hud->punch_age = 0;   // level up
    else
        hud->punch_age += delta;
    hud->multiplier = multiplier;
}

// debug text, scaled up and centered on x, y
static void text_at(EngineContext* context, float x, float y, float scale, const char* text)
{
    float w = SDL_strlen(text) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale;
    float h = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale;

    // coordinates are divided by scale, because the renderer multiplies them back
    SDL_SetRenderScale(context->renderer, scale, scale);
    SDL_RenderDebugText(context->renderer, (x - w / 2) / scale, (y - h / 2) / scale, text);
    SDL_SetRenderScale(context->renderer, context->zoom, context->zoom);
}

void combo_hud_render(EngineContext* context, const Combo_Hud* hud, const Score* score)
{
    int level = score_multiplier(score) - 1;   // 0 .. 3

    // level-up punch, only for the multiplier text
    float punch = 1;
    if(hud->multiplier > 1 && hud->punch_age < LEVEL_PUNCH_TIME)
        punch += LEVEL_PUNCH * SDL_expf(-LEVEL_PUNCH_DECAY * hud->punch_age) * SDL_cosf(LEVEL_PUNCH_WOBBLE * hud->punch_age);

    // random jitter every frame, stronger at higher multipliers
    float sx = LEVEL_SHAKE[level] * (2 * SDL_randf() - 1);
    float sy = LEVEL_SHAKE[level] * (2 * SDL_randf() - 1);

    float cx = context->sdl_window_w - HUD_RIGHT_MARGIN + sx;
    float cy = HUD_Y + sy;

    SDL_Color c = LEVEL_COLORS[level];
    SDL_SetRenderDrawColor(context->renderer, c.r, c.g, c.b, c.a);

    char line[16];
    text_at(context, cx, cy, 2, "COMBO");
    SDL_snprintf(line, sizeof(line), "%d", score->combo);
    text_at(context, cx, cy + 40, 4, line);
    SDL_snprintf(line, sizeof(line), "x%d", level + 1);
    text_at(context, cx, cy + 90, 3 * punch, line);

    // score on the left, under the hit text (TEXT_X, TEXT_Y in hit_text.cpp): white, no shake
    SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xFF, 0xFF, 0xFF);
    text_at(context, SCORE_X, SCORE_Y, 2, "SCORE");
    SDL_snprintf(line, sizeof(line), "%d", score->points);
    text_at(context, SCORE_X, SCORE_Y + 30, 3, line);
}

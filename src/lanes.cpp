#include "lanes.hpp"

// layout (screen pixels)
const float LANE_WIDTH = 80.0f;
const float LANE_GAP   = 10.0f;
const float BOX_HEIGHT = LANE_WIDTH;   // square, so the 64x64 button sprites aren't stretched

// D F J K are mapped to these in game_init
const BtnType LANE_BUTTONS[LANE_COUNT] = { BTN_TYPE_LEFT, BTN_TYPE_DOWN, BTN_TYPE_UP, BTN_TYPE_RIGHT };

// button sprites, shared by all lanes
static SDL_Texture* tex_button      = NULL;
static SDL_Texture* tex_button_held = NULL;

void lanes_init(EngineContext* context, Lane* lanes)
{
        tex_button      = itu_resources_texture_create(context, "data/button.png",      SDL_SCALEMODE_NEAREST);
        tex_button_held = itu_resources_texture_create(context, "data/button-held.png", SDL_SCALEMODE_NEAREST);

    float total_w = LANE_COUNT * LANE_WIDTH + (LANE_COUNT - 1) * LANE_GAP;
    float x0      = (context->sdl_window_w - total_w) / 2.0f;   // centered
    float hit_row_y = context->sdl_window_h * 2.0f / 3.0f;       // top of the buttons, 2/3 down the window

    for(int i = 0; i < LANE_COUNT; ++i)
    {
        lanes[i].button = LANE_BUTTONS[i];
        lanes[i].rect   = { x0 + i * (LANE_WIDTH + LANE_GAP), hit_row_y, LANE_WIDTH, BOX_HEIGHT };
        lanes[i].held   = false;

        lanes[i].hit_times = NULL;
        lanes[i].count     = 0;
        lanes[i].next      = 0;
    }
}

void lanes_update(EngineContext* context, Lane* lanes)
{
    for(int i = 0; i < LANE_COUNT; ++i)
        lanes[i].held = context->btn_isdown[lanes[i].button];
}

void lanes_render(EngineContext* context, const Lane* lanes)
{
    for(int i = 0; i < LANE_COUNT; ++i)
    {
        SDL_Texture* tex = lanes[i].held ? tex_button_held : tex_button;
        SDL_RenderTexture(context->renderer, tex, NULL, &lanes[i].rect);   // NULL = whole image
    }
}

// back to the first note (the chart itself stays loaded)
void lanes_reset(Lane* lanes)
{
    for(int i = 0; i < LANE_COUNT; ++i)
        lanes[i].next = 0;
}

void lanes_shutdown(Lane* lanes)
{
    for(int i = 0; i < LANE_COUNT; ++i)
    {
        SDL_free(lanes[i].hit_times);   
        lanes[i].hit_times = NULL;
        lanes[i].count     = 0;
        lanes[i].next      = 0;
    }

    SDL_DestroyTexture(tex_button);        
    SDL_DestroyTexture(tex_button_held);
    tex_button      = NULL;
    tex_button_held = NULL;
}

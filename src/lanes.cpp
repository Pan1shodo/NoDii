#include "lanes.hpp"

// layout (screen pixels)
const float LANE_WIDTH = 80.0f;
const float LANE_GAP   = 10.0f;
const float HIT_ROW_Y  = 500.0f;
const float BOX_HEIGHT = 40.0f;
const float AREA_TOP   = 80.0f;   // below the debug text
const float AREA_PAD   = 10.0f;   // space between lanes and the box

// D F J K are mapped to these in game_init
const BtnType LANE_BUTTONS[LANE_COUNT] = { BTN_TYPE_LEFT, BTN_TYPE_DOWN, BTN_TYPE_UP, BTN_TYPE_RIGHT };

void lanes_init(EngineContext* context, Lane* lanes)
{
    float total_w = LANE_COUNT * LANE_WIDTH + (LANE_COUNT - 1) * LANE_GAP;
    float x0      = (context->sdl_window_w - total_w) / 2.0f;   // centered

    for(int i = 0; i < LANE_COUNT; ++i)
    {
        lanes[i].button = LANE_BUTTONS[i];
        lanes[i].rect   = { x0 + i * (LANE_WIDTH + LANE_GAP), HIT_ROW_Y, LANE_WIDTH, BOX_HEIGHT };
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
        // fill: yellow while held
        if(lanes[i].held)
            SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xD0, 0x40, 0xFF);
        else
            SDL_SetRenderDrawColor(context->renderer, 0x30, 0x30, 0x50, 0xFF);
        SDL_RenderFillRect(context->renderer, &lanes[i].rect);

        // outline
        SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xFF, 0xFF, 0xFF);
        SDL_RenderRect(context->renderer, &lanes[i].rect);
    }
}

// from AREA_TOP down to just below the hit row, around all lanes
SDL_FRect lanes_area(const Lane* lanes)
{
    const Lane* first = &lanes[0];
    const Lane* last  = &lanes[LANE_COUNT - 1];

    SDL_FRect area;
    area.x = first->rect.x - AREA_PAD;
    area.y = AREA_TOP;
    area.w = last->rect.x + last->rect.w + AREA_PAD - area.x;
    area.h = first->rect.y + first->rect.h + AREA_PAD - area.y;
    return area;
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
        SDL_free(lanes[i].hit_times);   // NULL is fine, does nothing
        lanes[i].hit_times = NULL;
        lanes[i].count     = 0;
        lanes[i].next      = 0;
    }
}

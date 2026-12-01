#include <itu_engine.hpp>   // engine (unity build)

// game (unity build: compiled as part of main.cpp)
#include "lanes.cpp"
#include "chart.cpp"
#include "notes.cpp"
#include "pile.cpp"
#include "beats.cpp"
#include "song.cpp"
#include "particles.cpp"
#include "hit_text.cpp"
#include "combo_hud.cpp"
#include "judge.cpp"
#include "game.cpp"

int main(void)
{
    // config
    EngineConfig config;
    config.application_name      = "NoDii";
    config.window_w              = 800;
    config.window_h              = 600;
    config.step_per_second_fluid = 60;

    // init
    EngineContext* context = new EngineContext();
    itu_lib_context_init(&config, context);
    itu_lib_input_set_mapping_keyboard(context, SDLK_ESCAPE, BTN_TYPE_DEBUG_RESET);

    Game_State game = {};
    game_init(context, &game);

    // loop
    bool quit = false;
    itu_lib_context_frame_timing_setup(context);
    while(!quit)
    {
        // input
        quit = itu_lib_input_process_events(context);
        if(context->btn_isjustpressed[BTN_TYPE_DEBUG_RESET])
            quit = true;

        // update
        game_update(context, &game);

        // render
        SDL_SetRenderDrawColor(context->renderer, 0x10, 0x10, 0x18, 0xFF);
        SDL_RenderClear(context->renderer);

        game_render(context, &game);

        SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xFF, 0xFF, 0xFF);
        SDL_RenderDebugTextFormat(context->renderer, 10, 10, "frame : %6.3f ms", (float)context->elapsed_frame / 1000000.0f);
        SDL_RenderDebugTextFormat(context->renderer, 10, 20, "work  : %6.3f ms", (float)context->elapsed_work  / 1000000.0f);

        SDL_RenderPresent(context->renderer);

        // timing
        itu_lib_context_frame_timing_update(context);
    }

    // shutdown
    game_shutdown(&game);
    stbds_hmfree(context->mappings_keyboard);
    stbds_hmfree(context->mappings_mouse);
    SDL_DestroyRenderer(context->renderer);
    SDL_DestroyWindow(context->window);
    SDL_free((void*)context->working_dir);
    delete context;
    SDL_Quit();
    return 0;
}

// example executable

#include "box2d/id.h"
#include <itu_engine.hpp>
#include <itu_lib_context.hpp>
// #include "MidiFile.h"

struct MIDI_Data
{
    //læs midi data
    //lav til entities
    //læs tempo
    //læs notes
};

struct Game_Entity
{
    Sprite sprite;
    Transform2D transform;
    b2BodyId body_id;
    MIDI_Data midi_data;
    // vec2f velocity; VI UDELADER PHYSICS INDTIL VIDERE, PGA. NOTES IKKE ER PHYSICS OBJECT
};

struct Game_State
{
    Game_Entity* note;
    Game_Entity* lane;
    Game_Entity hitrow;
};

int main(void)
{
    const char* window_title = "NoDii";
    SDL_Log("Starting %s\n", window_title);

    SDL_Window*   window;
    SDL_Renderer* renderer;
    EngineConfig* config;
    EngineContext* context;
    window=context->window;
    renderer=context->renderer;


    SDL_CreateWindowAndRenderer(
        window_title,
        config->window_h, config->window_w, 0,
        &window,
        &renderer
    );
    bool quit = false;

    //forslået løsning fra Claude
    //     EngineConfig config;
    // EngineContext context_storage = { 0 };
    // EngineContext* context = &context_storage;

    // config.application_name = window_title;
    // itu_lib_context_init(&config, context);

    SDL_Event event;
    while(!quit)
    {
        // stop game when `x` button is pressed on the window border UI
        while(SDL_PollEvent(&event))
            if(event.type == SDL_EVENT_QUIT)
                quit = true;

        // clear the drawing surface to a dark blue
        SDL_SetRenderDrawColor(context->renderer, 0x0C, 0x42, 0xA1, 0x00);
        SDL_RenderClear(context->renderer);

        // write debug text
        SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xFF, 0xFF, 0xFF);
        SDL_RenderDebugText(context->renderer, 370, 290, "Hello NoDii");

        // show frame
        SDL_RenderPresent(context->renderer);

        // wait some time
        SDL_Delay(16);
    }
}

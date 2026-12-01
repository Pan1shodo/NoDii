#include "game.hpp"

const float COUNTDOWN_LENGTH = 3.0f;   // seconds

// engine buttons for the menu keys
const BtnType BTN_PLAY    = BTN_TYPE_UI_SELECT;   // Enter
const BtnType BTN_RESTART = BTN_TYPE_ACTION_0;    // R

// back to the start of the song, then count down
static void game_restart(Game_State* game)
{
    song_stop(&game->song);
    lanes_reset(game->lanes);
    pile_reset(&game->pile);
    game->score = {};
    game->hit_text = {};
    game->combo_hud = {};
    particles_reset(&game->particles);

    game->countdown_left = COUNTDOWN_LENGTH;
    game->phase          = PHASE_COUNTDOWN;
}

// judge this frame, and show text for the best result it had (perfect > good > miss)
static void judge_and_show(EngineContext* context, Game_State* game)
{
    Score before = game->score;
    judge_update(context, game->lanes, &game->song, &game->score, &game->particles, &game->events);

    if(game->score.perfect > before.perfect)
        hit_text_show(&game->hit_text, HIT_PERFECT);
    else if(game->score.good > before.good)
        hit_text_show(&game->hit_text, HIT_GOOD);
    else if(game->score.miss > before.miss)
        hit_text_show(&game->hit_text, HIT_MISS);
}

// debug text, scaled up and centered around x
static void text_centered(EngineContext* context, float x, float y, float scale, const char* text)
{
    float w = SDL_strlen(text) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale;

    // coordinates are divided by scale, because the renderer multiplies them back
    SDL_SetRenderScale(context->renderer, scale, scale);
    SDL_RenderDebugText(context->renderer, (x - w / 2) / scale, y / scale, text);
    SDL_SetRenderScale(context->renderer, context->zoom, context->zoom);
}

void game_init(EngineContext* context, Game_State* game)
{
    // lane keys
    itu_lib_input_set_mapping_keyboard(context, SDLK_D, BTN_TYPE_LEFT);
    itu_lib_input_set_mapping_keyboard(context, SDLK_F, BTN_TYPE_DOWN);
    itu_lib_input_set_mapping_keyboard(context, SDLK_J, BTN_TYPE_UP);
    itu_lib_input_set_mapping_keyboard(context, SDLK_K, BTN_TYPE_RIGHT);

    // menu keys
    itu_lib_input_set_mapping_keyboard(context, SDLK_RETURN, BTN_PLAY);
    itu_lib_input_set_mapping_keyboard(context, SDLK_R,      BTN_RESTART);

    lanes_init(context, game->lanes);
    particles_init(&game->particles);
    notes_init(context);
    pile_init(context, &game->pile);

    // chart (after lanes_init, which clears the lists)
    chart_load("data/EYESDISTANCE.mid", game->lanes);
    beats_load("data/EYESDISTANCE.mid", &game->beats);

    // song is loaded here, but only played when the countdown ends
    song_init(&game->song, "data/EYES - DISTANCE.wav");

    game->phase = PHASE_MENU;
}

// every missed note this frame jumps into the pile, from where it was drawn
static void spawn_missed_notes(Game_State* game)
{
    for(int i = 0; i < game->events.count; ++i)
    {
        const JudgeEvent* e = &game->events.list[i];
        if(e->judgement != JUDGE_MISS)
            continue;

        SDL_FRect rect = notes_rect(&game->lanes[e->lane], e->hit_time, game->song.time);
        pile_add(&game->pile, rect.x + rect.w / 2, rect.y + rect.h / 2);
    }
}

void game_update(EngineContext* context, Game_State* game)
{
    // judge events only live for one frame
    game->events.count = 0;

    // R: restart from anywhere except the menu
    if(game->phase != PHASE_MENU && context->btn_isjustpressed[BTN_RESTART])
        game_restart(game);

    lanes_update(context, game->lanes);
    particles_update(&game->particles, context->delta);
    hit_text_update(&game->hit_text, context->delta);
    combo_hud_update(&game->combo_hud, &game->score, context->delta);

    switch(game->phase)
    {
        case PHASE_MENU:
        {
            if(context->btn_isjustpressed[BTN_PLAY])
                game_restart(game);
            break;
        }

        case PHASE_COUNTDOWN:
        {
            // engine time counts down, song time runs from -3 up to 0
            game->countdown_left -= context->delta;
            song_set_time(&game->song, -game->countdown_left);

            judge_and_show(context, game);

            if(game->countdown_left <= 0.0f)
            {
                song_play(&game->song);
                game->phase = PHASE_PLAYING;
            }
            break;
        }

        case PHASE_PLAYING:
        {
            // song time first: everything after uses it
            song_update(&game->song);
            judge_and_show(context, game);

            // song over: anything left is a miss
            if(!song_is_playing(&game->song))
            {
                judge_finish(game->lanes, &game->score, &game->events);
                game->phase = PHASE_FINISHED;
            }
            break;
        }

        case PHASE_FINISHED:
            break;
    }

    // physics runs in every phase, so the pile keeps settling on the results screen
    spawn_missed_notes(game);
    pile_update(context, &game->pile);
}

void game_render(EngineContext* context, Game_State* game)
{
    float cx = context->sdl_window_w / 2.0f;

    SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xFF, 0xFF, 0xFF);

    switch(game->phase)
    {
        case PHASE_MENU:
        {
            text_centered(context, cx, 200, 6, "NoDii");
            text_centered(context, cx, 320, 2, "Press ENTER to play");
            text_centered(context, cx, 350, 1, "D F J K to hit notes");
            break;
        }

        case PHASE_COUNTDOWN:
        case PHASE_PLAYING:
        {
            beats_render(context, &game->beats, game->lanes, game->song.time);
            pile_render(context, &game->pile);   // behind the buttons
            lanes_render(context, game->lanes);
            notes_render(context, game->lanes, game->song.time);
            particles_render(context, &game->particles);
            hit_text_render(context, &game->hit_text);

            combo_hud_render(context, &game->combo_hud, &game->score);

            SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xFF, 0xFF, 0xFF);
            if(game->phase == PHASE_COUNTDOWN)
            {
                char number[8];
                SDL_snprintf(number, sizeof(number), "%d", (int)SDL_ceilf(game->countdown_left));
                text_centered(context, cx, 200, 6, number);
            }

            // score (debug)
            SDL_RenderDebugTextFormat(context->renderer, 10, 60, "score : %d   perfect %d  good %d  miss %d",
                                      game->score.points, game->score.perfect, game->score.good, game->score.miss);
            break;
        }

        case PHASE_FINISHED:
        {
            pile_render(context, &game->pile);
            SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xFF, 0xFF, 0xFF);

            char line[64];
            text_centered(context, cx, 150, 4, "FINISHED");

            SDL_snprintf(line, sizeof(line), "Score: %d", game->score.points);
            text_centered(context, cx, 230, 3, line);

            SDL_snprintf(line, sizeof(line), "Perfect %d   Good %d   Miss %d",
                         game->score.perfect, game->score.good, game->score.miss);
            text_centered(context, cx, 290, 2, line);

            text_centered(context, cx, 380, 2, "Press R to restart");
            break;
        }
    }

    // song time (debug)
    SDL_SetRenderDrawColor(context->renderer, 0xFF, 0xFF, 0xFF, 0xFF);
    SDL_RenderDebugTextFormat(context->renderer, 10, 40, "song  : %7.3f / %7.3f s", game->song.time, game->song.length);
}

void game_shutdown(Game_State* game)
{
    lanes_shutdown(game->lanes);
    beats_shutdown(&game->beats);
    particles_shutdown(&game->particles);
    pile_shutdown(&game->pile);
    notes_shutdown();
    song_shutdown(&game->song);
}

#pragma once

#include <itu_lib_context.hpp>
#include "lanes.hpp"
#include "chart.hpp"
#include "notes.hpp"
#include "beats.hpp"
#include "song.hpp"
#include "judge.hpp"
#include "pile.hpp"

enum GamePhase
{
    PHASE_MENU,       // waiting for Enter
    PHASE_COUNTDOWN,  // 3, 2, 1: notes fall in, music not started yet
    PHASE_PLAYING,    // music plays, presses are judged
    PHASE_FINISHED,   // results, waiting for R
};

struct Game_State
{
    GamePhase phase;
    float     countdown_left;   // seconds, engine time

    Lane  lanes[LANE_COUNT];
    Beats beats;
    Song  song;
    Score score;

    JudgeEvents events;   // judged this frame
    Pile        pile;     // missed notes (Box2D)
};

void game_init    (EngineContext* context, Game_State* game);
void game_update  (EngineContext* context, Game_State* game);
void game_render  (EngineContext* context, Game_State* game);
void game_shutdown(Game_State* game);

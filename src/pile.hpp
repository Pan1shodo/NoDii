#pragma once

#include <box2d/box2d.h>
#include "lanes.hpp"

const int PILE_MAX = 2048;   // when full, the oldest note is removed

// missed notes as Box2D bodies that fall and pile up at the bottom
struct Pile
{
    b2WorldId world;
    b2BodyId  bodies[PILE_MAX];   // ring buffer, null id = empty slot
    int       oldest;             // slot the next note goes into
    float     floor_y;            // pixels, top of the floor
};

void pile_init    (EngineContext* context, Pile* pile);
void pile_add     (Pile* pile, float x, float y, int lane);
void pile_update  (EngineContext* context, Pile* pile);
void pile_render  (EngineContext* context, const Pile* pile);
void pile_reset   (Pile* pile);
void pile_shutdown(Pile* pile);

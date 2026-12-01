#pragma once

#include <SDL3/SDL.h>
#include <box2d/box2d.h>
#include <itu_lib_context.hpp>
#include "lanes.hpp"

const int MAX_PARTICLES = 1024;

struct Particle
{
    b2BodyId   body;
    float      life;    // seconds left
    SDL_FColor color;
};

// own Box2D world, only for hit particles
// fixed pool: alive particles are packed at the front
struct Particles
{
    b2WorldId world;
    Particle  list[MAX_PARTICLES];
    int       count;
};

SDL_FColor rainbow(float hue);   // hue 0..1 -> fully saturated color (also used by hit_text)

void particles_init    (Particles* particles);
void particles_hit     (Particles* particles, const Lane* lane, bool perfect);
void particles_update  (Particles* particles, float delta);
void particles_render  (EngineContext* context, const Particles* particles);
void particles_reset   (Particles* particles);
void particles_shutdown(Particles* particles);

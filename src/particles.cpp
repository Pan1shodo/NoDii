#include "particles.hpp"

// Box2D works in meters; screen y points down, so gravity is +y
const float PARTICLE_PIXELS_PER_METER = 50.0f;
const float PARTICLE_GRAVITY          = 20.0f;    // meters per second^2

const int   PARTICLES_PERFECT = 30;
const int   PARTICLES_GOOD    = 17;
const float PARTICLE_LIFE     = 1.5f;    // seconds
const float PARTICLE_SPEED    = 15.0f;   // max start speed, meters per second
const float PARTICLE_SPIN     = 20.0f;   // max start spin, radians per second
const float PARTICLE_SIZE     = 4.0f;    // pixels

const SDL_FColor COLOR_GOOD = { 0.25f, 1.0f, 0.35f, 1.0f };   // green

static b2Vec2 particle_to_meters(float x, float y) { return { x / PARTICLE_PIXELS_PER_METER, y / PARTICLE_PIXELS_PER_METER }; }

// hue 0..1 -> fully saturated color
SDL_FColor rainbow(float hue)
{
    float r = SDL_fabsf(hue * 6 - 3) - 1;
    float g = 2 - SDL_fabsf(hue * 6 - 2);
    float b = 2 - SDL_fabsf(hue * 6 - 4);
    return { SDL_clamp(r, 0.0f, 1.0f), SDL_clamp(g, 0.0f, 1.0f), SDL_clamp(b, 0.0f, 1.0f), 1.0f };
}

void particles_init(Particles* particles)
{
    b2WorldDef world = b2DefaultWorldDef();
    world.gravity    = { 0.0f, PARTICLE_GRAVITY };
    particles->world = b2CreateWorld(&world);
    particles->count = 0;
}

// burst from the center of the lane's hit box
void particles_hit(Particles* particles, const Lane* lane, bool perfect)
{
    int amount = perfect ? PARTICLES_PERFECT : PARTICLES_GOOD;

    float cx = lane->rect.x + lane->rect.w / 2;
    float cy = lane->rect.y + lane->rect.h / 2;

    float     half = PARTICLE_SIZE / 2 / PARTICLE_PIXELS_PER_METER;
    b2Polygon box  = b2MakeBox(half, half);

    b2ShapeDef shape           = b2DefaultShapeDef();
    shape.material.restitution = 0.5f;   // a bit bouncy

    for(int i = 0; i < amount && particles->count < MAX_PARTICLES; ++i)   // pool full: skip the rest
    {
        // random direction in the upper half, random speed and spin
        float angle = SDL_PI_F * SDL_randf();
        float speed = PARTICLE_SPEED * (0.3f + 0.7f * SDL_randf());

        b2BodyDef def       = b2DefaultBodyDef();
        def.type            = b2_dynamicBody;
        def.position        = particle_to_meters(cx, cy);
        def.linearVelocity  = { SDL_cosf(angle) * speed, -SDL_sinf(angle) * speed };
        def.angularVelocity = PARTICLE_SPIN * (2 * SDL_randf() - 1);

        Particle* p = &particles->list[particles->count++];
        p->body  = b2CreateBody(particles->world, &def);
        p->life  = PARTICLE_LIFE;
        p->color = perfect ? rainbow((float)i / amount) : COLOR_GOOD;
        b2CreatePolygonShape(p->body, &shape, &box);
    }
}

void particles_update(Particles* particles, float delta)
{
    b2World_Step(particles->world, delta, 4);

    int i = 0;
    while(i < particles->count)
    {
        Particle* p = &particles->list[i];
        p->life -= delta;

        // dead: destroy the body, move the last one into this slot (order doesn't matter)
        if(p->life <= 0)
        {
            b2DestroyBody(p->body);
            *p = particles->list[--particles->count];
            continue;
        }
        ++i;
    }
}

// rotated boxes as two triangles each; alpha works because the engine sets SDL_BLENDMODE_BLEND at init
void particles_render(EngineContext* context, const Particles* particles)
{
    const float h = PARTICLE_SIZE / 2 / PARTICLE_PIXELS_PER_METER;
    const b2Vec2 corners[4] = { { -h, -h }, { h, -h }, { h, h }, { -h, h } };
    const int    indices[6] = { 0, 1, 2, 0, 2, 3 };

    for(int i = 0; i < particles->count; ++i)
    {
        const Particle* p = &particles->list[i];
        b2Transform     t = b2Body_GetTransform(p->body);

        // fade out over the lifetime
        SDL_FColor color = p->color;
        color.a = p->life / PARTICLE_LIFE;

        SDL_Vertex v[4];
        for(int c = 0; c < 4; ++c)
        {
            b2Vec2 world  = b2TransformPoint(t, corners[c]);
            v[c].position  = { world.x * PARTICLE_PIXELS_PER_METER, world.y * PARTICLE_PIXELS_PER_METER };
            v[c].color     = color;
            v[c].tex_coord = { 0, 0 };
        }
        SDL_RenderGeometry(context->renderer, NULL, v, 4, indices, 6);
    }
}

// remove all particles, keep the world
void particles_reset(Particles* particles)
{
    for(int i = 0; i < particles->count; ++i)
        b2DestroyBody(particles->list[i].body);
    particles->count = 0;
}

void particles_shutdown(Particles* particles)
{
    b2DestroyWorld(particles->world);   // also destroys all bodies
    particles->count = 0;
}

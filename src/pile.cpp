#include "pile.hpp"
#include "notes.hpp"

// Box2D works in meters, the game in pixels.
// The world uses screen orientation (y down), so gravity is positive y.
const float PIXELS_PER_METER = 32.0f;
const float GRAVITY          = 20.0f;   // m/s^2, a bit more than real so it feels snappy
const float PILE_NOTE_SIZE   = 48.0f;   // pixels, a bit smaller than a falling note

static b2Vec2 to_meters(float x, float y) { return b2Vec2{ x / PIXELS_PER_METER, y / PIXELS_PER_METER }; }

// static box, given in pixels (center + half size)
static void add_wall(b2WorldId world, float cx, float cy, float half_w, float half_h)
{
    b2BodyDef body_def = b2DefaultBodyDef();
    body_def.type      = b2_staticBody;
    body_def.position  = to_meters(cx, cy);

    b2ShapeDef shape_def = b2DefaultShapeDef();
    b2Polygon  box       = b2MakeBox(half_w / PIXELS_PER_METER, half_h / PIXELS_PER_METER);

    b2BodyId body = b2CreateBody(world, &body_def);
    b2CreatePolygonShape(body, &shape_def, &box);
}

void pile_init(EngineContext* context, Pile* pile)
{
    b2WorldDef world_def = b2DefaultWorldDef();
    world_def.gravity    = b2Vec2{ 0.0f, GRAVITY };
    pile->world = b2CreateWorld(&world_def);

    float w = context->sdl_window_w;
    float h = context->sdl_window_h;
    const float thick = 20.0f;   // half thickness of floor and walls, pixels

    // floor just below the screen, walls just outside the left and right edges
    add_wall(pile->world, w / 2,     h + thick,  w / 2, thick);
    add_wall(pile->world, -thick,    h / 2,      thick, h);
    add_wall(pile->world, w + thick, h / 2,      thick, h);

    for(int i = 0; i < PILE_MAX; ++i)
        pile->bodies[i] = b2_nullBodyId;
    pile->oldest  = 0;
    pile->floor_y = h;
}

void pile_add(Pile* pile, float x, float y, int lane)
{
    // full: remove the oldest note to make room
    b2BodyId* slot = &pile->bodies[pile->oldest];
    if(b2Body_IsValid(*slot))
        b2DestroyBody(*slot);
    pile->oldest = (pile->oldest + 1) % PILE_MAX;

    // never start inside or below the floor
    float max_y = pile->floor_y - PILE_NOTE_SIZE;
    if(y > max_y)
        y = max_y;

    // knocked out sideways: left lanes fly left, right lanes fly right
    float side = (lane < LANE_COUNT / 2) ? -1.0f : 1.0f;

    b2BodyDef body_def       = b2DefaultBodyDef();
    body_def.type            = b2_dynamicBody;
    body_def.position        = to_meters(x, y);
    body_def.linearVelocity  = b2Vec2{ side * (9.0f + SDL_randf() * 4.0f), -7.0f };   // m/s, out to the side with a hop
    body_def.angularVelocity = side * (2.0f + SDL_randf() * 4.0f);                    // rad/s

    b2ShapeDef shape_def           = b2DefaultShapeDef();
    shape_def.density              = 1.0f;   // 0 would give it no mass
    shape_def.material.friction    = 0.6f;
    shape_def.material.restitution = 0.2f;   // a little bounce

    float     half = PILE_NOTE_SIZE / 2 / PIXELS_PER_METER;
    b2Polygon box  = b2MakeBox(half, half);

    *slot = b2CreateBody(pile->world, &body_def);
    b2CreatePolygonShape(*slot, &shape_def, &box);
}

// fixed timestep, same pattern as ES04.2
void pile_update(EngineContext* context, Pile* pile)
{
    Sint64 step_ns = (Sint64)context->target_framerate_fixed_ns;
    float  step_s  = NS_TO_SECONDS(step_ns);

    context->physics_steps_per_frame_count = 0;
    while(context->accumulator_physics >= step_ns &&
          context->physics_steps_per_frame_count < context->config.physics_steps_per_frame_max)
    {
        b2World_Step(pile->world, step_s, 4);   // 4 sub-steps
        context->accumulator_physics -= step_ns;
        ++context->physics_steps_per_frame_count;
    }

    // too far behind (e.g. a long stall): drop the rest instead of trying to catch up
    if(context->physics_steps_per_frame_count == context->config.physics_steps_per_frame_max)
        context->accumulator_physics = 0;
}

void pile_render(EngineContext* context, const Pile* pile)
{
    for(int i = 0; i < PILE_MAX; ++i)
    {
        b2BodyId body = pile->bodies[i];
        if(!b2Body_IsValid(body))
            continue;

        // meters -> pixels, radians -> degrees
        b2Vec2 pos   = b2Body_GetPosition(body);
        float  angle = b2Rot_GetAngle(b2Body_GetRotation(body)) * RAD_2_DEG;

        SDL_FRect dst;
        dst.w = PILE_NOTE_SIZE;
        dst.h = PILE_NOTE_SIZE;
        dst.x = pos.x * PIXELS_PER_METER - dst.w / 2;
        dst.y = pos.y * PIXELS_PER_METER - dst.h / 2;

        // NULL center = rotate around the middle
        SDL_RenderTextureRotated(context->renderer, notes_texture(), NULL, &dst, angle, NULL, SDL_FLIP_NONE);
    }
}

// remove all notes, keep the world (floor and walls)
void pile_reset(Pile* pile)
{
    for(int i = 0; i < PILE_MAX; ++i)
    {
        if(b2Body_IsValid(pile->bodies[i]))
            b2DestroyBody(pile->bodies[i]);
        pile->bodies[i] = b2_nullBodyId;
    }
    pile->oldest = 0;
}

void pile_shutdown(Pile* pile)
{
    // destroys every body in it too
    b2DestroyWorld(pile->world);
    pile->world = b2_nullWorldId;
    for(int i = 0; i < PILE_MAX; ++i)
        pile->bodies[i] = b2_nullBodyId;
}

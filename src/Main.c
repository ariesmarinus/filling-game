#include <stdio.h>
#include <raylib.h>
#include <string.h>
#include <assert.h>
#include <inttypes.h>
#include <limits.h>

// *Really* minimal PCG32 code / (c) 2014 M.E. O'Neill / pcg-random.org
// Licensed under Apache License 2.0 (NO WARRANTY, etc. see website)

typedef struct { uint64_t state;  uint64_t inc; } pcg32_random_t;

uint32_t pcg32_random_r(pcg32_random_t* rng)
{
    uint64_t oldstate = rng->state;
    // Advance internal state
    rng->state = oldstate * 6364136223846793005ULL + (rng->inc|1);
    // Calculate output function (XSH RR), uses old state for max ILP
    uint32_t xorshifted = ((oldstate >> 18u) ^ oldstate) >> 27u;
    uint32_t rot = oldstate >> 59u;
    return (xorshifted >> rot) | (xorshifted << ((-rot) & 31));
}

// random float uniformly distributed between between 0 -> 1
float random_float(pcg32_random_t* rng)
{
    const uint32_t random_int = pcg32_random_r(rng);
    return (float)random_int / (float)UINT32_MAX;
}

typedef enum
{
    THING_TYPE_NONE,
    THING_TYPE_SEAGULL,
    THING_TYPE_PORCUPINE,
    THING_TYPE_WHALE,
    // add things before max
    THING_TYPE_MAX
} thing_type_t;

typedef enum
{
    THING_STATE_MOVING,
    THING_STATE_SITTING,
    THING_STATE_MOVING_FILLED,
    THING_STATE_SITTING_FILLED,
    THING_STATE_MAX
} thing_state_t;

typedef struct 
{
    Texture2D texture;
    float scale_x;
    float scale_y;
    int n_frames;
} sprite_t;

typedef struct 
{
    thing_type_t type;
    thing_state_t state;
    unsigned int current_frame;
    Vector2 position;
} thing_t;


#define MAX_SPRITES 50
#define MAX_THINGS 200

// Maps thing type -> possible sprites

typedef struct 
{
    int width;
    int height;
    int ground_height;
    pcg32_random_t generator; // your random number generator
    unsigned int frame_count;
    int n_sprites;
    sprite_t sprites[MAX_SPRITES];
    int thing_sprite_map[THING_TYPE_MAX][THING_STATE_MAX];
    thing_t things[MAX_THINGS];
} game_t;

int AddSprite(game_t* game, const char* file, float scale_x, float scale_y, int n_frames);
int AddThing(game_t* game, thing_type_t type);
void RemoveThing(game_t* game, int thing_id);
void UnloadGame(game_t* game);
void DrawThings(game_t* game);
void UpdateThings(game_t* game, float dt);
void Rectangles(sprite_t sprite, int frame, Vector2 position, Rectangle* sprite_rectangle, Rectangle* screen_rectangle);

void UpdateSeagull(const game_t* game, thing_t* thing, float dt);
void UpdatePorcupine(const game_t* game, thing_t* thing, float dt);
void UpdateWhale(const game_t* game, thing_t* thing, float dt);


void DrawSprite(sprite_t sprite, int frame, Vector2 position);
sprite_t LoadSprite(const char* file, float scale_x, float scale_y, int n_frames);
void UnloadSprite(sprite_t sprite);

int main()
{
    printf("Hello, world!\n");

    game_t game;
    memset(&game, 0, sizeof(game_t)); // set games memory to zero

    game.width = 1500;
    game.height = 900;
    game.ground_height = 200;

    const int game_seed = 44;
    game.generator = (pcg32_random_t){ game_seed, 0 };

    InitWindow(game.width, game.height, "game");
    SetTargetFPS(60);

    Texture2D background_color = LoadTexture("resources/world.png");

    game.thing_sprite_map[THING_TYPE_SEAGULL][THING_STATE_MOVING]           = AddSprite(&game, "resources/seagull.png", 5.0f, 5.0f, 4);
    game.thing_sprite_map[THING_TYPE_SEAGULL][THING_STATE_SITTING]          = AddSprite(&game, "resources/seagull.png", 5.0f, 10.0f, 4);
    game.thing_sprite_map[THING_TYPE_SEAGULL][THING_STATE_MOVING_FILLED]    = AddSprite(&game, "resources/seagull_filled.png", 5.0f, 5.0f, 4);
    game.thing_sprite_map[THING_TYPE_SEAGULL][THING_STATE_SITTING_FILLED]   = AddSprite(&game, "resources/seagull_filled.png", 5.0f, 10.0f, 4);
    game.thing_sprite_map[THING_TYPE_PORCUPINE][THING_STATE_MOVING]         = AddSprite(&game, "resources/porcupine.png", 10.0f, 10.0f, 2);
    game.thing_sprite_map[THING_TYPE_PORCUPINE][THING_STATE_SITTING]        = AddSprite(&game, "resources/porcupine_sit.png", 10.0f, 10.0f, 2);
    game.thing_sprite_map[THING_TYPE_PORCUPINE][THING_STATE_MOVING_FILLED]  = AddSprite(&game, "resources/porcupine_filled.png", 10.0f, 10.0f, 2);
    game.thing_sprite_map[THING_TYPE_PORCUPINE][THING_STATE_SITTING_FILLED] = AddSprite(&game, "resources/porcupine_sit_filled.png", 10.0f, 10.0f, 2);
    game.thing_sprite_map[THING_TYPE_WHALE][THING_STATE_MOVING]             = AddSprite(&game, "resources/whale.png", 10.0f, 10.0f, 2);
    game.thing_sprite_map[THING_TYPE_WHALE][THING_STATE_SITTING]            = AddSprite(&game, "resources/whale.png", 10.0f, 10.0f, 2);
    game.thing_sprite_map[THING_TYPE_WHALE][THING_STATE_MOVING_FILLED]      = AddSprite(&game, "resources/whale_filled.png", 10.0f, 10.0f, 2);
    game.thing_sprite_map[THING_TYPE_WHALE][THING_STATE_SITTING_FILLED]     = AddSprite(&game, "resources/whale_filled.png", 10.0f, 10.0f, 2);

    int seagull_1 = AddThing(&game, THING_TYPE_SEAGULL);
    int seagull_2 = AddThing(&game, THING_TYPE_SEAGULL);
    int seagull_3 = AddThing(&game, THING_TYPE_SEAGULL);
    int porcupine_1 = AddThing(&game, THING_TYPE_PORCUPINE);
    int whale_1 = AddThing(&game, THING_TYPE_WHALE);

    game.things[seagull_1].state = THING_STATE_MOVING;
    game.things[seagull_1].position = (Vector2){ game.width * random_float(&game.generator), game.height * random_float(&game.generator) };
    game.things[seagull_2].position = (Vector2){ game.width * random_float(&game.generator), game.height * random_float(&game.generator) };
    game.things[seagull_3].position = (Vector2){ game.width * random_float(&game.generator), game.height * random_float(&game.generator) };
    game.things[porcupine_1].state = THING_STATE_MOVING;
    game.things[porcupine_1].position = (Vector2){game.width * random_float(&game.generator), game.height* random_float(&game.generator) };
    game.things[whale_1].state = THING_STATE_MOVING;
    game.things[whale_1].position = (Vector2){ game.width * random_float(&game.generator), game.height * random_float(&game.generator) };
    
    int pos_x = -100.0f;
    int pos_y = 10.f;
    
    int animation_frames = 5;
    int current_frame = 0;
    
    while (!WindowShouldClose())
    {
        Vector2 position = {pos_x, pos_y};
        
        game.frame_count++;
        
        if ( game.frame_count % animation_frames == 0 )
        current_frame++;
        
        UpdateThings(&game, GetFrameTime());
        
        //if ( game.frame_count > 120 )
        //    RemoveThing(&game, seagull_1);
        
        BeginDrawing();
        ClearBackground(BLUE);
        DrawTexture(background_color, 0.0f, 0.0f, WHITE);
        DrawThings(&game);
        
        EndDrawing();
    }
    
    UnloadGame(&game);
    CloseWindow();
    
    
    return 0;
}

// The sprite id zero means invalid or no sprite
int AddSprite(game_t* game, const char* file, float scale_x, float scale_y, int n_frames)
{
    if ( game->n_sprites >= (MAX_SPRITES-1) )
    return 0;
    
    const int sprite_id = game->n_sprites + 1; // get the id of this new sprite
    game->sprites[sprite_id] = LoadSprite(file, scale_x, scale_y, n_frames); // set the sprite in the sprites array
    game->n_sprites++; // we added a sprite
    return sprite_id;
}

int AddThing(game_t* game, thing_type_t type)
{
    int thing_id = 0;
    for ( int i = 1; i < MAX_THINGS; i++ )
    {
        if ( game->things[i].type == THING_TYPE_NONE )
        {
            thing_id = i;
            break;
        }
    }
    
    if ( thing_id == 0 )
    return 0;
    
    memset(&game->things[thing_id], 0, sizeof(thing_t));
    game->things[thing_id].type = type;
    return thing_id;
}

void RemoveThing(game_t* game, int thing_id)
{
    assert(thing_id < MAX_THINGS);
    assert(thing_id >= 0);
    game->things[thing_id].type = THING_TYPE_NONE;
}

void DrawThings(game_t* game)
{
    for (int i = 0; i< MAX_THINGS; i++)
    {
        const thing_t* thing = &game->things[i];
        
        if ( thing->type == THING_TYPE_NONE )
        continue;
        
        const int sprite_id = game->thing_sprite_map[thing->type][thing->state];
        if ( sprite_id == 0 )
        continue;
        
        DrawSprite(game->sprites[sprite_id], thing->current_frame, thing->position);
    }
}

void UpdateThings(game_t* game, float dt)
{
    for (int i = 0; i < MAX_THINGS; i++)
    {
        thing_t* thing = &game->things[i];
        switch (thing->type)
        {
            case THING_TYPE_NONE:
            break;
            case THING_TYPE_SEAGULL:
            UpdateSeagull(game, thing, dt);
            break;
            case THING_TYPE_PORCUPINE:
            UpdatePorcupine(game, thing, dt);
            break;
            case THING_TYPE_WHALE:
            UpdateWhale(game, thing, dt);
            break;
        }
        Rectangle sprite_rectangle;
        Rectangle screen_rectangle;
        const int sprite_id = game->thing_sprite_map[thing->type][thing->state];
        Rectangles(game->sprites[sprite_id], 0, thing->position, &sprite_rectangle, &screen_rectangle);
        Vector2 mouse_position = GetMousePosition();
        bool MouseOnThing = CheckCollisionPointRec(mouse_position, screen_rectangle);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && MouseOnThing)
        {
            thing->state = THING_STATE_MOVING_FILLED;
        }
    }
}

void UpdateSeagull(const game_t* game, thing_t* thing, float dt)
{
    if ( game->frame_count % 5 == 0 )
        thing->current_frame++;

    thing->position.x += dt * 300.0;

    if ( thing->position.x > game->width )
        thing->position.x = 0.0f;
}

void UpdatePorcupine(const game_t* game, thing_t* thing, float dt)
{
    if ( game->frame_count % 5 == 0 )
        thing->current_frame++;

    thing->position.x += dt * 300.0;

    if ( thing->position.x > game->width/2 )
        thing->position.x = 0.0f;
}

void UpdateWhale(const game_t* game, thing_t* thing, float dt)
{
    if ( game->frame_count % 12 == 0 )
        thing->current_frame++;

    thing->position.x -= dt * 300.0;

    if ( thing->position.x < game->width/3 )
        thing->position.x = game->width;
}

void UnloadGame(game_t* game)
{
    for (int i = 0; i < game->n_sprites; i++)
    {
        UnloadSprite(game->sprites[i+1]);
    }
}
//int SpriteAnimate()
// {
    
// }
void Rectangles(sprite_t sprite, int frame, Vector2 position, Rectangle* sprite_rectangle, Rectangle* screen_rectangle)
{
    *sprite_rectangle = (Rectangle){0.0f, 0.0f, (float)sprite.texture.width/sprite.n_frames, (float)sprite.texture.height};
    sprite_rectangle->x = (float)frame*(float)sprite.texture.width/sprite.n_frames;

    *screen_rectangle = *sprite_rectangle;
    screen_rectangle->x = position.x;
    screen_rectangle->y = position.y;
    screen_rectangle->width *= sprite.scale_x;
    screen_rectangle->height *= sprite.scale_y;
}
void DrawSprite(sprite_t sprite, int frame, Vector2 position)
{
    frame = frame % sprite.n_frames;
    Rectangle sprite_rectangle;
    Rectangle screen_rectangle;
    Rectangles(sprite, frame, position, &sprite_rectangle, &screen_rectangle);
    DrawTexturePro(sprite.texture, sprite_rectangle, screen_rectangle, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
}

sprite_t LoadSprite(const char* file, float scale_x, float scale_y, int n_frames)
{
    sprite_t sprite;
    sprite.texture = LoadTexture(file);
    sprite.scale_x = scale_x;
    sprite.scale_y = scale_y;
    sprite.n_frames = n_frames;
    return sprite;
}
void UnloadSprite(sprite_t sprite)
{
    UnloadTexture(sprite.texture);
}
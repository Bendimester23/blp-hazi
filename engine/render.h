//
// Created by bendi on 2026. 11. 05..
//

#ifndef BLP_HAZI_RENDER_H
#define BLP_HAZI_RENDER_H

#include "error.h"
#include <stdint.h>
#include <raymath.h>

#define NUM_BLOCK_TEXTURES 8
#define MAX_ENEMIES 16
#define SHOOT_COOLDOWN 0.7f

//Spórolunk mert drága a RAM
//kb 2 héttel későbbi én: amúgy meglepően kevés RAM-ot használ. Egy release build a PI-on 3.5Mb körül van.
typedef enum : uint8_t {
    AIR = 0,
    EAGLE,
    REDBRICK,
    PURPLE_STONE,
    GREY_STONE,
    BLUE_STONE,
    MOSSY,
    WOOD,
    COLOR_STONE,
    UNKNOWN
} block_t;

typedef struct {
    Vector2 pos;
    float speed;
    int health;
    bool active;
    int damage;
    float damage_cooldown;
    float damage_interval;
} enemy_t;

typedef struct {
    block_t* walls;
    char* level_name; // mentsük el mert miért ne
    uint8_t world_width;
    uint8_t world_height;
    Vector2 barrel_pos; //kezdjük egy hordóval
    int enemy_count;
    enemy_t enemies[MAX_ENEMIES];
} world_t;

typedef struct {
    Vector2 pos;
    Vector2 forward;
    int ammo;
    int health;
    float shoot_cooldown;
} player_t;

block_t world_get_block_at(const world_t* wrld, int x, int y);

///Initialises the selected backend
err_t init_renderer();

///
///
/// @returns true if the backend can continue running
bool renderer_is_running();

void render_world(const world_t* wrld, const player_t* plyr);

void render_hud(const world_t* wrld, const player_t* plyr, int fps);

void render_cleanup();

float render_get_frametime();

void render_begin(uint32_t clearColor);

void render_end_frame();

#endif //BLP_HAZI_RENDER_H

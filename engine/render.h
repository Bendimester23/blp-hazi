//
// Created by bendi on 2026. 11. 05..
//

#ifndef BLP_HAZI_RENDER_H
#define BLP_HAZI_RENDER_H

#include "error.h"
#include <raymath.h>
#include <stdint.h>

#define NUM_BLOCK_TEXTURES 8

//Spórolunk mert drága a RAM
typedef enum : uint8_t {
    AIR = 0,
    REDBRICK,
    WOOD,
    PURPLE_STONE,
    MOSSY,
    GREY_STONE,
    EAGLE,
    COLOR_STONE,
    BLUE_STONE,
    UNKNOWN
} block_t;



typedef struct {
    block_t* walls;
    char* level_name; // mentsük el mert miért ne
    uint8_t world_width;
    uint8_t world_height;
} world_t;

block_t world_get_block_at(const world_t* wrld, int x, int y);

///Initialises the selected backend
err_t init_renderer();

///
///
/// @returns true if the backend can continue running
bool renderer_is_running();

void render_world(const world_t* wrld, Vector3 player_pos, Vector3 player_forward);

void render_hud();

void render_cleanup();

float render_get_frametime();

void render_begin(uint32_t clearColor);

void render_end_frame();

#endif //BLP_HAZI_RENDER_H

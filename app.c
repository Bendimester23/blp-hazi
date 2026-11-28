//
// Created by bendi on 2026. 11. 05..
//
#include "app.h"

#include <raylib.h>
#include <stdlib.h>

#include "engine/render.h"

static world_t CurrentWorld = {0};

err_t app_init() {
    CurrentWorld.world_height = 8;
    CurrentWorld.world_width = 8;
    CurrentWorld.walls = calloc(8*8, sizeof(block_t));
    for (int i = 0; i < 8; ++i) {
        CurrentWorld.walls[i] = GREY_STONE;
        CurrentWorld.walls[7*8+i] = GREY_STONE;
        CurrentWorld.walls[i*8] = GREY_STONE;
        CurrentWorld.walls[i*8+7] = GREY_STONE;
    }
    return ERR_OK;
}

void app_update(float delta) {
    //DrawText("igen", 100, 100, 22, BLACK);

    render_begin(0xffffffff);
    render_world(&CurrentWorld);
    render_hud();
    render_end_frame();
}

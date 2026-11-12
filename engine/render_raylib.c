//
// Created by bendi on 2026. 11. 05..
//
#include <raylib.h>

#include "render.h"

err_t init_renderer() {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(640, 480, "BLP hf");

    return ERR_OK;
}

bool renderer_is_running() {
    return !WindowShouldClose();
}

void render_world() {

}

void render_hud() {
    DrawFPS(5, 5);
}

void render_cleanup() {
    CloseWindow();
}

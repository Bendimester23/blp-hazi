//
// Created by bendi on 2026. 11. 05..
//
#include <raylib.h>
#include <rlgl.h>

#include "render.h"

static Camera3D playerCam = {0};
static Texture testTexture;

err_t init_renderer() {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(640, 480, "BLP hf");
    playerCam.projection = CAMERA_PERSPECTIVE;
    playerCam.fovy = 70;
    playerCam.position = (Vector3) {.x = 2, .y = 0.5f, .z = 2};
    playerCam.target = (Vector3) {.x = 2, .y = 0.5f, .z = 4};
    playerCam.up = (Vector3) {.x = 0, .y = 1, .z = 0};

    testTexture = LoadTexture("assets/bluestone.png");
    return ERR_OK;
}

bool renderer_is_running() {
    return !WindowShouldClose();
}

void render_world(const world_t* wrld) {
    BeginMode3D(playerCam);
    //Draw floor
    rlBegin(RL_QUADS);
    rlColor4ub(130, 130, 130, 255);
    rlVertex3f(0,0,0);
    rlVertex3f(0, 0, wrld->world_height);
    rlVertex3f(wrld->world_width, 0, wrld->world_height);
    rlVertex3f(wrld->world_width, 0, 0);
    rlEnd();

    //Draw ceiling
    rlBegin(RL_QUADS);
    rlColor4ub(130, 130, 130, 255);
    rlVertex3f(0,1,0);
    rlVertex3f(wrld->world_width, 1, 0);
    rlVertex3f(wrld->world_width, 1, wrld->world_height);
    rlVertex3f(0, 1, wrld->world_height);
    rlEnd();

    rlBegin(RL_QUADS);
    rlSetTexture(testTexture.id);
    rlColor4ub(255, 255, 255, 255);
    for (int x = 0; x < wrld->world_width; ++x) {
        for (int y = 0; y < wrld->world_height; ++y) {
            if (world_get_block_at(wrld, x, y) != AIR) {
                //ez itt egy kicsikét bonyollúlt lesz
                if (world_get_block_at(wrld, x-1, y) == AIR) {
                    rlNormal3f(-1.0f, 0.0f, 0.0f);
                    rlTexCoord2f(0.0f, 0.0f); rlVertex3f(x, 0, y);  // Bottom Left Of The Texture and Quad
                    rlTexCoord2f(1.0f, 0.0f); rlVertex3f(x, 0, y+1);  // Bottom Right Of The Texture and Quad
                    rlTexCoord2f(1.0f, 1.0f); rlVertex3f(x, 1, y+1);  // Top Right Of The Texture and Quad
                    rlTexCoord2f(0.0f, 1.0f); rlVertex3f(x, 1, y);  // Top Left Of The Texture and Quad
                }
                if (world_get_block_at(wrld, x+1, y) == AIR) {
                    rlNormal3f(1.0f, 0.0f, 0.0f);
                    rlTexCoord2f(0.0f, 0.0f); rlVertex3f(x+1, 0, y);  // Bottom Left Of The Texture and Quad
                    rlTexCoord2f(0.0f, 1.0f); rlVertex3f(x+1, 1, y);  // Top Left Of The Texture and Quad
                    rlTexCoord2f(1.0f, 1.0f); rlVertex3f(x+1, 1, y+1);  // Top Right Of The Texture and Quad
                    rlTexCoord2f(1.0f, 0.0f); rlVertex3f(x+1, 0, y+1);  // Bottom Right Of The Texture and Quad
                }
                if (world_get_block_at(wrld, x, y-1) == AIR) {
                    rlNormal3f(1.0f, 0.0f, -1.0f);
                    rlTexCoord2f(1.0f, 0.0f); rlVertex3f(x, 0, y);  // Bottom Right Of The Texture and Quad
                    rlTexCoord2f(1.0f, 1.0f); rlVertex3f(x, 1, y);  // Top Right Of The Texture and Quad
                    rlTexCoord2f(0.0f, 1.0f); rlVertex3f(x + 1, 1, y);  // Top Left Of The Texture and Quad
                    rlTexCoord2f(0.0f, 0.0f); rlVertex3f(x + 1, 0, y);  // Bottom Left Of The Texture and Quad
                }
                if (world_get_block_at(wrld, x, y+1) == AIR) {
                    rlNormal3f(1.0f, 0.0f, 1.0f);
                    rlTexCoord2f(1.0f, 0.0f); rlVertex3f(x, 0, y+1);  // Bottom Right Of The Texture and Quad
                    rlTexCoord2f(0.0f, 0.0f); rlVertex3f(x + 1, 0, y+1);  // Bottom Left Of The Texture and Quad
                    rlTexCoord2f(0.0f, 1.0f); rlVertex3f(x + 1, 1, y+1);  // Top Left Of The Texture and Quad
                    rlTexCoord2f(1.0f, 1.0f); rlVertex3f(x, 1, y+1);  // Top Right Of The Texture and Quad
                }
            }
        }
    }
    rlEnd();
    EndMode3D();
}

void render_hud() {
    DrawFPS(5, 5);
}

void render_cleanup() {
    CloseWindow();
}

float render_get_frametime() {
    return GetFrameTime();
}


void render_begin(uint32_t clearColor) {
    ClearBackground(GetColor(clearColor));
    BeginDrawing();
}

void render_end_frame() {
    EndDrawing();
}

block_t world_get_block_at(const world_t* wrld, const int x, const int y) {
    if (x < 0 || y < 0) return UNKNOWN;
    if (x >= wrld->world_width || y >= wrld->world_height) return UNKNOWN;
    return wrld->walls[x*wrld->world_height+y];
}

//
// Created by bendi on 2026. 11. 05..
//
#include <raylib.h>
#include <rlgl.h>
#include <raymath.h>

#include "render.h"

static Camera3D playerCam = {0};
static Texture testTexture;

//Block atlas is 4x2
#define BLOCK_UV_SIZE_X (0.25f)
#define BLOCK_UV_SIZE_Y (0.5f)

err_t init_renderer() {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(640, 480, "BLP hf");
    playerCam.projection = CAMERA_PERSPECTIVE;
    playerCam.fovy = 70;
    playerCam.position = (Vector3) {.x = 2, .y = 0.5f, .z = 2};
    playerCam.target = (Vector3) {.x = 3, .y = 0.5f, .z = 4};
    playerCam.up = (Vector3) {.x = 0, .y = 1, .z = 0};

    testTexture = LoadTexture("assets/block-atlas.png");

    return ERR_OK;
}

static Vector2 get_block_uv(const block_t b) {
    switch (b) {
        case REDBRICK:
            return (Vector2) {.x = 0*BLOCK_UV_SIZE_X, .y = 1*BLOCK_UV_SIZE_Y};
        case WOOD:
            return (Vector2) {.x = 3*BLOCK_UV_SIZE_X, .y = 1*BLOCK_UV_SIZE_Y};
        case PURPLE_STONE:
            return (Vector2) {.x = 2*BLOCK_UV_SIZE_X, .y = 1*BLOCK_UV_SIZE_Y};
        case MOSSY:
            return (Vector2) {.x = 1*BLOCK_UV_SIZE_X, .y = 1*BLOCK_UV_SIZE_Y};
        case GREY_STONE:
            return (Vector2) {.x = 3*BLOCK_UV_SIZE_X, .y = 0*BLOCK_UV_SIZE_Y};
        case EAGLE:
            return (Vector2) {.x = 2*BLOCK_UV_SIZE_X, .y = 0*BLOCK_UV_SIZE_Y};
        case COLOR_STONE:
            return (Vector2) {.x = 1*BLOCK_UV_SIZE_X, .y = 0*BLOCK_UV_SIZE_Y};
        case BLUE_STONE:
            return (Vector2) {.x = 0*BLOCK_UV_SIZE_X, .y = 0*BLOCK_UV_SIZE_Y};
        default:
            return (Vector2) {.x = 2*BLOCK_UV_SIZE_X, .y = 0};
    }
}

bool renderer_is_running() {
    return !WindowShouldClose();
}

void render_world(const world_t* wrld, float deltaPos, float rotation) {
    const Vector3 forward = Vector3RotateByAxisAngle((Vector3){.x = 1, .y = 0, .z = 0}, playerCam.up, rotation);
    playerCam.position = Vector3Add(playerCam.position, Vector3Scale(forward, deltaPos));
    playerCam.target = Vector3Add(playerCam.position,forward);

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
            const block_t b = world_get_block_at(wrld, x, y);

            if (b != AIR) {
                //ez itt egy kicsikét bonyollúlt lesz
                Vector2 uv = get_block_uv(b);
                if (world_get_block_at(wrld, x-1, y) == AIR) {
                    rlNormal3f(-1.0f, 0.0f, 0.0f);

                    rlTexCoord2f(uv.x, uv.y+BLOCK_UV_SIZE_Y);
                    rlVertex3f(x, 0, y);
                    rlTexCoord2f(uv.x+BLOCK_UV_SIZE_X, uv.y+BLOCK_UV_SIZE_Y);
                    rlVertex3f(x, 0, y+1);
                    rlTexCoord2f(uv.x+BLOCK_UV_SIZE_X, uv.y);
                    rlVertex3f(x, 1, y+1);
                    rlTexCoord2f(uv.x, uv.y);
                    rlVertex3f(x, 1, y);
                }
                if (world_get_block_at(wrld, x+1, y) == AIR) {
                    rlNormal3f(1.0f, 0.0f, 0.0f);

                    rlTexCoord2f(uv.x, uv.y+BLOCK_UV_SIZE_Y);
                    rlVertex3f(x+1, 0, y);
                    rlTexCoord2f(uv.x, uv.y);
                    rlVertex3f(x+1, 1, y);
                    rlTexCoord2f(uv.x+BLOCK_UV_SIZE_X, uv.y);
                    rlVertex3f(x+1, 1, y+1);
                    rlTexCoord2f(uv.x+BLOCK_UV_SIZE_X, uv.y+BLOCK_UV_SIZE_Y);
                    rlVertex3f(x+1, 0, y+1);
                }
                if (world_get_block_at(wrld, x, y-1) == AIR) {
                    rlNormal3f(1.0f, 0.0f, -1.0f);

                    rlTexCoord2f(uv.x+BLOCK_UV_SIZE_X, uv.y+BLOCK_UV_SIZE_Y);
                    rlVertex3f(x, 0, y);
                    rlTexCoord2f(uv.x+BLOCK_UV_SIZE_X, uv.y);
                    rlVertex3f(x, 1, y);
                    rlTexCoord2f(uv.x, uv.y);
                    rlVertex3f(x + 1, 1, y);
                    rlTexCoord2f(uv.x, uv.y+BLOCK_UV_SIZE_Y);
                    rlVertex3f(x + 1, 0, y);
                }
                if (world_get_block_at(wrld, x, y+1) == AIR) {
                    rlNormal3f(1.0f, 0.0f, 1.0f);

                    rlTexCoord2f(uv.x+BLOCK_UV_SIZE_X, uv.y+BLOCK_UV_SIZE_Y);
                    rlVertex3f(x, 0, y+1);
                    rlTexCoord2f(uv.x, uv.y+BLOCK_UV_SIZE_Y);
                    rlVertex3f(x + 1, 0, y+1);
                    rlTexCoord2f(uv.x, uv.y);
                    rlVertex3f(x + 1, 1, y+1);
                    rlTexCoord2f(uv.x+BLOCK_UV_SIZE_X, uv.y);
                    rlVertex3f(x, 1, y+1);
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

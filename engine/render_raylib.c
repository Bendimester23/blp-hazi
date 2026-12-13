//
// Created by bendi on 2026. 11. 05..
//
#include <raylib.h>
#include <rlgl.h>
#include <raymath.h>
#include <stdio.h>
#include <sys/syslog.h>

#include "input.h"
#include "render.h"
#include "../opts.h"
#include "../constants.h"
#include "../app.h"

static Camera3D playerCam = {0};
static Texture blockAtlasTexture, barrelTexture, drdoktorTexture;
static Texture pistolTexture[4];

extern config_t cfg;

//Block atlas is 4x2
#define BLOCK_UV_SIZE_X (0.25f)
#define BLOCK_UV_SIZE_Y (0.5f)

static int syslog_to_raylib_loglevel(int level);

err_t init_renderer() {
    SetTraceLogLevel(syslog_to_raylib_loglevel(cfg.loglevel));
    SetConfigFlags(FLAG_VSYNC_HINT);
    SetTargetFPS(cfg.max_fps);
    InitWindow(640, 480, "BLP hf");
    playerCam.projection = CAMERA_PERSPECTIVE;
    playerCam.fovy = 70;
    playerCam.position = (Vector3){.x = 2, .y = 0.5f, .z = 2};
    playerCam.target = (Vector3){.x = 3, .y = 0.5f, .z = 4};
    playerCam.up = (Vector3){.x = 0, .y = 1, .z = 0};

    blockAtlasTexture = LoadTexture("assets/block-atlas.png");
    barrelTexture = LoadTexture("assets/barrel.png");
    // elég random textúra, ezt találtam hirtelen
    drdoktorTexture = LoadTexture("assets/drdoktor.png");
    pistolTexture[0] = LoadTexture("assets/pistol/pistol0.png");
    pistolTexture[1] = LoadTexture("assets/pistol/pistol1.png");
    pistolTexture[2] = LoadTexture("assets/pistol/pistol2.png");
    pistolTexture[3] = LoadTexture("assets/pistol/pistol3.png");


    return ERR_OK;
}

static Vector2 get_block_uv(const block_t b) {
    switch (b) {
        case REDBRICK:
            return (Vector2){.x = 0 * BLOCK_UV_SIZE_X, .y = 1 * BLOCK_UV_SIZE_Y};
        case WOOD:
            return (Vector2){.x = 3 * BLOCK_UV_SIZE_X, .y = 1 * BLOCK_UV_SIZE_Y};
        case PURPLE_STONE:
            return (Vector2){.x = 2 * BLOCK_UV_SIZE_X, .y = 1 * BLOCK_UV_SIZE_Y};
        case MOSSY:
            return (Vector2){.x = 1 * BLOCK_UV_SIZE_X, .y = 1 * BLOCK_UV_SIZE_Y};
        case GREY_STONE:
            return (Vector2){.x = 3 * BLOCK_UV_SIZE_X, .y = 0 * BLOCK_UV_SIZE_Y};
        case EAGLE:
            return (Vector2){.x = 2 * BLOCK_UV_SIZE_X, .y = 0 * BLOCK_UV_SIZE_Y};
        case COLOR_STONE:
            return (Vector2){.x = 1 * BLOCK_UV_SIZE_X, .y = 0 * BLOCK_UV_SIZE_Y};
        case BLUE_STONE:
            return (Vector2){.x = 0 * BLOCK_UV_SIZE_X, .y = 0 * BLOCK_UV_SIZE_Y};
        default:
            return (Vector2){.x = 2 * BLOCK_UV_SIZE_X, .y = 0};
    }
}

bool renderer_is_running() {
    return !WindowShouldClose();
}

void render_world(const world_t *wrld, const player_t *plyr) {
    playerCam.position = (Vector3) {.x = plyr->pos.x, .y = 0.5f, .z = plyr->pos.y};
    playerCam.target = Vector3Add(playerCam.position, (Vector3) {.x = plyr->forward.x, .y = 0.0f, .z = plyr->forward.y});

    BeginMode3D(playerCam);
    //Draw floor
    rlBegin(RL_QUADS);
    rlColor4ub(130, 130, 130, 255);
    rlVertex3f(0, 0, 0);
    rlVertex3f(0, 0, wrld->world_height);
    rlVertex3f(wrld->world_width, 0, wrld->world_height);
    rlVertex3f(wrld->world_width, 0, 0);
    rlEnd();

    //Draw ceiling
    rlBegin(RL_QUADS);
    rlColor4ub(130, 130, 130, 255);
    rlVertex3f(0, 1, 0);
    rlVertex3f(wrld->world_width, 1, 0);
    rlVertex3f(wrld->world_width, 1, wrld->world_height);
    rlVertex3f(0, 1, wrld->world_height);
    rlEnd();

    rlBegin(RL_QUADS);
    rlSetTexture(blockAtlasTexture.id);
    rlColor4ub(255, 255, 255, 255);
    for (int x = 0; x < wrld->world_width; ++x) {
        for (int y = 0; y < wrld->world_height; ++y) {
            const block_t b = world_get_block_at(wrld, x, y);

            if (b != AIR) {
                //ez itt egy kicsikét bonyollúlt lesz
                const Vector2 uv = get_block_uv(b);
                if (world_get_block_at(wrld, x - 1, y) == AIR) {
                    rlNormal3f(-1.0f, 0.0f, 0.0f);

                    rlTexCoord2f(uv.x, uv.y + BLOCK_UV_SIZE_Y);
                    rlVertex3f(x, 0, y);
                    rlTexCoord2f(uv.x + BLOCK_UV_SIZE_X, uv.y + BLOCK_UV_SIZE_Y);
                    rlVertex3f(x, 0, y + 1);
                    rlTexCoord2f(uv.x + BLOCK_UV_SIZE_X, uv.y);
                    rlVertex3f(x, 1, y + 1);
                    rlTexCoord2f(uv.x, uv.y);
                    rlVertex3f(x, 1, y);
                }
                if (world_get_block_at(wrld, x + 1, y) == AIR) {
                    rlNormal3f(1.0f, 0.0f, 0.0f);

                    rlTexCoord2f(uv.x, uv.y + BLOCK_UV_SIZE_Y);
                    rlVertex3f(x + 1, 0, y);
                    rlTexCoord2f(uv.x, uv.y);
                    rlVertex3f(x + 1, 1, y);
                    rlTexCoord2f(uv.x + BLOCK_UV_SIZE_X, uv.y);
                    rlVertex3f(x + 1, 1, y + 1);
                    rlTexCoord2f(uv.x + BLOCK_UV_SIZE_X, uv.y + BLOCK_UV_SIZE_Y);
                    rlVertex3f(x + 1, 0, y + 1);
                }
                if (world_get_block_at(wrld, x, y - 1) == AIR) {
                    rlNormal3f(1.0f, 0.0f, -1.0f);

                    rlTexCoord2f(uv.x + BLOCK_UV_SIZE_X, uv.y + BLOCK_UV_SIZE_Y);
                    rlVertex3f(x, 0, y);
                    rlTexCoord2f(uv.x + BLOCK_UV_SIZE_X, uv.y);
                    rlVertex3f(x, 1, y);
                    rlTexCoord2f(uv.x, uv.y);
                    rlVertex3f(x + 1, 1, y);
                    rlTexCoord2f(uv.x, uv.y + BLOCK_UV_SIZE_Y);
                    rlVertex3f(x + 1, 0, y);
                }
                if (world_get_block_at(wrld, x, y + 1) == AIR) {
                    rlNormal3f(1.0f, 0.0f, 1.0f);

                    rlTexCoord2f(uv.x + BLOCK_UV_SIZE_X, uv.y + BLOCK_UV_SIZE_Y);
                    rlVertex3f(x, 0, y + 1);
                    rlTexCoord2f(uv.x, uv.y + BLOCK_UV_SIZE_Y);
                    rlVertex3f(x + 1, 0, y + 1);
                    rlTexCoord2f(uv.x, uv.y);
                    rlVertex3f(x + 1, 1, y + 1);
                    rlTexCoord2f(uv.x + BLOCK_UV_SIZE_X, uv.y);
                    rlVertex3f(x, 1, y + 1);
                }
            }
        }
    }
    rlEnd();

    DrawBillboard(playerCam, barrelTexture, (Vector3){.x = wrld->barrel_pos.x, .y = 0.5f, .z = wrld->barrel_pos.y},
                  1.0f, WHITE);
    for (size_t i = 0; i < wrld->enemy_count; i++) {
        if (!wrld->enemies[i].active) continue;
        // todo enemy texture
        DrawBillboard(
            playerCam,
            drdoktorTexture,
            (Vector3){.x = wrld->enemies[i].pos.x, .y = 0.5f, .z = wrld->enemies[i].pos.y},
            1.0f,
            WHITE
        );
    }
    EndMode3D();
}

void render_hud(const world_t *wrld, const player_t *plyr, const int fps) {
    DrawFPS(5, 5);
    static char buf[32];

    const Vector2 weapon_pos = {
        .x = 410,
        .y = 200
    };

    int frame = 0;
    if (plyr->shoot_cooldown > 0.0f) {
        const float progress = 1.0f - (plyr->shoot_cooldown / SHOOT_COOLDOWN);
        if (progress < 0.10f)
            frame = 1;
        else if (progress < 0.20f)
            frame = 2;
        else if (progress < 0.65f)
            frame = 3;
        else
            frame = 0;
    }

    DrawTextureEx(pistolTexture[frame], weapon_pos, 0.0f, 2.0f, WHITE);

    //Alsó csík
    DrawRectangle(0, GAME_HEIGHT - 50, GAME_WIDTH, 50, DARKBROWN);

    //HP csík és szöveg
    snprintf(buf, 31, "HP:   %d/100", plyr->health);
    DrawText(buf, 5, GAME_HEIGHT - 46, 20, WHITE);
    DrawRectangle(5, GAME_HEIGHT - 25, plyr->health << 1, 20, RED);
    DrawRectangleLines(3, GAME_HEIGHT - 27, 204, 24, BLACK);
    DrawRectangleLines(4, GAME_HEIGHT - 26, 202, 22, BLACK);

    //Ammo
    snprintf(buf, 31, "Ammo:   %d/40", plyr->ammo);
    DrawText(buf, GAME_WIDTH - 5 - MeasureText(buf, 20), GAME_HEIGHT - 46, 20, WHITE);
    DrawRectangle(GAME_WIDTH - 5 - plyr->ammo * 5, GAME_HEIGHT - 25, plyr->ammo * 5, 20, DARKGRAY);
    DrawRectangleLines(GAME_WIDTH - 206, GAME_HEIGHT - 26, 202, 22, BLACK);
    DrawRectangleLines(GAME_WIDTH - 207, GAME_HEIGHT - 27, 204, 24, BLACK);

    //Célkereszt
    DrawRectangle(GAME_WIDTH / 2 - 1, GAME_HEIGHT / 2 - 10, 2, 20, GREEN);
    DrawRectangle(GAME_WIDTH / 2 - 10, GAME_HEIGHT / 2 - 1, 20, 2, GREEN);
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

block_t world_get_block_at(const world_t *wrld, const int x, const int y) {
    if (x < 0 || y < 0) return UNKNOWN;
    if (x >= wrld->world_width || y >= wrld->world_height) return UNKNOWN;
    return wrld->walls[x * wrld->world_height + y];
}

static int syslog_to_raylib_loglevel(int level) {
    static const int map[] = {
        LOG_FATAL, // 0: LOG_EMERG
        LOG_FATAL, // 1: LOG_ALERT
        LOG_FATAL, // 2: LOG_CRIT
        LOG_ERROR, // 3: LOG_ERR
        LOG_WARNING, // 4: LOG_WARNING
        LOG_WARNING, // 5: LOG_NOTICE
        LOG_INFO, // 6: LOG_INFO
        LOG_DEBUG // 7: LOG_DEBUG
    };

    if (level < 0) return LOG_NONE;
    if (level > 7) return LOG_ALL;
    return map[level];
}

static Color unpack_rgb(uint32_t c) {
    return (Color){(c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF, 255};
}

int render_get_width(void) { return GetScreenWidth(); }
int render_get_height(void) { return GetScreenHeight(); }

int render_measure_text(const char *text, int font_size) {
    return MeasureText(text, font_size);
}

void render_draw_text(const char *text, int x, int y, int font_size, uint32_t color) {
    DrawText(text, x, y, font_size, unpack_rgb(color));
}

void set_max_fps(int fps) {
    SetTargetFPS(fps);
}

void game_over(bool win) {
    const char *text = win ? "You win" : "You lose";
    Color color = win ? GREEN : RED;
    int font_size = 48;

    int x = (GetScreenWidth() - MeasureText(text, font_size)) / 2;
    int y = (GetScreenHeight() - font_size) / 2;

    DrawText(text, x, y, font_size, color);
    render_end_frame();
    // todo az nem lesz túl jó, hogy nem lehet rendesen bezárni a programot xd
    while (!WindowShouldClose()) {
        ;
    }
}

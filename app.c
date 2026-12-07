//
// Created by bendi on 2026. 11. 05..
//
#include "app.h"

#include <errno.h>
#include <limits.h>
#include <raylib.h>
#define RAYMATH_IMPLEMENTATION
#include <raymath.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <sys/syslog.h>

#include "engine/render.h"
#include "engine/input.h"

static world_t CurrentWorld = {0};
static player_t CurrentPlayer = {0};

const static Vector3 up = {.x = 0, .y = 1, .z = 0};

typedef enum {
    PARAMS,
    WALLS,
    END
} level_parsing_step_t;

static void update_enemies(const float delta) {
    const Vector2 player_pos = {CurrentPlayer.pos.x, CurrentPlayer.pos.z};
    const float stop_dist = 0.8f;
    const float detect_dist = 10.0f;

    for (size_t i = 0; i < CurrentWorld.enemy_count; i++) {
        enemy_t* e = &CurrentWorld.enemies[i];
        if (!e->active) continue;
        Vector2 to_player = Vector2Subtract(player_pos, e->pos);
        float dist = Vector2Length(to_player);
        if (dist < detect_dist && dist > stop_dist) {
            Vector2 dir = Vector2Normalize(to_player);
            Vector2 step = Vector2Scale(dir, delta * e->speed);

            float next_x = e->pos.x + step.x;
            if (world_get_block_at(&CurrentWorld, (int)next_x, (int)e->pos.y) == AIR) {
                e->pos.x = next_x;
            }

            float next_y = e->pos.y + step.y;
            if (world_get_block_at(&CurrentWorld, (int)e->pos.x, (int)next_y) == AIR) {
                e->pos.y = next_y;
            }
        }
    }
}

// ezt a függvényt még lehetne pofozgatni
// na meg a hud valamiért nem frissül
static void update_damage (const float delta) {
    for (size_t i = 0; i < CurrentWorld.enemy_count; i++) {
        const Vector2 player_pos = {CurrentPlayer.pos.x, CurrentPlayer.pos.z};
        const float dist = Vector2Length(Vector2Subtract(player_pos, CurrentWorld.enemies[i].pos));
        if (dist < 1.0f && CurrentPlayer.health > 0) {
            CurrentPlayer.health -= (int)(delta * CurrentWorld.enemies[i].damage);
            if (CurrentPlayer.health < 0) {
                CurrentPlayer.health = 0;
            }
        }
    }
}

//Ezt nagyon ki kell majd takarítani
static void load_level() {
    FILE* f = fopen("./level.wrld", "r");
    if (f == nullptr) {
        perror("Opening level file");
        exit(EXIT_FAILURE); //TODO return error type to handle exit
    }

    char* buf = calloc(64, sizeof(char)); //ha heapen van a buffer akkor a getline meg tudja növelni ha kell
    size_t line_len = 0;

    level_parsing_step_t p_step = PARAMS;
    int linenum = 1;
    int x = 0;

    while (getline(&buf, &line_len, f) != -1) {
        buf[line_len - 1] = '\0'; // ha a sor túl hosszú és a getline foglal nagyobb buffert, akkor nincs még a
        // lezáró nullának is hely, viszont az utolsó karakter mindenképp a sorelválasztó ami
        // nekünk nem kell szóval felül lehet írni
        if (buf[0] == '%') continue; //kikommentezett sorok
        if (strncmp(buf, "--", 2) == 0) {
            //Change section
            if (strncmp(buf + 2, "params--", 8) == 0) {
                p_step = PARAMS;
            }
            else if (strncmp(buf + 2, "walls--", 7) == 0) {
                p_step = WALLS;
                if (CurrentWorld.world_height <= 0 || CurrentWorld.world_width <= 0) {
                    syslog(LOG_ERROR, "Level size must be set before walls section");
                    break;
                }
                CurrentWorld.walls = calloc(CurrentWorld.world_height * CurrentWorld.world_width, sizeof(block_t));
                //Legyen minden levegő alapból bár később úgyis felül lesz írva
                memset(CurrentWorld.walls, CurrentWorld.world_height * CurrentWorld.world_width, sizeof(block_t));
            }
            else if (strncmp(buf + 2, "end--", 5) == 0) {
                p_step = END;
                break;
            }
            else {
                syslog(LOG_WARNING, "Start of unknown section in line %d", linenum);
            }
            continue;
        }
        //Ez majd switch case lesz ha több szekció lesz
        if (p_step == PARAMS) {
            char pa_name[32];
            char pa_value[32];
            //Miért hiányzik az sscanf_s a LibC-ből? Miért csak az MSVCRT felhasználóknak jár?
            sscanf(buf, "%s = %s", pa_name, pa_value); //Ha a format stringben nincs benne a szóköz akkor
            // az egyenlőség jel utáni szóközt olvassa be egyedül
            //Ez itt nem lesz túl szép
            if (strncmp(pa_name, "name", 4) == 0) {
                //Kérlek ne adj meg sokmillió karakter hosszú nevet.
                CurrentWorld.level_name = malloc(strlen(pa_value) + 1);
                if (CurrentWorld.level_name != nullptr) {
                    strcpy(CurrentWorld.level_name, pa_value);
                }
            }
            else if (strncmp(pa_name, "w", 1) == 0) {
                //Én megmondtam
                long int value = strtol(pa_value, nullptr, 10);
                if (value == LONG_MIN || value == LONG_MAX) {
                    if (errno == EINVAL || errno == ERANGE) {
                        CurrentWorld.world_width = 0;
                        syslog(LOG_ERROR, "Invalid world width");
                    }
                }
                else CurrentWorld.world_width = value;
            }
            else if (strncmp(pa_name, "h", 1) == 0) {
                long int value = strtol(pa_value, nullptr, 10);
                if (value == LONG_MIN || value == LONG_MAX) {
                    if (errno == EINVAL || errno == ERANGE) {
                        CurrentWorld.world_height = 0;
                        syslog(LOG_ERROR, "Invalid world width");
                    }
                }
                else CurrentWorld.world_height = value;
            }
            else if (strncmp(pa_name, "px", 2) == 0) {
                float value = strtof(pa_value, nullptr);
                if (value == HUGE_VAL || value == HUGE_VALF || value == HUGE_VALL) {
                    if (errno == ERANGE) {
                        CurrentPlayer.pos.x = 0;
                        syslog(LOG_ERROR, "Invalid world width");
                    }
                }
                else CurrentPlayer.pos.x = value;
            }
            else if (strncmp(pa_name, "py", 2) == 0) {
                float value = strtof(pa_value, nullptr);
                if (value == HUGE_VAL || value == HUGE_VALF || value == HUGE_VALL) {
                    if (errno == ERANGE) {
                        CurrentPlayer.pos.z = 0;
                        syslog(LOG_ERROR, "Invalid world width");
                    }
                }
                else CurrentPlayer.pos.z = value;
            }
        }
        if (p_step == WALLS) {
            if (strlen(buf) < (CurrentWorld.world_width * 2 - 1)) {
                syslog(LOG_ERROR, "Line %d too short, please fix", linenum);
                break;
            }
            for (int y = 0; y < CurrentWorld.world_width; ++y) {
                if (buf[2 * y] < '0' || buf[2 * y] > '9') {
                    syslog(LOG_ERROR, "Unknown block at line %d:%d(must be 0..9)", linenum, 2 * y);
                    break;
                }
                //Itt szerintem össze-vissza vanak a koordináták, de működik
                CurrentWorld.walls[x * CurrentWorld.world_width + y] = buf[2 * y] - '0';
            }
            x++;
        }
        linenum++;
    }

    fclose(f);
}

err_t app_init() {
    CurrentWorld.walls = nullptr;
    // CurrentWorld.barrel_pos = (Vector2) {3.5f, 3.5f};

    CurrentWorld.enemies[0] = (enemy_t){
        .pos = {3.5f, 3.5f},
        .speed = 1.8f,
        .health = 100,
        .active = true,
        .damage = 5
    };
    CurrentWorld.enemy_count = 1;

    CurrentPlayer.pos = (Vector3){.x = 2, .y = 0.5f, .z = 8};
    CurrentPlayer.forward = (Vector3){.x = 1, .y = 0, .z = 0};
    CurrentPlayer.ammo = 10;
    CurrentPlayer.health = 100;
    load_level();
    return ERR_OK;
}

static float accu_delta = 0.0f;
static int frames = 0;

static void update_movement(const float delta) {
    if (input_is_down(INPUT_UP)) {
        const Vector3 newPos = Vector3Add(CurrentPlayer.pos, Vector3Scale(CurrentPlayer.forward, delta * 4));
        //Ez egy kicsit javít rajta gépen, de a másik fajta megjelenítessel a PI-on nincs rá szükség
        // const Vector3 checkPos = Vector3Add(pos, Vector3Scale(fwd, delta*4 + 0.2f));
        if (world_get_block_at(&CurrentWorld, (int)newPos.x, (int)CurrentPlayer.pos.z) == AIR) CurrentPlayer.pos.x =
            newPos.x;
        if (world_get_block_at(&CurrentWorld, (int)CurrentPlayer.pos.x, (int)newPos.z) == AIR) CurrentPlayer.pos.z =
            newPos.z;
    }
    if (input_is_down(INPUT_DOWN)) {
        const Vector3 newPos = Vector3Add(CurrentPlayer.pos, Vector3Scale(CurrentPlayer.forward, -delta * 4));
        // const Vector3 checkPos = Vector3Add(pos, Vector3Scale(fwd, -delta*4 - 0.2f));
        if (world_get_block_at(&CurrentWorld, (int)newPos.x, (int)CurrentPlayer.pos.z) == AIR) CurrentPlayer.pos.x =
            newPos.x;
        if (world_get_block_at(&CurrentWorld, (int)CurrentPlayer.pos.x, (int)newPos.z) == AIR) CurrentPlayer.pos.z =
            newPos.z;
    }
    if (input_is_down(INPUT_LEFT)) {
        CurrentPlayer.forward = Vector3RotateByAxisAngle(CurrentPlayer.forward, up, delta * 2.0f);
    }
    if (input_is_down(INPUT_RIGHT)) {
        CurrentPlayer.forward = Vector3RotateByAxisAngle(CurrentPlayer.forward, up, -delta * 2.0f);
    }
}

void app_update(const float delta) {
    static int fps = 0;
    accu_delta += delta;
    frames++;
    if (accu_delta > 1) {
        printf("FPS: %d\n", frames);
        fps = frames;
        accu_delta = 0;
        frames = 0;
    }

    update_movement(delta);
    update_enemies(delta);
    update_damage(delta);

    if (CheckCollisionPointCircle((Vector2){.x = CurrentPlayer.pos.x, .y = CurrentPlayer.pos.z},
                                  CurrentWorld.barrel_pos, 0.5f)) {
        CurrentWorld.barrel_pos = (Vector2){.x = -5000, .y = -5000}; //Eltűntetés
        CurrentPlayer.ammo += 10;
    }

    render_begin(0xffffffff);
    render_world(&CurrentWorld, &CurrentPlayer);
    render_hud(&CurrentWorld, &CurrentPlayer, 1 / delta);
    render_end_frame();
}

void app_cleanup() {
    if (CurrentWorld.walls != nullptr) free(CurrentWorld.walls);
}

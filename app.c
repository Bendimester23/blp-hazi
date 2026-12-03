//
// Created by bendi on 2026. 11. 05..
//
#include "app.h"

#include <errno.h>
#include <limits.h>
#include <raylib.h>
#include <raymath.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syslog.h>

#include "engine/render.h"
#include "engine/input.h"

static world_t CurrentWorld = {0};

//A pos az aktuális pozíció, a fwd meg az előre vektor
static Vector3 pos, fwd = {0};
const static Vector3 up = {.x = 0, .y = 1, .z = 0};

typedef enum {
    PARAMS,
    WALLS,
    END
} level_parsing_step_t;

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
        buf[line_len-1] = '\0'; // ha a sor túl hosszú és a getline foglal nagyobb buffert, akkor nincs még a
                                // lezáró nullának is hely, viszont az utolsó karakter mindenképp a sorelválasztó ami
                                // nekünk nem kell szóval felül lehet írni
        if (buf[0] == '%') continue; //kikommentezett sorok
        if (strncmp(buf, "--", 2) == 0) {
            //Change section
            if (strncmp(buf+2, "params--", 8) == 0) {
                p_step = PARAMS;
            } else if (strncmp(buf+2, "walls--", 7) == 0) {
                p_step = WALLS;
                if (CurrentWorld.world_height <= 0 || CurrentWorld.world_width <= 0) {
                    syslog(LOG_ERROR, "Level size must be set before walls section");
                    break;
                }
                CurrentWorld.walls = calloc(CurrentWorld.world_height*CurrentWorld.world_width, sizeof(block_t));
                //Legyen minden levegő alapból bár később úgyis felül lesz írva
                memset(CurrentWorld.walls, CurrentWorld.world_height*CurrentWorld.world_width, sizeof(block_t));
            } else if (strncmp(buf+2, "end--", 5) == 0) {
                p_step = END;
                break;
            } else {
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
                CurrentWorld.level_name = pa_value; // Lehet, nem előnyös stackre mutató pointert értékül adni
            } else if (strncmp(pa_name, "w", 1) == 0) {
                //Én megmondtam
                long int value = strtol(pa_value, nullptr, 10);
                if (value == LONG_MIN || value == LONG_MAX) {
                    if (errno == EINVAL || errno == ERANGE) {
                        CurrentWorld.world_width = 0;
                        syslog(LOG_ERROR, "Invalid world width");
                    }
                } else CurrentWorld.world_width = value;
            } else if (strncmp(pa_name, "h", 1) == 0) {
                long int value = strtol(pa_value, nullptr, 10);
                if (value == LONG_MIN || value == LONG_MAX) {
                    if (errno == EINVAL || errno == ERANGE) {
                        CurrentWorld.world_height = 0;
                        syslog(LOG_ERROR, "Invalid world width");
                    }
                } else CurrentWorld.world_height = value;
            } else if (strncmp(pa_name, "px", 1) == 0) {
                float value = strtof(pa_value, nullptr);
                if (value == HUGE_VAL || value == HUGE_VALF || value == HUGE_VALL) {
                    if (errno == ERANGE) {
                        pos.x = 0;
                        syslog(LOG_ERROR, "Invalid world width");
                    }
                } else pos.x = value;
            } else if (strncmp(pa_name, "py", 1) == 0) {
                float value = strtof(pa_value, nullptr);
                if (value == HUGE_VAL || value == HUGE_VALF || value == HUGE_VALL) {
                    if (errno == ERANGE) {
                        pos.z = 0;
                        syslog(LOG_ERROR, "Invalid world width");
                    }
                } else pos.z = value;
            }
        }
        if (p_step == WALLS) {
            if (strlen(buf) < (CurrentWorld.world_width*2-1)) {
                syslog(LOG_ERROR, "Line %d too short, please fix", linenum);
                break;
            }
            for (int y = 0; y < CurrentWorld.world_width; ++y) {
                if (buf[2*y] < '0' || buf[2*y] > '9') {
                    syslog(LOG_ERROR, "Unknown block at line %d:%d(must be 0..9)", linenum, 2*y);
                    break;
                }
                //Itt szerintem össze-vissza vanak a koordináták, de működik
                CurrentWorld.walls[x*CurrentWorld.world_width+y] = buf[2*y] - '0';
            }
            x++;
        }
        linenum++;
    }

    fclose(f);
}

err_t app_init() {
    CurrentWorld.walls = nullptr;
    pos = (Vector3) {.x = 2, .y = 0.5f, .z = 2};
    fwd = (Vector3) {.x = 1, .y = 0, .z = 0};
    load_level();
    return ERR_OK;
}

void app_update(const float delta) {
    // ezt majd valami szimpla keymap mask valtozoval jobb lenne, foleg ha parhuzamosan fut
    static input_t input[INPUT_MAX_KEYS] = {INPUT_NONE};
    err_t err = input_get(input);
    CHECK_ERROR_FATAL(err, "Failed to get input");

    for (size_t i = 0; i < INPUT_MAX_KEYS; i++) {
        switch (input[i]) {
            case INPUT_UP: {
                const Vector3 newPos = Vector3Add(pos, Vector3Scale(fwd, delta*4));
                const Vector3 checkPos = Vector3Add(pos, Vector3Scale(fwd, delta*4 + 0.2f));
                if (world_get_block_at(&CurrentWorld, (int)checkPos.x, (int)pos.z) == AIR) pos.x = newPos.x;
                if (world_get_block_at(&CurrentWorld, (int)pos.x, (int)checkPos.z) == AIR) pos.z = newPos.z;
                break;
            } case INPUT_LEFT: {
                fwd = Vector3RotateByAxisAngle(fwd, up, delta*2.0f);
                break;
            } case INPUT_DOWN: {
                const Vector3 newPos = Vector3Add(pos, Vector3Scale(fwd, -delta*4));
                const Vector3 checkPos = Vector3Add(pos, Vector3Scale(fwd, -delta*4 - 0.2f));
                if (world_get_block_at(&CurrentWorld, (int)checkPos.x, (int)pos.z) == AIR) pos.x = newPos.x;
                if (world_get_block_at(&CurrentWorld, (int)pos.x, (int)checkPos.z) == AIR) pos.z = newPos.z;
                break;
            } case INPUT_RIGHT: {
                fwd = Vector3RotateByAxisAngle(fwd, up, -delta*2.0f);
                break;
            }
            default:
        }
    }

   /* if (IsKeyDown(KEY_A)) {

    }
    if (IsKeyDown(KEY_D)) {

    }

    if (IsKeyDown(KEY_W)) {

    }
    if (IsKeyDown(KEY_S)) {

    }*/

    render_begin(0xffffffff);
    render_world(&CurrentWorld, pos, fwd);
    render_hud();
    render_end_frame();
}

void app_cleanup() {
    if (CurrentWorld.walls != nullptr) free(CurrentWorld.walls);
}

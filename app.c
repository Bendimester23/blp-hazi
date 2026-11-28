//
// Created by bendi on 2026. 11. 05..
//
#include "app.h"

#include <errno.h>
#include <limits.h>
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syslog.h>

#include "engine/render.h"

static world_t CurrentWorld = {0};

static float rot = 0.0f;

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
                CurrentWorld.level_name = pa_value;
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
    load_level();
    return ERR_OK;
}

void app_update(float delta) {
    if (IsKeyDown(KEY_A)) rot += delta*2;
    else if (IsKeyDown(KEY_D)) rot -= delta*2;
    render_begin(0xffffffff);
    render_world(&CurrentWorld, IsKeyDown(KEY_W) ? delta*4 : (IsKeyDown(KEY_S) ? -delta*4 : 0.0f),rot);
    render_hud();
    render_end_frame();
}

void app_cleanup() {
    if (CurrentWorld.walls != nullptr) free(CurrentWorld.walls);
}

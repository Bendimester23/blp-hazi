//
// Created by bendi on 2026. 11. 05..
//
#include "render.h"
#include <fcntl.h>
#include <unistd.h>
#include <raymath.h>

static int fbfd;

err_t init_renderer() {
    fbfd = open("/dev/fb0", O_RDWR);
    if (fbfd < 0) {
        //TODO ide jobb név kell az errornak
        return ERR_OTHER;
    }
    return ERR_OK;
}

bool renderer_is_running() {
    return true;
}

//Az lesz az igazán izgalmas hogy ide teljesen másik algoritmus kell a megjelenítéshez
void render_world(const world_t* wrld, Vector3 player_pos, Vector3 player_forward) {

}

void render_hud() {

}

void render_cleanup() {
    if (fbfd > 0) close(fbfd);
}

float render_get_frametime() {
    return 1.0f;
}

void render_begin(uint32_t clearColor) {

}

void render_end_frame() {

}


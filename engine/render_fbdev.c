//
// Created by bendi on 2026. 11. 05..
//
#include "render.h"
#include <fcntl.h>
#include <unistd.h>

static int fbfd;

err_t init_renderer() {
    fbfd = open("/dev/fb0", O_RDWR);
    return ERR_OK;
}

bool renderer_is_running() {
    return true;
}


void render_world(const world_t* wrld) {

}

void render_hud() {

}

void render_cleanup() {
    close(fbfd);
}

float render_get_frametime() {
    return 1.0f;
}

void render_begin(uint32_t clearColor) {

}

void render_end_frame() {

}


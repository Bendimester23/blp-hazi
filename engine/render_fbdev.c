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


void render_world() {

}

void render_hud() {

}

void render_cleanup() {
    close(fbfd);
}


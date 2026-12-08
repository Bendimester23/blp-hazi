//
// Created by bendi on 2026. 11. 05..
//
#include "render.h"
#include <fcntl.h>
#include <unistd.h>
#include <raymath.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include "../opts.h"

#include "../constants.h"
#define STB_IMAGE_IMPLEMENTATION
#include "../thirdparty/stb_image.h"

static int fbfd;

extern config_t cfg;

block_t world_get_block_at(const world_t* wrld, const int x, const int y) {
    if (x < 0 || y < 0) return UNKNOWN;
    if (x >= wrld->world_width || y >= wrld->world_height) return UNKNOWN;
    return wrld->walls[x*wrld->world_height+y];
}

static struct timespec tv_old = {0};

static char* fb_data = nullptr;
static int fb_data_size;
static int fb_pixel_count;

static char* draw_data = nullptr;

static uint32_t* block_textures[8];

static char* block_texture_paths[8] = {
    "./assets/redbrick.png",
    "./assets/wood.png",
    "./assets/purplestone.png",
    "./assets/mossy.png",
    "./assets/greystone.png",
    "./assets/eagle.png",
    "./assets/colorstone.png",
    "./assets/bluestone.png",
};

static err_t load_textures() {
    for (int i = 0; i < 8; ++i) {
        int x, y, ch;
        uint8_t* img = stbi_load(block_texture_paths[i], &x, &y, &ch, 3);
        if (img == nullptr) return ERR_OTHER;
        printf("Loaded image: w: %d h: %d ch: %d\n", x, y, ch);

        block_textures[i] = malloc(x*y*sizeof(uint32_t));
        if (block_textures[i] == nullptr) goto cleanup;

        for (int j = 0; j < x*y; ++j) {
            block_textures[i][j] = (img[j*ch+1] << 8) | (img[j*ch+0] << 16) | (img[j*ch+2] << 0);
        }
        cleanup:
        stbi_image_free(img);
    }

    return ERR_OK;
}

err_t init_renderer() {
    fbfd = open("/dev/fb0", O_RDWR);
    if (fbfd < 0) {
        //TODO ide jobb név kell az errornak
        return ERR_OTHER;
    }

    struct fb_var_screeninfo vinfo;
    if (ioctl (fbfd, FBIOGET_VSCREENINFO, &vinfo) == -1) {
        //TODO jobb error név
        return ERR_OTHER;
    }

    const int fb_width = vinfo.xres;
    const int fb_height = vinfo.yres;
    const int fb_bpp = vinfo.bits_per_pixel;
    const int fb_bytes = fb_bpp / 8;

    printf("Framebuffer: w: %d h: %d bpp: %d bytes: %d\n", fb_width, fb_height, fb_bpp, fb_bytes);

    fb_data_size = fb_width * fb_height * fb_bytes;

    draw_data = malloc(fb_data_size);
    if (draw_data == nullptr) {
        close(fbfd);
        return ERR_OTHER;
    }

    fb_pixel_count = fb_width * fb_height;

    fb_data = mmap (nullptr, fb_data_size,
            PROT_READ | PROT_WRITE, MAP_SHARED, fbfd, 0);
    if (fb_data == nullptr) {
        free(draw_data);
        close(fbfd);
        return ERR_OTHER;
    }
    err_t err = load_textures();
    if (err != ERR_OK) {
        return err;
    }
    clock_gettime(CLOCK_MONOTONIC, &tv_old);
    return ERR_OK;
}

bool renderer_is_running() {
    return true;
}

static float frame_time = 0.0f;

//Az lesz az igazán izgalmas hogy ide teljesen másik algoritmus kell a megjelenítéshez
void render_world(const world_t* wrld, const player_t* plyr) {
    const auto player_pos = (Vector2) {.x = plyr->pos.x, .y = plyr->pos.z};
    const auto player_forward = (Vector2) {.x = plyr->forward.x, .y = plyr->forward.z};

    for (int i = 0; i < (fb_pixel_count >> 1); ++i) {
        ((uint32_t*)draw_data)[i] = 0x82828282;
    }
    for (int i = (fb_pixel_count >> 1); i < fb_pixel_count; ++i) {
        ((uint32_t*)draw_data)[i] = 0x50505050;
    }

    for (int x = 0; x < GAME_WIDTH; x++) {
        //calculate ray position and direction
        const double cameraX = 2 * x / (double) GAME_HEIGHT - 1; //x-coordinate in camera space
        const double rayDirX = player_forward.x + (-(player_forward.y)) * cameraX;
        const double rayDirY = player_forward.y + player_forward.x * cameraX;
        //which box of the map we're in
        int mapX = (int) player_pos.x;
        int mapY = (int) player_pos.y;

        //length of ray from current position to next x or y-side
        double sideDistX;
        double sideDistY;

        const double deltaDistX = rayDirX == 0 ? 1e30 : fabs(1 / rayDirX);
        const double deltaDistY = rayDirY == 0 ? 1e30 : fabs(1 / rayDirY);

        double perpWallDist;

        //what direction to step in x or y-direction (either +1 or -1)
        int stepX;
        int stepY;

        int hit = 0; //was there a wall hit?
        int side = 0; //was a NS or a EW wall hit?
        //calculate step and initial sideDist
        if (rayDirX < 0) {
            stepX = -1;
            sideDistX = (player_pos.x - mapX) * deltaDistX;
        } else {
            stepX = 1;
            sideDistX = (mapX + 1.0 - player_pos.x) * deltaDistX;
        }
        if (rayDirY < 0) {
            stepY = -1;
            sideDistY = (player_pos.y - mapY) * deltaDistY;
        } else {
            stepY = 1;
            sideDistY = (mapY + 1.0 - player_pos.y) * deltaDistY;
        }
        //perform DDA
        while (hit == 0) {
            //jump to next map square, either in x-direction, or in y-direction
            if (sideDistX < sideDistY) {
                sideDistX += deltaDistX;
                mapX += stepX;
                side = 0;
            } else {
                sideDistY += deltaDistY;
                mapY += stepY;
                side = 1;
            }
            //Check if ray has hit a wall
            if (world_get_block_at(wrld, mapX, mapY) != AIR) hit = 1;
        }

        if (side == 0) perpWallDist = sideDistX - deltaDistX;
        else perpWallDist = sideDistY - deltaDistY;

        //Calculate height of line to draw on screen
        const int lineHeight = (int) (GAME_HEIGHT / perpWallDist);

        //calculate lowest and highest pixel to fill in current stripe
        int drawStart = -lineHeight / 2 + GAME_HEIGHT / 2;
        if (drawStart < 0) drawStart = 0;
        int drawEnd = lineHeight / 2 + GAME_HEIGHT / 2;
        if (drawEnd >= GAME_HEIGHT) drawEnd = GAME_HEIGHT - 1;

        const int texNum = world_get_block_at(wrld, mapX, mapY) - 1; //1 subtracted from it so that texture 0 can be used!

        //calculate value of wallX
        double wallX; //where exactly the wall was hit
        if (side == 0) wallX = player_pos.y + perpWallDist * rayDirY;
        else wallX = player_pos.x + perpWallDist * rayDirX;
        wallX -= floor(wallX);

        //x coordinate on the texture
        int texX = (int) (wallX * (double) 64);
        if (side == 0 && rayDirX > 0) texX = 64 - texX - 1;
        if (side == 1 && rayDirY < 0) texX = 64 - texX - 1;

        const double step = 1.0 * 64 / lineHeight;
        // Starting texture coordinate
        double texPos = (drawStart - GAME_HEIGHT / 2 + lineHeight / 2) * step;

        for (int i = drawStart; i < drawEnd; ++i) {
            const int texY = ((int) texPos) & (64 - 1);
            texPos += step;
            uint32_t color = block_textures[texNum][64 * texY + texX];
            if (side == 1) {

                color = (color >> 1) & 0x7f7f7f7f;
                color |= 0xff << 24;
            }
            ((uint32_t*)draw_data)[i*640+x] = color;
        }
    }
}

void render_hud(const world_t* wrld, const player_t* plyr, const int fps) {

}

void render_cleanup() {
    if (fb_data != nullptr) munmap(fb_data, fb_data_size);
    if (draw_data != nullptr) free(draw_data);
    if (fbfd > 0) close(fbfd);
}

float render_get_frametime() {
    return frame_time;
}

void render_begin(uint32_t clearColor) {
    clock_gettime(CLOCK_MONOTONIC, &tv_old);

    /*for (int i = 0; i < fb_pixel_count; ++i) {
        ((uint32_t*)draw_data)[i] = clearColor;
    }*/
}

void render_end_frame() {
    //Előző kép idejének számolása
    memcpy(fb_data, draw_data, fb_data_size);
    struct timespec tv = {0};
    clock_gettime(CLOCK_MONOTONIC, &tv);
    frame_time = (float)(tv.tv_sec-tv_old.tv_sec) + ((float)tv.tv_nsec-(float)tv_old.tv_nsec)/(float)10e8;
    float target_frame_time = 1.0f / (float)cfg.max_fps;
    if (target_frame_time - frame_time > 0.001f) {
        usleep((int)((target_frame_time - frame_time) * 1000000.0f));
        clock_gettime(CLOCK_MONOTONIC, &tv);
        //Új frame time
        frame_time = (float)(tv.tv_sec-tv_old.tv_sec) + ((float)tv.tv_nsec-(float)tv_old.tv_nsec)/(float)10e8;
    }
}


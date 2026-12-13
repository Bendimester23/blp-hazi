//
// Created by bendi on 2026. 11. 05..
//
#include <raymath.h>
#include "render.h"
#include <fcntl.h>
#include <unistd.h>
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
#include <sys/syslog.h>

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
static uint32_t fb_data_size;
static uint32_t fb_pixel_count;

// Kell a menu.c-be
// ReSharper disable once CppUseInternalLinkage
uint32_t* draw_data = nullptr;

static uint32_t* block_textures[8];
static uint32_t* pistol_frames[4];
static uint32_t* barrel_texture;
static uint32_t* enemy_texture;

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
        if (img == nullptr) return ERR_IMG_LOAD_FAIL;
        syslog(LOG_DEBUG, "Loaded image: w: %d h: %d ch: %d\n", x, y, ch);

        block_textures[i] = malloc(x*y*sizeof(uint32_t));
        if (block_textures[i] != nullptr) {
            for (int j = 0; j < x*y; ++j) {
                block_textures[i][j] = (img[j*ch+1] << 8) | (img[j*ch+0] << 16) | (img[j*ch+2] << 0);
            }
        }

        stbi_image_free(img);
    }

    for (int i = 0; i < 4; ++i) {
        char path[32];
        snprintf(path, 31, "./assets/pistol/pistol%d.png", i);
        int x, y, ch;
        uint8_t* img = stbi_load(path, &x, &y, &ch, 4);
        if (img == nullptr) return ERR_IMG_LOAD_FAIL;
        syslog(LOG_DEBUG, "Loaded image: w: %d h: %d ch: %d\n", x, y, ch);
        pistol_frames[i] = malloc(x*y*sizeof(uint32_t));
        if (pistol_frames[i] != nullptr) {
            for (int j = 0; j < x*y; ++j) {
                pistol_frames[i][j] = (img[j*ch+3] << 24) | (img[j*ch+1] << 8) | (img[j*ch+0] << 16) | (img[j*ch+2] << 0);
            }
        }
        stbi_image_free(img);
    }

    {
        int x, y, ch;
        uint8_t* img = stbi_load("./assets/barrel.png", &x, &y, &ch, 4);
        if (img == nullptr) return ERR_IMG_LOAD_FAIL;
        syslog(LOG_DEBUG, "Loaded image: w: %d h: %d ch: %d\n", x, y, ch);
        barrel_texture = malloc(x*y*sizeof(uint32_t));
        if (barrel_texture != nullptr) {
            for (int j = 0; j < x*y; ++j) {
                barrel_texture[j] = (img[j*ch+3] << 24) | (img[j*ch+1] << 8) | (img[j*ch+0] << 16) | (img[j*ch+2] << 0);
            }
        }
        stbi_image_free(img);
    }

    {
        int x, y, ch;
        uint8_t* img = stbi_load("./assets/drdoktor.png", &x, &y, &ch, 4);
        if (img == nullptr) return ERR_IMG_LOAD_FAIL;
        syslog(LOG_DEBUG, "Loaded image: w: %d h: %d ch: %d\n", x, y, ch);
        enemy_texture = malloc(x*y*sizeof(uint32_t));
        if (enemy_texture != nullptr) {
            for (int j = 0; j < x*y; ++j) {
                enemy_texture[j] = (img[j*ch+3] << 24) | (img[j*ch+1] << 8) | (img[j*ch+0] << 16) | (img[j*ch+2] << 0);
            }
        }
        stbi_image_free(img);
    }

    return ERR_OK;
}

err_t init_renderer() {
    fbfd = open("/dev/fb0", O_RDWR);
    if (fbfd < 0) {
        return ERR_FB_OPEN_FAIL;
    }

    struct fb_var_screeninfo vinfo;
    if (ioctl (fbfd, FBIOGET_VSCREENINFO, &vinfo) == -1) {
        return ERR_FB_IOCTL_FAIL;
    }

    const uint32_t fb_width = vinfo.xres;
    const uint32_t fb_height = vinfo.yres;
    const uint32_t fb_bpp = vinfo.bits_per_pixel;
    const uint32_t fb_bytes = fb_bpp / 8;

    printf("Framebuffer: w: %d h: %d bpp: %d bytes: %d\n", fb_width, fb_height, fb_bpp, fb_bytes);

    fb_data_size = fb_width * fb_height * fb_bytes;

    draw_data = malloc(fb_data_size);
    if (draw_data == nullptr) {
        close(fbfd);
        return ERR_MALLOC_FAIL;
    }

    fb_pixel_count = fb_width * fb_height;

    fb_data = mmap (nullptr, fb_data_size,
            PROT_READ | PROT_WRITE, MAP_SHARED, fbfd, 0);
    if (fb_data == nullptr) {
        free(draw_data);
        close(fbfd);
        return ERR_MMAP_FAIL;
    }

    const err_t err = load_textures();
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

static float z_buffer[GAME_WIDTH] = {0};

typedef struct {
    Vector2  pos;
    Vector2  rel_pos;
    float    dist_sq;
    uint32_t *tex;
    int      tex_w, tex_h;
    float    angular_div;
} sprite_t;

static int sprite_cmp(const void *a, const void *b) {
    const float da = ((const sprite_t *)a)->dist_sq;
    const float db = ((const sprite_t *)b)->dist_sq;
    return (da < db) - (da > db);
}

//Az lesz az igazán izgalmas hogy ide teljesen másik algoritmus kell a megjelenítéshez
void render_world(const world_t* wrld, const player_t* plyr) {
    const Vector2 plane = {.x = -plyr->forward.y, .y = plyr->forward.x};

    for (int i = 0; i < (fb_pixel_count >> 1); ++i) {
        draw_data[i] = 0x82828282;
    }
    for (uint32_t i = (fb_pixel_count >> 1); i < fb_pixel_count; ++i) {
        draw_data[i] = 0x50505050;
    }

    // A falakat és ellenségeket kirajzoló algoritmus innen van lopva: https://lodev.org/cgtutor/raycasting.html
    for (int x = 0; x < GAME_WIDTH; x++) {
        //calculate ray position and direction
        const double cameraX = 2 * x / (double) GAME_WIDTH - 1; //x-coordinate in camera space
        const double rayDirX = plyr->forward.x + plane.x * cameraX;
        const double rayDirY = plyr->forward.y + plane.y * cameraX;
        //which box of the map we're in
        int mapX = (int) plyr->pos.x;
        int mapY = (int) plyr->pos.y;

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
            sideDistX = (plyr->pos.x - (float)mapX) * deltaDistX;
        } else {
            stepX = 1;
            sideDistX = (mapX + 1.0 - plyr->pos.x) * deltaDistX;
        }
        if (rayDirY < 0) {
            stepY = -1;
            sideDistY = (plyr->pos.y - (float)mapY) * deltaDistY;
        } else {
            stepY = 1;
            sideDistY = (mapY + 1.0 - plyr->pos.y) * deltaDistY;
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

        z_buffer[x] = (float)perpWallDist;

        {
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
            if (side == 0) wallX = plyr->pos.y + perpWallDist * rayDirY;
            else wallX = plyr->pos.x + perpWallDist * rayDirX;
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
                draw_data[i*640+x] = color;
            }
        }
    }

    sprite_t sprites[64];
    int n = 0;

    for (int e = 0; e < wrld->enemy_count; e++) {
        if (!wrld->enemies[e].active) continue;
        const Vector2 rel = Vector2Subtract(wrld->enemies[e].pos, plyr->pos);
        sprites[n++] = (sprite_t){
            .pos = wrld->enemies[e].pos,
            .rel_pos = rel,
            .dist_sq = rel.x*rel.x + rel.y*rel.y,
            .tex = enemy_texture, .tex_w = 52, .tex_h = 91,
            .angular_div = 2.0f,
        };
    }
    if (wrld->barrel_pos.x > 0) {
        const Vector2 rel = Vector2Subtract(wrld->barrel_pos, plyr->pos);
        sprites[n++] = (sprite_t){
            .pos = wrld->barrel_pos,
            .rel_pos = rel,
            .dist_sq = rel.x*rel.x + rel.y*rel.y,
            .tex = barrel_texture, .tex_w = 64, .tex_h = 64,
            .angular_div = 2.5f,
        };
    }

    qsort(sprites, n, sizeof(sprite_t), sprite_cmp);


    for (int i = 0; i < n; ++i) {
        const float tx = sprites[i].rel_pos.x*plane.x + sprites[i].rel_pos.y*plane.y;
        const float ty = sprites[i].rel_pos.x*plyr->forward.x + sprites[i].rel_pos.y*plyr->forward.y;
        if (ty < 0.1f) continue;
        const float inv_ty = 1.0f / ty;

        int screen_x = (int)((GAME_WIDTH * 0.5f) * (1.0f + tx * inv_ty));

        int sprite_h = (int)fabsf(GAME_HEIGHT * inv_ty);
        int sprite_w = (int)((float)sprite_h * (float)sprites[i].tex_w / (float)sprites[i].tex_h);

        int x0 = screen_x - sprite_w / 2;
        int x1 = x0 + sprite_w;
        int y0 = GAME_HEIGHT / 2 - sprite_h / 2;
        int y1 = y0 + sprite_h;
        if (x0 < 0) x0 = 0;
        if (x1 > GAME_WIDTH)  x1 = GAME_WIDTH;
        if (y0 < 0) y0 = 0;
        if (y1 > GAME_HEIGHT) y1 = GAME_HEIGHT;

        for (int x = x0; x < x1; x++) {
            if (ty >= z_buffer[x]) continue;   // wall in front

            int texX = (x - (screen_x - sprite_w / 2)) * sprites[i].tex_w / sprite_w;
            if (texX < 0) texX = 0;
            if (texX >= sprites[i].tex_w) texX = sprites[i].tex_w - 1;

            for (int y = y0; y < y1; y++) {
                int texY = (y - (GAME_HEIGHT / 2 - sprite_h / 2))
                         * sprites[i].tex_h / sprite_h;
                if (texY < 0) texY = 0;
                if (texY >= sprites[i].tex_h) texY = sprites[i].tex_h - 1;

                uint32_t c = sprites[i].tex[texY * sprites[i].tex_w + texX];
                if (c & 0xff000000)
                    draw_data[y * GAME_WIDTH + x] = c;
            }
        }
    }
}

static void DrawRectangle(const int x, const int y, const int width, const int height, const uint32_t color) {
    for (int i = x; i < x+width; ++i) {
        for (int j = y; j < y+height; ++j) {
            draw_data[i+j*GAME_WIDTH] = color;
        }
    }
}

static void DrawRectangleLines(const int x, const int y, const int width, const int height, const uint32_t color) {
    for (int i = 0; i < width; ++i) {
        draw_data[(x+i)+(y)*GAME_WIDTH] = color;
        draw_data[(x+i)+(height+y)*GAME_WIDTH] = color;
    }
    for (int j = 0; j < height; ++j) {
        draw_data[(x+0)+(j+y)*GAME_WIDTH] = color;
        draw_data[(x+width)+(j+y)*GAME_WIDTH] = color;
    }
}

void render_hud(const world_t* wrld, const player_t* plyr, const int fps) {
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

    for (int x = 0; x < 256; ++x) {
        for (int y = 0; y < 256; ++y) {
            const uint32_t source_pixel = pistol_frames[frame][(y >> 1)*128+(x >> 1)]; // 2x-es skálázás
            if (source_pixel) {
                draw_data[(y+200)*GAME_WIDTH + x + 398] = source_pixel;
            }
        }
    }

    //Alsó csík
    DrawRectangle(0, GAME_HEIGHT - 50, GAME_WIDTH, 50, 0xff4c3f2f);

    //HP csík és szöveg
    // snprintf(buf, 31, "HP:   %d/100", plyr->health);
    // DrawText(buf, 5, GAME_HEIGHT - 46, 20, WHITE);
    DrawRectangle(5, GAME_HEIGHT - 25, plyr->health << 1, 20, 0xffe62937);
    DrawRectangleLines(3, GAME_HEIGHT - 27, 204, 24, 0x00000000);
    DrawRectangleLines(4, GAME_HEIGHT - 26, 202, 22, 0x00000000);

    //Ammo
    // snprintf(buf, 31, "Ammo:   %d/40", plyr->ammo);
    // DrawText(buf, GAME_WIDTH - 5 - MeasureText(buf, 20), GAME_HEIGHT - 46, 20, WHITE);
    DrawRectangle(GAME_WIDTH - 5 - plyr->ammo * 5, GAME_HEIGHT - 25, plyr->ammo * 5, 20, 0x50505050);
    DrawRectangleLines(GAME_WIDTH - 206, GAME_HEIGHT - 26, 202, 22, 0x00000000);
    DrawRectangleLines(GAME_WIDTH - 207, GAME_HEIGHT - 27, 204, 24, 0x00000000);

    //Célkereszt
    DrawRectangle(GAME_WIDTH / 2 - 1, GAME_HEIGHT / 2 - 10, 2, 20, 0xff00e430);
    DrawRectangle(GAME_WIDTH / 2 - 10, GAME_HEIGHT / 2 - 1, 20, 2, 0xff00e430);
}

void render_cleanup() {
    memset(fb_data, 0, fb_data_size);
    if (fb_data != nullptr) munmap(fb_data, fb_data_size);
    if (draw_data != nullptr) free(draw_data);
    if (fbfd > 0) close(fbfd);
}

float render_get_frametime() {
    return frame_time;
}

void render_begin(uint32_t clearColor) {
    clock_gettime(CLOCK_MONOTONIC, &tv_old);

    // Pazarlás mert sosem látszik ez a háttér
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
    if (cfg.max_fps <= 0) return;
    const float target_frame_time = 1.0f / (float)cfg.max_fps;
    if (target_frame_time - frame_time > 0.001f) {
        usleep((int)((target_frame_time - frame_time) * 1000000.0f));
        clock_gettime(CLOCK_MONOTONIC, &tv);
        //Új frame time
        frame_time = (float)(tv.tv_sec-tv_old.tv_sec) + ((float)tv.tv_nsec-(float)tv_old.tv_nsec)/(float)10e8;
    }
}

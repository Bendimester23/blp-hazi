#include "menu.h"
#include <stddef.h>
#include <string.h>

#include "constants.h"
#include "engine/input.h"
#include "engine/render.h"
#include "opts.h"

#include "thirdparty/stb_image.h"

#define NUM_ITEMS 2

extern config_t cfg;

static char* items[] = {
    "Play",
    "Exit"
};
static size_t selected = 0;

#ifdef PLATFORM_PC
#include <raylib.h>
#include <sys/syslog.h>

//Forrás: https://www.reddit.com/r/raylib/comments/12b1pgk/draw_outlined_text/
static void DrawOutlinedText(const char *text, const int posX, const int posY, const int fontSize, const Color color, const int outlineSize, const Color outlineColor) {
    DrawText(text, posX - outlineSize, posY - outlineSize, fontSize, outlineColor);
    DrawText(text, posX + outlineSize, posY - outlineSize, fontSize, outlineColor);
    DrawText(text, posX - outlineSize, posY + outlineSize, fontSize, outlineColor);
    DrawText(text, posX + outlineSize, posY + outlineSize, fontSize, outlineColor);
    DrawText(text, posX, posY, fontSize, color);
}
static Texture bgTexture;

void menu_render() {
    constexpr int spacing = 50;
    constexpr int start_y = (GAME_HEIGHT - NUM_ITEMS * spacing) / 2;

    DrawTexture(bgTexture, 0, 0, WHITE);
    DrawOutlinedText("FarkasKö 3D", GAME_WIDTH / 2 - MeasureText("FarkasKö 3D", 50) / 2, 60, 50, WHITE, 2, BLACK);

    for (size_t i = 0; i < NUM_ITEMS; i++) {
        constexpr int font_size = 32;
        const char *text = items[i];
        const Color color = (i == selected) ? YELLOW : RAYWHITE;
        const int text_w = MeasureText(text, font_size);
        const int x = (GAME_WIDTH - text_w) / 2;
        const int y = start_y + (int) i * spacing;

        if (i == selected) {
            DrawOutlinedText(">", x - 32, y, font_size, YELLOW, 2, BLACK);
        }
        DrawOutlinedText(text, x, y, font_size, color, 2, BLACK);
    }
}

void menu_render_game_over(const bool won) {
    if (won) {
        DrawText("Game Over, You Won!", 5, 5, 20, WHITE);
    } else {
        DrawText("Game Over, You Lost!", 5, 5, 20, WHITE);
    }
}

#else

#include <sys/syslog.h>
static uint32_t* menu_play_texture;
static uint32_t* menu_exit_texture;

extern uint32_t* draw_data;

void menu_render() {
    if (selected == 0) memcpy(draw_data, menu_play_texture, 640*480*sizeof(uint32_t));
    else memcpy(draw_data, menu_exit_texture, 640*480*sizeof(uint32_t));
}

void menu_render_game_over(bool won) {
    if (won) {

    }
}

#endif

game_state_t menu_get_option() {
    if (input_is_pressed(INPUT_UP)) {
        selected = (selected == 0) ? NUM_ITEMS - 1 : selected - 1;
    }

    if (input_is_pressed(INPUT_DOWN)) {
        selected = (selected + 1) % NUM_ITEMS;
    }

    if (input_is_pressed(INPUT_SHOOT)) {
        syslog(LOG_DEBUG, "Main menu option %u selected", selected);
        return selected == 0 ? GS_PLAYING : GS_EXIT;
    }
    return GS_NONE;
}

err_t menu_init() {
#ifdef PLATFORM_PC
    syslog(LOG_DEBUG, "Initializing main menu");
    bgTexture = LoadTexture("./assets/menu_bg0.png");
#else
    {
        int x, y, ch;
        uint8_t* img = stbi_load("./assets/menu_play.png", &x, &y, &ch, 4);
        if (img == nullptr) return ERR_IMG_LOAD_FAIL;
        syslog(LOG_DEBUG, "Loaded image: w: %d h: %d ch: %d\n", x, y, ch);
        menu_play_texture = malloc(x*y*sizeof(uint32_t));
        if (menu_play_texture != nullptr) {
            for (int j = 0; j < x*y; ++j) {
                menu_play_texture[j] = (img[j*ch+3] << 24) | (img[j*ch+1] << 8) | (img[j*ch+0] << 16) | (img[j*ch+2] << 0);
            }
        }
        stbi_image_free(img);
    }

{
    int x, y, ch;
    uint8_t* img = stbi_load("./assets/menu_exit.png", &x, &y, &ch, 4);
    if (img == nullptr) return ERR_IMG_LOAD_FAIL;
    syslog(LOG_DEBUG, "Loaded image: w: %d h: %d ch: %d\n", x, y, ch);
    menu_exit_texture = malloc(x*y*sizeof(uint32_t));
    if (menu_exit_texture != nullptr) {
        for (int j = 0; j < x*y; ++j) {
            menu_exit_texture[j] = (img[j*ch+3] << 24) | (img[j*ch+1] << 8) | (img[j*ch+0] << 16) | (img[j*ch+2] << 0);
        }
    }
    stbi_image_free(img);
}
#endif
    return ERR_OK;
}

void menu_cleanup() {
#ifdef PLATFORM_PC
    UnloadTexture(bgTexture);
#else
    if (menu_play_texture != nullptr) free(menu_play_texture);
    if (menu_exit_texture != nullptr) free(menu_exit_texture);
#endif

}

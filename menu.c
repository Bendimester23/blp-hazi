#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "constants.h"
#include "engine/input.h"
#include "engine/render.h"
#include "opts.h"

// syslog include-olására hibát dob a fordító, és hajnali
// kettőkor nulla kedvem van kihámozni a problémáját,

#define NUM_ITEMS 2

extern config_t cfg;

static char* items[] = {
    "Play",
    "Exit"
};
static size_t selected = 0;


//Forrás: https://www.reddit.com/r/raylib/comments/12b1pgk/draw_outlined_text/
static void DrawOutlinedText(const char *text, const int posX, const int posY, const int fontSize, const Color color, const int outlineSize, const Color outlineColor) {
    DrawText(text, posX - outlineSize, posY - outlineSize, fontSize, outlineColor);
    DrawText(text, posX + outlineSize, posY - outlineSize, fontSize, outlineColor);
    DrawText(text, posX - outlineSize, posY + outlineSize, fontSize, outlineColor);
    DrawText(text, posX + outlineSize, posY + outlineSize, fontSize, outlineColor);
    DrawText(text, posX, posY, fontSize, color);
}
#ifdef PLATFORM_PC

static Texture bgTexture;

void render_menu() {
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

#else

void render_menu() {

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

#endif


int menu_select() {
    if (NUM_ITEMS == 0) return -1;

    while (renderer_is_running()) {
        if (input_is_pressed(INPUT_UP)) {
            selected = (selected == 0) ? NUM_ITEMS - 1 : selected - 1;
        }
        if (input_is_pressed(INPUT_DOWN)) {
            selected = (selected + 1) % NUM_ITEMS;
        }
        if (input_is_pressed(INPUT_SHOOT)) {
            return (int) selected;
        }

        render_menu();
    }

    return -1;
}

err_t init_menu() {
    bgTexture = LoadTexture("./assets/menu_bg0.png");
    return ERR_OK;
}

void cleanup_menu() {
    UnloadTexture(bgTexture);
}

int show_menu() {
    const int choice = menu_select();

    UnloadTexture(bgTexture);
    return choice;
}

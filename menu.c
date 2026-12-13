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

typedef struct {
    const char *label;

    void (*action)();
} menu_item_t;

void do_start();
void do_quit();

menu_item_t items[] = {
    {.label = "Play", .action = do_start},
    {.label = "Exit", .action = do_quit},
};
size_t selected = 0;

static Texture bgTexture;

void DrawOutlinedText(const char *text, int posX, int posY, int fontSize, Color color, int outlineSize, Color outlineColor) {
    DrawText(text, posX - outlineSize, posY - outlineSize, fontSize, outlineColor);
    DrawText(text, posX + outlineSize, posY - outlineSize, fontSize, outlineColor);
    DrawText(text, posX - outlineSize, posY + outlineSize, fontSize, outlineColor);
    DrawText(text, posX + outlineSize, posY + outlineSize, fontSize, outlineColor);
    DrawText(text, posX, posY, fontSize, color);
}

void render_menu() {
    render_begin(0x000000);

    constexpr int spacing = 50;
    constexpr int start_y = (GAME_HEIGHT - NUM_ITEMS * spacing) / 2;

    DrawTexture(bgTexture, 0, 0, WHITE);
    DrawOutlinedText("BLP házi", GAME_WIDTH / 2 - render_measure_text("BLP házi", 50) / 2, 60, 50, WHITE, 2, BLACK);

    for (size_t i = 0; i < NUM_ITEMS; i++) {
        constexpr int font_size = 32;
        const char *text = items[i].label;
        const Color color = (i == selected) ? YELLOW : RAYWHITE;
        const int text_w = render_measure_text(text, font_size);
        const int x = (GAME_WIDTH - text_w) / 2;
        const int y = start_y + (int) i * spacing;

        if (i == selected) {
            DrawOutlinedText(">", x - 32, y, font_size, YELLOW, 2, BLACK);
        }
        DrawOutlinedText(text, x, y, font_size, color, 2, BLACK);
    }
}

int menu_select() {
    if (NUM_ITEMS == 0) return -1;

    bool prev_up = input_is_down(INPUT_UP);
    bool prev_down = input_is_down(INPUT_DOWN);
    bool prev_select = input_is_down(INPUT_SHOOT);
    bool prev_back = input_is_down(INPUT_BACK);

    while (renderer_is_running()) {
        bool up = input_is_down(INPUT_UP);
        bool down = input_is_down(INPUT_DOWN);
        bool select = input_is_down(INPUT_SHOOT);
        bool back = input_is_down(INPUT_BACK);

        if (up && !prev_up) {
            selected = (selected == 0) ? NUM_ITEMS - 1 : selected - 1;
        }
        if (down && !prev_down) {
            selected = (selected + 1) % NUM_ITEMS;
        }
        if (select && !prev_select) {
            return (int) selected;
        }
        if (back && !prev_back) {
            return -1;
        }

        prev_up = up;
        prev_down = down;
        prev_select = select;
        prev_back = back;

        render_menu();
        render_end_frame();
    }

    return -1;
}

void do_start(void) { ; }

void do_quit(void) {
    exit(EXIT_SUCCESS);
}

int show_menu(void) {
    bgTexture = LoadTexture("./assets/menu_bg0.png");
    int choice = menu_select();
    if (choice >= 0 && items[choice].action != NULL) {
        items[choice].action();
    }
    UnloadTexture(bgTexture);
    return choice;
}

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine/input.h"
#include "engine/render.h"
#include "opts.h"

// syslog include-olására hibát dob a fordító, és hajnali
// kettőkor nulla kedvem van kihámozni a problémáját,

#define NUM_ITEMS 3

extern config_t cfg;

typedef struct {
    const char *label;

    void (*action)(void);
} menu_item_t;

void do_start(void);
void do_set_fps(void);
void do_quit(void);

menu_item_t items[] = {
    {"Start", do_start},
    {"Fps limit", do_set_fps},
    {"Exit", do_quit},
};
size_t selected = 0;

void render_menu() {
    render_begin(0x000000);

    int screen_w = render_get_width();
    int screen_h = render_get_height();
    int font_size = 32;
    int spacing = 50;
    int start_y = (screen_h - (int) NUM_ITEMS * spacing) / 2;

    for (size_t i = 0; i < NUM_ITEMS; i++) {
        const char *text = items[i].label;
        uint32_t color = (i == selected) ? 0xE62937 : 0xF5F5F5;
        int text_w = render_measure_text(text, font_size);
        int x = (screen_w - text_w) / 2;
        int y = start_y + (int) i * spacing;

        if (i == selected) {
            render_draw_text(">", x - 32, y, font_size, 0xE62937);
        }
        if (strcmp(items[i].label, "Fps limit") == 0) {
            char fps[5];
            snprintf(fps, 5, "%d", cfg.max_fps);
            if (i == selected) {
                render_draw_text(fps, x + 140, y, font_size, 0xE62937);
            } else {
                render_draw_text(fps, x + 140, y, font_size, 0xF5F5F5);
            }
        }
        render_draw_text(text, x, y, font_size, color);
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

void do_set_fps(void) {
    bool prev_up = input_is_down(INPUT_UP);
    bool prev_down = input_is_down(INPUT_DOWN);
    bool prev_select = input_is_down(INPUT_SHOOT);

    while (renderer_is_running()) {
        bool up = input_is_down(INPUT_UP);
        bool down = input_is_down(INPUT_DOWN);
        bool select = input_is_down(INPUT_SHOOT);

        if (up && !prev_up) {
            cfg.max_fps++;
        }
        if (down && !prev_down) {
            cfg.max_fps--;
        }
        if (select && !prev_select) {
            break;
        }

        prev_up = up;
        prev_down = down;
        prev_select = select;

        render_menu();
        render_end_frame();
    }
    set_max_fps(cfg.max_fps);
    // egymásba ágyazott függvény hívások egyáltatlán nem elegánsak,
    // de én viszont elegánsan leszarom, mert aludni szeretnék lassan
    menu_select();
}
void do_quit(void) {
    exit(EXIT_SUCCESS);
}

int show_menu(void) {
    int choice = menu_select();
    if (choice >= 0 && items[choice].action != NULL) {
        items[choice].action();
    }
    return choice;
}

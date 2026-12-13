//
// Created by csgor on 2026. 12. 02..
//
#include "input.h"
#include "error.h"
#include "unistd.h"
#include <raylib.h>

err_t input_init() {
    return ERR_OK;
}

static struct {
    KeyboardKey keyboard_key;
    input_t input;
} keymap[] = {
    {.keyboard_key = KEY_A, .input = INPUT_LEFT},
    {.keyboard_key = KEY_D, .input = INPUT_RIGHT},
    {.keyboard_key = KEY_W, .input = INPUT_UP},
    {.keyboard_key = KEY_S, .input = INPUT_DOWN},
    {.keyboard_key = KEY_J, .input = INPUT_SHOOT},
    {.keyboard_key = KEY_L, .input = INPUT_BACK}
};

bool input_is_down(const input_t input) {
    for (size_t i = 0; i < sizeof(keymap) / sizeof(keymap[0]); i++) {
        if (keymap[i].input == input && IsKeyDown(keymap[i].keyboard_key)) {
            return true;
        }
    }
    return false;
}


bool input_is_pressed(const input_t input) {
    for (size_t i = 0; i < sizeof(keymap) / sizeof(keymap[0]); i++) {
        if (keymap[i].input == input && IsKeyPressed(keymap[i].keyboard_key)) {
            return true;
        }
    }
    return false;
}

void input_begin_frame() {
    //Üres
}

void input_end_frame() {
    //Nem kell semmi
}

err_t input_close() {
    return ERR_OK;
}

//
// Created by csgor on 2026. 12. 02..
//
#include "input.h"
#include "error.h"
#include "unistd.h"

err_t input_init() {
    return ERR_OK;
}

bool input_is_down(const input_t input) {
    bool result = false;
    for (size_t i = 0; i < sizeof(keymap) / sizeof(keymap[0]); i++) {
        if (keymap[i].input == input && IsKeyDown(keymap[i].keyboard_key)) {
            result = true;
        }
    }
    return result;
}

err_t input_close() {
    return ERR_OK;
}

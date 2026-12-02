//
// Created by csgor on 2026. 12. 02..
//
#include "input.h"
#include "error.h"
#include "unistd.h"

err_t input_init() {
    return ERR_OK;
}

err_t input_get(input_t* input) {
    err_t err = ERR_OK;

    for (size_t i = 0; i < INPUT_MAX_KEYS; i++) {
        input[i] = INPUT_NONE;
    }

    size_t i = 0;

    if (IsKeyDown(KEY_W) && i < INPUT_MAX_KEYS) {
        input[i++] = INPUT_UP;
    }
    if (IsKeyDown(KEY_A) && i < INPUT_MAX_KEYS) {
        input[i++] = INPUT_LEFT;
    }
    if (IsKeyDown(KEY_D) && i < INPUT_MAX_KEYS) {
        input[i++] = INPUT_RIGHT;
    }
    if (IsKeyDown(KEY_S) && i < INPUT_MAX_KEYS) {
        input[i++] = INPUT_DOWN;
    }
    return err;
}

err_t input_close() {
    return ERR_OK;
}

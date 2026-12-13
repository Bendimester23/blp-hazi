//
// Created by csgor on 2026. 12. 09..
//

#ifndef BLP_HAZI_MENU_H
#define BLP_HAZI_MENU_H
#include "engine/error.h"

typedef enum {
    GS_MENU,
    GS_PLAYING,
    GS_LOOSE,
    GS_WIN,
    GS_EXIT,
    GS_NONE
} game_state_t;

err_t menu_init();

void menu_cleanup();

void menu_render();

void menu_render_game_over(bool won);

game_state_t menu_get_option();

#endif //BLP_HAZI_MENU_H

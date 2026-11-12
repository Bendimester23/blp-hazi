//
// Created by bendi on 2026. 11. 05..
//

#ifndef BLP_HAZI_RENDER_H
#define BLP_HAZI_RENDER_H

#include "error.h"

///Initialises the selected backend
err_t init_renderer();

///
///
/// @returns true if the backend can continue running
bool renderer_is_running();

void render_world();

void render_hud();

void render_cleanup();

#endif //BLP_HAZI_RENDER_H

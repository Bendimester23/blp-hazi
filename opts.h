//
// Created by csgor on 2026. 12. 05..
//

#ifndef BLP_HAZI_OPTS_H
#define BLP_HAZI_OPTS_H

#include "engine/error.h"

typedef struct {
    char device[128];
    int max_fps;
    int loglevel;
} config_t;

err_t getopts(int argc, char *argv[]);

#endif //BLP_HAZI_OPTS_H

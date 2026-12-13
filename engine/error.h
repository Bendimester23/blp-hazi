//
// Created by bendi on 2026. 11. 05..
//

#ifndef BLP_HAZI_ERROR_H
#define BLP_HAZI_ERROR_H

typedef enum {
    ERR_OK = 0,
    ERR_NOT_FOUND,
    ERR_IMG_LOAD_FAIL,
    ERR_OTHER,
} err_t;

static char* err_to_string(const err_t err) {
    switch (err) {
        case ERR_OK:
            return "ERR_OK";
        case ERR_NOT_FOUND:
            return "ERR_NOT_FOUND";
        case ERR_IMG_LOAD_FAIL:
            return "ERR_IMG_LOAD_FAIL";
        case ERR_OTHER:
            return "ERR_OTHER";
    }
    return "ERR_UNKNOWN";
}

#define CHECK_ERROR_FATAL(err, x) if (err != ERR_OK) {syslog(LOG_ERROR, x":%s", err_to_string(err)); exit(EXIT_FAILURE);}

#endif //BLP_HAZI_ERROR_H

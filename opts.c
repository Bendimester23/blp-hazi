//
// Created by csgor on 2026. 12. 05..
//
#include <unistd.h>
#include <getopt.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "opts.h"
#include <limits.h>

extern config_t cfg;

static void print_usage(const char *prog_name) {
    printf("Usage: %s [OPTIONS]\n\n"
           "Options:\n"
           "  -c, --controller <device>  Controller character device path\n"
           "  -f, --max-fps <fps>        Maximum FPS limit (> 0, 0 if unlimited)\n"
           "  -l, --log-level <0-7>      Log verbosity level (0 = minimal, 7 = debug)\n"
           "  -h, --help                 Show this help message and exit\n",
           prog_name ? prog_name : "program");
}

err_t getopts(int argc, char *argv[]) {
    static const struct option long_opts[] = {
        {.name = "help", .has_arg = no_argument, .flag = 0, .val = 'h'},
        {.name = "controller", .has_arg = required_argument, .flag = 0, .val = 'c'},
        {.name = "max-fps", .has_arg = required_argument, .flag = 0, .val = 'f'},
        {.name = "log-level", .has_arg = required_argument, .flag = 0, .val = 'l'},
        {.name = 0, .has_arg = 0, .flag = 0, .val = 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "hc:f:l:", long_opts, nullptr)) != -1) {
        switch (opt) {
            case 'h':
                print_usage(argv[0]);
                exit(EXIT_SUCCESS);
            case 'c':
                if (strlen(optarg) > sizeof(cfg.device) - 1) {
                    fprintf(stderr, "device name is too long\n");
                    return ERR_OTHER;
                }
                struct stat st;
                if (stat(optarg, &st) == -1) {
                    perror(optarg);
                    return ERR_OTHER;
                }
                if (!S_ISCHR(st.st_mode)) {
                    fprintf(stderr, "device is not a character device\n");
                    return ERR_OTHER;
                }
                strcpy(cfg.device, optarg);
                break;
            case 'f': {
                char *endptr = nullptr;
                const long val = strtol(optarg, &endptr, 10);
                if (endptr == optarg || *endptr != '\0' || val < 0 || val >= INT_MAX) {
                    fprintf(stderr, "Invalid fps limit\n");
                    return ERR_OTHER;
                }
                cfg.max_fps = (int) val;
                break;
            }
            case 'l': {
                char *endptr = nullptr;
                const long ll = strtol(optarg, &endptr, 10);
                if (endptr == optarg || *endptr != '\0' || ll < 0 || ll > 7) {
                    fprintf(stderr, "Invalid log level\n");
                    return ERR_OTHER;
                }
                cfg.loglevel = (int) ll;
                break;
            }
            default:
                print_usage(argv[0]);
                return ERR_OTHER;
        }
    }

    return ERR_OK;
}

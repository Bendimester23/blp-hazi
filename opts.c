//
// Created by csgor on 2026. 12. 05..
//
#include <unistd.h>
#include "app.h"
#include <getopt.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "opts.h"
#include <limits.h>

#include "main.h"

extern struct config cfg;

static void print_usage(const char *prog_name) {
    printf("Usage: %s [OPTIONS]\n\n"
           "Options:\n"
           "  -c, --controller <device>  Controller character device path\n"
           "  -f, --max-fps <fps>        Maximum FPS limit (> 0)\n"
           "  -l, --log-level <0-7>      Log verbosity level (0 = minimal, 7 = debug)\n"
           "  -h, --help                 Show this help message and exit\n",
           prog_name ? prog_name : "program");
}

err_t getopts(int argc, char *argv[]) {
    static const struct option long_opts[] = {
        {"help", no_argument, 0, 'h'},
        {"controller", required_argument, 0, 'c'},
        {"max-fps", required_argument, 0, 'f'},
        {"log-level", required_argument, 0, 'l'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "hc:f:l:", long_opts, NULL)) != -1) {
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
                char *endptr = NULL;
                long val = strtol(optarg, &endptr, 10);
                if (endptr == optarg || *endptr != '\0' || val <= 0 || val >= INT_MAX) {
                    fprintf(stderr, "Invalid fps limit\n");
                    return ERR_OTHER;
                }
                cfg.max_fps = (int) val;
                break;
            }
            case 'l': {
                char *endptr = NULL;
                long ll = strtol(optarg, &endptr, 10);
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

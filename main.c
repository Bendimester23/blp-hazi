#include <stdio.h>
#include <raylib.h>
#include <stdlib.h>
#include <syslog.h>
#include <signal.h>

#include "opts.h"
#include "app.h"
#include "engine/render.h"
#include "constants.h"
#include "menu.h"
#include "engine/input.h"

#ifdef PLATFORM_PI
#define RAYMATH_IMPLEMENTATION
#include <raymath.h>
//#undef RAYMATH_IMPLEMENTATION
#endif

// ReSharper disable once CppUseInternalLinkage
config_t cfg = {
    .device = "/dev/ttyAMA0",
    .max_fps = 60,
    .loglevel = LOG_DEBUG
};

// ReSharper disable once CppUseInternalLinkage
bool running = true;

static void inthandler(int) {
    running = false;
    puts("Exiting");
}

int main(const int argc, char **argv) {
    //A 4 ugye egy random szám
    openlog(BLP_LOG_IDENT, LOG_PERROR | LOG_PID, LOG_LOCAL4);

    err_t err = getopts(argc, argv);
    CHECK_ERROR_FATAL(err, "Failed to get opts")
    setlogmask(LOG_UPTO(cfg.loglevel));

    syslog(LOG_INFO, "BLP HF starting.");
    syslog(LOG_INFO, "controller device: %s, fps limit: %d, log level: %u", cfg.device, cfg.max_fps, cfg.loglevel);

    const struct sigaction exitInt = {
        .sa_handler = &inthandler,
    };

    if (sigaction(SIGINT, &exitInt, nullptr) == -1) {
        perror("Setting SIGINT handler");
        syslog(LOG_ERROR, "Failed to set SIGINT handler");
        exit(EXIT_FAILURE);
    }

    err = init_renderer();
    CHECK_ERROR_FATAL(err, "Failed to init renderer")

    err = app_init();
    CHECK_ERROR_FATAL(err, "Failed to init app")

    err = input_init();
    CHECK_ERROR_FATAL(err, "Failed to init input")

    err = menu_init();
    CHECK_ERROR_FATAL(err, "Failed to init menu")

    while (renderer_is_running() && running) {
        input_begin_frame(); //Szinkronizáció miatt kell(hosszú elmagyarázni)
        app_update(render_get_frametime());
        input_end_frame(); //Kitörli a lenyomott gombokat hogy lehessen tudni mi az amit éppen most nyomtak le
    }

    menu_cleanup();
    render_cleanup();
    app_cleanup();
    closelog();
    input_close();
    return 0;
}

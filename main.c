#include <stdio.h>
#include <raylib.h>
#include <stdlib.h>
#include <syslog.h>

#include "opts.h"
#include "app.h"
#include "engine/render.h"
#include "constants.h"
#include "engine/input.h"
#include "menu.h"

#ifdef PLATFORM_PI
#define RAYMATH_IMPLEMENTATION
#include <raymath.h>
//#undef RAYMATH_IMPLEMENTATION
#endif

// ReSharper disable once CppUseInternalLinkage
config_t cfg = {
    .device = "/dev/ttyACM0",
    .max_fps = 60,
    .loglevel = LOG_DEBUG
};

int main(const int argc, char **argv) {
    //A 4 ugye egy random szám
    openlog(BLP_LOG_IDENT, LOG_PERROR | LOG_PID, LOG_LOCAL4);

    err_t err = getopts(argc, argv);
    CHECK_ERROR_FATAL(err, "Failed to get opts")
    setlogmask(LOG_UPTO(cfg.loglevel));

    syslog(LOG_INFO, "BLP HF starting.");
    syslog(LOG_INFO, "controller device: %s, fps limit: %d, log level: %u", cfg.device, cfg.max_fps, cfg.loglevel);

    err = input_init();
    CHECK_ERROR_FATAL(err, "Failed to init input")

    err = init_renderer();
    CHECK_ERROR_FATAL(err, "Failed to init renderer")

    show_menu();

    err = app_init();
    CHECK_ERROR_FATAL(err, "Failed to init app")

    while (renderer_is_running()) {
        app_update(render_get_frametime());
    }

    render_cleanup();
    app_cleanup();
    closelog();
    input_close();
    return 0;
}

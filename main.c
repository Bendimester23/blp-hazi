#include <stdio.h>
#include <raylib.h>
#include <stdlib.h>
#include <syslog.h>

#include "app.h"
#include "engine/render.h"
#include "constants.h"
#include "engine/input.h"

#ifdef PLATFORM_PI
#define RAYMATH_IMPLEMENTATION
#include <raymath.h>
//#undef RAYMATH_IMPLEMENTATION
#endif

int main(int argc, char** argv) {
    //A 4 ugye egy random szám
    openlog(BLP_LOG_IDENT, LOG_PERROR | LOG_PID, LOG_LOCAL4);
    syslog(LOG_INFO, "BLP HF starting.");

    err_t err = init_renderer();
    CHECK_ERROR_FATAL(err, "Failed to init renderer")

    err = app_init();
    CHECK_ERROR_FATAL(err, "Failed to init app")

    err = input_init();
    CHECK_ERROR_FATAL(err, "Failed to init input")

    while (renderer_is_running()) {
        app_update(render_get_frametime());
    }

    render_cleanup();
    app_cleanup();
    closelog();
    input_close();
    return 0;
}

#include <stdio.h>
#include <raylib.h>
#include <stdlib.h>
#include <syslog.h>

#include "app.h"
#include "engine/render.h"
#include "constants.h"

int main(int argc, char** argv) {
    //A 4 ugye egy random szám
    openlog(BLP_LOG_IDENT, LOG_PERROR | LOG_PID, LOG_LOCAL4);
    syslog(LOG_INFO, "BLP HF starting.");

    err_t err = init_renderer();
    CHECK_ERROR_FATAL(err, "Failed to init renderer")

    err = app_init();

    while (renderer_is_running()) {
        app_update(GetFrameTime());

#ifdef PLATFORM_PC
        ClearBackground(WHITE);
        BeginDrawing();
#endif

        render_world();
        render_hud();
#ifdef PLATFORM_PC
        EndDrawing();
#endif

    }

    render_cleanup();
    closelog();
    return 0;
}

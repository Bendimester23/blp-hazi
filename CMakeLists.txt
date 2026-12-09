cmake_minimum_required(VERSION 4.3)
project(blp_hazi C)

set(CMAKE_C_STANDARD 23)

add_executable(blp_hazi main.c app.c engine/input.h
        opts.c
        opts.h
        menu.c
        menu.h
        menu.c
        menu.c)

# Library containing all rendering functions
add_library(render_backend STATIC)

target_link_libraries(blp_hazi render_backend m)

if (TARGET_PLATFORM STREQUAL "PC")
    message(STATUS "Target platform set to PC(raylib renderer, keyboard input)")
    target_compile_definitions(blp_hazi PRIVATE PLATFORM_PC)

    target_sources(render_backend PRIVATE engine/render_raylib.c)
    target_sources(blp_hazi PRIVATE engine/input_raylib.c)
    target_link_libraries(render_backend raylib m)
elseif(TARGET_PLATFORM STREQUAL "PI")
    message(STATUS "Target platform set to PI(fbdev renderer, serial input)")
    target_compile_definitions(blp_hazi PRIVATE PLATFORM_PI)

    target_sources(blp_hazi PRIVATE engine/input_serial.c)
    target_sources(render_backend PRIVATE engine/render_fbdev.c)
else ()
    message(FATAL_ERROR "TARGET_PLATFORM not set! set it to PI or PC")
endif ()
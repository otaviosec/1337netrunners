cmake_minimum_required(VERSION 3.16)
project(1337_Netrunners C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

find_package(raylib REQUIRED)

set(NETRUNNERS_SOURCES
    src/main.c
    src/game.c
    src/assets.c
    src/assets_data.c
    src/audio.c
    src/gfx.c
    src/ui.c
    src/data.c
    src/engine/object.c
    src/engine/tileset.c
    src/engine/debris.c
    src/engine/guard.c
    src/engine/facility.c
    src/screen_menu.c
    src/screen_creation.c
    src/screen_desktop.c
    src/screen_fps.c
    src/app_terminal.c
    src/app_cameras.c
    src/app_hub.c
)

add_executable(netrunners ${NETRUNNERS_SOURCES})
target_include_directories(netrunners PRIVATE include)
target_link_libraries(netrunners PRIVATE raylib)

if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN)
    target_link_libraries(netrunners PRIVATE m)
endif()

if(MSVC)
    target_compile_options(netrunners PRIVATE /W3)
else()
    target_compile_options(netrunners PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

if(EMSCRIPTEN)
    set_target_properties(netrunners PROPERTIES SUFFIX ".html")
    target_compile_options(netrunners PRIVATE -Os)
    target_link_options(netrunners PRIVATE
        "-sUSE_GLFW=3"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sINITIAL_MEMORY=67108864"
        "-sMIN_WEBGL_VERSION=2"
        "-sMAX_WEBGL_VERSION=2"
        "-sEXPORTED_RUNTIME_METHODS=ccall,UTF8ToString"
        "--shell-file=${CMAKE_SOURCE_DIR}/web/shell.html"
    )
endif()

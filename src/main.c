#include "raylib.h"
#include "config.h"
#include "game.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

/* Keep GameState static so it never overflows the WebAssembly call stack */
static GameState s_game;

static void UpdateDrawFrame(void *arg) {
    GameState *g = (GameState *)arg;
    GameUpdate(g, GetFrameTime());
    GameDraw(g);
}

int main(void) {
#ifdef __EMSCRIPTEN__
    SetConfigFlags(FLAG_VSYNC_HINT);
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
#endif

    InitWindow(WINDOW_INIT_W, WINDOW_INIT_H, WINDOW_TITLE);
    SetExitKey(KEY_NULL); /* Use ESC for in-game navigation instead of abrupt exit */

    GameInit(&s_game);

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(UpdateDrawFrame, &s_game, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose() && !s_game.quit_requested) {
        UpdateDrawFrame(&s_game);
    }
#endif

    GameShutdown();
    CloseWindow();
    return 0;
}

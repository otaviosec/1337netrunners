#include "raylib.h"
#include "config.h"
#include "game.h"
#include <stdio.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

static GameState s_game;

#ifdef __EMSCRIPTEN__
/* Exported C callbacks invoked by browser Firebase Auth / Firestore bridge */
EMSCRIPTEN_KEEPALIVE
void NetrunnersSetCloudAuth(int signed_in, const char *display_name, const char *status_msg) {
    s_game.cloud_signed_in = (signed_in != 0);
    if (display_name) snprintf(s_game.cloud_user, sizeof(s_game.cloud_user), "%s", display_name);
    else s_game.cloud_user[0] = '\0';
    if (status_msg) snprintf(s_game.cloud_status, sizeof(s_game.cloud_status), "%s", status_msg);
}

EMSCRIPTEN_KEEPALIVE
void NetrunnersApplyCloudSave(int origin, int os_profile, int wallpaper_idx,
                              int credits, int cred, int ram, int ice_break,
                              int stealth, int heat, int hacks_done,
                              int kills, int kos, int dismembers) {
    if (origin >= 0 && origin < ORIGIN_COUNT) s_game.origin = (Origin)origin;
    if (os_profile >= 0 && os_profile < OS_COUNT) s_game.settings.os_profile = (OsProfile)os_profile;
    if (wallpaper_idx >= 0 && wallpaper_idx < MAX_WALLPAPERS) s_game.settings.wallpaper_idx = wallpaper_idx;
    if (credits >= 0) s_game.stats.credits = credits;
    if (cred >= 0) s_game.stats.cred = cred;
    if (ram > 0) s_game.stats.ram = ram;
    if (ice_break > 0) s_game.stats.ice_break = ice_break;
    if (stealth > 0) s_game.stats.stealth = stealth;
    if (heat >= 0 && heat <= 100) s_game.stats.heat = heat;
    if (hacks_done >= 0) s_game.stats.hacks_done = hacks_done;
    if (kills >= 0) s_game.stats.guards_killed = kills;
    if (kos >= 0) s_game.stats.guards_knocked_out = kos;
    if (dismembers >= 0) s_game.stats.limbs_severed = dismembers;
    GameNotify(&s_game, "CLOUD SAVE RESTORED FROM GOOGLE ACCOUNT!");
}
#endif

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
    SetExitKey(KEY_NULL);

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

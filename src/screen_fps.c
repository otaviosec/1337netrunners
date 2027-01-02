#include "screens.h"
#include "audio.h"
#include "game.h"
#include "ui.h"

void ScreenFPSUpdate(GameState *g, float dt) {
    g->cursor_style = g->facility.fps.first_person_mode ? CURSOR_CROSSHAIR : CURSOR_RETICLE;

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_TAB) || !g->facility.fps.active) {
        FacilityStopHijack(&g->facility);
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->open_app = APP_CAMERAS;
        GameSetScreen(g, SCREEN_DESKTOP);
        return;
    }

    int prev_kills = g->facility.fps.kills;
    int prev_kos   = g->facility.fps.knockouts;
    int prev_dism  = g->facility.fps.dismembers;

    int ed_delta = 0, heat_delta = 0;
    FacilityUpdateFPS(&g->facility, dt, g->settings.sfx_enabled, &ed_delta, &heat_delta);

    g->stats.credits += ed_delta;
    g->stats.heat    += heat_delta;
    if (g->stats.heat > 100) g->stats.heat = 100;

    if (g->facility.fps.kills > prev_kills) {
        g->stats.guards_killed += (g->facility.fps.kills - prev_kills);
        g->stats.cred += 6;
    }
    if (g->facility.fps.knockouts > prev_kos) {
        g->stats.guards_knocked_out += (g->facility.fps.knockouts - prev_kos);
        g->stats.cred += 8;
    }
    if (g->facility.fps.dismembers > prev_dism) {
        g->stats.limbs_severed += (g->facility.fps.dismembers - prev_dism);
    }

    if (!g->facility.fps.active) {
        /* Host guard was eliminated during hijack */
        GameNotify(g, "NEURAL LINK SEVERED // HOST GUARD TERMINATED");
        g->open_app = APP_CAMERAS;
        GameSetScreen(g, SCREEN_DESKTOP);
    }
}

void ScreenFPSDraw(const GameState *g) {
    FacilityDrawFPS(&g->facility, g->time_sec);
}

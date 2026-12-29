#include "game.h"
#include "assets.h"
#include "audio.h"
#include "data.h"
#include "gfx.h"
#include "screens.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>

void GameNotify(GameState *g, const char *msg) {
    if (!g || !msg) return;
    snprintf(g->toast, sizeof(g->toast), "%s", msg);
    g->toast_timer = 3.2f;
    snprintf(g->status, sizeof(g->status), "%s", msg);
}

void GameSetScreen(GameState *g, Screen next) {
    g->prev_screen = g->screen;
    g->screen = next;
    g->screen_fade = 0.55f;
}

void GameStartNewSession(GameState *g) {
    const OriginInfo *oi = DataGetOrigin(g->origin);
    const GearInfo   *pc = DataGetPC(g->origin, g->pc_choice);
    const GearInfo   *cy = DataGetCyber(g->origin, g->cyber_choice);
    const GearInfo   *im = DataGetImplant(g->origin, g->implant_choice);

    memset(&g->stats, 0, sizeof(g->stats));
    g->stats.credits   = oi->start_credits + pc->bonus_credits + cy->bonus_credits + im->bonus_credits;
    g->stats.cred      = oi->start_cred;
    g->stats.ram       = oi->base_ram + pc->bonus_ram + cy->bonus_ram + im->bonus_ram;
    g->stats.ice_break = oi->base_ice + pc->bonus_ice + cy->bonus_ice + im->bonus_ice;
    g->stats.stealth   = oi->base_stealth + pc->bonus_stealth + cy->bonus_stealth + im->bonus_stealth;
    g->stats.heat      = 5;

    for (int i = 0; i < 4; i++) g->stats.faction_rep[i] = 0;
    g->stats.faction_rep[g->origin] = 35;

    for (int i = 0; i < MAX_MISSIONS; i++) g->mission_states[i] = MISSION_AVAILABLE;
    g->mission_states[0] = MISSION_ACTIVE; /* First contract pre-accepted for smooth onboarding */

    for (int i = 0; i < MAX_NODES; i++) g->node_breached[i] = false;
    for (int i = 0; i < MAX_CAMERAS; i++) g->cam.scanned[i] = false;
    g->cam.active_cam = 0;
    g->cam.filter = CAM_FILTER_STD;
    g->cam.zoom = 1.0f;
    g->cam.pan_x = 0.0f;
    g->cam.scan_progress = 0.0f;

    g->open_app = APP_NONE;
    g->desktop_cursor = 0;
    g->app_cursor = 0;
    g->sub_cursor = 0;
    g->selected_node = 0;
    g->has_session = true;

    AppTerminalInit(g);
    GameNotify(g, "NEURAL LINK ESTABLISHED // CONTRACT #01 ACTIVE IN MESSAGES");
}

void GameCompleteNodeBreach(GameState *g, int node_idx) {
    if (node_idx < 0 || node_idx >= MAX_NODES) return;
    const NodeInfo *node = DataGetNode(node_idx);

    int reward = g->node_breached[node_idx] ? (node->reward / 4) : node->reward;
    int cred   = g->node_breached[node_idx] ? 3 : node->cred_gain;
    int heat   = node->heat_gain - (g->stats.stealth / 5);
    if (heat < 4) heat = 4;

    g->node_breached[node_idx] = true;
    g->stats.credits += reward;
    g->stats.cred    += cred;
    g->stats.heat    += heat;
    if (g->stats.heat > 100) g->stats.heat = 100;
    g->stats.hacks_done++;

    char msg[128];
    snprintf(msg, sizeof(msg), "BREACHED %s // +%d ED  +%d CRED", node->code, reward, cred);

    /* Check if any mission targeted this node */
    for (int i = 0; i < MAX_MISSIONS; i++) {
        const MissionInfo *m = DataGetMission(i);
        if (m->target_node == node_idx && g->mission_states[i] != MISSION_COMPLETED) {
            g->mission_states[i] = MISSION_COMPLETED;
            int bonus = m->reward;
            if (m->target_cam >= 0 && g->cam.scanned[m->target_cam]) bonus += 200;
            g->stats.credits += bonus;
            g->stats.cred    += m->cred_reward;
            if (m->faction_idx >= 0 && m->faction_idx < 4) {
                g->stats.faction_rep[m->faction_idx] += 20;
                if (g->stats.faction_rep[m->faction_idx] > 100) g->stats.faction_rep[m->faction_idx] = 100;
            }
            snprintf(msg, sizeof(msg), "CONTRACT COMPLETE: %s // +%d ED!", m->title, bonus + reward);
            /* Auto-activate next available mission if any */
            if (i + 1 < MAX_MISSIONS && g->mission_states[i + 1] == MISSION_AVAILABLE) {
                g->mission_states[i + 1] = MISSION_ACTIVE;
            }
            break;
        }
    }

    GameNotify(g, msg);
    AppTerminalLog(g, msg);
}

void GameInit(GameState *g) {
    memset(g, 0, sizeof(*g));
    AssetsLoad();
    GfxInit();

    g->screen = SCREEN_TITLE;
    g->origin = ORIGIN_CRIMINAL;
    g->settings.os_windows    = false;
    g->settings.crt_scanlines = true;
    g->settings.rain_fx       = true;
    g->settings.sfx_enabled   = true;
    g->settings.difficulty    = 0;
    snprintf(g->city_name, sizeof(g->city_name), "NIGHT CITY");
    snprintf(g->status, sizeof(g->status), "SYSTEM READY // WAITING FOR RUNNER");

    /* Prepare default quick-start session so CONTINUE works right away */
    GameStartNewSession(g);
    g->has_session = true;
    g->toast_timer = 0.0f;
}

void GameUpdate(GameState *g, float dt) {
    if (dt > 0.1f) dt = 0.1f;
    g->time_sec += dt;

    if (g->screen_fade > 0.0f) {
        g->screen_fade -= dt * 2.8f;
        if (g->screen_fade < 0.0f) g->screen_fade = 0.0f;
    }
    if (g->toast_timer > 0.0f) {
        g->toast_timer -= dt;
        if (g->toast_timer < 0.0f) g->toast_timer = 0.0f;
    }

    /* Unlock WebAudio cleanly on first user gesture */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || GetKeyPressed() != 0) {
        if (g->settings.sfx_enabled) AudioInitLazy();
    }

    GfxUpdate(dt, g);

    switch (g->screen) {
        case SCREEN_TITLE:      ScreenTitleUpdate(g);         break;
        case SCREEN_OPTIONS:    ScreenOptionsUpdate(g);       break;
        case SCREEN_NETWORK:    ScreenNetworkUpdate(g);       break;
        case SCREEN_BACKGROUND: ScreenBackgroundUpdate(g);    break;
        case SCREEN_LOADOUT:    ScreenLoadoutUpdate(g);       break;
        case SCREEN_DESKTOP:    ScreenDesktopUpdate(g, dt);   break;
    }
}

void GameDraw(const GameState *g) {
    GfxBeginVirtual();

    switch (g->screen) {
        case SCREEN_TITLE:      ScreenTitleDraw(g);      break;
        case SCREEN_OPTIONS:    ScreenOptionsDraw(g);    break;
        case SCREEN_NETWORK:    ScreenNetworkDraw(g);    break;
        case SCREEN_BACKGROUND: ScreenBackgroundDraw(g); break;
        case SCREEN_LOADOUT:    ScreenLoadoutDraw(g);    break;
        case SCREEN_DESKTOP:    ScreenDesktopDraw(g);    break;
    }

    UiToast(g);
    GfxEndVirtual(g);
}

void GameShutdown(void) {
    AudioShutdown();
    GfxShutdown();
    AssetsUnload();
}

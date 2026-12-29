#include "game.h"
#include "assets.h"
#include "audio.h"
#include "data.h"
#include "gfx.h"
#include "screens.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

void GameNotify(GameState *g, const char *msg) {
    if (!g || !msg) return;
    snprintf(g->toast, sizeof(g->toast), "%s", msg);
    g->toast_timer = 3.2f;
    snprintf(g->status, sizeof(g->status), "%s", msg);
}

void GameSetScreen(GameState *g, Screen next) {
    g->prev_screen = g->screen;
    g->screen = next;
    g->screen_fade = 0.50f;
}

void GameTriggerCloudSync(GameState *g, bool force_signin) {
    if (!g) return;
#ifdef __EMSCRIPTEN__
    char json[384];
    snprintf(json, sizeof(json),
             "{\"origin\":%d,\"osProfile\":%d,\"wallpaperIdx\":%d,"
             "\"credits\":%d,\"cred\":%d,\"ram\":%d,\"iceBreak\":%d,"
             "\"stealth\":%d,\"heat\":%d,\"hacksDone\":%d,"
             "\"guardsKilled\":%d,\"guardsKnockedOut\":%d,\"limbsSevered\":%d}",
             (int)g->origin, (int)g->settings.os_profile, g->settings.wallpaper_idx,
             g->stats.credits, g->stats.cred, g->stats.ram, g->stats.ice_break,
             g->stats.stealth, g->stats.heat, g->stats.hacks_done,
             g->stats.guards_killed, g->stats.guards_knocked_out, g->stats.limbs_severed);
    EM_ASM({
        if (window.NetrunnersCloud && window.NetrunnersCloud.saveProfile) {
            window.NetrunnersCloud.saveProfile(UTF8ToString($0), $1 !== 0);
        }
    }, json, force_signin ? 1 : 0);
    GameNotify(g, force_signin ? "CONNECTING GOOGLE ACCOUNT CLOUD SAVE..." : "SYNCING PROFILE TO FIRESTORE...");
#else
    (void)force_signin;
    GameNotify(g, "CLOUD SAVE ACTIVE IN BROWSER VERSION (GOOGLE AUTH + FIRESTORE)");
#endif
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
    g->mission_states[0] = MISSION_ACTIVE;

    for (int i = 0; i < MAX_NODES; i++) g->node_breached[i] = false;

    /* Generate live procedural corporate facility immediately */
    uint32_t seed = 0x1337BEEFu ^ (uint32_t)(g->time_sec * 1000.0f) ^ ((uint32_t)g->origin * 7919u);
    FacilityGenerate(&g->facility, seed, 0);

    g->cam.active_cam     = 0;
    g->cam.selected_guard = 0;
    g->cam.filter         = CAM_FILTER_STD;
    g->cam.scan_progress  = 0.0f;
    g->cam.static_burst   = 0.0f;

    g->browser.active_tab = 0;
    snprintf(g->browser.url, sizeof(g->browser.url), "https://netflow.nightcity.net/");

    g->open_app       = APP_NONE;
    g->desktop_cursor = 0;
    g->app_cursor     = 0;
    g->sub_cursor     = 0;
    g->selected_node  = 0;
    g->has_session    = true;

    AppTerminalInit(g);
    GameNotify(g, "WORKSTATION ONLINE // OPEN WATCHDOG TO HIJACK GUARDS");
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

    for (int i = 0; i < MAX_MISSIONS; i++) {
        const MissionInfo *m = DataGetMission(i);
        if (m->target_node == node_idx && g->mission_states[i] != MISSION_COMPLETED) {
            g->mission_states[i] = MISSION_COMPLETED;
            g->stats.credits += m->reward;
            g->stats.cred    += m->cred_reward;
            if (m->faction_idx >= 0 && m->faction_idx < 4) {
                g->stats.faction_rep[m->faction_idx] += 20;
                if (g->stats.faction_rep[m->faction_idx] > 100) g->stats.faction_rep[m->faction_idx] = 100;
            }
            snprintf(msg, sizeof(msg), "CONTRACT COMPLETE: %s // +%d ED!", m->title, m->reward + reward);
            if (i + 1 < MAX_MISSIONS && g->mission_states[i + 1] == MISSION_AVAILABLE) {
                g->mission_states[i + 1] = MISSION_ACTIVE;
            }
            break;
        }
    }

    GameNotify(g, msg);
    AppTerminalLog(g, msg);
    if (g->cloud_signed_in) GameTriggerCloudSync(g, false);
}

void GameInit(GameState *g) {
    memset(g, 0, sizeof(*g));
    AssetsLoad();
    GfxInit();

    /* Use our own custom pixel-art cursor! */
    HideCursor();

    g->screen                 = SCREEN_TITLE;
    g->origin                 = ORIGIN_CRIMINAL;
    g->settings.os_profile    = OS_HACKOS;
    g->settings.wallpaper_idx = 0;
    g->settings.crt_scanlines = true;
    g->settings.rain_fx       = true;
    g->settings.sfx_enabled   = true;
    g->settings.difficulty    = 0;
    g->cursor_style           = CURSOR_POINTER;
    snprintf(g->city_name, sizeof(g->city_name), "NIGHT CITY");
    snprintf(g->cloud_status, sizeof(g->cloud_status), "OFFLINE // CLICK SIGN IN WITH GOOGLE");
    snprintf(g->status, sizeof(g->status), "SYSTEM READY // WAITING FOR RUNNER");

    GameStartNewSession(g);
    g->toast_timer = 0.0f;
}

void GameUpdate(GameState *g, float dt) {
    if (dt > 0.1f) dt = 0.1f;
    g->time_sec += dt;

    /* Native Fullscreen toggle via F11 */
#ifndef __EMSCRIPTEN__
    if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
#endif

    if (g->screen_fade > 0.0f) {
        g->screen_fade -= dt * 2.8f;
        if (g->screen_fade < 0.0f) g->screen_fade = 0.0f;
    }
    if (g->toast_timer > 0.0f) {
        g->toast_timer -= dt;
        if (g->toast_timer < 0.0f) g->toast_timer = 0.0f;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || GetKeyPressed() != 0) {
        if (g->settings.sfx_enabled) AudioInitLazy();
    }

    /* Reset cursor style per frame; active screens can override to HAND/RETICLE/TEXT/CROSSHAIR */
    g->cursor_style = CURSOR_POINTER;

    GfxUpdate(dt, g);

    switch (g->screen) {
        case SCREEN_TITLE:      ScreenTitleUpdate(g);         break;
        case SCREEN_OPTIONS:    ScreenOptionsUpdate(g);       break;
        case SCREEN_NETWORK:    ScreenNetworkUpdate(g);       break;
        case SCREEN_BACKGROUND: ScreenBackgroundUpdate(g);    break;
        case SCREEN_LOADOUT:    ScreenLoadoutUpdate(g);       break;
        case SCREEN_DESKTOP:    ScreenDesktopUpdate(g, dt);   break;
        case SCREEN_FPS_HIJACK: ScreenFPSUpdate(g, dt);       break;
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
        case SCREEN_FPS_HIJACK: ScreenFPSDraw(g);        break;
    }

    UiToast(g);
    GfxEndVirtual(g);
}

void GameShutdown(void) {
    ShowCursor();
    AudioShutdown();
    GfxShutdown();
    AssetsUnload();
}

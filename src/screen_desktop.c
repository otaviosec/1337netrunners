#include "screens.h"
#include "assets.h"
#include "audio.h"
#include "config.h"
#include "data.h"
#include "game.h"
#include "gfx.h"
#include "ui.h"
#include <math.h>
#include <stdio.h>

static Rectangle desktop_icon_rect(int i, bool windows_os) {
    float top_off = windows_os ? 14.0f : 32.0f;
    return (Rectangle){14.0f, top_off + (float)i * 44.0f, 64.0f, 38.0f};
}

static Rectangle app_window_rect(bool windows_os) {
    if (windows_os) {
        return (Rectangle){86.0f, 12.0f, 542.0f, 316.0f};
    }
    return (Rectangle){86.0f, 28.0f, 542.0f, 318.0f};
}

static Rectangle app_close_rect(Rectangle win) {
    return (Rectangle){win.x + win.width - 18.0f, win.y + 3.0f, 14.0f, 13.0f};
}

static void open_app(GameState *g, AppId app) {
    g->open_app = app;
    g->app_cursor = 0;
    AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
}

void ScreenDesktopUpdate(GameState *g, float dt) {
    bool win_os = g->settings.os_windows;
    Rectangle win = app_window_rect(win_os);

    /* Quick clickable desktop icons always accessible on the left rail */
    for (int i = 0; i < MAX_APPS; i++) {
        Rectangle ir = desktop_icon_rect(i, win_os);
        if (GfxClickedRect(ir)) {
            g->desktop_cursor = i;
            open_app(g, (AppId)i);
            return;
        }
        if (g->open_app == APP_NONE && GfxMouseInRect(ir) &&
            (GetMouseDelta().x != 0 || GetMouseDelta().y != 0)) {
            if (g->desktop_cursor != i) {
                g->desktop_cursor = i;
                AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
            }
        }
    }

    /* Quick Main Menu button on taskbar/top bar */
    Rectangle menu_btn = win_os
        ? (Rectangle){6.0f, VIRTUAL_H - 22.0f, 68.0f, 18.0f}
        : (Rectangle){VIRTUAL_W - 66.0f, 3.0f, 58.0f, 14.0f};
    if (GfxClickedRect(menu_btn)) {
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->cursor = 0;
        GameSetScreen(g, SCREEN_TITLE);
        return;
    }

    if (g->open_app == APP_NONE) {
        /* Navigate desktop icon rail with keyboard */
        int prev = g->desktop_cursor;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) g->desktop_cursor = (g->desktop_cursor + 1) % MAX_APPS;
        if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) g->desktop_cursor = (g->desktop_cursor + MAX_APPS - 1) % MAX_APPS;
        if (g->desktop_cursor != prev) AudioPlay(SFX_MOVE, g->settings.sfx_enabled);

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            open_app(g, (AppId)g->desktop_cursor);
            return;
        }

        /* Quick-launch cards on the right dashboard */
        if (GfxClickedRect((Rectangle){362, 232, 122, 26})) { open_app(g, APP_CITYMAP);  return; }
        if (GfxClickedRect((Rectangle){492, 232, 122, 26})) { open_app(g, APP_CAMERAS);  return; }
        if (GfxClickedRect((Rectangle){362, 266, 122, 26})) { open_app(g, APP_TERMINAL); return; }
        if (GfxClickedRect((Rectangle){492, 266, 122, 26})) { open_app(g, APP_MESSAGES); return; }

        if (IsKeyPressed(KEY_ESCAPE)) {
            AudioPlay(SFX_BACK, g->settings.sfx_enabled);
            g->cursor = 0;
            GameSetScreen(g, SCREEN_TITLE);
            return;
        }
        return;
    }

    /* An app window is open */
    if (GfxClickedRect(app_close_rect(win)) ||
        (IsKeyPressed(KEY_TAB) && !g->breach.active) ||
        (IsKeyPressed(KEY_ESCAPE) && !g->breach.active)) {
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->open_app = APP_NONE;
        return;
    }

    /* Content inner rect below window title bar */
    Rectangle content = {win.x + 2, win.y + 19, win.width - 4, win.height - 21};

    switch (g->open_app) {
        case APP_MESSAGES: AppMessagesUpdate(g, content);     break;
        case APP_BROWSER:  AppBrowserUpdate(g, content);      break;
        case APP_DARKNET:  AppDarknetUpdate(g, content);      break;
        case APP_TERMINAL: AppTerminalUpdate(g, dt, content); break;
        case APP_CAMERAS:  AppCamerasUpdate(g, dt, content);  break;
        case APP_CITYMAP:  AppCityMapUpdate(g, content);      break;
        case APP_SOCIAL:   AppSocialUpdate(g, content);       break;
        default: break;
    }
}

static void draw_server_leds(float t) {
    /* Subtle live blinking LEDs over the server rack on the right edge of bg_desktop.png */
    for (int i = 0; i < 6; i++) {
        float ph = sinf(t * (3.2f + (float)i * 1.1f) + (float)i * 2.0f);
        if (ph > 0.25f) {
            Color c = (i % 3 == 0) ? COL_AMBER : COL_CYAN;
            DrawRectangle(618, 124 + i * 24, 3, 2, c);
        }
    }
}

void ScreenDesktopDraw(const GameState *g) {
    bool win_os = g->settings.os_windows;
    Color acc   = UiThemeAccent(g);
    Color sec   = UiThemeSecondary(g);

    /* Rainy apartment window pixel-art wallpaper */
    GfxDrawBackdrop(AssetsGet(ASSET_BG_DESKTOP), 0.14f);
    if (g->settings.rain_fx) {
        GfxDrawRain(g->time_sec, 0.68f, (Rectangle){74, 24, 492, 312});
    }
    draw_server_leds(g->time_sec);
    GfxDrawVignette(0.55f);

    /* OS-specific Chrome: NightLinux 6.8 top bar vs NightOS 11 bottom taskbar */
    char clock_buf[32];
    int mins = 23 * 60 + 14 + (int)(g->time_sec / 6.0f);
    snprintf(clock_buf, sizeof(clock_buf), "%02d:%02d", (mins / 60) % 24, mins % 60);

    char stat_buf[96];
    snprintf(stat_buf, sizeof(stat_buf), "ED:%d  CRED:%d  RAM:%dG  HEAT:%d%%",
             g->stats.credits, g->stats.cred, g->stats.ram, g->stats.heat);

    if (!win_os) {
        /* NightLinux 6.8 sleek top tiling status bar */
        DrawRectangle(0, 0, VIRTUAL_W, 20, (Color){5, 11, 18, 242});
        DrawRectangle(0, 20, VIRTUAL_W, 1, COL_BORDER);
        UiBadge(6, 4, "NIGHTLINUX 6.8", COL_GREEN, (Color){8, 24, 20, 255});
        UiMicro(stat_buf, 112, 6, COL_TEXT_DIM);
        UiMicro(clock_buf, VIRTUAL_W - 110, 6, acc);

        Rectangle mb = {VIRTUAL_W - 66, 3, 58, 14};
        DrawRectangleRec(mb, GfxMouseInRect(mb) ? COL_PANEL_HI : COL_PANEL);
        DrawRectangleLinesEx(mb, 1.0f, COL_BORDER);
        UiMicro("MENU", (int)mb.x + 17, (int)mb.y + 4, COL_AMBER);
    } else {
        /* NightOS 11 bottom frosted-pixel taskbar */
        DrawRectangle(0, VIRTUAL_H - 26, VIRTUAL_W, 26, (Color){7, 13, 24, 246});
        DrawRectangle(0, VIRTUAL_H - 26, VIRTUAL_W, 1, acc);

        Rectangle sb = {6, VIRTUAL_H - 22, 68, 18};
        DrawRectangleRec(sb, GfxMouseInRect(sb) ? COL_PANEL_HI : (Color){16, 36, 64, 255});
        DrawRectangleLinesEx(sb, 1.0f, acc);
        UiMicro("NIGHTOS", 18, VIRTUAL_H - 16, COL_TEXT);

        UiMicro(stat_buf, 86, VIRTUAL_H - 16, COL_TEXT_DIM);
        UiMicro(clock_buf, VIRTUAL_W - 44, VIRTUAL_H - 16, COL_AMBER);
    }

    /* Left Desktop Icon Dock (7 crisp custom pixel-art icons) */
    for (int i = 0; i < MAX_APPS; i++) {
        const AppInfo *ai = DataGetApp(i);
        Rectangle ir = desktop_icon_rect(i, win_os);
        bool is_open = (g->open_app == (AppId)i);
        bool sel     = is_open || (g->open_app == APP_NONE && g->desktop_cursor == i) || GfxMouseInRect(ir);

        if (sel) {
            DrawRectangleRec(ir, (Color){14, 34, 56, 200});
            DrawRectangleLinesEx(ir, 1.0f, is_open ? COL_AMBER : acc);
        }
        GfxDrawAppIcon((AppId)i, (int)ir.x + 21, (int)ir.y + 3, sel, g->time_sec);
        int lw = UiMicroWidth(ai->short_name);
        UiMicro(ai->short_name, (int)ir.x + (int)ir.width / 2 - lw / 2, (int)ir.y + 28,
                sel ? COL_TEXT : COL_TEXT_DIM);
    }

    if (g->open_app == APP_NONE) {
        /* Idle Desktop: sleek Runner HUD widget + Active Contract widget on the right */
        const OriginInfo *oi = DataGetOrigin(g->origin);
        const GearInfo   *pc = DataGetPC(g->origin, g->pc_choice);

        Rectangle card = {350, win_os ? 28.0f : 42.0f, 274.0f, 266.0f};
        UiPanel(card, (Color){7, 13, 24, 218}, COL_BORDER, acc);

        /* Runner Portrait + Identity */
        Texture2D port = AssetsGetPortrait(g->origin);
        Rectangle pbox = {362, card.y + 12, 54, 72};
        if (port.id != 0) {
            DrawTexturePro(port, (Rectangle){0, 0, (float)port.width, (float)port.height},
                           pbox, (Vector2){0, 0}, 0.0f, WHITE);
        }
        DrawRectangleLinesEx(pbox, 1.0f, acc);

        UiMicro("NETRUNNER SESSION ACTIVE", 424, (int)card.y + 12, sec);
        UiText(oi->name, 424, (int)card.y + 24, 10, COL_TEXT);
        UiMicro(pc->name, 424, (int)card.y + 38, COL_CYAN);

        char stats_l[48];
        snprintf(stats_l, sizeof(stats_l), "RAM:%dG  ICE:%d  STL:%d",
                 g->stats.ram, g->stats.ice_break, g->stats.stealth);
        UiMicro(stats_l, 424, (int)card.y + 52, COL_TEXT_DIM);

        char prog_l[48];
        snprintf(prog_l, sizeof(prog_l), "BREACHES:%d  RECON:%d/4",
                 g->stats.hacks_done, g->stats.intel_tagged);
        UiMicro(prog_l, 424, (int)card.y + 66, COL_AMBER);

        /* Active Contract Highlight */
        DrawRectangle(362, (int)card.y + 94, 250, 1, COL_BORDER_DIM);
        int active_m = -1;
        for (int i = 0; i < MAX_MISSIONS; i++) {
            if (g->mission_states[i] == MISSION_ACTIVE) { active_m = i; break; }
        }
        if (active_m >= 0) {
            const MissionInfo *m = DataGetMission(active_m);
            UiMicro("ACTIVE CONTRACT:", 362, (int)card.y + 102, COL_AMBER);
            UiText(m->title, 362, (int)card.y + 114, 10, COL_TEXT);
            char obj[42];
            snprintf(obj, sizeof(obj), "%.39s", m->objective);
            UiMicro(obj, 362, (int)card.y + 130, COL_CYAN);
            char rew[44];
            snprintf(rew, sizeof(rew), "PAYOUT: %d ED  //  %s", m->reward, m->faction);
            UiMicro(rew, 362, (int)card.y + 144, COL_TEXT_DIM);
        } else {
            UiMicro("ALL CITY CONTRACTS CLEARED!", 362, (int)card.y + 110, COL_GREEN);
            UiMicro("YOU ARE THE GHOST IN NIGHT CITY.", 362, (int)card.y + 124, COL_TEXT_DIM);
        }

        /* Quick Launch Buttons */
        UiMicro("QUICK LAUNCH:", 362, (int)card.y + 168, COL_TEXT_MUTED);
        UiButton((Rectangle){362, 232, 122, 26}, "CITY GRID", "MAP",  false, acc);
        UiButton((Rectangle){492, 232, 122, 26}, "WATCHDOG",  "CAMS", false, COL_AMBER);
        UiButton((Rectangle){362, 266, 122, 26}, "TERMINAL",  "HACK", false, COL_GREEN);
        UiButton((Rectangle){492, 266, 122, 26}, "MESSAGES",  "JOBS", false, acc);

        /* Selected dock tooltip at bottom-left */
        const AppInfo *hi = DataGetApp(g->desktop_cursor);
        UiPanel((Rectangle){92, win_os ? 290.0f : 310.0f, 248.0f, 34.0f}, COL_PANEL, COL_BORDER_DIM, acc);
        UiMicro(hi->name, 100, win_os ? 296 : 316, COL_CYAN);
        UiMicro(hi->subtitle, 100, win_os ? 309 : 329, COL_TEXT_DIM);
        return;
    }

    /* Draw Open Application Window */
    Rectangle win = app_window_rect(win_os);
    const AppInfo *ai = DataGetApp((int)g->open_app);
    UiPanel(win, (Color){7, 13, 23, 244}, acc, acc);

    /* Title Bar */
    DrawRectangle((int)win.x + 1, (int)win.y + 1, (int)win.width - 2, 17,
                  win_os ? (Color){16, 36, 66, 255} : (Color){10, 22, 34, 255});
    DrawRectangle((int)win.x + 1, (int)win.y + 18, (int)win.width - 2, 1, COL_BORDER);

    char wtitle[80];
    snprintf(wtitle, sizeof(wtitle), "%s // %s", ai->name, ai->subtitle);
    UiMicro(wtitle, (int)win.x + 8, (int)win.y + 6, COL_TEXT);

    /* Window Close [X] button */
    Rectangle cb = app_close_rect(win);
    DrawRectangleRec(cb, GfxMouseInRect(cb) ? COL_CRIMSON : (Color){44, 20, 28, 255});
    DrawRectangleLinesEx(cb, 1.0f, COL_CRIMSON);
    UiMicro("X", (int)cb.x + 4, (int)cb.y + 3, COL_TEXT);

    Rectangle content = {win.x + 2, win.y + 19, win.width - 4, win.height - 21};

    switch (g->open_app) {
        case APP_MESSAGES: AppMessagesDraw(g, content); break;
        case APP_BROWSER:  AppBrowserDraw(g, content);  break;
        case APP_DARKNET:  AppDarknetDraw(g, content);  break;
        case APP_TERMINAL: AppTerminalDraw(g, content); break;
        case APP_CAMERAS:  AppCamerasDraw(g, content);  break;
        case APP_CITYMAP:  AppCityMapDraw(g, content);  break;
        case APP_SOCIAL:   AppSocialDraw(g, content);   break;
        default: break;
    }
}

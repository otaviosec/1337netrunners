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

static Rectangle desktop_icon_rect(int i, OsProfile os) {
    if (os == OS_FUJIN) {
        /* macOS-like centered bottom glass dock! */
        float total_w = (float)MAX_APPS * 52.0f;
        float start_x = ((float)VIRTUAL_W - total_w) * 0.5f;
        return (Rectangle){start_x + (float)i * 52.0f, VIRTUAL_H - 42.0f, 46.0f, 36.0f};
    }
    /* Left desktop icon column (HackOS & Doors) */
    float top_off = (os == OS_DOORS) ? 10.0f : 26.0f;
    return (Rectangle){12.0f, top_off + (float)i * 40.0f, 62.0f, 36.0f};
}

static Rectangle app_window_rect(OsProfile os) {
    if (os == OS_FUJIN) {
        return (Rectangle){48.0f, 24.0f, 544.0f, 286.0f};
    }
    if (os == OS_DOORS) {
        return (Rectangle){84.0f, 10.0f, 544.0f, 318.0f};
    }
    /* OS_HACKOS */
    return (Rectangle){84.0f, 26.0f, 544.0f, 322.0f};
}

static Rectangle app_close_rect(Rectangle win, OsProfile os) {
    if (os == OS_FUJIN) {
        /* macOS traffic-light red close button top-left! */
        return (Rectangle){win.x + 6.0f, win.y + 4.0f, 10.0f, 10.0f};
    }
    return (Rectangle){win.x + win.width - 18.0f, win.y + 3.0f, 14.0f, 13.0f};
}

static void open_app(GameState *g, AppId app) {
    g->open_app = app;
    g->app_cursor = 0;
    AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
}

void ScreenDesktopUpdate(GameState *g, float dt) {
    OsProfile os = g->settings.os_profile;
    Rectangle win = app_window_rect(os);

    /* Keep live procedural corporate world ticking in real time! */
    FacilityUpdate(&g->facility, dt);

    /* Desktop / Dock Icons */
    for (int i = 0; i < MAX_APPS; i++) {
        Rectangle ir = desktop_icon_rect(i, os);
        if (GfxMouseInRect(ir)) g->cursor_style = CURSOR_HAND;
        if (GfxClickedRect(ir)) {
            g->desktop_cursor = i;
            open_app(g, (AppId)i);
            return;
        }
        if (g->open_app == APP_NONE && GfxMouseInRect(ir) &&
            (GetMouseDelta().x != 0 || GetMouseDelta().y != 0) && g->desktop_cursor != i) {
            g->desktop_cursor = i;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
    }

    /* Quick OS Switch pill & Main Menu button */
    Rectangle menu_btn = (os == OS_DOORS)
        ? (Rectangle){6.0f, VIRTUAL_H - 22.0f, 66.0f, 18.0f}
        : (Rectangle){VIRTUAL_W - 64.0f, 3.0f, 58.0f, 14.0f};
    if (GfxMouseInRect(menu_btn)) g->cursor_style = CURSOR_HAND;
    if (GfxClickedRect(menu_btn)) {
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->cursor = 0;
        GameSetScreen(g, SCREEN_TITLE);
        return;
    }

    if (g->open_app == APP_NONE) {
        int prev = g->desktop_cursor;
        if (os == OS_FUJIN) {
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) g->desktop_cursor = (g->desktop_cursor + 1) % MAX_APPS;
            if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) g->desktop_cursor = (g->desktop_cursor + MAX_APPS - 1) % MAX_APPS;
        } else {
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) g->desktop_cursor = (g->desktop_cursor + 1) % MAX_APPS;
            if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) g->desktop_cursor = (g->desktop_cursor + MAX_APPS - 1) % MAX_APPS;
        }
        if (g->desktop_cursor != prev) AudioPlay(SFX_MOVE, g->settings.sfx_enabled);

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            open_app(g, (AppId)g->desktop_cursor);
            return;
        }

        /* Quick-launch cards on desktop widget */
        Rectangle q1 = {362, 224, 122, 24};
        Rectangle q2 = {492, 224, 122, 24};
        Rectangle q3 = {362, 254, 122, 24};
        Rectangle q4 = {492, 254, 122, 24};
        if (GfxMouseInRect(q1) || GfxMouseInRect(q2) || GfxMouseInRect(q3) || GfxMouseInRect(q4)) {
            g->cursor_style = CURSOR_HAND;
        }
        if (GfxClickedRect(q1)) { open_app(g, APP_CAMERAS);  return; }
        if (GfxClickedRect(q2)) { open_app(g, APP_BROWSER);  return; }
        if (GfxClickedRect(q3)) { open_app(g, APP_SETTINGS); return; }
        if (GfxClickedRect(q4)) { open_app(g, APP_TERMINAL); return; }

        if (IsKeyPressed(KEY_ESCAPE)) {
            AudioPlay(SFX_BACK, g->settings.sfx_enabled);
            g->cursor = 0;
            GameSetScreen(g, SCREEN_TITLE);
            return;
        }
        return;
    }

    /* Close window */
    Rectangle cb = app_close_rect(win, os);
    if (GfxMouseInRect(cb)) g->cursor_style = CURSOR_HAND;
    if (GfxClickedRect(cb) ||
        (IsKeyPressed(KEY_TAB) && !g->breach.active) ||
        (IsKeyPressed(KEY_ESCAPE) && !g->breach.active)) {
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->open_app = APP_NONE;
        return;
    }

    Rectangle content = {win.x + 2, win.y + 19, win.width - 4, win.height - 21};

    switch (g->open_app) {
        case APP_MESSAGES: AppMessagesUpdate(g, content);     break;
        case APP_BROWSER:  AppBrowserUpdate(g, content);      break;
        case APP_DARKNET:  AppDarknetUpdate(g, content);      break;
        case APP_TERMINAL: AppTerminalUpdate(g, dt, content); break;
        case APP_CAMERAS:  AppCamerasUpdate(g, dt, content);  break;
        case APP_CITYMAP:  AppCityMapUpdate(g, content);      break;
        case APP_SETTINGS: AppSettingsUpdate(g, content);     break;
        case APP_SOCIAL:   AppSocialUpdate(g, content);       break;
        default: break;
    }
}

static void draw_os_chrome(const GameState *g) {
    OsProfile os = g->settings.os_profile;
    Color acc = UiThemeAccent(g);

    char clock_buf[16];
    int mins = 23 * 60 + 14 + (int)(g->time_sec / 6.0f);
    snprintf(clock_buf, sizeof(clock_buf), "%02d:%02d", (mins / 60) % 24, mins % 60);

    char stat_buf[96];
    snprintf(stat_buf, sizeof(stat_buf), "ED:%d  CRED:%d  RAM:%dG  HEAT:%d%%",
             g->stats.credits, g->stats.cred, g->stats.ram, g->stats.heat);

    if (os == OS_HACKOS) {
        /* HackOS (Kali Linux parallel): Sleek pentest top tiling bar */
        DrawRectangle(0, 0, VIRTUAL_W, 20, (Color){5, 11, 18, 242});
        DrawRectangle(0, 20, VIRTUAL_W, 1, COL_CYAN);
        UiBadge(6, 4, "HACKOS // KALI", COL_CYAN, (Color){8, 24, 34, 255});
        UiMicro(stat_buf, 114, 6, COL_TEXT_DIM);
        UiMicro(clock_buf, VIRTUAL_W - 108, 6, COL_GREEN);

        Rectangle mb = {VIRTUAL_W - 64, 3, 58, 14};
        DrawRectangleRec(mb, GfxMouseInRect(mb) ? COL_PANEL_HI : COL_PANEL);
        DrawRectangleLinesEx(mb, 1.0f, COL_BORDER);
        UiMicro("MENU", (int)mb.x + 16, (int)mb.y + 4, COL_AMBER);
    } else if (os == OS_DOORS) {
        /* Doors (Windows parallel): Bottom frosted-pixel taskbar */
        DrawRectangle(0, VIRTUAL_H - 26, VIRTUAL_W, 26, (Color){7, 13, 24, 248});
        DrawRectangle(0, VIRTUAL_H - 26, VIRTUAL_W, 1, COL_BLUE);

        Rectangle sb = {6, VIRTUAL_H - 22, 66, 18};
        DrawRectangleRec(sb, GfxMouseInRect(sb) ? COL_PANEL_HI : (Color){16, 42, 78, 255});
        DrawRectangleLinesEx(sb, 1.0f, COL_BLUE);
        /* 4-pane Doors logo pixel glyph */
        DrawRectangle(11, VIRTUAL_H - 17, 3, 3, COL_CYAN);
        DrawRectangle(15, VIRTUAL_H - 17, 3, 3, COL_BLUE);
        DrawRectangle(11, VIRTUAL_H - 13, 3, 3, COL_BLUE);
        DrawRectangle(15, VIRTUAL_H - 13, 3, 3, COL_AMBER);
        UiMicro("DOORS", 23, VIRTUAL_H - 16, COL_TEXT);

        UiMicro(stat_buf, 84, VIRTUAL_H - 16, COL_TEXT_DIM);
        UiMicro(clock_buf, VIRTUAL_W - 44, VIRTUAL_H - 16, COL_AMBER);
    } else {
        /* Fujin (macOS parallel): Translucent top menu bar + centered bottom glass dock */
        DrawRectangle(0, 0, VIRTUAL_W, 19, (Color){14, 15, 26, 232});
        DrawRectangle(0, 19, VIRTUAL_W, 1, (Color){120, 108, 175, 160});
        UiMicro("FUJIN OS", 10, 6, COL_VIOLET);
        UiMicro("FILE  EDIT  NET  HIJACK", 70, 6, COL_SILVER);
        UiMicro(stat_buf, 234, 6, COL_TEXT_DIM);
        UiMicro(clock_buf, VIRTUAL_W - 106, 6, COL_SILVER);

        Rectangle mb = {VIRTUAL_W - 64, 3, 58, 13};
        DrawRectangleRec(mb, GfxMouseInRect(mb) ? COL_PANEL_HI : (Color){26, 24, 44, 240});
        DrawRectangleLinesEx(mb, 1.0f, acc);
        UiMicro("MENU", (int)mb.x + 16, (int)mb.y + 3, COL_SILVER);

        /* Dock glass tray */
        float total_w = (float)MAX_APPS * 52.0f + 16.0f;
        float dx = ((float)VIRTUAL_W - total_w) * 0.5f;
        DrawRectangle((int)dx, VIRTUAL_H - 45, (int)total_w, 42, (Color){14, 16, 28, 215});
        DrawRectangleLines((int)dx, VIRTUAL_H - 45, (int)total_w, 42, (Color){130, 120, 190, 160});
    }
}

void ScreenDesktopDraw(const GameState *g) {
    OsProfile os = g->settings.os_profile;
    Color acc    = UiThemeAccent(g);
    Color sec    = UiThemeSecondary(g);

    /* User-selected realistic pixel-art wallpaper! */
    GfxDrawBackdrop(AssetsGetWallpaper(g->settings.wallpaper_idx), 0.14f);
    if (g->settings.rain_fx) {
        GfxDrawRain(g->time_sec, 0.55f, (Rectangle){0, 0, VIRTUAL_W, VIRTUAL_H});
    }
    GfxDrawVignette(0.50f);

    draw_os_chrome(g);

    /* Draw 8 App Icons (Desktop column for HackOS/Doors, Centered Dock for Fujin) */
    for (int i = 0; i < MAX_APPS; i++) {
        const AppInfo *ai = DataGetApp(i);
        Rectangle ir = desktop_icon_rect(i, os);
        bool is_open = (g->open_app == (AppId)i);
        bool sel     = is_open || (g->open_app == APP_NONE && g->desktop_cursor == i) || GfxMouseInRect(ir);

        if (sel) {
            DrawRectangleRec(ir, (Color){14, 34, 56, 200});
            DrawRectangleLinesEx(ir, 1.0f, is_open ? COL_AMBER : acc);
        }
        GfxDrawAppIcon((AppId)i, (int)ir.x + (int)ir.width / 2 - 11, (int)ir.y + 2, sel, g->time_sec);
        int lw = UiMicroWidth(ai->short_name);
        UiMicro(ai->short_name, (int)ir.x + (int)ir.width / 2 - lw / 2, (int)ir.y + 26,
                sel ? COL_TEXT : COL_TEXT_DIM);
    }

    if (g->open_app == APP_NONE) {
        const OriginInfo *oi = DataGetOrigin(g->origin);
        const GearInfo   *pc = DataGetPC(g->origin, g->pc_choice);

        Rectangle card = {350, (os == OS_DOORS) ? 24.0f : 34.0f, 274.0f, 256.0f};
        UiPanel(card, (Color){7, 13, 24, 220}, COL_BORDER, acc);

        Texture2D port = AssetsGetPortrait(g->origin);
        Rectangle pbox = {362, card.y + 12, 54, 72};
        if (port.id != 0) {
            DrawTexturePro(port, (Rectangle){0, 0, (float)port.width, (float)port.height},
                           pbox, (Vector2){0, 0}, 0.0f, WHITE);
        }
        DrawRectangleLinesEx(pbox, 1.0f, acc);

        UiMicro(UiOsName(os), 424, (int)card.y + 12, sec);
        UiText(oi->name, 424, (int)card.y + 24, 10, COL_TEXT);
        UiMicro(pc->name, 424, (int)card.y + 38, acc);

        char stats_l[48];
        snprintf(stats_l, sizeof(stats_l), "RAM:%dG  ICE:%d  STL:%d",
                 g->stats.ram, g->stats.ice_break, g->stats.stealth);
        UiMicro(stats_l, 424, (int)card.y + 52, COL_TEXT_DIM);

        char prog_l[48];
        snprintf(prog_l, sizeof(prog_l), "KILLS:%d  KO:%d  DISM:%d",
                 g->stats.guards_killed, g->stats.guards_knocked_out, g->stats.limbs_severed);
        UiMicro(prog_l, 424, (int)card.y + 66, COL_AMBER);

        DrawRectangle(362, (int)card.y + 92, 250, 1, COL_BORDER_DIM);
        UiMicro("LIVE PROCEDURAL CORP TARGET:", 362, (int)card.y + 100, COL_AMBER);
        UiText(g->facility.corp_name, 362, (int)card.y + 112, 10, COL_TEXT);
        UiMicro(g->facility.floor_label, 362, (int)card.y + 127, COL_CYAN);
        UiMicro("OPEN WATCHDOG -> SELECT GUARD -> HIJACK", 362, (int)card.y + 140, COL_GREEN);

        UiMicro("QUICK LAUNCH:", 362, (int)card.y + 162, COL_TEXT_MUTED);
        UiButton((Rectangle){362, 224, 122, 24}, "WATCHDOG", "HIJACK", false, COL_AMBER);
        UiButton((Rectangle){492, 224, 122, 24}, "NETFLOW",  "WEB",    false, acc);
        UiButton((Rectangle){362, 254, 122, 24}, "SYSTEM",   "OS/WP",  false, COL_VIOLET);
        UiButton((Rectangle){492, 254, 122, 24}, "TERMINAL", "HACK",   false, COL_GREEN);

        /* Selected app tooltip */
        const AppInfo *hi = DataGetApp(g->desktop_cursor);
        int ty = (os == OS_FUJIN) ? 268 : (os == OS_DOORS ? 290 : 310);
        UiPanel((Rectangle){92, (float)ty, 248.0f, 34.0f}, COL_PANEL, COL_BORDER_DIM, acc);
        UiMicro(hi->name, 100, ty + 6, acc);
        UiMicro(hi->subtitle, 100, ty + 19, COL_TEXT_DIM);
        return;
    }

    /* Open Application Window with OS-specific titlebar style! */
    Rectangle win = app_window_rect(os);
    const AppInfo *ai = DataGetApp((int)g->open_app);
    UiPanel(win, (Color){7, 13, 23, 245}, acc, acc);

    Color bar_bg = (os == OS_DOORS) ? (Color){16, 38, 72, 255}
                 : (os == OS_FUJIN ? (Color){24, 22, 42, 255} : (Color){9, 22, 32, 255});
    DrawRectangle((int)win.x + 1, (int)win.y + 1, (int)win.width - 2, 17, bar_bg);
    DrawRectangle((int)win.x + 1, (int)win.y + 18, (int)win.width - 2, 1, COL_BORDER);

    char wtitle[80];
    snprintf(wtitle, sizeof(wtitle), "%s // %s", ai->name, ai->subtitle);

    if (os == OS_FUJIN) {
        /* Fujin (macOS) traffic-light buttons on top-left! */
        DrawCircle((int)win.x + 11, (int)win.y + 9, 3.5f, COL_CRIMSON);
        DrawCircle((int)win.x + 22, (int)win.y + 9, 3.5f, COL_AMBER);
        DrawCircle((int)win.x + 33, (int)win.y + 9, 3.5f, COL_GREEN);
        UiMicro(wtitle, (int)win.x + 48, (int)win.y + 6, COL_TEXT);
    } else {
        UiMicro(wtitle, (int)win.x + 8, (int)win.y + 6, COL_TEXT);
        if (os == OS_DOORS) {
            /* Doors (Windows) minimize + maximize decorative buttons */
            DrawRectangle((int)(win.x + win.width - 48), (int)win.y + 3, 13, 13, (Color){20, 34, 54, 255});
            DrawRectangleLines((int)(win.x + win.width - 48), (int)win.y + 3, 13, 13, COL_BORDER);
            UiMicro("_", (int)(win.x + win.width - 44), (int)win.y + 5, COL_TEXT_DIM);

            DrawRectangle((int)(win.x + win.width - 33), (int)win.y + 3, 13, 13, (Color){20, 34, 54, 255});
            DrawRectangleLines((int)(win.x + win.width - 33), (int)win.y + 3, 13, 13, COL_BORDER);
            DrawRectangleLines((int)(win.x + win.width - 30), (int)win.y + 6, 7, 7, COL_TEXT_DIM);
        }
        Rectangle cb = app_close_rect(win, os);
        DrawRectangleRec(cb, GfxMouseInRect(cb) ? COL_CRIMSON : (Color){44, 20, 28, 255});
        DrawRectangleLinesEx(cb, 1.0f, COL_CRIMSON);
        UiMicro("X", (int)cb.x + 4, (int)cb.y + 3, COL_TEXT);
    }

    Rectangle content = {win.x + 2, win.y + 19, win.width - 4, win.height - 21};

    switch (g->open_app) {
        case APP_MESSAGES: AppMessagesDraw(g, content); break;
        case APP_BROWSER:  AppBrowserDraw(g, content);  break;
        case APP_DARKNET:  AppDarknetDraw(g, content);  break;
        case APP_TERMINAL: AppTerminalDraw(g, content); break;
        case APP_CAMERAS:  AppCamerasDraw(g, content);  break;
        case APP_CITYMAP:  AppCityMapDraw(g, content);  break;
        case APP_SETTINGS: AppSettingsDraw(g, content); break;
        case APP_SOCIAL:   AppSocialDraw(g, content);   break;
        default: break;
    }
}

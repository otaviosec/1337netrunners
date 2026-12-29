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

static int wrap_cursor(int cur, int count, bool *moved) {
    int prev = cur;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) cur = (cur + 1) % count;
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) cur = (cur + count - 1) % count;
    if (moved) *moved = (cur != prev);
    return cur;
}

static Rectangle title_btn_rect(int i) {
    return (Rectangle){34.0f, 152.0f + (float)i * 32.0f, 224.0f, 26.0f};
}

void ScreenTitleUpdate(GameState *g) {
    bool moved = false;
    g->cursor = wrap_cursor(g->cursor, 5, &moved);
    if (moved) AudioPlay(SFX_MOVE, g->settings.sfx_enabled);

    int activate = -1;
    for (int i = 0; i < 5; i++) {
        Rectangle r = title_btn_rect(i);
        if (GfxMouseInRect(r)) {
            g->cursor_style = CURSOR_HAND;
            if ((GetMouseDelta().x != 0 || GetMouseDelta().y != 0) && g->cursor != i) {
                g->cursor = i;
                AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
            }
        }
        if (GfxClickedRect(r)) activate = i;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) activate = g->cursor;

    if (activate >= 0) {
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
        switch (activate) {
            case 0:
                GameSetScreen(g, SCREEN_DESKTOP);
                break;
            case 1:
                g->cursor = (int)g->origin;
                GameSetScreen(g, SCREEN_BACKGROUND);
                break;
            case 2:
                g->cursor = 0;
                GameSetScreen(g, SCREEN_OPTIONS);
                break;
            case 3:
                g->cursor = 0;
                GameSetScreen(g, SCREEN_NETWORK);
                break;
            case 4:
#ifdef __EMSCRIPTEN__
                GameNotify(g, "BROWSER SESSION ACTIVE // CLOSE TAB TO DISCONNECT");
#else
                g->quit_requested = true;
#endif
                break;
        }
    }
}

void ScreenTitleDraw(const GameState *g) {
    Color acc = UiThemeAccent(g);

    GfxDrawBackdrop(AssetsGet(ASSET_BG_TITLE), 0.14f);
    GfxDrawSkylineTraffic(g->time_sec);
    if (g->settings.rain_fx) {
        GfxDrawRain(g->time_sec, 1.0f, (Rectangle){0, 0, VIRTUAL_W, VIRTUAL_H});
    }
    GfxDrawVignette(0.75f);

    DrawRectangleGradientH(0, 0, 320, VIRTUAL_H, (Color){4, 8, 15, 215}, (Color){4, 8, 15, 0});

    UiMicro("BUILD 3.0 // OBJECT ENGINE // HACKOS + DOORS + FUJIN", 34, 14, COL_TEXT_DIM);
    float blink = 0.5f + 0.5f * sinf(g->time_sec * 3.5f);
    DrawRectangle(VIRTUAL_W - 124, 14, 5, 5, blink > 0.5f ? COL_GREEN : COL_TEAL);
    UiMicro(g->cloud_signed_in ? "GOOGLE CLOUD SYNC" : "CITY NET ONLINE", VIRTUAL_W - 114, 13, COL_GREEN);

    DrawRectangle(34, 42, 4, 62, acc);
    DrawRectangle(40, 42, 2, 24, COL_AMBER);
    UiText("1337", 50, 40, 20, acc);
    UiText("NETRUNNERS", 50, 62, 20, COL_TEXT);
    UiMicro("THE CITY IS A MACHINE. YOU ARE THE GHOST IN ITS WIRES.", 50, 88, COL_AMBER);
    UiMicro("CYBERPUNK NETRUNNER RPG // NEURAL HIJACK FPS", 50, 100, COL_TEXT_DIM);

    DrawRectangle(34, 120, 224, 1, COL_BORDER);
    int gx = 34 + (int)(fmodf(g->time_sec * 42.0f, 196.0f));
    DrawRectangle(gx, 120, 28, 1, acc);

    static const char *kLabels[5] = {
        "CONTINUE SESSION",
        "NEW RUNNER",
        "SYSTEM OPTIONS",
        "GLOBAL NET LOBBY",
        "DISCONNECT"
    };
    static const char *kTags[5] = {
        "JACK IN", "CREATE", "OS/GFX", "MULTI", "EXIT"
    };

    for (int i = 0; i < 5; i++) {
        UiButton(title_btn_rect(i), kLabels[i], kTags[i], g->cursor == i, acc);
    }

    Rectangle card = {394, 244, 226, 86};
    UiPanel(card, (Color){6, 12, 22, 200}, COL_BORDER_DIM, COL_AMBER);
    char osline[48];
    snprintf(osline, sizeof(osline), "OS: %s", UiOsName(g->settings.os_profile));
    UiMicro(osline, 404, 252, COL_AMBER);
    UiMicro("CORP ENGINE: REAL-TIME PROCEDURAL", 404, 265, COL_CYAN);
    UiMicro("CCTV -> HIJACK GUARD -> 1ST PERSON", 404, 277, COL_TEXT_DIM);
    UiMicro("MANTIS BLADES / CRIT OPTICS / KO", 404, 289, COL_TEXT_DIM);
    if (g->cloud_signed_in && g->cloud_user[0]) {
        char cu[48];
        snprintf(cu, sizeof(cu), "USER: %.28s", g->cloud_user);
        UiMicro(cu, 404, 308, COL_GREEN);
    } else {
        UiMicro("MOUSE CUSTOM + FULLSCREEN READY", 404, 308, COL_TEXT_MUTED);
    }

    UiFooterHint("MOUSE OR ARROWS + ENTER: PLAY   F11: FULLSCREEN", "1337-NETRUNNERS // C11 ENGINE");
}

/* ========================= OPTIONS SCREEN ========================= */

static Rectangle opt_btn_rect(int i) {
    return (Rectangle){96.0f, 64.0f + (float)i * 36.0f, 448.0f, 28.0f};
}

void ScreenOptionsUpdate(GameState *g) {
    bool moved = false;
    g->cursor = wrap_cursor(g->cursor, 7, &moved);
    if (moved) AudioPlay(SFX_MOVE, g->settings.sfx_enabled);

    int toggle_idx = -1;
    int dir = IsKeyPressed(KEY_RIGHT) ? 1 : (IsKeyPressed(KEY_LEFT) ? -1 : 0);

    for (int i = 0; i < 7; i++) {
        Rectangle r = opt_btn_rect(i);
        if (GfxMouseInRect(r)) {
            g->cursor_style = CURSOR_HAND;
            if ((GetMouseDelta().x != 0 || GetMouseDelta().y != 0) && g->cursor != i) {
                g->cursor = i;
                AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
            }
        }
        if (GfxClickedRect(r)) toggle_idx = i;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) toggle_idx = g->cursor;
    if (dir != 0 && g->cursor < 6) toggle_idx = g->cursor;

    if (toggle_idx >= 0) {
        switch (toggle_idx) {
            case 0:
                g->settings.os_profile = (OsProfile)((g->settings.os_profile + (dir < 0 ? OS_COUNT - 1 : 1)) % OS_COUNT);
                AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
                break;
            case 1:
                g->settings.wallpaper_idx = (g->settings.wallpaper_idx + (dir < 0 ? MAX_WALLPAPERS - 1 : 1)) % MAX_WALLPAPERS;
                AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
                break;
            case 2:
                g->settings.crt_scanlines = !g->settings.crt_scanlines;
                AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
                break;
            case 3:
                g->settings.rain_fx = !g->settings.rain_fx;
                AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
                break;
            case 4:
                g->settings.sfx_enabled = !g->settings.sfx_enabled;
                if (g->settings.sfx_enabled) AudioPlay(SFX_SELECT, true);
                break;
            case 5:
                g->settings.difficulty = (g->settings.difficulty + (dir < 0 ? 2 : 1)) % 3;
                AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
                break;
            case 6:
                AudioPlay(SFX_BACK, g->settings.sfx_enabled);
                g->cursor = 2;
                GameSetScreen(g, SCREEN_TITLE);
                break;
        }
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_TAB)) {
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->cursor = 2;
        GameSetScreen(g, SCREEN_TITLE);
    }
}

void ScreenOptionsDraw(const GameState *g) {
    Color acc = UiThemeAccent(g);
    GfxDrawBackdrop(AssetsGetWallpaper(g->settings.wallpaper_idx), 0.45f);
    if (g->settings.rain_fx) GfxDrawRain(g->time_sec, 0.50f, (Rectangle){0, 0, VIRTUAL_W, VIRTUAL_H});
    GfxDrawVignette(0.7f);

    UiHeader("SYSTEM CONFIGURATION // OS & APPEARANCE", g);

    static const char *kDiff[3] = {"RUNNER (STD)", "GHOST (HARD)", "BLACK-ICE (EXTREME)"};
    char os_val[48];
    snprintf(os_val, sizeof(os_val), "< %s >", UiOsName(g->settings.os_profile));
    char wp_val[48];
    snprintf(wp_val, sizeof(wp_val), "< %s >", DataGetWallpaper(g->settings.wallpaper_idx)->name);

    const char *labels[7] = {
        "OPERATING SYSTEM",
        "DESKTOP WALLPAPER",
        "CRT SCANLINE FILTER",
        "ATMOSPHERIC RAIN FX",
        "SYNTH AUDIO SFX",
        "BREACH ICE DIFFICULTY",
        "RETURN TO MAIN MENU"
    };
    const char *vals[7] = {
        os_val,
        wp_val,
        g->settings.crt_scanlines ? "< ENABLED >" : "< OFF >",
        g->settings.rain_fx ? "< ENABLED >" : "< OFF >",
        g->settings.sfx_enabled ? "< ENABLED >" : "< MUTED >",
        kDiff[g->settings.difficulty],
        "ESC"
    };

    for (int i = 0; i < 7; i++) {
        UiButton(opt_btn_rect(i), labels[i], vals[i], g->cursor == i, i == 6 ? COL_AMBER : acc);
    }

    UiFooterHint("HACKOS (KALI)  //  DOORS (WINDOWS)  //  FUJIN (MACOS)", "ESC: BACK TO TITLE");
}

/* ========================= NETWORK LOBBY SCREEN ========================= */

static const char *kCities[4] = {"NIGHT CITY", "NEO-KYOTO", "SAO PAULO-9", "NEW BERLIN"};

void ScreenNetworkUpdate(GameState *g) {
    bool moved = false;
    g->cursor = wrap_cursor(g->cursor, 3, &moved);
    if (moved) AudioPlay(SFX_MOVE, g->settings.sfx_enabled);

    int activate = -1;
    for (int i = 0; i < 3; i++) {
        Rectangle r = {44.0f, 150.0f + (float)i * 38.0f, 260.0f, 30.0f};
        if (GfxMouseInRect(r)) {
            g->cursor_style = CURSOR_HAND;
            if ((GetMouseDelta().x != 0 || GetMouseDelta().y != 0) && g->cursor != i) {
                g->cursor = i;
                AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
            }
        }
        if (GfxClickedRect(r)) activate = i;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) activate = g->cursor;

    if (g->cursor == 1 && (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT))) {
        g->sub_cursor = (g->sub_cursor + (IsKeyPressed(KEY_RIGHT) ? 1 : 3)) % 4;
        snprintf(g->city_name, sizeof(g->city_name), "%s", kCities[g->sub_cursor]);
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    if (activate == 0) {
        AudioPlay(SFX_SCAN, g->settings.sfx_enabled);
        GameTriggerCloudSync(g, true);
    } else if (activate == 1) {
        g->sub_cursor = (g->sub_cursor + 1) % 4;
        snprintf(g->city_name, sizeof(g->city_name), "%s", kCities[g->sub_cursor]);
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
    } else if (activate == 2 || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_TAB)) {
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->cursor = 3;
        GameSetScreen(g, SCREEN_TITLE);
    }
}

void ScreenNetworkDraw(const GameState *g) {
    Color acc = UiThemeAccent(g);
    GfxDrawBackdrop(AssetsGet(ASSET_BG_CITYMAP), 0.55f);
    GfxDrawVignette(0.75f);

    UiHeader("GLOBAL NET // GOOGLE CLOUD & CITY RELAY", g);

    UiPanel((Rectangle){44, 56, 260, 78}, COL_PANEL, COL_BORDER, acc);
    UiText("CLOUD UPLINK & CITIES", 56, 66, 10, COL_TEXT);
    UiMicro("SYNC YOUR RUNNER PROFILE VIA", 56, 84, COL_TEXT_DIM);
    UiMicro("GOOGLE ACCOUNT + FIRESTORE DB.", 56, 95, COL_TEXT_DIM);
    UiMicro(g->cloud_signed_in ? "STATUS: SIGNED IN WITH GOOGLE" : "STATUS: LOCAL SESSION", 56, 112,
            g->cloud_signed_in ? COL_GREEN : COL_AMBER);

    char city_tag[40];
    snprintf(city_tag, sizeof(city_tag), "< %s >", g->city_name);
    UiButton((Rectangle){44, 150, 260, 30}, "GOOGLE CLOUD SYNC", "AUTH", g->cursor == 0, COL_GREEN);
    UiButton((Rectangle){44, 188, 260, 30}, "TARGET CITY", city_tag, g->cursor == 1, acc);
    UiButton((Rectangle){44, 226, 260, 30}, "RETURN TO TITLE", "ESC", g->cursor == 2, COL_AMBER);

    Rectangle rad = {334, 56, 266, 242};
    UiPanel(rad, COL_PANEL_DARK, COL_BORDER, COL_TEAL);
    UiMicro("SIGNAL TOPOLOGY // ONLINE", 346, 66, COL_CYAN);

    int cx = 467, cy = 166;
    DrawCircleLines(cx, cy, 68.0f, COL_BORDER_DIM);
    DrawCircleLines(cx, cy, 46.0f, COL_BORDER_DIM);
    DrawCircleLines(cx, cy, 24.0f, COL_BORDER);
    DrawLine(cx - 72, cy, cx + 72, cy, COL_BORDER_DIM);
    DrawLine(cx, cy - 72, cx, cy + 72, COL_BORDER_DIM);

    float ang = g->time_sec * 1.4f;
    DrawLine(cx, cy, cx + (int)(cosf(ang) * 68.0f), cy + (int)(sinf(ang) * 68.0f), acc);

    static const int px[4] = {-36, 28, -18, 42};
    static const int py[4] = {-22, -32, 34, 18};
    for (int i = 0; i < 4; i++) {
        bool sel = (i == g->sub_cursor);
        DrawRectangle(cx + px[i] - 2, cy + py[i] - 2, 5, 5, sel ? COL_AMBER : COL_CYAN);
        UiMicro(kCities[i], cx + px[i] + 6, cy + py[i] - 3, sel ? COL_AMBER : COL_TEXT_DIM);
    }

    UiMicro(g->cloud_status, 346, 264, COL_CYAN);
    UiMicro("PROCEDURAL CORPS ACTIVE IN WATCHDOG", 346, 278, COL_GREEN);

    UiFooterHint("LEFT/RIGHT: SWITCH CITY   ENTER: GOOGLE SYNC", "ESC: BACK");
}

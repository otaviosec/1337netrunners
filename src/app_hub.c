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

/* ========================= MESSAGES / CONTRACTS ========================= */

void AppMessagesUpdate(GameState *g, Rectangle win) {
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        g->app_cursor = (g->app_cursor + 1) % MAX_MISSIONS;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        g->app_cursor = (g->app_cursor + MAX_MISSIONS - 1) % MAX_MISSIONS;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    for (int i = 0; i < MAX_MISSIONS; i++) {
        Rectangle r = {win.x + 8.0f, win.y + 8.0f + (float)i * 42.0f, 214.0f, 36.0f};
        if (GfxMouseInRect(r)) g->cursor_style = CURSOR_HAND;
        if (GfxClickedRect(r)) {
            g->app_cursor = i;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
    }

    const MissionInfo *m = DataGetMission(g->app_cursor);
    MissionState st = g->mission_states[g->app_cursor];

    Rectangle act_btn = {win.x + 236.0f, win.y + 206.0f, 138.0f, 28.0f};
    Rectangle cam_btn = {win.x + 382.0f, win.y + 206.0f, 138.0f, 28.0f};
    if (GfxMouseInRect(act_btn) || GfxMouseInRect(cam_btn)) g->cursor_style = CURSOR_HAND;

    if ((IsKeyPressed(KEY_ENTER) || GfxClickedRect(act_btn))) {
        if (st == MISSION_AVAILABLE) {
            g->mission_states[g->app_cursor] = MISSION_ACTIVE;
            AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
            GameNotify(g, "CONTRACT ACCEPTED // TARGET MARKED ON CITY GRID");
        } else if (st == MISSION_ACTIVE) {
            g->selected_node = m->target_node;
            AppTerminalStartBreach(g, m->target_node);
        }
    }

    if (GfxClickedRect(cam_btn)) {
        uint32_t seed = 0x5150u + (uint32_t)(m->target_corp * 997);
        FacilityGenerate(&g->facility, seed, m->target_corp);
        g->cam.active_cam = 0;
        g->cam.selected_guard = 0;
        g->open_app = APP_CAMERAS;
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
    }
}

void AppMessagesDraw(const GameState *g, Rectangle win) {
    Color acc = UiThemeAccent(g);
    int wx = (int)win.x, wy = (int)win.y;

    for (int i = 0; i < MAX_MISSIONS; i++) {
        const MissionInfo *m = DataGetMission(i);
        MissionState st = g->mission_states[i];
        Rectangle r = {win.x + 8.0f, win.y + 8.0f + (float)i * 42.0f, 214.0f, 36.0f};
        bool sel = (i == g->app_cursor);
        Color sc = (st == MISSION_COMPLETED) ? COL_GREEN : (st == MISSION_ACTIVE ? COL_AMBER : COL_TEXT_DIM);

        UiPanel(r, sel ? COL_PANEL_HI : COL_PANEL, sel ? acc : COL_BORDER, sc);
        char short_t[26];
        snprintf(short_t, sizeof(short_t), "%.23s", m->title);
        UiMicro(short_t, (int)r.x + 8, (int)r.y + 6, sel ? COL_TEXT : COL_TEXT_DIM);

        const char *badge = (st == MISSION_COMPLETED) ? "DONE" : (st == MISSION_ACTIVE ? "ACTIVE" : "OPEN");
        UiMicro(badge, (int)(r.x + r.width) - 38, (int)r.y + 6, sc);

        char rew[32];
        snprintf(rew, sizeof(rew), "%d ED // %s", m->reward, m->faction);
        UiMicro(rew, (int)r.x + 8, (int)r.y + 20, COL_TEXT_MUTED);
    }

    const MissionInfo *m = DataGetMission(g->app_cursor);
    MissionState st = g->mission_states[g->app_cursor];
    const NodeInfo *node = DataGetNode(m->target_node);

    UiPanel((Rectangle){win.x + 228, win.y + 8, 302, 250}, COL_PANEL_DARK, COL_BORDER, acc);
    UiMicro("ENCRYPTED CONTRACT BRIEF", wx + 240, wy + 18, COL_AMBER);
    UiText(m->title, wx + 240, wy + 30, 10, COL_TEXT);
    UiMicro(m->fixer, wx + 240, wy + 44, COL_CYAN);
    DrawRectangle(wx + 240, wy + 58, 278, 1, COL_BORDER_DIM);

    const char *s = m->brief;
    int pos = 0;
    for (int line = 0; line < 3 && s[pos]; line++) {
        char buf[46] = {0};
        int len = 0;
        while (s[pos + len] && len < 42) len++;
        if (s[pos + len] != '\0') {
            int cut = len;
            while (cut > 0 && s[pos + cut] != ' ') cut--;
            if (cut > 0) len = cut;
        }
        for (int k = 0; k < len && k < 45; k++) buf[k] = s[pos + k];
        pos += len;
        if (s[pos] == ' ') pos++;
        UiMicro(buf, wx + 240, wy + 68 + line * 13, COL_TEXT);
    }

    DrawRectangle(wx + 240, wy + 114, 278, 1, COL_BORDER_DIM);
    UiMicro("OBJECTIVE:", wx + 240, wy + 122, COL_AMBER);
    UiMicro(m->objective, wx + 240, wy + 134, COL_CYAN);

    char ninfo[64];
    snprintf(ninfo, sizeof(ninfo), "TARGET NODE: %s (%s) // SEC L%d", node->code, node->ip, node->security);
    UiMicro(ninfo, wx + 240, wy + 154, COL_TEXT_DIM);

    char rinfo[64];
    snprintf(rinfo, sizeof(rinfo), "PAYOUT: %d ED  +  %d STREET CRED", m->reward, m->cred_reward);
    UiMicro(rinfo, wx + 240, wy + 170, COL_GREEN);

    const char *act_label = (st == MISSION_AVAILABLE) ? "ACCEPT JOB"
                          : (st == MISSION_ACTIVE ? "BREACH TARGET" : "COMPLETED");
    UiButton((Rectangle){win.x + 236, win.y + 206, 138, 28}, act_label,
             st == MISSION_COMPLETED ? "OK" : "GO", st != MISSION_COMPLETED,
             st == MISSION_ACTIVE ? COL_AMBER : COL_GREEN);
    UiButton((Rectangle){win.x + 382, win.y + 206, 138, 28}, "CORP CCTV", "HIJACK", false, COL_CRIMSON);
    UiMicro("ENTER: ACTION  //  ESC OR TAB: CLOSE", wx + 240, wy + 242, COL_TEXT_MUTED);
}

/* ========================= CITY MAP (TACTICAL GRID) ========================= */

void AppCityMapUpdate(GameState *g, Rectangle win) {
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        g->selected_node = (g->selected_node + 1) % MAX_NODES;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        g->selected_node = (g->selected_node + MAX_NODES - 1) % MAX_NODES;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    Rectangle map_area = {win.x + 6, win.y + 6, win.width - 12, 186};
    for (int i = 0; i < MAX_NODES; i++) {
        const NodeInfo *n = DataGetNode(i);
        float nx = map_area.x + ((float)n->map_x / (float)VIRTUAL_W) * map_area.width;
        float ny = map_area.y + ((float)n->map_y / (float)VIRTUAL_H) * map_area.height;
        Rectangle hit = {nx - 14, ny - 14, 28, 28};
        if (GfxMouseInRect(hit)) g->cursor_style = CURSOR_HAND;
        if (GfxClickedRect(hit)) {
            if (g->selected_node == i) {
                AppTerminalStartBreach(g, i);
                return;
            }
            g->selected_node = i;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
    }

    Rectangle jack_btn = {win.x + 372, win.y + 206, 152, 26};
    Rectangle cctv_btn = {win.x + 372, win.y + 236, 152, 24};
    if (GfxMouseInRect(jack_btn) || GfxMouseInRect(cctv_btn)) g->cursor_style = CURSOR_HAND;

    if (IsKeyPressed(KEY_ENTER) || GfxClickedRect(jack_btn)) {
        AppTerminalStartBreach(g, g->selected_node);
    } else if (GfxClickedRect(cctv_btn)) {
        FacilityGenerate(&g->facility, 0x1337u + (uint32_t)(g->selected_node * 4099), g->selected_node);
        g->cam.active_cam = 0;
        g->cam.selected_guard = 0;
        g->open_app = APP_CAMERAS;
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
    }
}

void AppCityMapDraw(const GameState *g, Rectangle win) {
    Rectangle map_area = {win.x + 6, win.y + 6, win.width - 12, 186};
    Texture2D mtex = AssetsGet(ASSET_BG_CITYMAP);
    if (mtex.id != 0) {
        DrawTexturePro(mtex, (Rectangle){0, 0, (float)mtex.width, (float)mtex.height},
                       map_area, (Vector2){0, 0}, 0.0f, (Color){225, 238, 250, 255});
    } else {
        DrawRectangleRec(map_area, COL_BG_DEEP);
    }
    DrawRectangleRec(map_area, (Color){4, 10, 18, 65});
    DrawRectangleLinesEx(map_area, 1.0f, COL_CYAN);

    for (int i = 0; i < MAX_NODES; i++) {
        const NodeInfo *a = DataGetNode(i);
        float ax = map_area.x + ((float)a->map_x / (float)VIRTUAL_W) * map_area.width;
        float ay = map_area.y + ((float)a->map_y / (float)VIRTUAL_H) * map_area.height;
        for (int k = 0; k < 2; k++) {
            int j = a->links[k];
            if (j < 0 || j >= MAX_NODES) continue;
            const NodeInfo *b = DataGetNode(j);
            float bx = map_area.x + ((float)b->map_x / (float)VIRTUAL_W) * map_area.width;
            float by = map_area.y + ((float)b->map_y / (float)VIRTUAL_H) * map_area.height;
            DrawLine((int)ax, (int)ay, (int)bx, (int)by, (Color){56, 178, 212, 115});
            float p = fmodf(g->time_sec * 0.35f + (float)(i + k) * 0.27f, 1.0f);
            DrawRectangle((int)(ax + (bx - ax) * p) - 1, (int)(ay + (by - ay) * p) - 1, 3, 3, COL_CYAN);
        }
    }

    for (int i = 0; i < MAX_NODES; i++) {
        const NodeInfo *n = DataGetNode(i);
        float nx = map_area.x + ((float)n->map_x / (float)VIRTUAL_W) * map_area.width;
        float ny = map_area.y + ((float)n->map_y / (float)VIRTUAL_H) * map_area.height;
        bool sel = (i == g->selected_node);
        bool owned = g->node_breached[i];

        Color nc = owned ? COL_GREEN : (sel ? COL_AMBER : COL_CYAN);
        if (sel) DrawCircleLines((int)nx, (int)ny, 10.0f + 2.5f * sinf(g->time_sec * 5.0f), COL_AMBER);
        DrawRectangle((int)nx - 6, (int)ny - 6, 12, 12, (Color){6, 12, 22, 235});
        DrawRectangleLines((int)nx - 6, (int)ny - 6, 12, 12, nc);
        DrawRectangle((int)nx - 2, (int)ny - 2, 4, 4, nc);

        int lw = UiMicroWidth(n->code);
        DrawRectangle((int)nx - lw / 2 - 3, (int)ny + 8, lw + 6, 10, (Color){5, 10, 18, 220});
        UiMicro(n->code, (int)nx - lw / 2, (int)ny + 9, nc);
    }

    const NodeInfo *sn = DataGetNode(g->selected_node);
    UiPanel((Rectangle){win.x + 6, win.y + 198, win.width - 12, 68}, COL_PANEL_DARK, COL_BORDER, COL_CYAN);

    char hdr[64];
    snprintf(hdr, sizeof(hdr), "%s  [%s]", sn->name, sn->ip);
    UiText(hdr, (int)win.x + 16, (int)win.y + 205, 10, COL_TEXT);

    char meta[64];
    snprintf(meta, sizeof(meta), "%s  //  %s", sn->district, sn->owner);
    UiMicro(meta, (int)win.x + 16, (int)win.y + 221, COL_CYAN);

    char stat[64];
    snprintf(stat, sizeof(stat), "SEC L%d  //  PAYOUT: %d ED  //  %s",
             sn->security, sn->reward, g->node_breached[g->selected_node] ? "OWNED" : "LOCKED");
    UiMicro(stat, (int)win.x + 16, (int)win.y + 235, g->node_breached[g->selected_node] ? COL_GREEN : COL_AMBER);
    UiMicro("INVADA O ICE OU ABRA AS CAMERAS DA EMPRESA", (int)win.x + 16, (int)win.y + 250, COL_TEXT_MUTED);

    UiButton((Rectangle){win.x + 372, win.y + 206, 152, 26}, "JACK IN",   "BREACH", true,  COL_AMBER);
    UiButton((Rectangle){win.x + 372, win.y + 236, 152, 24}, "CORP CCTV", "HIJACK", false, COL_CRIMSON);
}

/* ========================= DARKNET MARKET (ONION-X) ========================= */

void AppDarknetUpdate(GameState *g, Rectangle win) {
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) { g->app_cursor = (g->app_cursor + 1) % MAX_SHOP_ITEMS; AudioPlay(SFX_MOVE, g->settings.sfx_enabled); }
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) { g->app_cursor = (g->app_cursor + MAX_SHOP_ITEMS - 1) % MAX_SHOP_ITEMS; AudioPlay(SFX_MOVE, g->settings.sfx_enabled); }

    int buy_idx = -1;
    for (int i = 0; i < MAX_SHOP_ITEMS; i++) {
        Rectangle r = {win.x + 10.0f, win.y + 30.0f + (float)i * 38.0f, win.width - 20.0f, 32.0f};
        if (GfxMouseInRect(r)) g->cursor_style = CURSOR_HAND;
        if (GfxClickedRect(r)) { g->app_cursor = i; buy_idx = i; }
    }
    if (IsKeyPressed(KEY_ENTER)) buy_idx = g->app_cursor;

    if (buy_idx >= 0) {
        const ShopItemInfo *it = DataGetShopItem(buy_idx);
        bool repeatable = (it->heat_clear > 0 && it->bonus_ram == 0 && it->bonus_ice == 0 && it->bonus_stealth == 0);
        if (!repeatable && g->stats.owned_items[buy_idx]) {
            AudioPlay(SFX_DENY, g->settings.sfx_enabled);
            GameNotify(g, "MODULE ALREADY INSTALLED ON CYBERDECK");
        } else if (g->stats.credits < it->price) {
            AudioPlay(SFX_DENY, g->settings.sfx_enabled);
            GameNotify(g, "INSUFFICIENT EURODOLLARS");
        } else {
            g->stats.credits   -= it->price;
            g->stats.ram       += it->bonus_ram;
            g->stats.ice_break += it->bonus_ice;
            g->stats.stealth   += it->bonus_stealth;
            g->stats.heat      -= it->heat_clear;
            if (g->stats.heat < 0) g->stats.heat = 0;
            if (!repeatable) g->stats.owned_items[buy_idx] = true;
            AudioPlay(SFX_BREACH_OK, g->settings.sfx_enabled);
            char msg[96];
            snprintf(msg, sizeof(msg), "INSTALLED: %s", it->name);
            GameNotify(g, msg);
        }
    }
}

void AppDarknetDraw(const GameState *g, Rectangle win) {
    int wx = (int)win.x, wy = (int)win.y;
    UiMicro("ONION-X // HIDDEN HARDWARE & EXPLOIT RELAY", wx + 12, wy + 8, COL_VIOLET);
    char bal[48];
    snprintf(bal, sizeof(bal), "WALLET: %d ED   HEAT: %d%%", g->stats.credits, g->stats.heat);
    UiMicro(bal, wx + (int)win.width - UiMicroWidth(bal) - 12, wy + 8, COL_GREEN);
    DrawRectangle(wx + 10, wy + 22, (int)win.width - 20, 1, COL_BORDER);

    for (int i = 0; i < MAX_SHOP_ITEMS; i++) {
        const ShopItemInfo *it = DataGetShopItem(i);
        Rectangle r = {win.x + 10.0f, win.y + 30.0f + (float)i * 38.0f, win.width - 20.0f, 32.0f};
        bool sel = (i == g->app_cursor);
        bool owned = g->stats.owned_items[i];
        bool afford = (g->stats.credits >= it->price);

        UiPanel(r, sel ? COL_PANEL_HI : COL_PANEL, sel ? COL_VIOLET : COL_BORDER,
                owned ? COL_GREEN : (afford ? COL_AMBER : COL_BORDER_DIM));

        UiBadge((int)r.x + 8, (int)r.y + 5, it->category, COL_VIOLET, COL_PANEL_DARK);
        UiText(it->name, (int)r.x + 76, (int)r.y + 5, 10, owned ? COL_GREEN : COL_TEXT);
        UiMicro(it->desc, (int)r.x + 76, (int)r.y + 19, COL_TEXT_DIM);

        char price[24];
        if (owned) snprintf(price, sizeof(price), "INSTALLED");
        else snprintf(price, sizeof(price), "%d ED", it->price);
        int pw = UiMicroWidth(price);
        UiMicro(price, (int)(r.x + r.width) - pw - 10, (int)r.y + 12,
                owned ? COL_GREEN : (afford ? COL_AMBER : COL_CRIMSON));
    }
}

/* ========================= FULL INTERACTIVE BROWSER (NETFLOW) ========================= */

static const char *kBrowserTabs[4] = {"HOME", "NIGHTWIRE", "IMPLANTS", "WALLPAPERS"};
static const char *kBrowserUrls[4] = {
    "https://netflow.nightcity.net/home",
    "https://nightwire.net/feed/live",
    "https://wiki.cyberware.onion/guards",
    "https://wallpapers.nightcity.net/gallery"
};

void AppBrowserUpdate(GameState *g, Rectangle win) {
    /* Browser top tab bar */
    for (int i = 0; i < 4; i++) {
        Rectangle tb = {win.x + 10.0f + (float)i * 100.0f, win.y + 6.0f, 94.0f, 18.0f};
        if (GfxMouseInRect(tb)) g->cursor_style = CURSOR_HAND;
        if (GfxClickedRect(tb)) {
            g->browser.active_tab = i;
            snprintf(g->browser.url, sizeof(g->browser.url), "%s", kBrowserUrls[i]);
            AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
        }
    }

    if (IsKeyPressed(KEY_RIGHT)) g->browser.active_tab = (g->browser.active_tab + 1) % 4;
    if (IsKeyPressed(KEY_LEFT))  g->browser.active_tab = (g->browser.active_tab + 3) % 4;

    /* Interactive page buttons inside each website */
    if (g->browser.active_tab == 0) {
        /* Home quick links */
        for (int i = 0; i < 4; i++) {
            Rectangle card = {win.x + 14.0f + (float)(i % 2) * 256.0f,
                              win.y + 92.0f + (float)(i / 2) * 76.0f, 246.0f, 66.0f};
            if (GfxMouseInRect(card)) g->cursor_style = CURSOR_HAND;
            if (GfxClickedRect(card)) {
                AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
                if (i == 0) g->browser.active_tab = 1;
                else if (i == 1) g->browser.active_tab = 2;
                else if (i == 2) g->browser.active_tab = 3;
                else g->open_app = APP_CAMERAS;
                return;
            }
        }
    } else if (g->browser.active_tab == 3) {
        /* Wallpapers Gallery: click any wallpaper to apply instantly! */
        for (int i = 0; i < MAX_WALLPAPERS; i++) {
            int col = i % 3;
            int row = i / 3;
            Rectangle tile = {win.x + 14.0f + (float)col * 172.0f,
                              win.y + 56.0f + (float)row * 72.0f, 164.0f, 64.0f};
            if (GfxMouseInRect(tile)) g->cursor_style = CURSOR_HAND;
            if (GfxClickedRect(tile)) {
                g->settings.wallpaper_idx = i;
                AudioPlay(SFX_BREACH_OK, g->settings.sfx_enabled);
                char msg[64];
                snprintf(msg, sizeof(msg), "WALLPAPER APPLIED: %s", DataGetWallpaper(i)->name);
                GameNotify(g, msg);
            }
        }
    }
}

void AppBrowserDraw(const GameState *g, Rectangle win) {
    int wx = (int)win.x, wy = (int)win.y;
    Color acc = UiThemeAccent(g);

    /* Tab bar */
    for (int i = 0; i < 4; i++) {
        Rectangle tb = {win.x + 10.0f + (float)i * 100.0f, win.y + 6.0f, 94.0f, 18.0f};
        bool sel = (g->browser.active_tab == i);
        DrawRectangleRec(tb, sel ? COL_PANEL_HI : COL_PANEL_DARK);
        DrawRectangleLinesEx(tb, 1.0f, sel ? acc : COL_BORDER_DIM);
        UiMicro(kBrowserTabs[i], (int)tb.x + 8, (int)tb.y + 6, sel ? COL_TEXT : COL_TEXT_DIM);
    }

    /* Address Bar */
    DrawRectangle(wx + 10, wy + 28, (int)win.width - 20, 18, COL_PANEL_DARK);
    DrawRectangleLines(wx + 10, wy + 28, (int)win.width - 20, 18, COL_BORDER);
    UiMicro(kBrowserUrls[g->browser.active_tab], wx + 18, wy + 33, COL_CYAN);

    if (g->browser.active_tab == 0) {
        /* NETFLOW HOME / SEARCH PORTAL */
        UiTextCentered("NETFLOW // NIGHT CITY WEB", wx + (int)win.width / 2, wy + 58, 10, acc);
        UiMicro("BOOKMARKS & LIVE SERVICES:", wx + 14, wy + 78, COL_TEXT_DIM);

        static const char *kTitles[4] = {"NIGHTWIRE LIVE NEWS", "GUARD IMPLANTS WIKI", "HD PIXEL WALLPAPERS", "WATCHDOG CORP CAMERAS"};
        static const char *kDescs[4]  = {
            "Breaking corp-sec feeds & city alerts",
            "Mantis Blades, Crit Optics & weaknesses",
            "Download & apply custom PC wallpapers",
            "Jump to live procedural corporate CCTV"
        };
        Color cols[4] = {COL_CYAN, COL_AMBER, COL_VIOLET, COL_CRIMSON};

        for (int i = 0; i < 4; i++) {
            Rectangle card = {win.x + 14.0f + (float)(i % 2) * 256.0f,
                              win.y + 92.0f + (float)(i / 2) * 76.0f, 246.0f, 66.0f};
            bool hov = GfxMouseInRect(card);
            UiPanel(card, hov ? COL_PANEL_HI : COL_PANEL, hov ? cols[i] : COL_BORDER, cols[i]);
            UiText(kTitles[i], (int)card.x + 10, (int)card.y + 12, 10, COL_TEXT);
            UiMicro(kDescs[i], (int)card.x + 10, (int)card.y + 32, COL_TEXT_DIM);
            UiMicro("CLICK TO OPEN ->", (int)card.x + 10, (int)card.y + 48, cols[i]);
        }
    } else if (g->browser.active_tab == 1) {
        /* NIGHTWIRE NEWS */
        int y = wy + 54;
        for (int i = 0; i < MAX_NEWS; i++) {
            const NewsItem *n = DataGetNews(i);
            if (y + 38 > wy + (int)win.height - 4) break;
            UiPanel((Rectangle){win.x + 10, (float)y, win.width - 20, 38}, COL_PANEL, COL_BORDER_DIM, COL_BLUE);
            UiBadge(wx + 18, y + 5, n->tag, COL_CYAN, COL_PANEL_DARK);
            UiMicro(n->source, wx + 82, y + 7, COL_AMBER);
            UiMicro(n->headline, wx + 18, y + 18, COL_TEXT);
            char snip[78];
            snprintf(snip, sizeof(snip), "%.74s", n->body);
            UiMicro(snip, wx + 18, y + 28, COL_TEXT_DIM);
            y += 42;
        }
    } else if (g->browser.active_tab == 2) {
        /* CYBERWARE IMPLANTS WIKI */
        UiMicro("CORP-SEC GUARD IMPLANT DATABASE (HIJACKABLE IN WATCHDOG):", wx + 14, wy + 54, COL_AMBER);
        for (int i = 0; i < IMPLANT_COUNT; i++) {
            const GuardImplantSpec *sp = GuardGetImplantSpec((GuardImplant)i);
            int y = wy + 68 + i * 32;
            UiPanel((Rectangle){win.x + 12, (float)y, win.width - 24, 28}, COL_PANEL, COL_BORDER_DIM, sp->accent);
            UiBadge(wx + 20, y + 8, sp->short_tag, sp->accent, COL_PANEL_DARK);
            UiMicro(sp->name, wx + 76, y + 5, COL_TEXT);
            UiMicro(sp->ability_desc, wx + 76, y + 16, COL_TEXT_DIM);
        }
    } else {
        /* WALLPAPER GALLERY INSIDE BROWSER */
        for (int i = 0; i < MAX_WALLPAPERS; i++) {
            int col = i % 3;
            int row = i / 3;
            Rectangle tile = {win.x + 14.0f + (float)col * 172.0f,
                              win.y + 56.0f + (float)row * 72.0f, 164.0f, 64.0f};
            bool active = (g->settings.wallpaper_idx == i);
            Texture2D wt = AssetsGetWallpaper(i);
            if (wt.id != 0) {
                DrawTexturePro(wt, (Rectangle){0, 0, (float)wt.width, (float)wt.height},
                               tile, (Vector2){0, 0}, 0.0f, WHITE);
            }
            DrawRectangle((int)tile.x, (int)(tile.y + tile.height - 16), (int)tile.width, 16, (Color){5, 9, 16, 220});
            DrawRectangleLinesEx(tile, active ? 2.0f : 1.0f, active ? COL_GREEN : COL_BORDER);
            UiMicro(DataGetWallpaper(i)->name, (int)tile.x + 6, (int)(tile.y + tile.height - 12),
                    active ? COL_GREEN : COL_TEXT);
        }
    }
}

/* ========================= SYSTEM / PERSONALIZATION APP ========================= */

void AppSettingsUpdate(GameState *g, Rectangle win) {
    /* 3 OS Profile cards: HackOS (Kali) / Doors (Windows) / Fujin (macOS) */
    for (int i = 0; i < OS_COUNT; i++) {
        Rectangle r = {win.x + 12.0f + (float)i * 172.0f, win.y + 24.0f, 164.0f, 50.0f};
        if (GfxMouseInRect(r)) g->cursor_style = CURSOR_HAND;
        if (GfxClickedRect(r)) {
            g->settings.os_profile = (OsProfile)i;
            AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
            char msg[64];
            snprintf(msg, sizeof(msg), "SWITCHED OS TO %s", UiOsName((OsProfile)i));
            GameNotify(g, msg);
        }
    }

    /* Wallpaper selector strip (7 thumbnails) */
    for (int i = 0; i < MAX_WALLPAPERS; i++) {
        Rectangle r = {win.x + 12.0f + (float)i * 73.0f, win.y + 102.0f, 68.0f, 44.0f};
        if (GfxMouseInRect(r)) g->cursor_style = CURSOR_HAND;
        if (GfxClickedRect(r)) {
            g->settings.wallpaper_idx = i;
            AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
            char msg[64];
            snprintf(msg, sizeof(msg), "WALLPAPER: %s", DataGetWallpaper(i)->name);
            GameNotify(g, msg);
        }
    }

    /* Toggle buttons */
    Rectangle b_crt   = {win.x + 12.0f,  win.y + 174.0f, 164.0f, 26.0f};
    Rectangle b_rain  = {win.x + 184.0f, win.y + 174.0f, 164.0f, 26.0f};
    Rectangle b_sfx   = {win.x + 356.0f, win.y + 174.0f, 164.0f, 26.0f};
    Rectangle b_cloud = {win.x + 12.0f,  win.y + 218.0f, 260.0f, 32.0f};

    if (GfxMouseInRect(b_crt) || GfxMouseInRect(b_rain) || GfxMouseInRect(b_sfx) || GfxMouseInRect(b_cloud)) {
        g->cursor_style = CURSOR_HAND;
    }

    if (GfxClickedRect(b_crt))   { g->settings.crt_scanlines = !g->settings.crt_scanlines; AudioPlay(SFX_SELECT, g->settings.sfx_enabled); }
    if (GfxClickedRect(b_rain))  { g->settings.rain_fx = !g->settings.rain_fx; AudioPlay(SFX_SELECT, g->settings.sfx_enabled); }
    if (GfxClickedRect(b_sfx))   { g->settings.sfx_enabled = !g->settings.sfx_enabled; if (g->settings.sfx_enabled) AudioPlay(SFX_SELECT, true); }
    if (GfxClickedRect(b_cloud)) { AudioPlay(SFX_SCAN, g->settings.sfx_enabled); GameTriggerCloudSync(g, true); }
}

void AppSettingsDraw(const GameState *g, Rectangle win) {
    int wx = (int)win.x, wy = (int)win.y;

    UiMicro("1. OPERATING SYSTEM (HACKOS / DOORS / FUJIN):", wx + 12, wy + 10, COL_AMBER);
    Color ocols[3] = {COL_CYAN, COL_BLUE, COL_VIOLET};
    static const char *osubs[3] = {"KALI LINUX PARALLEL", "WINDOWS PARALLEL", "MACOS PARALLEL"};
    for (int i = 0; i < OS_COUNT; i++) {
        Rectangle r = {win.x + 12.0f + (float)i * 172.0f, win.y + 24.0f, 164.0f, 50.0f};
        bool sel = (g->settings.os_profile == (OsProfile)i);
        UiPanel(r, sel ? COL_PANEL_HI : COL_PANEL_DARK, sel ? ocols[i] : COL_BORDER, ocols[i]);
        UiText(UiOsName((OsProfile)i), (int)r.x + 10, (int)r.y + 10, 10, sel ? COL_TEXT : COL_TEXT_DIM);
        UiMicro(osubs[i], (int)r.x + 10, (int)r.y + 26, sel ? ocols[i] : COL_TEXT_MUTED);
        if (sel) UiMicro("ACTIVE", (int)r.x + 116, (int)r.y + 38, COL_GREEN);
    }

    UiMicro("2. DESKTOP WALLPAPER (CLICK TO APPLY):", wx + 12, wy + 88, COL_CYAN);
    for (int i = 0; i < MAX_WALLPAPERS; i++) {
        Rectangle r = {win.x + 12.0f + (float)i * 73.0f, win.y + 102.0f, 68.0f, 44.0f};
        bool sel = (g->settings.wallpaper_idx == i);
        Texture2D wt = AssetsGetWallpaper(i);
        if (wt.id != 0) {
            DrawTexturePro(wt, (Rectangle){0, 0, (float)wt.width, (float)wt.height}, r, (Vector2){0, 0}, 0.0f, WHITE);
        }
        DrawRectangleLinesEx(r, sel ? 2.0f : 1.0f, sel ? COL_GREEN : COL_BORDER);
        if (sel) UiMicro("ON", (int)r.x + 4, (int)r.y + 4, COL_GREEN);
    }
    char wname[64];
    snprintf(wname, sizeof(wname), "SELECTED: %s // %s",
             DataGetWallpaper(g->settings.wallpaper_idx)->name,
             DataGetWallpaper(g->settings.wallpaper_idx)->desc);
    UiMicro(wname, wx + 12, wy + 152, COL_TEXT_DIM);

    UiButton((Rectangle){win.x + 12.0f,  win.y + 174.0f, 164.0f, 26.0f}, "CRT SCAN", g->settings.crt_scanlines ? "ON" : "OFF", g->settings.crt_scanlines, COL_CYAN);
    UiButton((Rectangle){win.x + 184.0f, win.y + 174.0f, 164.0f, 26.0f}, "RAIN FX",  g->settings.rain_fx ? "ON" : "OFF",       g->settings.rain_fx,       COL_CYAN);
    UiButton((Rectangle){win.x + 356.0f, win.y + 174.0f, 164.0f, 26.0f}, "AUDIO",    g->settings.sfx_enabled ? "ON" : "MUTE",  g->settings.sfx_enabled,   COL_CYAN);

    /* Google Account + Firestore Cloud Save bar */
    UiButton((Rectangle){win.x + 12.0f, win.y + 218.0f, 260.0f, 32.0f},
             g->cloud_signed_in ? "SYNC CLOUD SAVE" : "GOOGLE SIGN-IN",
             "CLOUD", true, COL_GREEN);

    UiPanel((Rectangle){win.x + 282.0f, win.y + 218.0f, 238.0f, 32.0f}, COL_PANEL_DARK, COL_BORDER_DIM, COL_GREEN);
    UiMicro(g->cloud_signed_in ? g->cloud_user : "LOCAL PROFILE ONLY", wx + 290, wy + 224,
            g->cloud_signed_in ? COL_GREEN : COL_TEXT_DIM);
    UiMicro(g->cloud_status, wx + 290, wy + 236, COL_TEXT_MUTED);
}

/* ========================= SOCIAL / TRACE DOSSIER ========================= */

void AppSocialUpdate(GameState *g, Rectangle win) {
    (void)g;
    (void)win;
}

void AppSocialDraw(const GameState *g, Rectangle win) {
    int wx = (int)win.x, wy = (int)win.y;
    const OriginInfo *oi = DataGetOrigin(g->origin);
    const GearInfo   *pc = DataGetPC(g->origin, g->pc_choice);
    const GearInfo   *cy = DataGetCyber(g->origin, g->cyber_choice);
    const GearInfo   *im = DataGetImplant(g->origin, g->implant_choice);

    UiPanel((Rectangle){win.x + 10, win.y + 10, 224, 248}, COL_PANEL_DARK, COL_BORDER, COL_CYAN);
    Texture2D port = AssetsGetPortrait(g->origin);
    Rectangle pbox = {win.x + 22, win.y + 20, 68, 90};
    if (port.id != 0) {
        DrawTexturePro(port, (Rectangle){0, 0, (float)port.width, (float)port.height},
                       pbox, (Vector2){0, 0}, 0.0f, WHITE);
    }
    DrawRectangleLinesEx(pbox, 1.0f, COL_CYAN);

    UiMicro("RUNNER HANDLE", wx + 98, wy + 22, COL_AMBER);
    UiText(g->cloud_signed_in && g->cloud_user[0] ? g->cloud_user : "GHOST_1337", wx + 98, wy + 34, 10, COL_TEXT);
    UiMicro(oi->name, wx + 98, wy + 48, COL_CYAN);
    char ed[32];
    snprintf(ed, sizeof(ed), "FUNDS: %d ED", g->stats.credits);
    UiMicro(ed, wx + 98, wy + 64, COL_GREEN);
    char cr[32];
    snprintf(cr, sizeof(cr), "CRED:  %d", g->stats.cred);
    UiMicro(cr, wx + 98, wy + 78, COL_TEXT);

    DrawRectangle(wx + 22, wy + 118, 200, 1, COL_BORDER_DIM);
    UiMicro("INSTALLED HARDWARE:", wx + 22, wy + 124, COL_AMBER);
    UiMicro(pc->name, wx + 22, wy + 136, COL_TEXT);
    UiMicro(cy->name, wx + 22, wy + 148, COL_TEXT_DIM);
    UiMicro(im->name, wx + 22, wy + 160, COL_TEXT_DIM);

    UiStatBar(wx + 22, wy + 178, 200, 6, "CYBERDECK RAM", g->stats.ram,       36, COL_CYAN);
    UiStatBar(wx + 22, wy + 202, 200, 6, "ICE-BREAKER",   g->stats.ice_break, 36, COL_AMBER);
    UiStatBar(wx + 22, wy + 226, 200, 6, "STEALTH",       g->stats.stealth,   36, COL_GREEN);

    UiPanel((Rectangle){win.x + 244, win.y + 10, 286, 134}, COL_PANEL_DARK, COL_BORDER, COL_AMBER);
    UiMicro("CITY FACTION STANDINGS", wx + 256, wy + 18, COL_AMBER);
    static const char *kFactions[4] = {"KURODA CORPORATE", "NEO-U ACADEMIA", "UNDERWORLD SYNDICATE", "AEGIS CORP-SEC"};
    Color fcols[4] = {COL_BLUE, COL_CYAN, COL_AMBER, COL_VIOLET};
    for (int i = 0; i < 4; i++) {
        UiStatBar(wx + 256, wy + 34 + i * 26, 262, 6, kFactions[i],
                  g->stats.faction_rep[i] + 20, 120, fcols[i]);
    }

    Color hc = (g->stats.heat >= 70) ? COL_CRIMSON : (g->stats.heat >= 35 ? COL_AMBER : COL_GREEN);
    UiPanel((Rectangle){win.x + 244, win.y + 152, 286, 106}, COL_PANEL_DARK, hc, hc);
    UiMicro("CORP-SEC TRACE & HIJACK RECORD", wx + 256, wy + 160, hc);
    UiStatBar(wx + 256, wy + 174, 262, 7, "TRACE HEAT %", g->stats.heat, 100, hc);

    char p1[64], p2[64];
    snprintf(p1, sizeof(p1), "GUARDS KILLED: %d   KNOCKED OUT: %d",
             g->stats.guards_killed, g->stats.guards_knocked_out);
    snprintf(p2, sizeof(p2), "LIMBS SEVERED: %d   NODES BREACHED: %d",
             g->stats.limbs_severed, g->stats.hacks_done);
    UiMicro(p1, wx + 256, wy + 204, COL_TEXT);
    UiMicro(p2, wx + 256, wy + 218, COL_AMBER);
    UiMicro("HIJACK GUARDS IN WATCHDOG FOR 1ST-PERSON COMBAT", wx + 256, wy + 236, COL_TEXT_MUTED);
}

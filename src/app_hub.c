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
        Rectangle r = {win.x + 8.0f, win.y + 10.0f + (float)i * 44.0f, 214.0f, 38.0f};
        if (GfxClickedRect(r)) {
            g->app_cursor = i;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
    }

    const MissionInfo *m = DataGetMission(g->app_cursor);
    MissionState st = g->mission_states[g->app_cursor];

    Rectangle act_btn = {win.x + 236.0f, win.y + 218.0f, 138.0f, 28.0f};
    Rectangle cam_btn = {win.x + 382.0f, win.y + 218.0f, 138.0f, 28.0f};

    if ((IsKeyPressed(KEY_ENTER) || GfxClickedRect(act_btn))) {
        if (st == MISSION_AVAILABLE) {
            g->mission_states[g->app_cursor] = MISSION_ACTIVE;
            AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
            GameNotify(g, "CONTRACT ACCEPTED // TARGET MARKED ON CITY GRID");
        } else if (st == MISSION_ACTIVE) {
            g->selected_node = m->target_node;
            AppTerminalStartBreach(g, m->target_node);
        } else {
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
    }

    if (m->target_cam >= 0 && GfxClickedRect(cam_btn)) {
        g->cam.active_cam = m->target_cam;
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
        Rectangle r = {win.x + 8.0f, win.y + 10.0f + (float)i * 44.0f, 214.0f, 38.0f};
        bool sel = (i == g->app_cursor);
        Color sc = (st == MISSION_COMPLETED) ? COL_GREEN : (st == MISSION_ACTIVE ? COL_AMBER : COL_TEXT_DIM);

        UiPanel(r, sel ? COL_PANEL_HI : COL_PANEL, sel ? acc : COL_BORDER, sc);
        char short_t[28];
        snprintf(short_t, sizeof(short_t), "%.24s", m->title);
        UiMicro(short_t, (int)r.x + 8, (int)r.y + 7, sel ? COL_TEXT : COL_TEXT_DIM);

        const char *badge = (st == MISSION_COMPLETED) ? "DONE" : (st == MISSION_ACTIVE ? "ACTIVE" : "OPEN");
        UiMicro(badge, (int)(r.x + r.width) - 38, (int)r.y + 7, sc);

        char rew[32];
        snprintf(rew, sizeof(rew), "%d ED // %s", m->reward, m->faction);
        UiMicro(rew, (int)r.x + 8, (int)r.y + 22, COL_TEXT_MUTED);
    }

    /* Right Contract Detail Pane */
    const MissionInfo *m = DataGetMission(g->app_cursor);
    MissionState st = g->mission_states[g->app_cursor];
    const NodeInfo *node = DataGetNode(m->target_node);

    UiPanel((Rectangle){win.x + 228, win.y + 10, 302, 272}, COL_PANEL_DARK, COL_BORDER, acc);
    UiMicro("ENCRYPTED CONTRACT BRIEF", wx + 240, wy + 20, COL_AMBER);
    UiText(m->title, wx + 240, wy + 34, 10, COL_TEXT);
    UiMicro(m->fixer, wx + 240, wy + 50, COL_CYAN);
    DrawRectangle(wx + 240, wy + 64, 278, 1, COL_BORDER_DIM);

    /* Wrap brief cleanly across 3 lines */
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
        UiMicro(buf, wx + 240, wy + 74 + line * 13, COL_TEXT);
    }

    DrawRectangle(wx + 240, wy + 122, 278, 1, COL_BORDER_DIM);
    UiMicro("OBJECTIVE:", wx + 240, wy + 130, COL_AMBER);
    UiMicro(m->objective, wx + 240, wy + 142, COL_CYAN);

    char ninfo[64];
    snprintf(ninfo, sizeof(ninfo), "TARGET NODE: %s (%s) // SEC L%d", node->code, node->ip, node->security);
    UiMicro(ninfo, wx + 240, wy + 162, COL_TEXT_DIM);

    char rinfo[64];
    snprintf(rinfo, sizeof(rinfo), "PAYOUT: %d ED  +  %d STREET CRED", m->reward, m->cred_reward);
    UiMicro(rinfo, wx + 240, wy + 178, COL_GREEN);

    if (m->target_cam >= 0) {
        bool sc = g->cam.scanned[m->target_cam];
        UiMicro(sc ? "RECON BONUS: CAM INTEL VERIFIED (+200 ED)" : "OPTIONAL: SCAN LINKED CCTV (+200 ED)",
                wx + 240, wy + 194, sc ? COL_GREEN : COL_AMBER);
    }

    const char *act_label = (st == MISSION_AVAILABLE) ? "ACCEPT JOB"
                          : (st == MISSION_ACTIVE ? "BREACH TARGET" : "COMPLETED");
    UiButton((Rectangle){win.x + 236, win.y + 218, 138, 28}, act_label,
             st == MISSION_COMPLETED ? "OK" : "GO", st != MISSION_COMPLETED,
             st == MISSION_ACTIVE ? COL_AMBER : COL_GREEN);

    if (m->target_cam >= 0) {
        UiButton((Rectangle){win.x + 382, win.y + 218, 138, 28}, "OPEN CCTV", "RECON", false, COL_CYAN);
    }

    UiMicro("ENTER: ACTION  //  ESC OR TAB: CLOSE", wx + 240, wy + 262, COL_TEXT_MUTED);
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

    Rectangle map_area = {win.x + 6, win.y + 6, win.width - 12, 206};
    for (int i = 0; i < MAX_NODES; i++) {
        const NodeInfo *n = DataGetNode(i);
        float nx = map_area.x + ((float)n->map_x / (float)VIRTUAL_W) * map_area.width;
        float ny = map_area.y + ((float)n->map_y / (float)VIRTUAL_H) * map_area.height;
        Rectangle hit = {nx - 14, ny - 14, 28, 28};
        if (GfxClickedRect(hit)) {
            if (g->selected_node == i) {
                AppTerminalStartBreach(g, i);
                return;
            }
            g->selected_node = i;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
    }

    Rectangle jack_btn = {win.x + 372, win.y + 236, 152, 30};
    if (IsKeyPressed(KEY_ENTER) || GfxClickedRect(jack_btn)) {
        AppTerminalStartBreach(g, g->selected_node);
    }
}

void AppCityMapDraw(const GameState *g, Rectangle win) {
    Rectangle map_area = {win.x + 6, win.y + 6, win.width - 12, 206};
    Texture2D mtex = AssetsGet(ASSET_BG_CITYMAP);
    if (mtex.id != 0) {
        DrawTexturePro(mtex, (Rectangle){0, 0, (float)mtex.width, (float)mtex.height},
                       map_area, (Vector2){0, 0}, 0.0f, (Color){225, 238, 250, 255});
    } else {
        DrawRectangleRec(map_area, COL_BG_DEEP);
    }
    DrawRectangleRec(map_area, (Color){4, 10, 18, 65});
    DrawRectangleLinesEx(map_area, 1.0f, COL_CYAN);

    /* Fiber-optic routes + animated packet pulses between nodes */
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
            int px = (int)(ax + (bx - ax) * p);
            int py = (int)(ay + (by - ay) * p);
            DrawRectangle(px - 1, py - 1, 3, 3, COL_CYAN);
        }
    }

    /* Draw interactive network nodes */
    for (int i = 0; i < MAX_NODES; i++) {
        const NodeInfo *n = DataGetNode(i);
        float nx = map_area.x + ((float)n->map_x / (float)VIRTUAL_W) * map_area.width;
        float ny = map_area.y + ((float)n->map_y / (float)VIRTUAL_H) * map_area.height;
        bool sel = (i == g->selected_node);
        bool owned = g->node_breached[i];

        Color nc = owned ? COL_GREEN : (sel ? COL_AMBER : COL_CYAN);
        if (sel) {
            float rad = 10.0f + 2.5f * sinf(g->time_sec * 5.0f);
            DrawCircleLines((int)nx, (int)ny, rad, COL_AMBER);
        }
        DrawRectangle((int)nx - 6, (int)ny - 6, 12, 12, (Color){6, 12, 22, 235});
        DrawRectangleLines((int)nx - 6, (int)ny - 6, 12, 12, nc);
        DrawRectangle((int)nx - 2, (int)ny - 2, 4, 4, nc);

        /* Node tag pill */
        int lw = UiMicroWidth(n->code);
        DrawRectangle((int)nx - lw / 2 - 3, (int)ny + 8, lw + 6, 10, (Color){5, 10, 18, 220});
        UiMicro(n->code, (int)nx - lw / 2, (int)ny + 9, nc);
    }

    /* Bottom Node Inspector Panel */
    const NodeInfo *sn = DataGetNode(g->selected_node);
    UiPanel((Rectangle){win.x + 6, win.y + 218, win.width - 12, 70}, COL_PANEL_DARK, COL_BORDER, COL_CYAN);

    char hdr[64];
    snprintf(hdr, sizeof(hdr), "%s  [%s]", sn->name, sn->ip);
    UiText(hdr, (int)win.x + 16, (int)win.y + 225, 10, COL_TEXT);

    char meta[64];
    snprintf(meta, sizeof(meta), "%s  //  %s", sn->district, sn->owner);
    UiMicro(meta, (int)win.x + 16, (int)win.y + 241, COL_CYAN);

    char stat[64];
    snprintf(stat, sizeof(stat), "SEC L%d  //  PAYOUT: %d ED  //  %s",
             sn->security, sn->reward, g->node_breached[g->selected_node] ? "OWNED" : "LOCKED");
    UiMicro(stat, (int)win.x + 16, (int)win.y + 255, g->node_breached[g->selected_node] ? COL_GREEN : COL_AMBER);
    UiMicro("CLICK NODE OR ARROWS // ENTER TO BREACH", (int)win.x + 16, (int)win.y + 271, COL_TEXT_MUTED);

    UiButton((Rectangle){win.x + 372, win.y + 236, 152, 30}, "JACK IN", "BREACH", true, COL_AMBER);
}

/* ========================= DARKNET MARKET (ONION-X) ========================= */

void AppDarknetUpdate(GameState *g, Rectangle win) {
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        g->app_cursor = (g->app_cursor + 1) % MAX_SHOP_ITEMS;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        g->app_cursor = (g->app_cursor + MAX_SHOP_ITEMS - 1) % MAX_SHOP_ITEMS;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    int buy_idx = -1;
    for (int i = 0; i < MAX_SHOP_ITEMS; i++) {
        Rectangle r = {win.x + 10.0f, win.y + 34.0f + (float)i * 40.0f, win.width - 20.0f, 34.0f};
        if (GfxClickedRect(r)) {
            g->app_cursor = i;
            buy_idx = i;
        }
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
            GameNotify(g, "INSUFFICIENT EURODOLLARS // COMPLETE CONTRACTS OR BREACH NODES");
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
    UiMicro("ONION-X // HIDDEN HARDWARE & EXPLOIT RELAY", wx + 12, wy + 10, COL_VIOLET);
    char bal[48];
    snprintf(bal, sizeof(bal), "WALLET: %d ED   HEAT: %d%%", g->stats.credits, g->stats.heat);
    UiMicro(bal, wx + (int)win.width - UiMicroWidth(bal) - 12, wy + 10, COL_GREEN);
    DrawRectangle(wx + 10, wy + 24, (int)win.width - 20, 1, COL_BORDER);

    for (int i = 0; i < MAX_SHOP_ITEMS; i++) {
        const ShopItemInfo *it = DataGetShopItem(i);
        Rectangle r = {win.x + 10.0f, win.y + 34.0f + (float)i * 40.0f, win.width - 20.0f, 34.0f};
        bool sel = (i == g->app_cursor);
        bool owned = g->stats.owned_items[i];
        bool afford = (g->stats.credits >= it->price);

        UiPanel(r, sel ? COL_PANEL_HI : COL_PANEL, sel ? COL_VIOLET : COL_BORDER,
                owned ? COL_GREEN : (afford ? COL_AMBER : COL_BORDER_DIM));

        UiBadge((int)r.x + 8, (int)r.y + 6, it->category, COL_VIOLET, COL_PANEL_DARK);
        UiText(it->name, (int)r.x + 76, (int)r.y + 6, 10, owned ? COL_GREEN : COL_TEXT);
        UiMicro(it->desc, (int)r.x + 76, (int)r.y + 20, COL_TEXT_DIM);

        char price[24];
        if (owned) snprintf(price, sizeof(price), "INSTALLED");
        else snprintf(price, sizeof(price), "%d ED", it->price);
        int pw = UiMicroWidth(price);
        UiMicro(price, (int)(r.x + r.width) - pw - 10, (int)r.y + 13,
                owned ? COL_GREEN : (afford ? COL_AMBER : COL_CRIMSON));
    }

    UiMicro("CLICK ITEM OR PRESS ENTER TO PURCHASE // ZERO LOGS KEPT", wx + 12, wy + 278, COL_TEXT_MUTED);
}

/* ========================= BROWSER (NETFLOW NEWS) ========================= */

void AppBrowserUpdate(GameState *g, Rectangle win) {
    (void)win;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        g->app_cursor = (g->app_cursor + 1) % MAX_NEWS;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        g->app_cursor = (g->app_cursor + MAX_NEWS - 1) % MAX_NEWS;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }
}

void AppBrowserDraw(const GameState *g, Rectangle win) {
    int wx = (int)win.x, wy = (int)win.y;
    /* Address Bar */
    DrawRectangle(wx + 10, wy + 8, (int)win.width - 20, 18, COL_PANEL_DARK);
    DrawRectangleLines(wx + 10, wy + 8, (int)win.width - 20, 18, COL_BORDER);
    UiMicro("HTTPS://NETFLOW.NIGHTCITY.NET/FEED/LIVE", wx + 18, wy + 13, COL_CYAN);

    /* Dynamic breaking banner reacting to player hacks */
    if (g->stats.hacks_done > 0) {
        UiPanel((Rectangle){win.x + 10, win.y + 32, win.width - 20, 26},
                (Color){28, 12, 18, 240}, COL_CRIMSON, COL_CRIMSON);
        char brk[96];
        snprintf(brk, sizeof(brk), "BREAKING: %d UNIDENTIFIED SUBNET INTRUSION(S) REPORTED BY AEGIS!",
                 g->stats.hacks_done);
        UiMicro(brk, wx + 18, wy + 41, COL_AMBER);
    }

    int start_y = (g->stats.hacks_done > 0) ? (wy + 66) : (wy + 34);
    for (int i = 0; i < MAX_NEWS; i++) {
        const NewsItem *n = DataGetNews(i);
        int y = start_y + i * 44;
        if (y + 38 > wy + (int)win.height - 6) break;
        bool sel = (i == g->app_cursor);
        UiPanel((Rectangle){win.x + 10, (float)y, win.width - 20, 38},
                sel ? COL_PANEL_HI : COL_PANEL, sel ? COL_CYAN : COL_BORDER_DIM, COL_BLUE);
        UiBadge(wx + 18, y + 5, n->tag, COL_CYAN, COL_PANEL_DARK);
        UiMicro(n->source, wx + 82, y + 7, COL_AMBER);
        UiMicro(n->headline, wx + 18, y + 18, COL_TEXT);
        char snip[78];
        snprintf(snip, sizeof(snip), "%.74s", n->body);
        UiMicro(snip, wx + 18, y + 28, COL_TEXT_DIM);
    }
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

    /* Left Identity Column */
    UiPanel((Rectangle){win.x + 10, win.y + 10, 224, 272}, COL_PANEL_DARK, COL_BORDER, COL_CYAN);
    Texture2D port = AssetsGetPortrait(g->origin);
    Rectangle pbox = {win.x + 22, win.y + 22, 72, 96};
    if (port.id != 0) {
        DrawTexturePro(port, (Rectangle){0, 0, (float)port.width, (float)port.height},
                       pbox, (Vector2){0, 0}, 0.0f, WHITE);
    }
    DrawRectangleLinesEx(pbox, 1.0f, COL_CYAN);

    UiMicro("RUNNER HANDLE", wx + 102, wy + 24, COL_AMBER);
    UiText("GHOST_1337", wx + 102, wy + 36, 10, COL_TEXT);
    UiMicro(oi->name, wx + 102, wy + 52, COL_CYAN);
    char ed[32];
    snprintf(ed, sizeof(ed), "FUNDS: %d ED", g->stats.credits);
    UiMicro(ed, wx + 102, wy + 68, COL_GREEN);
    char cr[32];
    snprintf(cr, sizeof(cr), "CRED:  %d", g->stats.cred);
    UiMicro(cr, wx + 102, wy + 82, COL_TEXT);

    DrawRectangle(wx + 22, wy + 128, 200, 1, COL_BORDER_DIM);
    UiMicro("INSTALLED HARDWARE:", wx + 22, wy + 136, COL_AMBER);
    UiMicro(pc->name, wx + 22, wy + 150, COL_TEXT);
    UiMicro(cy->name, wx + 22, wy + 162, COL_TEXT_DIM);
    UiMicro(im->name, wx + 22, wy + 174, COL_TEXT_DIM);

    UiStatBar(wx + 22, wy + 196, 200, 6, "CYBERDECK RAM", g->stats.ram,       36, COL_CYAN);
    UiStatBar(wx + 22, wy + 222, 200, 6, "ICE-BREAKER",   g->stats.ice_break, 36, COL_AMBER);
    UiStatBar(wx + 22, wy + 248, 200, 6, "STEALTH",       g->stats.stealth,   36, COL_GREEN);

    /* Right Factions & Trace Heat Column */
    UiPanel((Rectangle){win.x + 244, win.y + 10, 286, 152}, COL_PANEL_DARK, COL_BORDER, COL_AMBER);
    UiMicro("CITY FACTION STANDINGS", wx + 256, wy + 20, COL_AMBER);
    static const char *kFactions[4] = {"KURODA CORPORATE", "NEO-U ACADEMIA", "UNDERWORLD SYNDICATE", "AEGIS CORP-SEC"};
    Color fcols[4] = {COL_BLUE, COL_CYAN, COL_AMBER, COL_VIOLET};
    for (int i = 0; i < 4; i++) {
        UiStatBar(wx + 256, wy + 38 + i * 28, 262, 6, kFactions[i],
                  g->stats.faction_rep[i] + 20, 120, fcols[i]);
    }

    /* Trace Heat & Campaign Progress */
    Color hc = (g->stats.heat >= 70) ? COL_CRIMSON : (g->stats.heat >= 35 ? COL_AMBER : COL_GREEN);
    UiPanel((Rectangle){win.x + 244, win.y + 170, 286, 112}, COL_PANEL_DARK, hc, hc);
    UiMicro("CORP-SEC TRACE EXPOSURE", wx + 256, wy + 180, hc);
    UiStatBar(wx + 256, wy + 196, 262, 8, "TRACE HEAT %", g->stats.heat, 100, hc);

    int done_m = 0, owned_n = 0;
    for (int i = 0; i < MAX_MISSIONS; i++) if (g->mission_states[i] == MISSION_COMPLETED) done_m++;
    for (int i = 0; i < MAX_NODES; i++) if (g->node_breached[i]) owned_n++;

    char p1[64], p2[64];
    snprintf(p1, sizeof(p1), "CONTRACTS COMPLETED: %d / %d", done_m, MAX_MISSIONS);
    snprintf(p2, sizeof(p2), "CITY NODES OWNED: %d / %d   CAM INTEL: %d / %d",
             owned_n, MAX_NODES, g->stats.intel_tagged, MAX_CAMERAS);
    UiMicro(p1, wx + 256, wy + 228, COL_TEXT);
    UiMicro(p2, wx + 256, wy + 242, COL_CYAN);
    UiMicro("TIP: BUY ID SCRUBBER ON ONION-X TO LOWER HEAT", wx + 256, wy + 262, COL_TEXT_MUTED);
}

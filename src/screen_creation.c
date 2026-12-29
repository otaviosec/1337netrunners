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

/* ========================= ORIGIN SELECTION ========================= */

static Rectangle origin_card_rect(int i) {
    return (Rectangle){20.0f, 52.0f + (float)i * 68.0f, 340.0f, 60.0f};
}

void ScreenBackgroundUpdate(GameState *g) {
    int prev = g->cursor;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) g->cursor = (g->cursor + 1) % ORIGIN_COUNT;
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) g->cursor = (g->cursor + ORIGIN_COUNT - 1) % ORIGIN_COUNT;
    if (g->cursor != prev) AudioPlay(SFX_MOVE, g->settings.sfx_enabled);

    bool confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);

    for (int i = 0; i < ORIGIN_COUNT; i++) {
        Rectangle r = origin_card_rect(i);
        if (GfxMouseInRect(r) && (GetMouseDelta().x != 0 || GetMouseDelta().y != 0)) {
            if (g->cursor != i) {
                g->cursor = i;
                AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
            }
        }
        if (GfxClickedRect(r)) {
            if (g->cursor == i) confirm = true;
            else {
                g->cursor = i;
                AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
            }
        }
    }

    Rectangle next_btn = {384.0f, 294.0f, 236.0f, 26.0f};
    if (GfxClickedRect(next_btn)) confirm = true;

    if (confirm) {
        g->origin = (Origin)g->cursor;
        g->pc_choice = 0;
        g->cyber_choice = 0;
        g->implant_choice = 0;
        g->cursor = 0;
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
        GameSetScreen(g, SCREEN_LOADOUT);
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_TAB)) {
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->cursor = 1;
        GameSetScreen(g, SCREEN_TITLE);
    }
}

void ScreenBackgroundDraw(const GameState *g) {
    Color acc = UiThemeAccent(g);
    GfxDrawBackdrop(AssetsGet(ASSET_BG_TITLE), 0.62f);
    if (g->settings.rain_fx) GfxDrawRain(g->time_sec, 0.45f, (Rectangle){0, 0, VIRTUAL_W, VIRTUAL_H});
    GfxDrawVignette(0.75f);

    UiHeader("CHARACTER CREATION // STEP 1 OF 2 // ORIGIN", g);

    /* Left list of 4 origins with mini portrait thumbnails */
    for (int i = 0; i < ORIGIN_COUNT; i++) {
        const OriginInfo *oi = DataGetOrigin((Origin)i);
        Rectangle r = origin_card_rect(i);
        bool sel = (g->cursor == i);
        UiPanel(r, sel ? COL_PANEL_HI : COL_PANEL, sel ? acc : COL_BORDER, sel ? acc : COL_BORDER_DIM);

        /* Mini pixel portrait thumbnail */
        Texture2D p = AssetsGetPortrait((Origin)i);
        Rectangle thumb = {r.x + 8, r.y + 6, 36, 48};
        if (p.id != 0) {
            DrawTexturePro(p, (Rectangle){0, 0, (float)p.width, (float)p.height},
                           thumb, (Vector2){0, 0}, 0.0f, sel ? WHITE : (Color){185, 198, 212, 255});
        }
        DrawRectangleLinesEx(thumb, 1.0f, sel ? acc : COL_BORDER_DIM);

        UiText(oi->name, (int)r.x + 52, (int)r.y + 8, 10, sel ? COL_TEXT : COL_TEXT_DIM);
        UiBadge((int)r.x + 52, (int)r.y + 22, oi->faction, sel ? COL_AMBER : COL_TEXT_DIM, COL_PANEL_DARK);
        UiMicro(oi->tagline, (int)r.x + 52, (int)r.y + 40, COL_TEXT_DIM);
    }

    /* Right biometric dossier card with large crisp realistic pixel portrait */
    const OriginInfo *sel_oi = DataGetOrigin((Origin)g->cursor);
    Rectangle dossier = {376, 52, 248, 274};
    UiPanel(dossier, COL_PANEL_DARK, acc, COL_AMBER);

    Texture2D port = AssetsGetPortrait((Origin)g->cursor);
    Rectangle pbox = {388, 64, 96, 128};
    if (port.id != 0) {
        DrawTexturePro(port, (Rectangle){0, 0, (float)port.width, (float)port.height},
                       pbox, (Vector2){0, 0}, 0.0f, WHITE);
    }
    /* Subtle animated biometric scan line across portrait */
    int scan_y = (int)pbox.y + (int)fmodf(g->time_sec * 34.0f, pbox.height);
    DrawRectangle((int)pbox.x, scan_y, (int)pbox.width, 1, (Color){72, 224, 248, 120});
    DrawRectangleLinesEx(pbox, 1.0f, acc);

    /* Right of portrait: stats */
    UiMicro("BIOMETRIC DOSSIER", 492, 64, COL_AMBER);
    char ed[32];
    snprintf(ed, sizeof(ed), "FUNDS: %d ED", sel_oi->start_credits);
    UiMicro(ed, 492, 78, COL_GREEN);
    char cr[32];
    snprintf(cr, sizeof(cr), "CRED:  %d", sel_oi->start_cred);
    UiMicro(cr, 492, 90, COL_CYAN);

    UiStatBar(492, 108, 122, 6, "RAM",     sel_oi->base_ram,     22, COL_CYAN);
    UiStatBar(492, 132, 122, 6, "ICE-BRK", sel_oi->base_ice,     22, COL_AMBER);
    UiStatBar(492, 156, 122, 6, "STEALTH", sel_oi->base_stealth, 22, COL_GREEN);

    /* Bio text wrapped cleanly across up to 3 lines inside dossier box */
    DrawRectangle(388, 198, 224, 1, COL_BORDER_DIM);
    UiMicro("PROFILE SUMMARY:", 388, 204, COL_CYAN);
    const char *s = sel_oi->bio;
    int pos = 0;
    for (int line = 0; line < 3 && s[pos]; line++) {
        char buf[38] = {0};
        int len = 0;
        while (s[pos + len] && len < 35) len++;
        if (s[pos + len] != '\0') {
            int cut = len;
            while (cut > 0 && s[pos + cut] != ' ') cut--;
            if (cut > 0) len = cut;
        }
        for (int k = 0; k < len && k < 37; k++) buf[k] = s[pos + k];
        pos += len;
        if (s[pos] == ' ') pos++;
        UiMicro(buf, 388, 217 + line * 11, line == 0 ? COL_TEXT : COL_TEXT_DIM);
    }

    UiMicro("STARTING RIG SETS UNLOCKED:", 388, 256, COL_TEXT_MUTED);
    UiMicro("3 DECKS // 3 CYBERSPACES // 3 IMPLANTS", 388, 268, COL_TEXT_DIM);

    UiButton((Rectangle){384, 294, 236, 26}, "SELECT ORIGIN", "NEXT >", true, acc);

    UiFooterHint("UP/DOWN OR CLICK: INSPECT ORIGIN   ENTER: CONTINUE", "ESC: MAIN MENU");
}

/* ========================= LOADOUT SELECTION ========================= */

static Rectangle loadout_row_rect(int i) {
    return (Rectangle){20.0f, 56.0f + (float)i * 80.0f, 368.0f, 70.0f};
}

void ScreenLoadoutUpdate(GameState *g) {
    int prev = g->cursor;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) g->cursor = (g->cursor + 1) % 4;
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) g->cursor = (g->cursor + 3) % 4;
    if (g->cursor != prev) AudioPlay(SFX_MOVE, g->settings.sfx_enabled);

    int delta = 0;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) delta = 1;
    if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) delta = 2;

    for (int i = 0; i < 3; i++) {
        Rectangle r = loadout_row_rect(i);
        Rectangle left_arrow  = {r.x + r.width - 66, r.y + 38, 26, 20};
        Rectangle right_arrow = {r.x + r.width - 34, r.y + 38, 26, 20};
        if (GfxMouseInRect(r) && (GetMouseDelta().x != 0 || GetMouseDelta().y != 0)) {
            if (g->cursor != i) {
                g->cursor = i;
                AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
            }
        }
        if (GfxClickedRect(left_arrow))  { g->cursor = i; delta = 2; }
        if (GfxClickedRect(right_arrow)) { g->cursor = i; delta = 1; }
    }

    if (delta != 0 && g->cursor < 3) {
        if (g->cursor == 0) g->pc_choice      = (g->pc_choice + delta) % MAX_GEAR_CHOICES;
        if (g->cursor == 1) g->cyber_choice   = (g->cyber_choice + delta) % MAX_GEAR_CHOICES;
        if (g->cursor == 2) g->implant_choice = (g->implant_choice + delta) % MAX_GEAR_CHOICES;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    Rectangle launch_btn = {402.0f, 294.0f, 218.0f, 28.0f};
    bool launch = GfxClickedRect(launch_btn) ||
                  ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) && (g->cursor == 3 || true));

    if (IsKeyPressed(KEY_ENTER) && g->cursor < 3) {
        /* Smooth flow: pressing Enter on a gear row or Launch button jacks straight in */
        launch = true;
    }

    if (launch) {
        AudioPlay(SFX_BREACH_OK, g->settings.sfx_enabled);
        GameStartNewSession(g);
        GameSetScreen(g, SCREEN_DESKTOP);
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_TAB)) {
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        g->cursor = (int)g->origin;
        GameSetScreen(g, SCREEN_BACKGROUND);
    }
}

void ScreenLoadoutDraw(const GameState *g) {
    Color acc = UiThemeAccent(g);
    GfxDrawBackdrop(AssetsGet(ASSET_BG_DESKTOP), 0.56f);
    if (g->settings.rain_fx) GfxDrawRain(g->time_sec, 0.4f, (Rectangle){0, 0, VIRTUAL_W, VIRTUAL_H});
    GfxDrawVignette(0.75f);

    UiHeader("CHARACTER CREATION // STEP 2 OF 2 // STARTING LOADOUT", g);

    const OriginInfo *oi = DataGetOrigin(g->origin);
    const GearInfo   *pc = DataGetPC(g->origin, g->pc_choice);
    const GearInfo   *cy = DataGetCyber(g->origin, g->cyber_choice);
    const GearInfo   *im = DataGetImplant(g->origin, g->implant_choice);

    const char     *cats[3]  = {"PERSONAL COMPUTER / DECK", "CYBERSPACE SANDBOX", "NEURAL IMPLANT"};
    const GearInfo *gears[3] = {pc, cy, im};
    int             vars[3]  = {g->pc_choice, g->cyber_choice, g->implant_choice};

    for (int i = 0; i < 3; i++) {
        Rectangle r = loadout_row_rect(i);
        bool sel = (g->cursor == i);
        UiPanel(r, sel ? COL_PANEL_HI : COL_PANEL, sel ? acc : COL_BORDER, sel ? acc : COL_BORDER_DIM);

        GfxDrawGearIcon(i, vars[i], (int)r.x + 12, (int)r.y + 17, sel ? acc : COL_TEXT_DIM);

        UiMicro(cats[i], (int)r.x + 58, (int)r.y + 10, sel ? COL_AMBER : COL_TEXT_DIM);
        UiText(gears[i]->name, (int)r.x + 58, (int)r.y + 22, 10, COL_TEXT);
        UiMicro(gears[i]->spec, (int)r.x + 58, (int)r.y + 42, COL_TEXT_DIM);

        /* Choice index pips */
        for (int p = 0; p < 3; p++) {
            DrawRectangle((int)r.x + 58 + p * 12, (int)r.y + 56, 8, 3,
                          p == vars[i] ? acc : COL_BORDER_DIM);
        }

        /* Clickable < > buttons */
        Rectangle lb = {r.x + r.width - 66, r.y + 38, 26, 20};
        Rectangle rb = {r.x + r.width - 34, r.y + 38, 26, 20};
        DrawRectangleRec(lb, GfxMouseInRect(lb) ? COL_PANEL_HI : COL_PANEL_DARK);
        DrawRectangleLinesEx(lb, 1.0f, sel ? acc : COL_BORDER);
        UiMicro("<", (int)lb.x + 10, (int)lb.y + 6, COL_TEXT);

        DrawRectangleRec(rb, GfxMouseInRect(rb) ? COL_PANEL_HI : COL_PANEL_DARK);
        DrawRectangleLinesEx(rb, 1.0f, sel ? acc : COL_BORDER);
        UiMicro(">", (int)rb.x + 10, (int)rb.y + 6, COL_TEXT);
    }

    /* Right summary preview panel */
    UiPanel((Rectangle){402, 56, 218, 230}, COL_PANEL_DARK, acc, COL_AMBER);
    Texture2D port = AssetsGetPortrait(g->origin);
    Rectangle pbox = {414, 66, 60, 80};
    if (port.id != 0) {
        DrawTexturePro(port, (Rectangle){0, 0, (float)port.width, (float)port.height},
                       pbox, (Vector2){0, 0}, 0.0f, WHITE);
    }
    DrawRectangleLinesEx(pbox, 1.0f, acc);

    UiMicro("RUNNER BUILD", 482, 68, COL_AMBER);
    UiMicro(oi->name, 482, 82, COL_TEXT);
    UiMicro(g->settings.os_windows ? "OS: NIGHTOS 11" : "OS: NIGHTLINUX", 482, 96, COL_CYAN);

    int total_ed  = oi->start_credits + pc->bonus_credits + cy->bonus_credits + im->bonus_credits;
    int total_ram = oi->base_ram      + pc->bonus_ram     + cy->bonus_ram     + im->bonus_ram;
    int total_ice = oi->base_ice      + pc->bonus_ice     + cy->bonus_ice     + im->bonus_ice;
    int total_stl = oi->base_stealth  + pc->bonus_stealth + cy->bonus_stealth + im->bonus_stealth;

    char ed_txt[32];
    snprintf(ed_txt, sizeof(ed_txt), "FUNDS: %d ED", total_ed);
    UiMicro(ed_txt, 482, 114, COL_GREEN);
    char cr_txt[32];
    snprintf(cr_txt, sizeof(cr_txt), "CRED:  %d", oi->start_cred);
    UiMicro(cr_txt, 482, 128, COL_TEXT_DIM);

    UiStatBar(414, 158, 194, 7, "CYBERDECK RAM",   total_ram, 28, COL_CYAN);
    UiStatBar(414, 186, 194, 7, "ICE-BREAKER PWR", total_ice, 28, COL_AMBER);
    UiStatBar(414, 214, 194, 7, "TRACE STEALTH",   total_stl, 28, COL_GREEN);

    UiMicro("ALL APPS & BREACH ENGINE READY", 414, 250, COL_TEXT_DIM);
    UiMicro("PRESS ENTER TO BOOT WORKSTATION", 414, 263, COL_TEXT_MUTED);

    UiButton((Rectangle){402, 294, 218, 28}, "BOOT WORKSTATION", "JACK IN", g->cursor == 3, COL_GREEN);

    UiFooterHint("LEFT/RIGHT OR < >: CYCLE GEAR   ENTER: BOOT OS", "ESC: CHANGE ORIGIN");
}

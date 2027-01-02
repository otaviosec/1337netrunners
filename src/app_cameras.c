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

static void select_cam(GameState *g, int idx) {
    int n = g->facility.cam_count;
    if (n <= 0) return;
    if (idx < 0) idx = n - 1;
    if (idx >= n) idx = 0;
    if (g->cam.active_cam != idx) {
        g->cam.active_cam = idx;
        g->cam.static_burst = 0.20f;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        /* Auto-focus first living guard in this room if any */
        int rid = g->facility.cams[idx].room_id;
        for (int i = 0; i < g->facility.guard_count; i++) {
            if (g->facility.guards[i].room_id == rid &&
                g->facility.guards[i].state != GUARD_DEAD &&
                g->facility.guards[i].state != GUARD_KNOCKED_OUT) {
                g->cam.selected_guard = i;
                break;
            }
        }
    }
}

void AppCamerasUpdate(GameState *g, float dt, Rectangle win) {
    CameraState *c = &g->cam;
    Facility *f = &g->facility;

    if (c->static_burst > 0.0f) {
        c->static_burst -= dt;
        if (c->static_burst < 0.0f) c->static_burst = 0.0f;
    }

    Rectangle feed = {win.x + 8.0f, win.y + 8.0f, 366.0f, 206.0f};
    if (GfxMouseInRect(feed)) g->cursor_style = CURSOR_RETICLE;

    /* Camera hotkeys 1..6 */
    if (IsKeyPressed(KEY_ONE))   select_cam(g, 0);
    if (IsKeyPressed(KEY_TWO))   select_cam(g, 1);
    if (IsKeyPressed(KEY_THREE)) select_cam(g, 2);
    if (IsKeyPressed(KEY_FOUR))  select_cam(g, 3);
    if (IsKeyPressed(KEY_FIVE))  select_cam(g, 4);
    if (IsKeyPressed(KEY_SIX))   select_cam(g, 5);
    if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) select_cam(g, c->active_cam - 1);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) select_cam(g, c->active_cam + 1);

    /* Cycle selectable guards in facility */
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) {
        c->selected_guard = (c->selected_guard + f->guard_count - 1) % f->guard_count;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        c->selected_guard = (c->selected_guard + 1) % f->guard_count;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    if (IsKeyPressed(KEY_F)) {
        c->filter = (CamFilter)((c->filter + 1) % CAM_FILTER_COUNT);
        c->static_burst = 0.14f;
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
    }

    /* Clicking inside live CCTV feed selects nearest guard in view */
    if (GfxClickedRect(feed) && f->cam_count > 0) {
        const FacilityRoom *rm = &f->rooms[f->cams[c->active_cam].room_id];
        float scale = (float)TILE_PX * 1.35f;
        float cam_cx = (float)rm->x + (float)rm->w * 0.5f;
        float cam_cy = (float)rm->y + (float)rm->h * 0.5f;
        float ox = feed.x + feed.width * 0.5f - cam_cx * scale;
        float oy = feed.y + feed.height * 0.5f - cam_cy * scale;
        Vector2 mp = GfxMousePos();
        int best = -1;
        float best_d = 34.0f;
        for (int i = 0; i < f->guard_count; i++) {
            float gx = ox + f->guards[i].base.x * scale;
            float gy = oy + f->guards[i].base.y * scale - scale * 0.45f;
            float d = hypotf(mp.x - gx, mp.y - gy);
            if (d < best_d) { best_d = d; best = i; }
        }
        if (best >= 0) {
            c->selected_guard = best;
            AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
        }
    }

    /* Bottom camera tabs (CAM-01..CAM-06) */
    for (int i = 0; i < f->cam_count; i++) {
        Rectangle tb = {win.x + 8.0f + (float)i * 61.5f, win.y + 218.0f, 58.0f, 20.0f};
        if (GfxMouseInRect(tb)) g->cursor_style = CURSOR_HAND;
        if (GfxClickedRect(tb)) select_cam(g, i);
    }

    /* Right sidebar interactive buttons */
    float sx = win.x + 382.0f;
    Rectangle prev_g   = {sx,       win.y + 122.0f, 70.0f, 20.0f};
    Rectangle next_g   = {sx + 76,  win.y + 122.0f, 70.0f, 20.0f};
    Rectangle hijack_b = {sx,       win.y + 150.0f, 146.0f, 30.0f};
    Rectangle filter_b = {sx,       win.y + 186.0f, 146.0f, 24.0f};
    Rectangle regen_b  = {sx,       win.y + 216.0f, 146.0f, 26.0f};
    Rectangle breach_b = {sx,       win.y + 248.0f, 146.0f, 24.0f};

    if (GfxMouseInRect(prev_g) || GfxMouseInRect(next_g) || GfxMouseInRect(hijack_b) ||
        GfxMouseInRect(filter_b) || GfxMouseInRect(regen_b) || GfxMouseInRect(breach_b)) {
        g->cursor_style = CURSOR_HAND;
    }

    if (GfxClickedRect(prev_g)) {
        c->selected_guard = (c->selected_guard + f->guard_count - 1) % f->guard_count;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }
    if (GfxClickedRect(next_g)) {
        c->selected_guard = (c->selected_guard + 1) % f->guard_count;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    /* LAUNCH FIRST-PERSON NEURAL BODY HIJACK! */
    if (GfxClickedRect(hijack_b) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        if (FacilityStartHijack(f, c->selected_guard)) {
            AudioPlay(SFX_BREACH_OK, g->settings.sfx_enabled);
            GameSetScreen(g, SCREEN_FPS_HIJACK);
            return;
        } else {
            AudioPlay(SFX_DENY, g->settings.sfx_enabled);
            GameNotify(g, "GUARDA INCAPACITADO // SELECIONE UM GUARDA ATIVO");
        }
    }

    if (GfxClickedRect(filter_b)) {
        c->filter = (CamFilter)((c->filter + 1) % CAM_FILTER_COUNT);
        c->static_burst = 0.14f;
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
    }

    /* Regenerate brand-new procedural corporation in real time! */
    if (GfxClickedRect(regen_b) || IsKeyPressed(KEY_G)) {
        uint32_t new_seed = f->seed * 1664525u + (uint32_t)(g->time_sec * 1000.0f) + 1013904223u;
        int next_corp = (f->corp_index + 1) % 6;
        FacilityGenerate(f, new_seed, next_corp);
        c->active_cam = 0;
        c->selected_guard = 0;
        c->static_burst = 0.30f;
        AudioPlay(SFX_SCAN, g->settings.sfx_enabled);
        GameNotify(g, "NOVA EMPRESA GERADA PROCEDURALMENTE EM TEMPO REAL!");
    }

    if (GfxClickedRect(breach_b)) {
        g->selected_node = f->corp_index % MAX_NODES;
        AppTerminalStartBreach(g, g->selected_node);
    }
}

void AppCamerasDraw(const GameState *g, Rectangle win) {
    const CameraState *c = &g->cam;
    const Facility    *f = &g->facility;

    Rectangle feed = {win.x + 8.0f, win.y + 8.0f, 366.0f, 206.0f};
    FacilityDrawCameraView(f, c->active_cam, feed, (int)c->filter, g->time_sec, c->selected_guard);

    /* Static burst on camera switch */
    if (c->static_burst > 0.0f) {
        BeginScissorMode((int)feed.x, (int)feed.y, (int)feed.width, (int)feed.height);
        for (int y = (int)feed.y; y < (int)(feed.y + feed.height); y += 6) {
            GfxDrawNoiseBar(y, 2, g->time_sec + (float)y, (Color){180, 230, 255, 115});
        }
        EndScissorMode();
    }

    /* Live CCTV HUD overlays on top of procedural corporate room */
    int fx = (int)feed.x, fy = (int)feed.y, fw = (int)feed.width, fh = (int)feed.height;
    DrawRectangleLinesEx(feed, 1.0f, COL_CYAN);

    if (((int)(g->time_sec * 2.0f) % 2) == 0) {
        DrawRectangle(fx + 8, fy + 8, 5, 5, COL_CRIMSON);
    }
    const FacilityRoom *rm = &f->rooms[f->cams[c->active_cam].room_id];
    char top_l[64];
    snprintf(top_l, sizeof(top_l), "REC %s // %s", f->cams[c->active_cam].label, rm->name);
    UiMicro(top_l, fx + 17, fy + 7, COL_TEXT);

    UiMicro(f->corp_name, fx + fw - UiMicroWidth(f->corp_name) - 8, fy + 7, COL_AMBER);

    static const char *kFilterNames[CAM_FILTER_COUNT] = {"STD", "NIGHT-VIS", "THERMAL", "DECRYPT"};
    char bot_l[64];
    snprintf(bot_l, sizeof(bot_l), "%s  |  MODE:%s", f->floor_label, kFilterNames[c->filter]);
    UiMicro(bot_l, fx + 8, fy + fh - 12, COL_CYAN);

    /* Camera room selector tabs */
    for (int i = 0; i < f->cam_count; i++) {
        Rectangle tb = {win.x + 8.0f + (float)i * 61.5f, win.y + 218.0f, 58.0f, 20.0f};
        bool sel = (i == c->active_cam);
        DrawRectangleRec(tb, sel ? COL_PANEL_HI : COL_PANEL_DARK);
        DrawRectangleLinesEx(tb, 1.0f, sel ? COL_CYAN : COL_BORDER);
        UiMicro(f->cams[i].label, (int)tb.x + 11, (int)tb.y + 6, sel ? COL_CYAN : COL_TEXT_DIM);
    }

    /* Bottom tactical tip box */
    UiPanel((Rectangle){win.x + 8, win.y + 242, 366, 36}, COL_PANEL_DARK, COL_BORDER_DIM, COL_AMBER);
    UiMicro("VISAO TOP-DOWN FIRERED REALISTA // CLIQUE EM UM GUARDA", (int)win.x + 16, (int)win.y + 248, COL_TEXT);
    UiMicro("INVADA O CORPO -> ANDE, MATE, NOCAUTEIE OU DESMEMBRE! (V:1P)", (int)win.x + 16, (int)win.y + 261, COL_AMBER);

    /* Right Inspector Panel: Realistic Pixel-Art Guard Preview + Unique Implant! */
    float sx = win.x + 382.0f;
    const GuardObj *sg = &f->guards[c->selected_guard];
    const GuardImplantSpec *sp = GuardGetImplantSpec(sg->implant);

    UiPanel((Rectangle){sx, win.y + 8, 146, 110}, COL_PANEL_DARK, sp->accent, sp->accent);
    /* Guard realistic pixel-art sprite portrait/full-body */
    Rectangle gbox = {sx + 6, win.y + 14, 54, 72};
    DrawRectangleRec(gbox, (Color){5, 10, 18, 255});
    GuardDrawModularSprite(sg, gbox, WHITE, false, LIMB_TORSO);
    DrawRectangleLinesEx(gbox, 1.0f, COL_BORDER);

    UiMicro(sg->callsign, (int)sx + 64, (int)win.y + 14, COL_TEXT);
    const char *st_txt = (sg->state == GUARD_DEAD) ? "DEAD"
                       : (sg->state == GUARD_KNOCKED_OUT ? "NOCAUTE" : "PATROL");
    Color st_col = (sg->state == GUARD_DEAD) ? COL_CRIMSON
                 : (sg->state == GUARD_KNOCKED_OUT ? COL_BLUE : COL_GREEN);
    UiBadge((int)sx + 64, (int)win.y + 26, st_txt, st_col, COL_PANEL);

    char hp_l[24];
    snprintf(hp_l, sizeof(hp_l), "HP:%d/%d", sg->hp, sg->max_hp);
    UiMicro(hp_l, (int)sx + 64, (int)win.y + 42, COL_TEXT_DIM);

    UiMicro("IMPLANT:", (int)sx + 64, (int)win.y + 56, COL_TEXT_MUTED);
    UiMicro(sp->short_tag, (int)sx + 64, (int)win.y + 67, sp->accent);

    /* Wrap implant description at bottom of guard card */
    char desc_s[26];
    snprintf(desc_s, sizeof(desc_s), "%.22s", sp->name);
    UiMicro(desc_s, (int)sx + 6, (int)win.y + 92, sp->accent);
    char desc_d[26];
    snprintf(desc_d, sizeof(desc_d), "DMG:%d RNG:%.1f", sp->base_dmg, sp->range);
    UiMicro(desc_d, (int)sx + 6, (int)win.y + 104, COL_TEXT_DIM);

    /* Prev / Next Guard buttons */
    DrawRectangleRec((Rectangle){sx, win.y + 122, 70, 20}, COL_PANEL);
    DrawRectangleLines((int)sx, (int)win.y + 122, 70, 20, COL_BORDER);
    UiMicro("< GUARD", (int)sx + 13, (int)win.y + 128, COL_TEXT);

    DrawRectangleRec((Rectangle){sx + 76, win.y + 122, 70, 20}, COL_PANEL);
    DrawRectangleLines((int)sx + 76, (int)win.y + 122, 70, 20, COL_BORDER);
    UiMicro("GUARD >", (int)sx + 90, (int)win.y + 128, COL_TEXT);

    /* Action Buttons */
    bool can_hijack = (sg->state != GUARD_DEAD && sg->state != GUARD_KNOCKED_OUT);
    UiButton((Rectangle){sx, win.y + 150, 146, 30}, "INVADIR", "HIJACK", can_hijack,
             can_hijack ? COL_CRIMSON : COL_BORDER);
    UiButton((Rectangle){sx, win.y + 186, 146, 24}, "FILTER", kFilterNames[c->filter], false, COL_CYAN);
    UiButton((Rectangle){sx, win.y + 216, 146, 26}, "NOVA EMPRESA", "GEN", false, COL_AMBER);
    UiButton((Rectangle){sx, win.y + 248, 146, 24}, "BREACH ICE", "HACK", false, COL_GREEN);
}

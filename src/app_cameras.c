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

static void switch_cam(GameState *g, int idx) {
    if (idx < 0) idx = MAX_CAMERAS - 1;
    if (idx >= MAX_CAMERAS) idx = 0;
    if (g->cam.active_cam != idx) {
        g->cam.active_cam = idx;
        g->cam.pan_x = 0.0f;
        g->cam.scan_progress = 0.0f;
        g->cam.static_burst = 0.22f;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }
}

void AppCamerasUpdate(GameState *g, float dt, Rectangle win) {
    CameraState *c = &g->cam;
    if (c->static_burst > 0.0f) {
        c->static_burst -= dt;
        if (c->static_burst < 0.0f) c->static_burst = 0.0f;
    }

    /* Camera selection via 1-4 or Up/Down */
    if (IsKeyPressed(KEY_ONE))   switch_cam(g, 0);
    if (IsKeyPressed(KEY_TWO))   switch_cam(g, 1);
    if (IsKeyPressed(KEY_THREE)) switch_cam(g, 2);
    if (IsKeyPressed(KEY_FOUR))  switch_cam(g, 3);
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) switch_cam(g, c->active_cam - 1);
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) switch_cam(g, c->active_cam + 1);

    /* Camera pan left/right */
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) c->pan_x -= 45.0f * dt;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) c->pan_x += 45.0f * dt;
    if (c->pan_x < -28.0f) c->pan_x = -28.0f;
    if (c->pan_x >  28.0f) c->pan_x =  28.0f;

    /* Filter mode toggle */
    if (IsKeyPressed(KEY_F)) {
        c->filter = (CamFilter)((c->filter + 1) % CAM_FILTER_COUNT);
        c->static_burst = 0.14f;
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
    }

    /* Zoom toggle */
    if (IsKeyPressed(KEY_Z)) {
        c->zoom = (c->zoom > 1.1f) ? 1.0f : 1.28f;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    /* Sidebar camera buttons */
    float sx = win.x + 398.0f;
    for (int i = 0; i < MAX_CAMERAS; i++) {
        Rectangle r = {sx, win.y + 8.0f + (float)i * 34.0f, 130.0f, 28.0f};
        if (GfxClickedRect(r)) switch_cam(g, i);
    }

    /* Filter & Zoom buttons */
    Rectangle filter_btn = {sx, win.y + 150.0f, 130.0f, 24.0f};
    Rectangle zoom_btn   = {sx, win.y + 180.0f, 130.0f, 24.0f};
    Rectangle scan_btn   = {sx, win.y + 214.0f, 130.0f, 30.0f};
    Rectangle hack_btn   = {sx, win.y + 250.0f, 130.0f, 28.0f};

    if (GfxClickedRect(filter_btn)) {
        c->filter = (CamFilter)((c->filter + 1) % CAM_FILTER_COUNT);
        c->static_burst = 0.14f;
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
    }
    if (GfxClickedRect(zoom_btn)) {
        c->zoom = (c->zoom > 1.1f) ? 1.0f : 1.28f;
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    /* Hold SPACE / ENTER or hold click on SCAN button (or click feed target) to extract intel */
    Rectangle feed = {win.x + 8.0f, win.y + 8.0f, 382.0f, 215.0f};
    bool scanning = !c->scanned[c->active_cam] &&
                    (IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_ENTER) ||
                     (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && (GfxMouseInRect(scan_btn) || GfxMouseInRect(feed))));

    if (scanning) {
        c->scan_progress += dt * 0.85f;
        if (c->scan_progress >= 1.0f) {
            c->scan_progress = 1.0f;
            c->scanned[c->active_cam] = true;
            g->stats.credits += 150;
            g->stats.cred    += 5;
            g->stats.intel_tagged++;
            AudioPlay(SFX_BREACH_OK, g->settings.sfx_enabled);
            const CameraInfo *ci = DataGetCamera(c->active_cam);
            char msg[128];
            snprintf(msg, sizeof(msg), "INTEL EXTRACTED [%s]: +150 ED // ICE TIMER +6S ON LINKED NODE", ci->id);
            GameNotify(g, msg);
        }
    } else if (c->scan_progress > 0.0f && !c->scanned[c->active_cam]) {
        c->scan_progress -= dt * 0.6f;
        if (c->scan_progress < 0.0f) c->scan_progress = 0.0f;
    }

    if (GfxClickedRect(hack_btn)) {
        int node = DataGetCamera(c->active_cam)->linked_node;
        g->selected_node = node;
        AppTerminalStartBreach(g, node);
    }
}

void AppCamerasDraw(const GameState *g, Rectangle win) {
    const CameraState *c  = &g->cam;
    const CameraInfo  *ci = DataGetCamera(c->active_cam);

    Rectangle feed = {win.x + 8.0f, win.y + 8.0f, 382.0f, 215.0f};
    DrawRectangleRec(feed, COL_BG_DEEP);

    /* Render realistic pixel-art CCTV feed with pan/zoom and filter tint */
    Texture2D tex = AssetsGetCamera(c->active_cam);
    Color tint = WHITE;
    if (c->filter == CAM_FILTER_NIGHTVIS) tint = (Color){130, 255, 165, 255};
    else if (c->filter == CAM_FILTER_THERMAL) tint = (Color){255, 145, 95, 255};
    else if (c->filter == CAM_FILTER_DECRYPT) tint = (Color){145, 220, 255, 255};

    BeginScissorMode((int)feed.x, (int)feed.y, (int)feed.width, (int)feed.height);
    if (tex.id != 0) {
        float z = (c->zoom > 1.0f) ? c->zoom : 1.0f;
        float sw = (float)tex.width / z;
        float sh = (float)tex.height / z;
        float sx = ((float)tex.width - sw) * 0.5f + c->pan_x;
        if (sx < 0) sx = 0;
        if (sx + sw > (float)tex.width) sx = (float)tex.width - sw;
        float sy = ((float)tex.height - sh) * 0.5f;
        DrawTexturePro(tex, (Rectangle){sx, sy, sw, sh}, feed, (Vector2){0, 0}, 0.0f, tint);
    }

    /* Live animated elements over the CCTV feed: patrolling security drone & spotlight! */
    float dx = feed.x + 60.0f + (0.5f + 0.5f * sinf(g->time_sec * 0.65f + (float)c->active_cam)) * 260.0f;
    float dy = feed.y + 38.0f + sinf(g->time_sec * 2.1f) * 8.0f;
    /* Drone spotlight beam */
    DrawTriangle(
        (Vector2){dx, dy + 4},
        (Vector2){dx - 24, dy + 72},
        (Vector2){dx + 24, dy + 72},
        (Color){120, 228, 255, 26}
    );
    /* Crisp pixel drone silhouette */
    DrawRectangle((int)dx - 5, (int)dy, 10, 4, (Color){18, 26, 36, 255});
    DrawRectangle((int)dx - 7, (int)dy + 1, 14, 1, COL_TEXT_DIM);
    DrawPixel((int)dx, (int)dy + 2, ((int)(g->time_sec * 6.0f) % 2) ? COL_CRIMSON : COL_CYAN);

    /* Rain inside CCTV feed */
    if (g->settings.rain_fx) {
        GfxDrawRain(g->time_sec, 0.7f, feed);
    }

    /* Filter overlays */
    if (c->filter == CAM_FILTER_NIGHTVIS) {
        DrawRectangleRec(feed, (Color){10, 45, 18, 42});
    } else if (c->filter == CAM_FILTER_THERMAL) {
        DrawRectangleRec(feed, (Color){55, 12, 65, 58});
    } else if (c->filter == CAM_FILTER_DECRYPT) {
        for (int y = (int)feed.y; y < (int)(feed.y + feed.height); y += 16) {
            DrawLine((int)feed.x, y, (int)(feed.x + feed.width), y, (Color){72, 224, 248, 35});
        }
    }

    /* Recon Target Reticle */
    int tx = (int)(feed.x + (float)ci->target_x - c->pan_x * 0.7f);
    int ty = (int)(feed.y + (float)ci->target_y);
    bool tagged = c->scanned[c->active_cam];
    Color rc = tagged ? COL_GREEN : COL_AMBER;
    int rsz = tagged ? 14 : (14 + (int)(2.0f * sinf(g->time_sec * 6.0f)));
    DrawRectangleLines(tx - rsz, ty - rsz, rsz * 2, rsz * 2, rc);
    DrawLine(tx - rsz - 5, ty, tx - rsz + 3, ty, rc);
    DrawLine(tx + rsz - 3, ty, tx + rsz + 5, ty, rc);
    DrawLine(tx, ty - rsz - 5, tx, ty - rsz + 3, rc);
    DrawLine(tx, ty + rsz - 3, tx, ty + rsz + 5, rc);
    UiMicro(tagged ? "INTEL TAGGED" : "TARGET", tx - 18, ty - rsz - 10, rc);

    /* Progress ring/bar while scanning */
    if (c->scan_progress > 0.01f && !tagged) {
        DrawRectangle(tx - 24, ty + rsz + 4, 48, 5, COL_PANEL_DARK);
        DrawRectangle(tx - 23, ty + rsz + 5, (int)(46.0f * c->scan_progress), 3, COL_CYAN);
    }

    /* Camera static burst when switching */
    if (c->static_burst > 0.0f) {
        for (int y = (int)feed.y; y < (int)(feed.y + feed.height); y += 6) {
            GfxDrawNoiseBar(y, 2, g->time_sec + (float)y, (Color){180, 230, 255, 110});
        }
    }

    /* CCTV Corner Brackets & Telemetry HUD */
    int fx = (int)feed.x, fy = (int)feed.y, fw = (int)feed.width, fh = (int)feed.height;
    DrawRectangle(fx + 6, fy + 6, 12, 1, COL_CYAN);
    DrawRectangle(fx + 6, fy + 6, 1, 12, COL_CYAN);
    DrawRectangle(fx + fw - 18, fy + 6, 12, 1, COL_CYAN);
    DrawRectangle(fx + fw - 7, fy + 6, 1, 12, COL_CYAN);
    DrawRectangle(fx + 6, fy + fh - 7, 12, 1, COL_CYAN);
    DrawRectangle(fx + 6, fy + fh - 18, 1, 12, COL_CYAN);
    DrawRectangle(fx + fw - 18, fy + fh - 7, 12, 1, COL_CYAN);
    DrawRectangle(fx + fw - 7, fy + fh - 18, 1, 12, COL_CYAN);

    /* Live REC indicator + Timestamp */
    if (((int)(g->time_sec * 2.0f) % 2) == 0) {
        DrawRectangle(fx + 12, fy + 12, 5, 5, COL_CRIMSON);
    }
    UiMicro("REC", fx + 21, fy + 11, COL_TEXT);

    char ts[48];
    int sec = (int)g->time_sec;
    snprintf(ts, sizeof(ts), "%s // 2089-11-26 23:%02d:%02d", ci->id, 14 + (sec / 60) % 45, sec % 60);
    UiMicro(ts, fx + fw - UiMicroWidth(ts) - 12, fy + 11, COL_TEXT);

    static const char *kFilterNames[CAM_FILTER_COUNT] = {"STD", "NIGHT-VIS", "THERMAL", "DECRYPT"};
    char mode[48];
    snprintf(mode, sizeof(mode), "MODE:%s  ZOOM:%.1fX", kFilterNames[c->filter], c->zoom);
    UiMicro(mode, fx + 12, fy + fh - 16, COL_CYAN);

    EndScissorMode();
    DrawRectangleLinesEx(feed, 1.0f, COL_CYAN);

    /* Bottom feed intel info bar */
    UiPanel((Rectangle){win.x + 8, win.y + 229, 382, 58}, COL_PANEL_DARK, COL_BORDER, COL_TEAL);
    UiMicro(ci->district, (int)win.x + 16, (int)win.y + 236, COL_CYAN);
    UiMicro(ci->location, (int)win.x + 16, (int)win.y + 248, COL_TEXT_DIM);
    UiMicro(c->scanned[c->active_cam] ? ci->intel_note : ci->target_label,
            (int)win.x + 16, (int)win.y + 263, c->scanned[c->active_cam] ? COL_GREEN : COL_AMBER);
    UiMicro("ARROWS: PAN/SWITCH  F: FILTER  Z: ZOOM  HOLD CLICK/SPACE: SCAN",
            (int)win.x + 16, (int)win.y + 275, COL_TEXT_MUTED);

    /* Right Camera Control Sidebar */
    float sx = win.x + 398.0f;
    for (int i = 0; i < MAX_CAMERAS; i++) {
        const CameraInfo *item = DataGetCamera(i);
        Rectangle r = {sx, win.y + 8.0f + (float)i * 34.0f, 130.0f, 28.0f};
        bool sel = (i == c->active_cam);
        UiPanel(r, sel ? COL_PANEL_HI : COL_PANEL, sel ? COL_CYAN : COL_BORDER,
                c->scanned[i] ? COL_GREEN : (sel ? COL_CYAN : COL_BORDER_DIM));
        UiMicro(item->id, (int)r.x + 8, (int)r.y + 5, sel ? COL_TEXT : COL_TEXT_DIM);
        UiMicro(c->scanned[i] ? "INTEL OK" : "LIVE", (int)r.x + 74, (int)r.y + 5,
                c->scanned[i] ? COL_GREEN : COL_AMBER);
        char dist_short[20];
        snprintf(dist_short, sizeof(dist_short), "%.18s", item->district);
        UiMicro(dist_short, (int)r.x + 8, (int)r.y + 16, COL_TEXT_MUTED);
    }

    UiButton((Rectangle){sx, win.y + 150, 130, 24}, "FILTER", kFilterNames[c->filter], false, COL_CYAN);
    UiButton((Rectangle){sx, win.y + 180, 130, 24}, "ZOOM", c->zoom > 1.1f ? "1.3X" : "1.0X", false, COL_CYAN);
    UiButton((Rectangle){sx, win.y + 214, 130, 30},
             c->scanned[c->active_cam] ? "SCANNED" : "HOLD SCAN",
             c->scanned[c->active_cam] ? "OK" : "INTEL",
             !c->scanned[c->active_cam],
             c->scanned[c->active_cam] ? COL_GREEN : COL_AMBER);
    UiButton((Rectangle){sx, win.y + 250, 130, 28}, "BREACH NODE", "HACK", false, COL_CRIMSON);
}

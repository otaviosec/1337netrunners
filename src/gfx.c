#include "gfx.h"
#include "config.h"
#include "ui.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
    float x, y;
    float vx, vy;
    float len;
    int   layer;
} RainDrop;

typedef struct {
    float x, y;
    float speed;
    int   dir;
    bool  cyan;
} SpinnerCar;

static RenderTexture2D s_target;
static bool            s_inited = false;
static Rectangle       s_dst_rect = {0, 0, VIRTUAL_W, VIRTUAL_H};
static RainDrop        s_rain[MAX_RAIN_DROPS];
static SpinnerCar      s_cars[MAX_TRAFFIC];

static float frand01(unsigned int *seed) {
    *seed = (*seed * 1664525u) + 1013904223u;
    return (float)((*seed >> 8) & 0x00FFFFFFu) / 16777216.0f;
}

void GfxInit(void) {
    if (s_inited) return;
    s_target = LoadRenderTexture(VIRTUAL_W, VIRTUAL_H);
    SetTextureFilter(s_target.texture, TEXTURE_FILTER_POINT);

    unsigned int seed = 0x1337C0DEu;
    for (int i = 0; i < MAX_RAIN_DROPS; i++) {
        int layer = (i < 45) ? 0 : (i < 85 ? 1 : 2);
        s_rain[i].layer = layer;
        s_rain[i].x = frand01(&seed) * (float)VIRTUAL_W;
        s_rain[i].y = frand01(&seed) * (float)VIRTUAL_H;
        float sp = (layer == 0) ? 135.0f : (layer == 1 ? 215.0f : 310.0f);
        s_rain[i].vy = sp * (0.85f + 0.30f * frand01(&seed));
        s_rain[i].vx = -s_rain[i].vy * 0.22f;
        s_rain[i].len = (layer == 0) ? 5.0f : (layer == 1 ? 9.0f : 14.0f);
    }

    for (int i = 0; i < MAX_TRAFFIC; i++) {
        s_cars[i].x = frand01(&seed) * (float)VIRTUAL_W;
        s_cars[i].y = 85.0f + frand01(&seed) * 145.0f;
        s_cars[i].dir = (i % 2 == 0) ? 1 : -1;
        s_cars[i].speed = 12.0f + frand01(&seed) * 28.0f;
        s_cars[i].cyan = (i % 3 != 0);
    }

    s_inited = true;
}

void GfxShutdown(void) {
    if (!s_inited) return;
    UnloadRenderTexture(s_target);
    s_inited = false;
}

void GfxUpdate(float dt, const GameState *g) {
    (void)g;
    for (int i = 0; i < MAX_RAIN_DROPS; i++) {
        s_rain[i].x += s_rain[i].vx * dt;
        s_rain[i].y += s_rain[i].vy * dt;
        if (s_rain[i].y > VIRTUAL_H + 16) {
            s_rain[i].y = -12.0f;
            s_rain[i].x = fmodf(s_rain[i].x + (float)VIRTUAL_W + 90.0f, (float)VIRTUAL_W);
        }
        if (s_rain[i].x < -16.0f) s_rain[i].x += (float)VIRTUAL_W + 16.0f;
    }

    for (int i = 0; i < MAX_TRAFFIC; i++) {
        s_cars[i].x += s_cars[i].speed * (float)s_cars[i].dir * dt;
        if (s_cars[i].dir > 0 && s_cars[i].x > VIRTUAL_W + 18) s_cars[i].x = -18.0f;
        if (s_cars[i].dir < 0 && s_cars[i].x < -18) s_cars[i].x = (float)VIRTUAL_W + 18.0f;
    }
}

static void update_dst_rect(void) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    if (sw <= 0 || sh <= 0) return;

    float sx = (float)sw / (float)VIRTUAL_W;
    float sy = (float)sh / (float)VIRTUAL_H;
    float scale = (sx < sy) ? sx : sy;

    float dw = floorf((float)VIRTUAL_W * scale);
    float dh = floorf((float)VIRTUAL_H * scale);
    s_dst_rect = (Rectangle){
        floorf(((float)sw - dw) * 0.5f),
        floorf(((float)sh - dh) * 0.5f),
        dw,
        dh
    };
}

void GfxBeginVirtual(void) {
    update_dst_rect();
    BeginTextureMode(s_target);
    ClearBackground(COL_BG_DEEP);
}

void GfxDrawCustomCursor(Vector2 pos, CursorStyle style, Color accent, float t) {
    int x = (int)pos.x;
    int y = (int)pos.y;
    if (x < -16 || y < -16 || x > VIRTUAL_W + 16 || y > VIRTUAL_H + 16) return;

    if (style == CURSOR_CROSSHAIR) {
        /* FPS combat reticle handled in center HUD; show subtle mini tracking dot at pointer */
        DrawPixel(x, y, accent);
        DrawPixel(x - 2, y, (Color){accent.r, accent.g, accent.b, 120});
        DrawPixel(x + 2, y, (Color){accent.r, accent.g, accent.b, 120});
        return;
    }

    if (style == CURSOR_RETICLE) {
        int r = 6 + (int)(sinf(t * 6.0f));
        DrawRectangleLines(x - r, y - r, r * 2 + 1, r * 2 + 1, COL_AMBER);
        DrawPixel(x, y, COL_CYAN);
        DrawLine(x - r - 3, y, x - r + 1, y, COL_CYAN);
        DrawLine(x + r - 1, y, x + r + 3, y, COL_CYAN);
        DrawLine(x, y - r - 3, x, y - r + 1, COL_CYAN);
        DrawLine(x, y + r - 1, x, y + r + 3, COL_CYAN);
        return;
    }

    if (style == CURSOR_TEXT) {
        DrawLine(x, y - 5, x, y + 5, accent);
        DrawLine(x - 2, y - 5, x + 2, y - 5, accent);
        DrawLine(x - 2, y + 5, x + 2, y + 5, accent);
        return;
    }

    /* Crisp hand-crafted pixel-art cyberpunk arrow cursor (11x14) */
    static const char *kArrow[13] = {
        "##.........",
        "#@#........",
        "#@@#.......",
        "#@@@#......",
        "#@@@@#.....",
        "#@@@@@#....",
        "#@@@@@@#...",
        "#@@@@@@@#..",
        "#@@@@####..",
        "#@@#@#.....",
        "#@#.#@#....",
        "##..#@#....",
        ".....##...."
    };
    Color fill = (style == CURSOR_HAND) ? COL_AMBER : COL_TEXT;
    Color edge = (Color){4, 8, 16, 255};
    for (int row = 0; row < 13; row++) {
        for (int col = 0; col < 11; col++) {
            char ch = kArrow[row][col];
            if (ch == '#') {
                DrawPixel(x + col + 1, y + row + 1, (Color){0, 0, 0, 120});
                DrawPixel(x + col, y + row, edge);
            } else if (ch == '@') {
                DrawPixel(x + col, y + row, fill);
            }
        }
    }
    /* Glowing cyber tip pixel */
    DrawPixel(x + 1, y + 1, accent);
    DrawPixel(x + 2, y + 2, accent);
}

void GfxEndVirtual(const GameState *g) {
    if (g) {
        if (g->settings.crt_scanlines) {
            GfxDrawScanlines(0.14f);
        }
        /* Draw our own custom pixel-art mouse cursor on top of everything! */
        GfxDrawCustomCursor(GfxMousePos(), g->cursor_style, UiThemeAccent(g), g->time_sec);

        if (g->screen_fade > 0.01f) {
            unsigned char a = (unsigned char)(g->screen_fade * 255.0f);
            DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, (Color){4, 7, 14, a});
        }
    }
    EndTextureMode();

    BeginDrawing();
    ClearBackground((Color){2, 4, 9, 255});
    Rectangle src = {0.0f, 0.0f, (float)VIRTUAL_W, -(float)VIRTUAL_H};
    DrawTexturePro(s_target.texture, src, s_dst_rect, (Vector2){0, 0}, 0.0f, WHITE);
    EndDrawing();
}

Vector2 GfxMousePos(void) {
    Vector2 m = GetMousePosition();
    if (s_dst_rect.width <= 0.0f || s_dst_rect.height <= 0.0f) return (Vector2){-1, -1};
    float vx = (m.x - s_dst_rect.x) * ((float)VIRTUAL_W / s_dst_rect.width);
    float vy = (m.y - s_dst_rect.y) * ((float)VIRTUAL_H / s_dst_rect.height);
    return (Vector2){vx, vy};
}

bool GfxMouseInRect(Rectangle r) {
    Vector2 m = GfxMousePos();
    return (m.x >= r.x && m.x < r.x + r.width && m.y >= r.y && m.y < r.y + r.height);
}

bool GfxClickedRect(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && GfxMouseInRect(r);
}

void GfxDrawBackdrop(Texture2D tex, float dim_alpha) {
    if (tex.id != 0) {
        Rectangle src = {0, 0, (float)tex.width, (float)tex.height};
        Rectangle dst = {0, 0, (float)VIRTUAL_W, (float)VIRTUAL_H};
        DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, COL_BG_DEEP);
    }
    if (dim_alpha > 0.0f) {
        unsigned char a = (unsigned char)(dim_alpha * 255.0f);
        DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, (Color){4, 8, 16, a});
    }
}

void GfxDrawSkylineTraffic(float t) {
    for (int i = 0; i < MAX_TRAFFIC; i++) {
        int x = (int)s_cars[i].x;
        int y = (int)s_cars[i].y;
        float pulse = 0.7f + 0.3f * sinf(t * 4.0f + (float)i);
        Color head = s_cars[i].cyan ? COL_CYAN : COL_AMBER;
        Color tail = s_cars[i].cyan ? (Color){40, 140, 210, 140} : (Color){220, 68, 52, 160};
        head.a = (unsigned char)(200.0f * pulse);
        DrawRectangle(x, y, 2, 1, head);
        DrawRectangle(x - s_cars[i].dir * 2, y, 3, 1, tail);
        DrawRectangle(x - s_cars[i].dir * 5, y, 2, 1, (Color){tail.r, tail.g, tail.b, 55});
    }
}

void GfxDrawRain(float t, float intensity, Rectangle clip) {
    if (intensity <= 0.01f) return;
    int count = (int)((float)MAX_RAIN_DROPS * intensity);
    if (count > MAX_RAIN_DROPS) count = MAX_RAIN_DROPS;

    BeginScissorMode((int)clip.x, (int)clip.y, (int)clip.width, (int)clip.height);
    for (int i = 0; i < count; i++) {
        const RainDrop *d = &s_rain[i];
        int x0 = (int)d->x;
        int y0 = (int)d->y;
        int x1 = (int)(d->x - d->len * 0.22f);
        int y1 = (int)(d->y + d->len);
        unsigned char alpha = (d->layer == 0) ? 34 : (d->layer == 1 ? 58 : 88);
        Color c = (d->layer == 2) ? (Color){160, 224, 248, alpha} : (Color){120, 178, 210, alpha};
        DrawLine(x0, y0, x1, y1, c);

        if (d->layer == 2 && y1 > (int)(clip.y + clip.height) - 48 && ((i + (int)(t * 14.0f)) % 9 == 0)) {
            DrawPixel(x1 - 1, y1, (Color){170, 232, 255, 95});
            DrawPixel(x1 + 1, y1, (Color){170, 232, 255, 95});
        }
    }
    EndScissorMode();
}

void GfxDrawDitherShade(Rectangle r, Color c) {
    int x0 = (int)r.x, y0 = (int)r.y;
    int x1 = x0 + (int)r.width, y1 = y0 + (int)r.height;
    for (int y = y0; y < y1; y += 2) {
        int off = (y & 2) ? 1 : 0;
        for (int x = x0 + off; x < x1; x += 2) {
            DrawPixel(x, y, c);
        }
    }
}

void GfxDrawVignette(float alpha) {
    int a_edge = (int)(alpha * 195.0f);
    if (a_edge > 255) a_edge = 255;
    DrawRectangleGradientV(0, 0, VIRTUAL_W, 42, (Color){2, 5, 10, (unsigned char)a_edge}, (Color){2, 5, 10, 0});
    DrawRectangleGradientV(0, VIRTUAL_H - 44, VIRTUAL_W, 44, (Color){2, 5, 10, 0}, (Color){2, 5, 10, (unsigned char)a_edge});
    DrawRectangleGradientH(0, 0, 36, VIRTUAL_H, (Color){2, 5, 10, (unsigned char)(a_edge * 0.7f)}, (Color){2, 5, 10, 0});
    DrawRectangleGradientH(VIRTUAL_W - 36, 0, 36, VIRTUAL_H, (Color){2, 5, 10, 0}, (Color){2, 5, 10, (unsigned char)(a_edge * 0.7f)});
}

void GfxDrawScanlines(float alpha) {
    unsigned char a = (unsigned char)(alpha * 255.0f);
    for (int y = 0; y < VIRTUAL_H; y += 2) {
        DrawRectangle(0, y, VIRTUAL_W, 1, (Color){0, 0, 0, a});
    }
}

void GfxDrawNoiseBar(int y, int h, float t, Color c) {
    unsigned int seed = (unsigned int)(t * 1000.0f) ^ (unsigned int)(y * 37);
    for (int row = y; row < y + h; row++) {
        for (int x = 0; x < VIRTUAL_W; x += 4) {
            if ((int)(frand01(&seed) * 10.0f) < 3) {
                DrawRectangle(x, row, 3, 1, c);
            }
        }
    }
}

/* Crisp hand-crafted pixel-art desktop application icons */
void GfxDrawAppIcon(AppId app, int x, int y, bool selected, float t) {
    Color frame = selected ? COL_CYAN : COL_BORDER;
    Color bg    = selected ? (Color){16, 40, 64, 240} : (Color){9, 17, 30, 225};
    DrawRectangle(x, y, 22, 22, bg);
    DrawRectangleLines(x, y, 22, 22, frame);
    DrawPixel(x + 1, y + 1, selected ? COL_AMBER : COL_TEAL);

    int ix = x + 3;
    int iy = y + 3;
    float pulse = 0.5f + 0.5f * sinf(t * 5.0f);

    switch (app) {
        case APP_MESSAGES:
            DrawRectangle(ix + 1, iy + 3, 14, 10, (Color){20, 48, 72, 255});
            DrawRectangleLines(ix + 1, iy + 3, 14, 10, COL_CYAN);
            DrawLine(ix + 2, iy + 4, ix + 8, iy + 9, COL_CYAN);
            DrawLine(ix + 14, iy + 4, ix + 8, iy + 9, COL_CYAN);
            DrawRectangle(ix + 11, iy + 1, 4, 4, COL_AMBER);
            break;

        case APP_BROWSER:
            DrawCircleLines(ix + 8, iy + 8, 6.0f, COL_BLUE);
            DrawLine(ix + 2, iy + 8, ix + 14, iy + 8, COL_CYAN);
            DrawLine(ix + 8, iy + 2, ix + 8, iy + 14, COL_CYAN);
            DrawRectangleLines(ix + 5, iy + 3, 6, 10, COL_TEAL);
            DrawPixel(ix + 8, iy + 8, COL_AMBER);
            break;

        case APP_DARKNET:
            DrawRectangle(ix + 4, iy + 2, 8, 7, COL_VIOLET);
            DrawRectangle(ix + 3, iy + 4, 10, 5, COL_VIOLET);
            DrawRectangle(ix + 5, iy + 9, 6, 3, COL_VIOLET);
            DrawRectangle(ix + 5, iy + 5, 2, 2, COL_BG_DEEP);
            DrawRectangle(ix + 9, iy + 5, 2, 2, COL_BG_DEEP);
            DrawPixel(ix + 5, iy + 5, pulse > 0.5f ? COL_CRIMSON : COL_AMBER);
            DrawPixel(ix + 10, iy + 5, pulse > 0.5f ? COL_CRIMSON : COL_AMBER);
            break;

        case APP_TERMINAL:
            DrawRectangle(ix + 1, iy + 2, 14, 12, (Color){5, 16, 14, 255});
            DrawRectangleLines(ix + 1, iy + 2, 14, 12, COL_GREEN);
            DrawLine(ix + 4, iy + 5, ix + 7, iy + 8, COL_GREEN);
            DrawLine(ix + 4, iy + 11, ix + 7, iy + 8, COL_GREEN);
            if (pulse > 0.4f) DrawRectangle(ix + 9, iy + 10, 4, 2, COL_GREEN);
            break;

        case APP_CAMERAS:
            DrawRectangle(ix + 2, iy + 5, 10, 7, (Color){44, 64, 82, 255});
            DrawRectangleLines(ix + 2, iy + 5, 10, 7, COL_TEXT);
            DrawRectangle(ix + 12, iy + 6, 3, 5, COL_CYAN);
            DrawLine(ix + 5, iy + 12, ix + 3, iy + 15, COL_TEXT_DIM);
            DrawRectangle(ix + 4, iy + 7, 2, 2, pulse > 0.5f ? COL_CRIMSON : (Color){90, 20, 30, 255});
            break;

        case APP_CITYMAP:
            DrawRectangle(ix + 1, iy + 2, 14, 12, (Color){8, 22, 36, 255});
            DrawLine(ix + 1, iy + 6, ix + 15, iy + 6, COL_BORDER);
            DrawLine(ix + 1, iy + 10, ix + 15, iy + 10, COL_BORDER);
            DrawLine(ix + 6, iy + 2, ix + 6, iy + 14, COL_BORDER);
            DrawLine(ix + 11, iy + 2, ix + 11, iy + 14, COL_BORDER);
            DrawRectangle(ix + 4, iy + 4, 3, 3, COL_CYAN);
            DrawRectangle(ix + 10, iy + 9, 3, 3, COL_AMBER);
            DrawLine(ix + 5, iy + 5, ix + 11, iy + 10, COL_TEAL);
            break;

        case APP_SETTINGS:
            /* Gear / Wallpaper Personalization icon */
            DrawCircleLines(ix + 8, iy + 8, 5.0f, COL_AMBER);
            DrawRectangle(ix + 7, iy + 1, 2, 3, COL_AMBER);
            DrawRectangle(ix + 7, iy + 12, 2, 3, COL_AMBER);
            DrawRectangle(ix + 1, iy + 7, 3, 2, COL_AMBER);
            DrawRectangle(ix + 12, iy + 7, 3, 2, COL_AMBER);
            DrawRectangle(ix + 6, iy + 6, 4, 4, COL_CYAN);
            break;

        case APP_SOCIAL:
            DrawRectangle(ix + 3, iy + 11, 2, 3, COL_CYAN);
            DrawRectangle(ix + 7, iy + 8, 2, 6, COL_CYAN);
            DrawRectangle(ix + 11, iy + 4, 2, 10, COL_AMBER);
            DrawRectangleLines(ix + 1, iy + 2, 14, 13, COL_BORDER);
            break;

        default:
            break;
    }
}

void GfxDrawGearIcon(int category, int variant, int x, int y, Color accent) {
    DrawRectangle(x, y, 36, 36, (Color){7, 13, 24, 245});
    DrawRectangleLines(x, y, 36, 36, COL_BORDER);
    Color hi = accent;
    Color mid = COL_TEAL;

    if (category == 0) {
        DrawRectangle(x + 6, y + 6, 24, 15, (Color){14, 28, 44, 255});
        DrawRectangleLines(x + 6, y + 6, 24, 15, hi);
        DrawRectangle(x + 9, y + 9, 10 + variant * 3, 2, mid);
        DrawRectangle(x + 9, y + 13, 14, 2, COL_TEXT_DIM);
        DrawRectangle(x + 4, y + 23, 28, 6, (Color){26, 38, 52, 255});
        DrawRectangleLines(x + 4, y + 23, 28, 6, COL_BORDER);
        for (int k = 0; k < 6; k++) DrawPixel(x + 7 + k * 4, y + 26, hi);
    } else if (category == 1) {
        for (int i = 0; i < 4; i++) DrawLine(x + 5, y + 20 + i * 3, x + 31, y + 20 + i * 3, COL_BORDER);
        DrawLine(x + 18, y + 7, x + 8, y + 29, mid);
        DrawLine(x + 18, y + 7, x + 28, y + 29, mid);
        DrawRectangleLines(x + 13 - variant, y + 9, 10 + variant * 2, 10, hi);
        DrawRectangle(x + 16, y + 12, 4, 4, COL_AMBER);
    } else {
        DrawCircleLines(x + 18, y + 18, 10.0f, COL_BORDER);
        DrawCircleLines(x + 18, y + 18, 6.0f + (float)variant, hi);
        DrawRectangle(x + 16, y + 16, 4, 4, COL_AMBER);
        DrawLine(x + 4, y + 18, x + 11, y + 18, mid);
        DrawLine(x + 25, y + 18, x + 32, y + 18, mid);
        DrawLine(x + 18, y + 4, x + 18, y + 11, mid);
        DrawLine(x + 18, y + 25, x + 18, y + 32, mid);
    }
}

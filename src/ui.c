#include "ui.h"
#include "config.h"
#include "gfx.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* Crisp 5x7 micro bitmap pixel font (ASCII 32..95) */
static const unsigned char kFont5x7[64][7] = {
    [' ' - 32] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    ['!' - 32] = {0x04,0x04,0x04,0x04,0x04,0x00,0x04},
    ['"' - 32] = {0x0A,0x0A,0x00,0x00,0x00,0x00,0x00},
    ['#' - 32] = {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00},
    ['$' - 32] = {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04},
    ['%' - 32] = {0x19,0x1A,0x04,0x04,0x0B,0x13,0x00},
    ['&' - 32] = {0x0C,0x12,0x0C,0x15,0x12,0x0D,0x00},
    ['\'' - 32]= {0x04,0x04,0x00,0x00,0x00,0x00,0x00},
    ['(' - 32] = {0x02,0x04,0x08,0x08,0x08,0x04,0x02},
    [')' - 32] = {0x08,0x04,0x02,0x02,0x02,0x04,0x08},
    ['*' - 32] = {0x00,0x0A,0x04,0x1F,0x04,0x0A,0x00},
    ['+' - 32] = {0x00,0x04,0x04,0x1F,0x04,0x04,0x00},
    [',' - 32] = {0x00,0x00,0x00,0x00,0x04,0x04,0x08},
    ['-' - 32] = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00},
    ['.' - 32] = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C},
    ['/' - 32] = {0x01,0x02,0x02,0x04,0x08,0x08,0x10},
    ['0' - 32] = {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},
    ['1' - 32] = {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},
    ['2' - 32] = {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F},
    ['3' - 32] = {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E},
    ['4' - 32] = {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},
    ['5' - 32] = {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
    ['6' - 32] = {0x0E,0x10,0x1E,0x11,0x11,0x11,0x0E},
    ['7' - 32] = {0x1F,0x01,0x02,0x04,0x04,0x04,0x04},
    ['8' - 32] = {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},
    ['9' - 32] = {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},
    [':' - 32] = {0x00,0x04,0x04,0x00,0x04,0x04,0x00},
    [';' - 32] = {0x00,0x04,0x04,0x00,0x04,0x04,0x08},
    ['<' - 32] = {0x02,0x04,0x08,0x10,0x08,0x04,0x02},
    ['=' - 32] = {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00},
    ['>' - 32] = {0x08,0x04,0x02,0x01,0x02,0x04,0x08},
    ['?' - 32] = {0x0E,0x11,0x01,0x06,0x04,0x00,0x04},
    ['@' - 32] = {0x0E,0x11,0x17,0x15,0x17,0x10,0x0E},
    ['A' - 32] = {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},
    ['B' - 32] = {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
    ['C' - 32] = {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
    ['D' - 32] = {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E},
    ['E' - 32] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
    ['F' - 32] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
    ['G' - 32] = {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F},
    ['H' - 32] = {0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
    ['I' - 32] = {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
    ['J' - 32] = {0x07,0x02,0x02,0x02,0x12,0x12,0x0C},
    ['K' - 32] = {0x11,0x12,0x14,0x18,0x14,0x12,0x11},
    ['L' - 32] = {0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
    ['M' - 32] = {0x11,0x1B,0x15,0x11,0x11,0x11,0x11},
    ['N' - 32] = {0x11,0x19,0x15,0x13,0x11,0x11,0x11},
    ['O' - 32] = {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
    ['P' - 32] = {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},
    ['Q' - 32] = {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},
    ['R' - 32] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
    ['S' - 32] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},
    ['T' - 32] = {0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
    ['U' - 32] = {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
    ['V' - 32] = {0x11,0x11,0x11,0x11,0x11,0x0A,0x04},
    ['W' - 32] = {0x11,0x11,0x11,0x11,0x15,0x1B,0x11},
    ['X' - 32] = {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
    ['Y' - 32] = {0x11,0x11,0x0A,0x04,0x04,0x04,0x04},
    ['Z' - 32] = {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
    ['[' - 32] = {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E},
    ['\\' - 32]= {0x10,0x08,0x08,0x04,0x02,0x02,0x01},
    [']' - 32] = {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E},
    ['^' - 32] = {0x04,0x0A,0x11,0x00,0x00,0x00,0x00},
    ['_' - 32] = {0x00,0x00,0x00,0x00,0x00,0x00,0x1F},
};

void UiMicro(const char *text, int x, int y, Color col) {
    if (!text) return;
    int cx = x;
    for (const char *p = text; *p; p++) {
        unsigned char ch = (unsigned char)toupper((unsigned char)*p);
        if (ch >= 32 && ch < 96) {
            const unsigned char *glyph = kFont5x7[ch - 32];
            for (int row = 0; row < 7; row++) {
                unsigned char bits = glyph[row];
                if (!bits) continue;
                for (int bit = 0; bit < 5; bit++) {
                    if (bits & (1u << (4 - bit))) {
                        DrawPixel(cx + bit, y + row + 1, (Color){2, 4, 8, 175});
                        DrawPixel(cx + bit, y + row, col);
                    }
                }
            }
        }
        cx += 6;
    }
}

int UiMicroWidth(const char *text) {
    if (!text || !*text) return 0;
    return (int)strlen(text) * 6 - 1;
}

void UiText(const char *text, int x, int y, int size, Color col) {
    if (!text) return;
    int snapped = (size >= 18) ? 20 : 10;
    Font f = GetFontDefault();
    float spacing = (snapped >= 20) ? 2.0f : 1.0f;
    DrawTextEx(f, text, (Vector2){(float)(x + 1), (float)(y + 1)}, (float)snapped, spacing, (Color){2, 5, 10, 200});
    DrawTextEx(f, text, (Vector2){(float)x, (float)y}, (float)snapped, spacing, col);
}

int UiTextWidth(const char *text, int size) {
    if (!text) return 0;
    int snapped = (size >= 18) ? 20 : 10;
    float spacing = (snapped >= 20) ? 2.0f : 1.0f;
    return (int)MeasureTextEx(GetFontDefault(), text, (float)snapped, spacing).x;
}

void UiTextCentered(const char *text, int cx, int y, int size, Color col) {
    int w = UiTextWidth(text, size);
    UiText(text, cx - w / 2, y, size, col);
}

const char *UiOsName(OsProfile os) {
    switch (os) {
        case OS_HACKOS: return "HACKOS 2089";
        case OS_DOORS:  return "DOORS 11";
        case OS_FUJIN:  return "FUJIN OS X";
        default:        return "HACKOS 2089";
    }
}

const char *UiOsTagline(OsProfile os) {
    switch (os) {
        case OS_HACKOS: return "KALI-LIKE PENTEST KERNEL";
        case OS_DOORS:  return "WINDOWS-LIKE DESKTOP SHELL";
        case OS_FUJIN:  return "MAC-LIKE AQUA WORKSPACE";
        default:        return "KALI-LIKE PENTEST KERNEL";
    }
}

Color UiThemeAccent(const GameState *g) {
    if (!g) return COL_CYAN;
    switch (g->settings.os_profile) {
        case OS_HACKOS: return COL_CYAN;
        case OS_DOORS:  return COL_BLUE;
        case OS_FUJIN:  return COL_VIOLET;
        default:        return COL_CYAN;
    }
}

Color UiThemeSecondary(const GameState *g) {
    if (!g) return COL_GREEN;
    switch (g->settings.os_profile) {
        case OS_HACKOS: return COL_GREEN;
        case OS_DOORS:  return COL_AMBER;
        case OS_FUJIN:  return COL_SILVER;
        default:        return COL_GREEN;
    }
}

void UiPanel(Rectangle r, Color bg, Color border, Color accent) {
    int x = (int)r.x, y = (int)r.y, w = (int)r.width, h = (int)r.height;
    DrawRectangle(x + 2, y + 2, w, h, (Color){0, 0, 0, 110});
    DrawRectangle(x, y, w, h, bg);
    DrawRectangle(x + 1, y + 1, w - 2, 1, (Color){180, 224, 255, 22});
    DrawRectangleLines(x, y, w, h, border);
    DrawRectangle(x, y, 2, h, accent);
    DrawPixel(x + w - 2, y + 1, accent);
    DrawPixel(x + w - 3, y + 1, accent);
    DrawPixel(x + w - 2, y + 2, accent);
}

void UiHeader(const char *subtitle, const GameState *g) {
    Color acc = UiThemeAccent(g);
    DrawRectangle(0, 0, VIRTUAL_W, 34, (Color){5, 10, 18, 225});
    DrawRectangle(0, 34, VIRTUAL_W, 1, COL_BORDER);
    DrawRectangle(0, 35, VIRTUAL_W, 1, (Color){0, 0, 0, 130});

    DrawRectangle(12, 8, 3, 18, acc);
    DrawRectangle(17, 8, 2, 10, COL_AMBER);
    UiText("1337 // NETRUNNERS", 24, 7, 10, COL_TEXT);
    UiMicro(subtitle, 24, 20, COL_TEXT_DIM);

    char info[64];
    if (g && g->has_session) {
        snprintf(info, sizeof(info), "%s  |  ED:%d  CRED:%d  HEAT:%d%%",
                 UiOsName(g->settings.os_profile), g->stats.credits, g->stats.cred, g->stats.heat);
        int iw = UiMicroWidth(info);
        Color hc = (g->stats.heat >= 70) ? COL_CRIMSON : (g->stats.heat >= 35 ? COL_AMBER : acc);
        UiMicro(info, VIRTUAL_W - iw - 14, 13, hc);
    } else {
        const char *os = g ? UiOsName(g->settings.os_profile) : "HACKOS 2089";
        int iw = UiMicroWidth(os);
        UiMicro(os, VIRTUAL_W - iw - 14, 13, acc);
    }
}

bool UiButton(Rectangle r, const char *label, const char *tag, bool selected, Color accent) {
    bool hovered = GfxMouseInRect(r);
    bool active  = selected || hovered;

    Color bg     = active ? COL_PANEL_HI : COL_PANEL;
    Color border = active ? accent : COL_BORDER;
    Color bar    = active ? accent : COL_BORDER_DIM;

    UiPanel(r, bg, border, bar);

    if (active) {
        DrawRectangle((int)r.x + 2, (int)r.y + 1, (int)r.width - 3, (int)r.height - 2,
                      (Color){accent.r, accent.g, accent.b, 18});
        UiMicro(">", (int)r.x + 8, (int)r.y + (int)r.height / 2 - 3, accent);
    }

    UiText(label, (int)r.x + (active ? 18 : 12), (int)r.y + (int)r.height / 2 - 5, 10,
           active ? COL_TEXT : COL_TEXT_DIM);

    if (tag && *tag) {
        int tw = UiMicroWidth(tag);
        UiMicro(tag, (int)(r.x + r.width) - tw - 10, (int)r.y + (int)r.height / 2 - 3,
                active ? COL_AMBER : COL_TEXT_MUTED);
    }

    return GfxClickedRect(r);
}

void UiBadge(int x, int y, const char *text, Color fg, Color bg) {
    int w = UiMicroWidth(text) + 8;
    DrawRectangle(x, y, w, 11, bg);
    DrawRectangleLines(x, y, w, 11, fg);
    UiMicro(text, x + 4, y + 2, fg);
}

void UiStatBar(int x, int y, int w, int h, const char *label, int val, int max_val, Color col) {
    if (max_val <= 0) max_val = 1;
    if (val < 0) val = 0;
    if (val > max_val) val = max_val;

    UiMicro(label, x, y, COL_TEXT_DIM);
    char num[16];
    snprintf(num, sizeof(num), "%d", val);
    UiMicro(num, x + w - UiMicroWidth(num), y, COL_TEXT);

    int by = y + 9;
    DrawRectangle(x, by, w, h, (Color){6, 12, 22, 240});
    DrawRectangleLines(x, by, w, h, COL_BORDER_DIM);

    int fill = (w - 2) * val / max_val;
    if (fill > 0) {
        DrawRectangle(x + 1, by + 1, fill, h - 2, col);
        for (int tx = x + 6; tx < x + 1 + fill; tx += 6) {
            DrawRectangle(tx, by + 1, 1, h - 2, (Color){4, 9, 16, 120});
        }
    }
}

void UiToast(const GameState *g) {
    if (!g || g->toast_timer <= 0.0f || g->toast[0] == '\0') return;
    int tw = UiMicroWidth(g->toast);
    int w = tw + 22;
    if (w > VIRTUAL_W - 24) w = VIRTUAL_W - 24;
    int x = (VIRTUAL_W - w) / 2;
    int y = 38;
    UiPanel((Rectangle){(float)x, (float)y, (float)w, 16.0f},
            (Color){10, 22, 36, 244}, COL_AMBER, COL_AMBER);
    UiMicro(g->toast, x + 10, y + 5, COL_TEXT);
}

void UiFooterHint(const char *left_hint, const char *right_hint) {
    DrawRectangle(0, VIRTUAL_H - 18, VIRTUAL_W, 18, (Color){5, 9, 16, 235});
    DrawRectangle(0, VIRTUAL_H - 18, VIRTUAL_W, 1, COL_BORDER_DIM);
    if (left_hint)  UiMicro(left_hint, 10, VIRTUAL_H - 12, COL_TEXT_DIM);
    if (right_hint) {
        int rw = UiMicroWidth(right_hint);
        UiMicro(right_hint, VIRTUAL_W - rw - 10, VIRTUAL_H - 12, COL_TEXT_MUTED);
    }
}

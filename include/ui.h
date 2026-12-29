#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"
#include "types.h"

/* Crisp bitmap pixel typography */
void UiText(const char *text, int x, int y, int size, Color col);
void UiTextCentered(const char *text, int cx, int y, int size, Color col);
int  UiTextWidth(const char *text, int size);
void UiMicro(const char *text, int x, int y, Color col);
int  UiMicroWidth(const char *text);

/* Cyber-glass beveled pixel panels & controls */
void UiPanel(Rectangle r, Color bg, Color border, Color accent);
void UiHeader(const char *subtitle, const GameState *g);
bool UiButton(Rectangle r, const char *label, const char *tag, bool selected, Color accent);
void UiBadge(int x, int y, const char *text, Color fg, Color bg);
void UiStatBar(int x, int y, int w, int h, const char *label, int val, int max_val, Color col);
void UiToast(const GameState *g);
void UiFooterHint(const char *left_hint, const char *right_hint);

/* OS Profile helpers: HackOS (Kali) / Doors (Windows) / Fujin (macOS) */
const char *UiOsName(OsProfile os);
const char *UiOsTagline(OsProfile os);
Color       UiThemeAccent(const GameState *g);
Color       UiThemeSecondary(const GameState *g);

#endif /* UI_H */

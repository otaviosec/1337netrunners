#ifndef GFX_H
#define GFX_H

#include <stdbool.h>
#include "raylib.h"
#include "types.h"

void    GfxInit(void);
void    GfxShutdown(void);
void    GfxUpdate(float dt, const GameState *g);

void    GfxBeginVirtual(void);
void    GfxEndVirtual(const GameState *g);

/* Convert window mouse coords into virtual 640x360 pixel space */
Vector2 GfxMousePos(void);
bool    GfxMouseInRect(Rectangle r);
bool    GfxClickedRect(Rectangle r);

/* Custom pixel-art mouse cursor */
void    GfxDrawCustomCursor(Vector2 pos, CursorStyle style, Color accent, float t);

/* Atmospheric realistic pixel-art live overlays */
void    GfxDrawBackdrop(Texture2D tex, float dim_alpha);
void    GfxDrawSkylineTraffic(float t);
void    GfxDrawRain(float t, float intensity, Rectangle clip);
void    GfxDrawDitherShade(Rectangle r, Color c);
void    GfxDrawVignette(float alpha);
void    GfxDrawScanlines(float alpha);
void    GfxDrawNoiseBar(int y, int h, float t, Color c);

/* Crisp pixel-art icon library */
void    GfxDrawAppIcon(AppId app, int x, int y, bool selected, float t);
void    GfxDrawGearIcon(int category, int variant, int x, int y, Color accent);

#endif /* GFX_H */

#ifndef SCREENS_H
#define SCREENS_H

#include "types.h"

/* Menus */
void ScreenTitleUpdate(GameState *g);
void ScreenTitleDraw(const GameState *g);
void ScreenOptionsUpdate(GameState *g);
void ScreenOptionsDraw(const GameState *g);
void ScreenNetworkUpdate(GameState *g);
void ScreenNetworkDraw(const GameState *g);

/* Character Creation */
void ScreenBackgroundUpdate(GameState *g);
void ScreenBackgroundDraw(const GameState *g);
void ScreenLoadoutUpdate(GameState *g);
void ScreenLoadoutDraw(const GameState *g);

/* Desktop OS Shell (HackOS / Doors / Fujin) */
void ScreenDesktopUpdate(GameState *g, float dt);
void ScreenDesktopDraw(const GameState *g);

/* First-Person Neural Guard Hijack Mode */
void ScreenFPSUpdate(GameState *g, float dt);
void ScreenFPSDraw(const GameState *g);

/* Playable Apps inside Desktop */
void AppTerminalInit(GameState *g);
void AppTerminalLog(GameState *g, const char *line);
void AppTerminalStartBreach(GameState *g, int node_idx);
void AppTerminalUpdate(GameState *g, float dt, Rectangle win);
void AppTerminalDraw(const GameState *g, Rectangle win);

void AppCamerasUpdate(GameState *g, float dt, Rectangle win);
void AppCamerasDraw(const GameState *g, Rectangle win);

void AppMessagesUpdate(GameState *g, Rectangle win);
void AppMessagesDraw(const GameState *g, Rectangle win);

void AppCityMapUpdate(GameState *g, Rectangle win);
void AppCityMapDraw(const GameState *g, Rectangle win);

void AppDarknetUpdate(GameState *g, Rectangle win);
void AppDarknetDraw(const GameState *g, Rectangle win);

void AppBrowserUpdate(GameState *g, Rectangle win);
void AppBrowserDraw(const GameState *g, Rectangle win);

void AppSettingsUpdate(GameState *g, Rectangle win);
void AppSettingsDraw(const GameState *g, Rectangle win);

void AppSocialUpdate(GameState *g, Rectangle win);
void AppSocialDraw(const GameState *g, Rectangle win);

#endif /* SCREENS_H */

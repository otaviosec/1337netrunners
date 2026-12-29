#ifndef CONFIG_H
#define CONFIG_H

#include "raylib.h"

/* Crisp 16:9 pixel-art virtual canvas (exact 2x at 1280x720, 3x at 1920x1080) */
#define VIRTUAL_W 640
#define VIRTUAL_H 360

#define WINDOW_INIT_W 1280
#define WINDOW_INIT_H 720
#define WINDOW_TITLE  "1337 NETRUNNERS"

/* Limits */
#define MAX_ORIGINS        4
#define MAX_GEAR_CHOICES   3
#define MAX_APPS           8
#define MAX_WALLPAPERS     7
#define MAX_CAMERAS        6
#define MAX_NODES          6
#define MAX_MISSIONS       6
#define MAX_SHOP_ITEMS     6
#define MAX_NEWS           5
#define MAX_TERM_LINES     14
#define MAX_TERM_INPUT     48
#define MAX_RAIN_DROPS     110
#define MAX_TRAFFIC        14
#define MAX_BREACH_GRID    4
#define MAX_BREACH_SEQ     4
#define MAX_BREACH_BUFFER  6

/* Object-Oriented Engine & Real-Time Procedural Facility Limits */
#define ENGINE_MAX_OBJECTS 128
#define FAC_GRID_W         28
#define FAC_GRID_H         20
#define FAC_MAX_ROOMS      8
#define FAC_MAX_GUARDS     10
#define FAC_MAX_DEBRIS     48
#define FAC_MAX_PARTICLES  96

/* Cohesive atmospheric cyberpunk pixel-art palette */
#define COL_BG_DEEP    ((Color){  5,   9,  16, 255})
#define COL_PANEL      ((Color){  9,  16,  28, 228})
#define COL_PANEL_DARK ((Color){  6,  11,  20, 242})
#define COL_PANEL_HI   ((Color){ 16,  30,  48, 238})
#define COL_BORDER     ((Color){ 36,  72, 104, 255})
#define COL_BORDER_DIM ((Color){ 22,  42,  64, 255})

#define COL_CYAN       ((Color){ 72, 224, 248, 255})
#define COL_TEAL       ((Color){ 34, 158, 178, 255})
#define COL_BLUE       ((Color){ 54, 142, 250, 255})
#define COL_AMBER      ((Color){245, 178,  68, 255})
#define COL_ORANGE     ((Color){232, 118,  52, 255})
#define COL_CRIMSON    ((Color){235,  64,  88, 255})
#define COL_BLOOD      ((Color){168,  22,  38, 255})
#define COL_GREEN      ((Color){ 72, 224, 142, 255})
#define COL_VIOLET     ((Color){168, 122, 248, 255})
#define COL_SILVER     ((Color){198, 212, 228, 255})

#define COL_TEXT       ((Color){222, 236, 248, 255})
#define COL_TEXT_DIM   ((Color){126, 152, 178, 255})
#define COL_TEXT_MUTED ((Color){ 76,  98, 122, 255})

#endif /* CONFIG_H */

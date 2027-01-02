#ifndef ENGINE_TILESET_H
#define ENGINE_TILESET_H

#include "raylib.h"
#include <stdbool.h>

#define TILE_PX 24

typedef enum {
    TS_FLOOR_MARBLE = 0,
    TS_FLOOR_CORRIDOR,
    TS_FLOOR_SERVER,
    TS_FLOOR_CARPET,
    TS_FLOOR_HAZARD,
    TS_WALL_ROOF,
    TS_WALL_CONCRETE,
    TS_WALL_GLASS,
    TS_WALL_SERVER,
    TS_DOOR_OPEN,
    TS_COUNT
} TileSpriteId;

typedef enum {
    PROP_DESK = 0,
    PROP_SERVER_TOWER,
    PROP_CRATE,
    PROP_HOLO_PLANT,
    PROP_TERM_CONSOLE,
    PROP_STEAM_VENT,
    PROP_COUNT
} PropKind;

void      TilesetLoad(void);
void      TilesetUnload(void);
Texture2D TilesetGetTile(TileSpriteId id);
Texture2D TilesetGetProp(PropKind kind);

/* Draw crisp pixel-art 3/4 top-down tile or prop at exact integer coordinates */
void      TilesetDrawTile(TileSpriteId id, int x, int y, float scale, Color tint);
void      TilesetDrawProp(PropKind kind, int x, int y, float scale, float time_sec, bool hacked);

#endif /* ENGINE_TILESET_H */

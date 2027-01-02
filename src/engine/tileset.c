#include "engine/tileset.h"
#include "config.h"
#include <math.h>
#include <stdint.h>

static Texture2D s_tiles[TS_COUNT];
static Texture2D s_props[PROP_COUNT];
static bool      s_loaded = false;

static uint32_t hash2d(int x, int y, uint32_t seed) {
    uint32_t h = ((uint32_t)x * 374761393u + (uint32_t)y * 668265263u) ^ seed;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static Color shade_col(Color c, int delta) {
    int r = (int)c.r + delta;
    int g = (int)c.g + delta;
    int b = (int)c.b + delta;
    if (r < 0) r = 0; else if (r > 255) r = 255;
    if (g < 0) g = 0; else if (g > 255) g = 255;
    if (b < 0) b = 0; else if (b > 255) b = 255;
    return (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, c.a};
}

static Texture2D bake_img(Image img) {
    Texture2D t = LoadTextureFromImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_POINT);
    SetTextureWrap(t, TEXTURE_WRAP_CLAMP);
    UnloadImage(img);
    return t;
}

static void build_floor_marble(Image *img) {
    Color base = {22, 31, 44, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            uint32_t h = hash2d(x, y, 0x11u);
            int d = ((int)(h % 7)) - 3;
            /* Subtle diagonal wet marble specular sheen */
            if (((x + y) == 14 || (x + y) == 15) && (x > 4 && x < 18)) d += 10;
            if (((x - y) == 6) && (h % 3 == 0)) d += 6;
            Color c = shade_col(base, d);
            /* Crisp beveled 12x12 sub-tile grout seams (classic FireRed interior polish!) */
            if (x == 0 || y == 0 || x == 12 || y == 12) c = shade_col(base, -10);
            else if (x == 1 || y == 1 || x == 13 || y == 13) c = shade_col(c, 6);
            ImageDrawPixel(img, x, y, c);
        }
    }
}

static void build_floor_corridor(Image *img) {
    Color base = {28, 35, 44, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            uint32_t h = hash2d(x, y, 0x22u);
            int d = ((int)(h % 9)) - 4;
            if ((x == 0 || y == 0) || (y == 12 && (x % 2 == 0))) d -= 10;
            if (x == 1 || y == 1) d += 5;
            /* Corner rivets */
            if ((x == 3 || x == 20) && (y == 3 || y == 20)) d += 14;
            ImageDrawPixel(img, x, y, shade_col(base, d));
        }
    }
}

static void build_floor_server(Image *img) {
    Color steel = {19, 27, 37, 255};
    Color under = {8, 16, 26, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            bool is_slot = ((y % 4 == 2) && (x >= 3 && x <= 20) && (x != 11 && x != 12));
            if (is_slot) {
                /* Under-floor glowing cyan fiber optic cable */
                if (x == 7 || x == 16) ImageDrawPixel(img, x, y, (Color){26, 118, 148, 255});
                else ImageDrawPixel(img, x, y, under);
            } else {
                int d = (((x + y) & 1) ? 2 : -2);
                if (x == 0 || y == 0 || x == 23 || y == 23) d -= 8;
                else if (x == 1 || y == 1) d += 7;
                ImageDrawPixel(img, x, y, shade_col(steel, d));
            }
        }
    }
}

static void build_floor_carpet(Image *img) {
    Color base = {17, 38, 48, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            uint32_t h = hash2d(x, y, 0x44u);
            int weave = ((x ^ y) & 1) ? 4 : -3;
            int d = weave + ((int)(h % 5) - 2);
            Color c = shade_col(base, d);
            /* Subtle woven executive gold micro-piping */
            if (y == 2 || y == 21) c = (Color){110, 86, 44, 255};
            ImageDrawPixel(img, x, y, c);
        }
    }
}

static void build_floor_hazard(Image *img) {
    Color steel = {30, 36, 44, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            uint32_t h = hash2d(x, y, 0x55u);
            int d = (int)(h % 7) - 3;
            if (y >= 19) {
                /* Crisp diagonal yellow-amber & obsidian caution stripe */
                bool stripe = (((x + y) / 4) & 1) == 0;
                Color sc = stripe ? (Color){196, 138, 38, 255} : (Color){18, 22, 28, 255};
                ImageDrawPixel(img, x, y, shade_col(sc, d));
            } else {
                if (x == 0 || y == 0) d -= 9;
                else if (x == 1 || y == 1) d += 6;
                ImageDrawPixel(img, x, y, shade_col(steel, d));
            }
        }
    }
}

static void build_wall_roof(Image *img) {
    Color roof = {11, 16, 24, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            uint32_t h = hash2d(x, y, 0x66u);
            int d = (int)(h % 5) - 2;
            if (x == 0 || y == 0) d += 4;
            if ((x == 6 || x == 18) && (y % 2 == 0)) d -= 3;
            ImageDrawPixel(img, x, y, shade_col(roof, d));
        }
    }
}

/* 3/4 Pokémon FireRed Architectural Wall: Top Cornice (0..7) + Vertical Front Concrete Facade (8..23) */
static void build_wall_concrete(Image *img) {
    Color top_cap = {24, 34, 48, 255};
    Color face    = {46, 58, 74, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            uint32_t h = hash2d(x, y, 0x77u);
            int d = (int)(h % 7) - 3;
            if (y < 7) {
                /* 3/4 Top architectural roof overhang */
                Color c = shade_col(top_cap, d);
                if (y == 6) c = (Color){82, 108, 134, 255}; /* Crisp lit front bevel */
                else if (y == 0) c = shade_col(top_cap, -8);
                ImageDrawPixel(img, x, y, c);
            } else if (y == 7) {
                ImageDrawPixel(img, x, y, (Color){16, 22, 32, 255}); /* Under-cornice shadow */
            } else if (y < 21) {
                /* Textured vertical concrete wall panel */
                Color c = shade_col(face, d - (y - 8) / 3);
                if (x == 0 || x == 12) c = shade_col(c, -14);
                else if (x == 1 || x == 13) c = shade_col(c, 8);
                /* Subtle amber/cyan corporate architectural light strip */
                if (y == 12 && x >= 3 && x <= 20) c = (Color){52, 158, 192, 255};
                if (y == 13 && x >= 3 && x <= 20) c = (Color){26, 66, 86, 255};
                /* Metallic bolts */
                if ((y == 10 || y == 18) && (x == 3 || x == 9 || x == 15 || x == 21)) c = (Color){92, 110, 132, 255};
                ImageDrawPixel(img, x, y, c);
            } else {
                /* Brushed metal baseboard + floor contact AO */
                Color c = (y == 21) ? (Color){64, 78, 96, 255}
                        : (y == 22 ? (Color){28, 36, 48, 255} : (Color){12, 16, 24, 255});
                ImageDrawPixel(img, x, y, c);
            }
        }
    }
}

/* 3/4 Reinforced Cyberpunk Glass Wall Partition */
static void build_wall_glass(Image *img) {
    Color frame = {34, 48, 66, 255};
    Color glass = {20, 62, 88, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            if (y < 6) {
                Color c = (y == 5) ? (Color){92, 206, 236, 255} : shade_col(frame, (y == 0) ? -10 : 0);
                ImageDrawPixel(img, x, y, c);
            } else if (y == 6 || y >= 21 || x == 0 || x == 1 || x == 12 || x == 23) {
                Color c = (y == 22 || y == 23) ? (Color){14, 22, 32, 255} : frame;
                if (x == 1 && y > 6 && y < 21) c = shade_col(frame, 18);
                ImageDrawPixel(img, x, y, c);
            } else {
                /* Reflective cyan glass with crisp diagonal specular highlights */
                int shine = ((x + y == 16) || (x + y == 17) || (x + y == 26)) ? 45 : 0;
                int grad = (16 - y) * 2;
                ImageDrawPixel(img, x, y, shade_col(glass, shine + grad));
            }
        }
    }
}

/* 3/4 Quantum Server Rack Wall Monolith */
static void build_wall_server(Image *img) {
    Color cap   = {18, 26, 38, 255};
    Color rack  = {14, 20, 30, 255};
    for (int y = 0; y < TILE_PX; y++) {
        for (int x = 0; x < TILE_PX; x++) {
            if (y < 6) {
                /* Top cooling vent grille */
                bool vent = (y >= 2 && y <= 4 && (x % 2 == 0) && x >= 3 && x <= 20);
                Color c = (y == 5) ? (Color){68, 92, 118, 255} : (vent ? (Color){7, 11, 18, 255} : cap);
                ImageDrawPixel(img, x, y, c);
            } else if (x == 0 || x == 23 || y == 6 || y >= 22) {
                ImageDrawPixel(img, x, y, (Color){36, 48, 64, 255});
            } else {
                /* Server blade trays */
                bool tray = ((y - 7) % 3 == 0);
                Color c = tray ? (Color){26, 36, 50, 255} : rack;
                if (!tray && x >= 3 && x <= 14 && ((x & 1) == 0)) c = (Color){8, 12, 20, 255};
                if (!tray && x == 18) c = ((y % 6 == 2) ? COL_AMBER : COL_CYAN);
                if (!tray && x == 20) c = COL_GREEN;
                ImageDrawPixel(img, x, y, c);
            }
        }
    }
}

static void build_door_open(Image *img) {
    build_floor_corridor(img);
    /* Automatic sliding security door threshold & side jambs */
    for (int y = 0; y < TILE_PX; y++) {
        ImageDrawPixel(img, 0, y, (Color){48, 62, 78, 255});
        ImageDrawPixel(img, 1, y, (Color){26, 36, 48, 255});
        ImageDrawPixel(img, 22, y, (Color){26, 36, 48, 255});
        ImageDrawPixel(img, 23, y, (Color){48, 62, 78, 255});
    }
    for (int x = 2; x < 22; x++) {
        ImageDrawPixel(img, x, 11, (Color){54, 178, 212, 180});
        ImageDrawPixel(img, x, 12, (Color){20, 48, 66, 200});
    }
}

/* ==================== 3/4 TOP-DOWN REALISTIC PIXEL PROPS ==================== */

static void build_prop_desk(Image *img) {
    /* 3/4 Corporate Cyber-Desk with dual glowing monitors & dark steel legs */
    for (int y = 18; y < 23; y++) {
        for (int x = 2; x < 22; x++) ImageDrawPixel(img, x, y, (Color){0, 0, 0, 110}); /* Floor shadow */
    }
    /* Desk top surface */
    for (int y = 8; y < 17; y++) {
        for (int x = 2; x < 22; x++) {
            Color c = (y == 8) ? (Color){78, 92, 110, 255}
                    : (y < 14 ? (Color){46, 56, 70, 255} : (Color){26, 34, 46, 255});
            if (x == 2 || x == 21) c = shade_col(c, -12);
            ImageDrawPixel(img, x, y, c);
        }
    }
    /* Legs */
    for (int y = 17; y < 22; y++) {
        ImageDrawPixel(img, 3, y, (Color){32, 42, 54, 255});
        ImageDrawPixel(img, 4, y, (Color){20, 26, 36, 255});
        ImageDrawPixel(img, 19, y, (Color){32, 42, 54, 255});
        ImageDrawPixel(img, 20, y, (Color){20, 26, 36, 255});
    }
    /* Dual Glowing Monitors on top of desk */
    for (int m = 0; m < 2; m++) {
        int mx = 4 + m * 9;
        for (int y = 3; y < 10; y++) {
            for (int x = mx; x < mx + 7; x++) {
                bool border = (x == mx || x == mx + 6 || y == 3 || y == 9);
                Color mc = border ? (Color){18, 24, 34, 255}
                         : (m == 0 ? (Color){54, 204, 236, 255} : (Color){44, 178, 136, 255});
                if (!border && y == 6 && (x % 2 == 0)) mc = WHITE;
                ImageDrawPixel(img, x, y, mc);
            }
        }
        ImageDrawPixel(img, mx + 3, 10, (Color){50, 60, 74, 255});
    }
    /* Keyboard */
    for (int x = 8; x < 16; x++) ImageDrawPixel(img, x, 12, (Color){18, 26, 36, 255});
}

static void build_prop_server_tower(Image *img) {
    for (int y = 19; y < 23; y++)
        for (int x = 4; x < 20; x++) ImageDrawPixel(img, x, y, (Color){0, 0, 0, 120});
    for (int y = 2; y < 21; y++) {
        for (int x = 5; x < 19; x++) {
            if (y < 6) {
                Color c = (y == 5) ? (Color){74, 96, 122, 255} : (Color){26, 36, 50, 255};
                ImageDrawPixel(img, x, y, c);
            } else {
                bool edge = (x == 5 || x == 18 || y == 20);
                Color c = edge ? (Color){38, 50, 66, 255} : (Color){14, 20, 30, 255};
                if (!edge && (y % 3 == 0) && x >= 7 && x <= 14) c = (Color){28, 40, 56, 255};
                if (!edge && (y % 3 == 1) && x == 16) c = (y < 12 ? COL_CYAN : COL_AMBER);
                ImageDrawPixel(img, x, y, c);
            }
        }
    }
}

static void build_prop_crate(Image *img) {
    for (int y = 19; y < 23; y++)
        for (int x = 3; x < 21; x++) ImageDrawPixel(img, x, y, (Color){0, 0, 0, 115});
    for (int y = 6; y < 21; y++) {
        for (int x = 4; x < 20; x++) {
            bool top = (y < 11);
            Color base = top ? (Color){62, 74, 88, 255} : (Color){40, 50, 62, 255};
            if (x == 4 || x == 19 || y == 6 || y == 11 || y == 20) base = shade_col(base, -18);
            if (!top && y == 15 && x >= 7 && x <= 16) base = (Color){210, 152, 46, 255};
            ImageDrawPixel(img, x, y, base);
        }
    }
}

static void build_prop_holo_plant(Image *img) {
    /* Classic FireRed office potted plant reimagined as realistic cyberpunk atrium planter */
    for (int y = 18; y < 23; y++)
        for (int x = 5; x < 19; x++) ImageDrawPixel(img, x, y, (Color){0, 0, 0, 110});
    /* Matte steel planter pot */
    for (int y = 13; y < 21; y++) {
        for (int x = 6; x < 18; x++) {
            Color c = (y == 13) ? (Color){84, 102, 122, 255}
                    : (y == 14 ? (Color){32, 44, 58, 255} : (Color){42, 54, 68, 255});
            if (x == 6 || x == 17) c = shade_col(c, -15);
            if (y == 17 && x >= 8 && x <= 15) c = COL_CYAN;
            ImageDrawPixel(img, x, y, c);
        }
    }
    /* Lush pixel foliage fronds */
    for (int y = 3; y < 14; y++) {
        for (int x = 4; x < 20; x++) {
            int dx = x - 12, dy = y - 9;
            int dist2 = dx * dx + dy * dy;
            if (dist2 < 36 && ((hash2d(x, y, 0x99u) % 5) != 0)) {
                Color leaf = (y < 7) ? (Color){68, 172, 118, 255}
                           : (y < 11 ? (Color){38, 126, 86, 255} : (Color){22, 76, 56, 255});
                if (dx < 0 && y < 8) leaf = shade_col(leaf, 18);
                ImageDrawPixel(img, x, y, leaf);
            }
        }
    }
}

static void build_prop_terminal(Image *img) {
    for (int y = 19; y < 23; y++)
        for (int x = 5; x < 19; x++) ImageDrawPixel(img, x, y, (Color){0, 0, 0, 120});
    /* Pedestal */
    for (int y = 12; y < 21; y++) {
        for (int x = 8; x < 16; x++) {
            ImageDrawPixel(img, x, y, (x == 8 || x == 15) ? (Color){24, 34, 46, 255} : (Color){42, 56, 74, 255});
        }
    }
    /* Angled glowing hackable terminal screen */
    for (int y = 3; y < 13; y++) {
        for (int x = 5; x < 19; x++) {
            bool edge = (x == 5 || x == 18 || y == 3 || y == 12);
            Color c = edge ? (Color){34, 48, 66, 255} : (Color){14, 52, 66, 255};
            if (!edge && (y == 5 || y == 7 || y == 9) && x >= 7 && x <= 15) c = COL_CYAN;
            if (!edge && y == 10 && x >= 7 && x <= 11) c = COL_AMBER;
            ImageDrawPixel(img, x, y, c);
        }
    }
}

static void build_prop_steam_vent(Image *img) {
    for (int y = 6; y < 18; y++) {
        for (int x = 5; x < 19; x++) {
            bool border = (x == 5 || x == 18 || y == 6 || y == 17);
            bool bar = ((y - 6) % 2 == 0);
            Color c = border ? (Color){58, 70, 84, 255}
                    : (bar ? (Color){30, 38, 48, 255} : (Color){8, 12, 18, 255});
            ImageDrawPixel(img, x, y, c);
        }
    }
}

void TilesetLoad(void) {
    if (s_loaded) return;

    Image timg[TS_COUNT];
    for (int i = 0; i < TS_COUNT; i++) timg[i] = GenImageColor(TILE_PX, TILE_PX, BLANK);
    build_floor_marble(&timg[TS_FLOOR_MARBLE]);
    build_floor_corridor(&timg[TS_FLOOR_CORRIDOR]);
    build_floor_server(&timg[TS_FLOOR_SERVER]);
    build_floor_carpet(&timg[TS_FLOOR_CARPET]);
    build_floor_hazard(&timg[TS_FLOOR_HAZARD]);
    build_wall_roof(&timg[TS_WALL_ROOF]);
    build_wall_concrete(&timg[TS_WALL_CONCRETE]);
    build_wall_glass(&timg[TS_WALL_GLASS]);
    build_wall_server(&timg[TS_WALL_SERVER]);
    build_door_open(&timg[TS_DOOR_OPEN]);
    for (int i = 0; i < TS_COUNT; i++) s_tiles[i] = bake_img(timg[i]);

    Image pimg[PROP_COUNT];
    for (int i = 0; i < PROP_COUNT; i++) pimg[i] = GenImageColor(TILE_PX, TILE_PX, BLANK);
    build_prop_desk(&pimg[PROP_DESK]);
    build_prop_server_tower(&pimg[PROP_SERVER_TOWER]);
    build_prop_crate(&pimg[PROP_CRATE]);
    build_prop_holo_plant(&pimg[PROP_HOLO_PLANT]);
    build_prop_terminal(&pimg[PROP_TERM_CONSOLE]);
    build_prop_steam_vent(&pimg[PROP_STEAM_VENT]);
    for (int i = 0; i < PROP_COUNT; i++) s_props[i] = bake_img(pimg[i]);

    s_loaded = true;
}

void TilesetUnload(void) {
    if (!s_loaded) return;
    for (int i = 0; i < TS_COUNT; i++) if (s_tiles[i].id) UnloadTexture(s_tiles[i]);
    for (int i = 0; i < PROP_COUNT; i++) if (s_props[i].id) UnloadTexture(s_props[i]);
    s_loaded = false;
}

Texture2D TilesetGetTile(TileSpriteId id) {
    if (id < 0 || id >= TS_COUNT) return (Texture2D){0};
    return s_tiles[id];
}

Texture2D TilesetGetProp(PropKind kind) {
    if (kind < 0 || kind >= PROP_COUNT) return (Texture2D){0};
    return s_props[kind];
}

void TilesetDrawTile(TileSpriteId id, int x, int y, float scale, Color tint) {
    Texture2D t = TilesetGetTile(id);
    if (t.id == 0) return;
    float sz = (float)TILE_PX * scale;
    DrawTexturePro(t, (Rectangle){0, 0, (float)TILE_PX, (float)TILE_PX},
                   (Rectangle){(float)x, (float)y, sz, sz}, (Vector2){0, 0}, 0.0f, tint);
}

void TilesetDrawProp(PropKind kind, int x, int y, float scale, float time_sec, bool hacked) {
    Texture2D t = TilesetGetProp(kind);
    if (t.id == 0) return;
    float sz = (float)TILE_PX * scale;
    Color tint = (kind == PROP_TERM_CONSOLE && hacked) ? (Color){145, 255, 185, 255} : WHITE;
    DrawTexturePro(t, (Rectangle){0, 0, (float)TILE_PX, (float)TILE_PX},
                   (Rectangle){(float)x, (float)y, sz, sz}, (Vector2){0, 0}, 0.0f, tint);

    /* Subtle live pixel animation accents on server towers, consoles & steam vents */
    if (kind == PROP_TERM_CONSOLE && !hacked) {
        if (((int)(time_sec * 3.0f) & 1) == 0) {
            DrawRectangle(x + (int)(8.0f * scale), y + (int)(6.0f * scale), (int)(5.0f * scale), (int)fmaxf(1.0f, scale), COL_AMBER);
        }
    } else if (kind == PROP_STEAM_VENT) {
        int rise = (int)fmodf(time_sec * 14.0f, 10.0f);
        DrawRectangle(x + (int)(9.0f * scale), y + (int)((11 - rise) * scale), (int)(3.0f * scale), (int)(2.0f * scale),
                      (Color){175, 210, 232, (unsigned char)(110 - rise * 9)});
        DrawRectangle(x + (int)(13.0f * scale), y + (int)((14 - rise) * scale), (int)(2.0f * scale), (int)(2.0f * scale),
                      (Color){155, 195, 222, (unsigned char)(95 - rise * 8)});
    }
}

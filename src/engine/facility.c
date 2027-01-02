#include "engine/facility.h"
#include "assets.h"
#include "audio.h"
#include "gfx.h"
#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static uint32_t s_prng = 0x1337B00Bu;
static uint32_t prng_next(void) {
    s_prng ^= s_prng << 13;
    s_prng ^= s_prng >> 17;
    s_prng ^= s_prng << 5;
    return s_prng;
}
static int prng_range(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (int)(prng_next() % (uint32_t)(hi - lo + 1));
}

static const char *kCorpNames[6] = {
    "BLACK LOTUS SYNDICATE HUB",
    "NEO-U QUANTUM ARCHIVE",
    "PACIFIC RUST DOCKS DEPOT",
    "KURODA TOWER SEC-FLOOR 44",
    "AEGIS PRECINCT 09 CITADEL",
    "GHOST BACKBONE VAULT"
};

static const char *kRoomTitles[6] = {
    "MAIN LOBBY",
    "SERVER VAULT",
    "SEC CHECKPOINT",
    "CYBERWARE LAB",
    "EXEC CORRIDOR",
    "REACTOR BAY"
};

static void prop_draw_2d(const GameObject *self, const EngineWorld *world, float ox, float oy, float scale) {
    (void)world;
    const PropObj *p = (const PropObj *)self;
    int px = (int)floorf(ox + (self->x - 0.5f) * scale);
    int py = (int)floorf(oy + (self->y - 0.5f) * scale);
    TilesetDrawProp(p->kind, px, py, scale / (float)TILE_PX, (float)GetTime(), p->hacked);
}

static const ObjectVTable kPropVTable = {
    .update    = NULL,
    .draw_2d   = prop_draw_2d,
    .on_damage = NULL,
    .destroy   = NULL
};

static void add_prop(Facility *f, PropKind kind, float tx, float ty, bool solid) {
    if (f->prop_count >= FAC_MAX_PROPS) return;
    PropObj *p = &f->props[f->prop_count++];
    GameObjectInit(&p->base, OBJ_PROP, "prop", tx, ty, &kPropVTable);
    p->kind   = kind;
    p->solid  = solid;
    p->hacked = false;
    EngineWorldAdd(&f->world, &p->base);
}

bool FacilityIsSolid(const Facility *f, float wx, float wy) {
    int gx = (int)floorf(wx);
    int gy = (int)floorf(wy);
    if (gx < 0 || gx >= FAC_GRID_W || gy < 0 || gy >= FAC_GRID_H) return true;
    FacilityTile t = f->grid[gy][gx];
    if (t != TILE_FLOOR && t != TILE_DOOR) return true;

    for (int i = 0; i < f->prop_count; i++) {
        const PropObj *p = &f->props[i];
        if (!p->solid) continue;
        if (fabsf(wx - p->base.x) < 0.36f && fabsf(wy - p->base.y) < 0.34f) return true;
    }
    return false;
}

static void carve_room(Facility *f, int x, int y, int w, int h, FacilityTile wall_type, TileSpriteId floor_tile) {
    for (int ry = y; ry < y + h && ry < FAC_GRID_H; ry++) {
        for (int rx = x; rx < x + w && rx < FAC_GRID_W; rx++) {
            if (rx == x || rx == x + w - 1 || ry == y || ry == y + h - 1) {
                if (f->grid[ry][rx] == TILE_VOID) f->grid[ry][rx] = wall_type;
            } else {
                f->grid[ry][rx] = TILE_FLOOR;
                f->floor_map[ry][rx] = floor_tile;
            }
        }
    }
}

static void carve_corridor(Facility *f, int x0, int y0, int x1, int y1) {
    int cx = x0, cy = y0;
    while (cx != x1) {
        if (cx > 1 && cx < FAC_GRID_W - 2 && cy > 1 && cy < FAC_GRID_H - 2) {
            if (f->grid[cy][cx] != TILE_FLOOR) {
                f->grid[cy][cx] = TILE_FLOOR;
                f->floor_map[cy][cx] = TS_FLOOR_CORRIDOR;
            }
            if (f->grid[cy - 1][cx] == TILE_VOID) f->grid[cy - 1][cx] = TILE_WALL_CONCRETE;
            if (f->grid[cy + 1][cx] == TILE_VOID) f->grid[cy + 1][cx] = TILE_WALL_CONCRETE;
        }
        cx += (x1 > cx) ? 1 : -1;
    }
    while (cy != y1) {
        if (cx > 1 && cx < FAC_GRID_W - 2 && cy > 1 && cy < FAC_GRID_H - 2) {
            if (f->grid[cy][cx] != TILE_FLOOR) {
                f->grid[cy][cx] = TILE_FLOOR;
                f->floor_map[cy][cx] = TS_FLOOR_CORRIDOR;
            }
            if (f->grid[cy][cx - 1] == TILE_VOID) f->grid[cy][cx - 1] = TILE_WALL_CONCRETE;
            if (f->grid[cy][cx + 1] == TILE_VOID) f->grid[cy][cx + 1] = TILE_WALL_CONCRETE;
        }
        cy += (y1 > cy) ? 1 : -1;
    }
}

void FacilityGenerate(Facility *f, uint32_t seed, int corp_index) {
    memset(f, 0, sizeof(*f));
    f->seed       = seed ? seed : 0xC0DE1337u;
    f->corp_index = (corp_index >= 0 && corp_index < 6) ? corp_index : 0;
    s_prng        = f->seed ^ ((uint32_t)(f->corp_index + 1) * 2654435761u);

    snprintf(f->corp_name, sizeof(f->corp_name), "%s", kCorpNames[f->corp_index]);
    snprintf(f->floor_label, sizeof(f->floor_label), "FLOOR %02d // SEED #%04X",
             10 + (int)(f->seed % 70), (unsigned)(f->seed & 0xFFFF));

    EngineWorldInit(&f->world, f);

    for (int y = 0; y < FAC_GRID_H; y++) {
        for (int x = 0; x < FAC_GRID_W; x++) {
            f->grid[y][x] = TILE_VOID;
            f->floor_map[y][x] = TS_FLOOR_CORRIDOR;
        }
    }

    Color rcols[6] = {COL_CYAN, COL_GREEN, COL_AMBER, COL_VIOLET, COL_BLUE, COL_ORANGE};
    FacilityTile wtypes[6] = {
        TILE_WALL_GLASS, TILE_WALL_SERVER, TILE_WALL_CONCRETE,
        TILE_WALL_GLASS, TILE_WALL_SERVER, TILE_WALL_CONCRETE
    };
    TileSpriteId fltypes[6] = {
        TS_FLOOR_MARBLE, TS_FLOOR_SERVER, TS_FLOOR_HAZARD,
        TS_FLOOR_MARBLE, TS_FLOOR_CARPET, TS_FLOOR_CORRIDOR
    };

    f->room_count = 6;
    for (int i = 0; i < 6; i++) {
        int col = i % 3;
        int row = i / 3;
        int rw = prng_range(6, 7);
        int rh = prng_range(6, 7);
        int rx = 1 + col * 9 + prng_range(0, 1);
        int ry = 1 + row * 9 + prng_range(0, 1);
        if (rx + rw >= FAC_GRID_W - 1) rx = FAC_GRID_W - 1 - rw;
        if (ry + rh >= FAC_GRID_H - 1) ry = FAC_GRID_H - 1 - rh;

        FacilityRoom *rm = &f->rooms[i];
        rm->id         = i;
        rm->x          = rx;
        rm->y          = ry;
        rm->w          = rw;
        rm->h          = rh;
        rm->cam_x      = rx + rw / 2;
        rm->cam_y      = ry + rh / 2;
        rm->light_col  = rcols[i];
        rm->floor_tile = fltypes[i];
        snprintf(rm->name, sizeof(rm->name), "%s", kRoomTitles[i]);

        carve_room(f, rx, ry, rw, rh, wtypes[i], fltypes[i]);
    }

    for (int i = 0; i < 5; i++) {
        carve_corridor(f, f->rooms[i].cam_x, f->rooms[i].cam_y,
                       f->rooms[i + 1].cam_x, f->rooms[i + 1].cam_y);
    }
    carve_corridor(f, f->rooms[0].cam_x, f->rooms[0].cam_y, f->rooms[3].cam_x, f->rooms[3].cam_y);
    carve_corridor(f, f->rooms[1].cam_x, f->rooms[1].cam_y, f->rooms[4].cam_x, f->rooms[4].cam_y);

    /* Furnish every procedural corporate room with FireRed-style 3/4 pixel props! */
    for (int i = 0; i < f->room_count; i++) {
        FacilityRoom *rm = &f->rooms[i];
        /* Corner atrium plants, desks, server towers, crates, hackable terminals, steam vents */
        if (i == 0) {
            add_prop(f, PROP_HOLO_PLANT, (float)(rm->x + 1) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_HOLO_PLANT, (float)(rm->x + rm->w - 2) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_DESK,       (float)rm->cam_x + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_TERM_CONSOLE,(float)(rm->x + 1) + 0.5f, (float)(rm->y + rm->h - 2) + 0.5f, true);
        } else if (i == 1) {
            add_prop(f, PROP_SERVER_TOWER, (float)(rm->x + 1) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_SERVER_TOWER, (float)(rm->x + rm->w - 2) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_TERM_CONSOLE, (float)rm->cam_x + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_STEAM_VENT,   (float)rm->cam_x + 0.5f, (float)rm->cam_y + 0.5f, false);
        } else if (i == 2) {
            add_prop(f, PROP_CRATE,        (float)(rm->x + 1) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_CRATE,        (float)(rm->x + rm->w - 2) + 0.5f, (float)(rm->y + rm->h - 2) + 0.5f, true);
            add_prop(f, PROP_TERM_CONSOLE, (float)(rm->x + rm->w - 2) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
        } else if (i == 3) {
            add_prop(f, PROP_DESK,         (float)(rm->x + 1) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_TERM_CONSOLE, (float)(rm->x + rm->w - 2) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_HOLO_PLANT,   (float)(rm->x + 1) + 0.5f, (float)(rm->y + rm->h - 2) + 0.5f, true);
        } else if (i == 4) {
            add_prop(f, PROP_DESK,         (float)rm->cam_x + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_HOLO_PLANT,   (float)(rm->x + rm->w - 2) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_SERVER_TOWER, (float)(rm->x + 1) + 0.5f, (float)(rm->y + rm->h - 2) + 0.5f, true);
        } else {
            add_prop(f, PROP_CRATE,        (float)(rm->x + 1) + 0.5f, (float)(rm->y + 1) + 0.5f, true);
            add_prop(f, PROP_STEAM_VENT,   (float)rm->cam_x + 0.5f, (float)rm->cam_y + 0.5f, false);
            add_prop(f, PROP_TERM_CONSOLE, (float)(rm->x + rm->w - 2) + 0.5f, (float)(rm->y + rm->h - 2) + 0.5f, true);
        }
    }

    /* Mount 6 CCTV cameras */
    f->cam_count = f->room_count;
    for (int i = 0; i < f->cam_count; i++) {
        FacilityCamObj *cam = &f->cams[i];
        GameObjectInit(&cam->base, OBJ_CAMERA, "cctv",
                       (float)f->rooms[i].cam_x + 0.5f, (float)f->rooms[i].cam_y + 0.5f, NULL);
        cam->cam_index     = i;
        cam->room_id       = i;
        cam->sweep_angle   = 0.0f;
        cam->intel_scanned = false;
        snprintf(cam->label, sizeof(cam->label), "CAM-%02d", i + 1);
        EngineWorldAdd(&f->world, &cam->base);
    }

    /* Spawn 8 realistic pixel-art guards with unique cyberware implants on guaranteed walkable tiles */
    f->guard_count = 8;
    for (int i = 0; i < f->guard_count; i++) {
        int rid = i % f->room_count;
        FacilityRoom *rm = &f->rooms[rid];
        float ax = (float)rm->cam_x + 0.5f + ((i >= 6) ? 1.0f : -1.0f);
        float ay = (float)rm->cam_y + 0.5f;
        float bx = (float)rm->cam_x + 0.5f + ((i >= 6) ? -1.0f : 1.0f);
        float by = (float)(rm->y + rm->h - 2) + 0.5f;
        if (FacilityIsSolid(f, ax, ay)) { ax = (float)rm->cam_x + 0.5f; ay = (float)rm->cam_y + 0.5f; }
        if (FacilityIsSolid(f, bx, by)) { bx = (float)rm->cam_x + 0.5f; by = (float)rm->cam_y + 0.5f; }

        GuardImplant imp = (i < IMPLANT_COUNT) ? (GuardImplant)i : (GuardImplant)(prng_next() % IMPLANT_COUNT);
        GuardObjInit(&f->guards[i], i, imp, rid, ax, ay, bx, by);
        EngineWorldAdd(&f->world, &f->guards[i].base);
    }

    f->fps.active             = false;
    f->fps.first_person_mode  = false; /* Default: FireRed 3/4 Top-Down Realistic Pixel-Art RPG! */
    f->fps.hijacked_guard_idx = -1;
    f->fps.target_limb        = LIMB_HEAD;
}

void FacilitySpawnBurst(Facility *f, float x, float y, float z, Color c, int count) {
    for (int n = 0; n < count; n++) {
        for (int i = 0; i < FAC_MAX_PARTICLES; i++) {
            if (!f->particles[i].active) {
                PixelParticle *p = &f->particles[i];
                p->active   = true;
                p->x        = x;
                p->y        = y;
                p->z        = z;
                float a     = ((float)(prng_next() % 628)) / 100.0f;
                float spd   = 0.8f + ((float)(prng_next() % 240)) / 100.0f;
                p->vx       = cosf(a) * spd;
                p->vy       = sinf(a) * spd;
                p->vz       = 0.7f + ((float)(prng_next() % 180)) / 100.0f;
                p->max_life = 0.35f + ((float)(prng_next() % 35)) / 100.0f;
                p->life     = p->max_life;
                p->color    = c;
                p->size     = (n % 3 == 0) ? 2 : 1;
                break;
            }
        }
    }
}

void FacilitySpawnLimb(Facility *f, AssetId asset, BodyLimb limb,
                       float x, float y, float z, float dir_x, float dir_y) {
    if (f->debris_count >= FAC_MAX_DEBRIS) return;
    SeveredLimbObj *d = &f->debris[f->debris_count++];
    SeveredLimbInit(d, asset, limb, x, y, z, dir_x, dir_y);
    EngineWorldAdd(&f->world, &d->base);
}

void FacilityUpdate(Facility *f, float dt) {
    EngineWorldUpdate(&f->world, dt);

    for (int i = 0; i < FAC_MAX_PARTICLES; i++) {
        PixelParticle *p = &f->particles[i];
        if (!p->active) continue;
        p->life -= dt;
        if (p->life <= 0.0f) { p->active = false; continue; }
        p->x  += p->vx * dt;
        p->y  += p->vy * dt;
        p->vz -= 5.2f * dt;
        p->z  += p->vz * dt;
        if (p->z < 0.02f) { p->z = 0.02f; p->vz *= -0.3f; p->vx *= 0.5f; p->vy *= 0.5f; }
    }
}

/* ==================== FIRERED 3/4 TOP-DOWN REALISTIC PIXEL RENDERER ==================== */

static void draw_pixel_vision_cone(int ox, int oy, float angle, float radius_px, Color col) {
    /* Dithered crisp pixel-stepped vision sector (100% pixelated!) */
    int steps = 10;
    for (int s = 2; s <= steps; s++) {
        float r = radius_px * ((float)s / (float)steps);
        int arc_pts = s + 2;
        for (int a = -arc_pts; a <= arc_pts; a++) {
            float ang = angle + ((float)a / (float)arc_pts) * 0.42f;
            int px = (ox + (int)(cosf(ang) * r)) & ~1;
            int py = (oy + (int)(sinf(ang) * r)) & ~1;
            DrawRectangle(px, py, 2, 2, col);
        }
    }
}

void FacilityDrawTopDown(const Facility *f, Rectangle viewport, float cam_wx, float cam_wy,
                         float tile_scale, int filter_mode, float time_sec,
                         int highlight_guard_idx, bool show_aim_hud) {
    float scale = (float)TILE_PX * tile_scale;
    float ox = floorf(viewport.x + viewport.width * 0.5f - cam_wx * scale);
    float oy = floorf(viewport.y + viewport.height * 0.5f - cam_wy * scale);

    BeginScissorMode((int)viewport.x, (int)viewport.y, (int)viewport.width, (int)viewport.height);
    DrawRectangleRec(viewport, (Color){5, 9, 15, 255});

    /* PASS 1 & 2: Realistic 24x24 Pixel-Art Floors + Cast Shadows + 3/4 FireRed Walls */
    for (int gy = 0; gy < FAC_GRID_H; gy++) {
        for (int gx = 0; gx < FAC_GRID_W; gx++) {
            int ix = (int)(ox + (float)gx * scale);
            int iy = (int)(oy + (float)gy * scale);
            int isz = (int)ceilf(scale);
            if (ix + isz < (int)viewport.x || ix > (int)(viewport.x + viewport.width) ||
                iy + isz < (int)viewport.y || iy > (int)(viewport.y + viewport.height)) {
                continue;
            }

            FacilityTile t = f->grid[gy][gx];
            if (t == TILE_VOID) {
                TilesetDrawTile(TS_WALL_ROOF, ix, iy, tile_scale, (Color){160, 175, 195, 255});
                continue;
            }

            if (t == TILE_FLOOR || t == TILE_DOOR) {
                TileSpriteId ft = (t == TILE_DOOR) ? TS_DOOR_OPEN : f->floor_map[gy][gx];
                TilesetDrawTile(ft, ix, iy, tile_scale, WHITE);

                /* Authentic FireRed architectural cast shadow from walls NORTH and WEST! */
                if (gy > 0 && f->grid[gy - 1][gx] != TILE_FLOOR && f->grid[gy - 1][gx] != TILE_DOOR) {
                    DrawRectangle(ix, iy, isz, (int)(5.0f * tile_scale), (Color){0, 0, 0, 110});
                    DrawRectangle(ix, iy + (int)(5.0f * tile_scale), isz, (int)(3.0f * tile_scale), (Color){0, 0, 0, 52});
                }
                if (gx > 0 && f->grid[gy][gx - 1] != TILE_FLOOR && f->grid[gy][gx - 1] != TILE_DOOR) {
                    DrawRectangle(ix, iy, (int)(4.0f * tile_scale), isz, (Color){0, 0, 0, 72});
                }
            } else {
                /* 3/4 FireRed perspective wall: show textured front vertical facade if south tile is walkable! */
                bool south_walkable = (gy + 1 < FAC_GRID_H) &&
                                      (f->grid[gy + 1][gx] == TILE_FLOOR || f->grid[gy + 1][gx] == TILE_DOOR);
                if (south_walkable) {
                    TileSpriteId wt = (t == TILE_WALL_GLASS) ? TS_WALL_GLASS
                                    : (t == TILE_WALL_SERVER ? TS_WALL_SERVER : TS_WALL_CONCRETE);
                    TilesetDrawTile(wt, ix, iy, tile_scale, WHITE);
                    /* Live animated server diodes on front wall facade */
                    if (t == TILE_WALL_SERVER) {
                        bool blink = ((int)(time_sec * 4.5f) + gx * 3 + gy) % 3 != 0;
                        DrawRectangle(ix + (int)(18.0f * tile_scale), iy + (int)(10.0f * tile_scale),
                                      (int)fmaxf(2.0f, 2.0f * tile_scale), (int)fmaxf(2.0f, 2.0f * tile_scale),
                                      blink ? COL_CYAN : COL_AMBER);
                    }
                } else {
                    TilesetDrawTile(TS_WALL_ROOF, ix, iy, tile_scale, WHITE);
                    /* Crisp roof edge highlight bordering walkable tiles */
                    if (gx + 1 < FAC_GRID_W && f->grid[gy][gx + 1] == TILE_FLOOR) {
                        DrawRectangle(ix + isz - 2, iy, 2, isz, (Color){68, 92, 118, 255});
                    }
                    if (gx > 0 && f->grid[gy][gx - 1] == TILE_FLOOR) {
                        DrawRectangle(ix, iy, 2, isz, (Color){44, 62, 82, 255});
                    }
                    if (gy > 0 && f->grid[gy - 1][gx] == TILE_FLOOR) {
                        DrawRectangle(ix, iy, isz, 2, (Color){78, 108, 136, 255});
                    }
                }
            }
        }
    }

    /* Subtle pixelated ceiling light pools per room */
    for (int i = 0; i < f->room_count; i++) {
        const FacilityRoom *rm = &f->rooms[i];
        int rx = (int)(ox + ((float)rm->x + (float)rm->w * 0.5f) * scale);
        int ry = (int)(oy + ((float)rm->y + (float)rm->h * 0.5f) * scale);
        int rad = (int)(scale * 2.2f);
        if (rx + rad < (int)viewport.x || rx - rad > (int)(viewport.x + viewport.width)) continue;
        GfxDrawDitherShade((Rectangle){(float)(rx - rad / 2), (float)(ry - rad / 2), (float)rad, (float)rad},
                           (Color){rm->light_col.r, rm->light_col.g, rm->light_col.b, 16});
    }

    /* Vision cones underneath characters (dithered pixel-art cones!) */
    for (int i = 0; i < f->guard_count; i++) {
        const GuardObj *g = &f->guards[i];
        if (g->state == GUARD_DEAD || g->state == GUARD_KNOCKED_OUT) continue;
        const GuardImplantSpec *sp = GuardGetImplantSpec(g->implant);
        int gx = (int)(ox + g->base.x * scale);
        int gy = (int)(oy + g->base.y * scale);
        Color vc = (g->state == GUARD_HIJACKED) ? (Color){72, 224, 142, 46}
                 : (g->state == GUARD_COMBAT ? (Color){235, 64, 88, 52}
                 : (Color){sp->accent.r, sp->accent.g, sp->accent.b, 36});
        draw_pixel_vision_cone(gx, gy, g->base.angle, scale * 2.4f, vc);
    }

    /* PASS 4: EXACT POKÉMON FIRERED Y-SORTED PAINTER'S ALGORITHM (Props + Guards + Severed Limbs!) */
    const GameObject *sorted[ENGINE_MAX_OBJECTS];
    int scount = 0;
    for (int i = 0; i < f->world.count; i++) {
        const GameObject *o = f->world.objects[i];
        if (!o || !o->active || !o->visible || !o->vtable || !o->vtable->draw_2d) continue;
        sorted[scount++] = o;
    }
    /* Insertion sort by foot Y coordinate (back-to-front) */
    for (int i = 1; i < scount; i++) {
        const GameObject *key = sorted[i];
        int j = i - 1;
        while (j >= 0 && sorted[j]->y > key->y) {
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = key;
    }
    for (int i = 0; i < scount; i++) {
        sorted[i]->vtable->draw_2d(sorted[i], &f->world, ox, oy, scale);
    }

    /* PASS 5: Top-Down Combat FX (Mantis Slash Arc, Crit-Optics Laser, EMP Bolt, Knockout Ring) */
    if (f->fps.fx_t > 0.0f) {
        int x0 = (int)(ox + f->fps.fx_x * scale);
        int y0 = (int)(oy + f->fps.fx_y * scale - scale * 0.4f);
        int x1 = (int)(ox + f->fps.fx_tx * scale);
        int y1 = (int)(oy + f->fps.fx_ty * scale - scale * 0.4f);
        if (f->fps.fx_is_ko) {
            int r = (int)((1.2f - f->fps.fx_t) * scale * 1.4f);
            DrawRectangleLines(x1 - r, y1 - r, r * 2, r * 2, COL_CYAN);
            DrawRectangleLines(x1 - r + 2, y1 - r + 2, r * 2 - 4, r * 2 - 4, COL_AMBER);
        } else {
            const GuardObj *host = (f->fps.hijacked_guard_idx >= 0) ? &f->guards[f->fps.hijacked_guard_idx] : NULL;
            Color fc = host ? GuardGetImplantSpec(host->implant)->accent : COL_CYAN;
            if (host && !GuardGetImplantSpec(host->implant)->is_ranged) {
                /* Dual Mantis Blade scissor slash arc in pixel art! */
                DrawLine(x1 - 14, y1 - 12, x1 + 14, y1 + 12, fc);
                DrawLine(x1 - 13, y1 - 12, x1 + 15, y1 + 12, WHITE);
                DrawLine(x1 - 14, y1 + 12, x1 + 14, y1 - 12, fc);
                DrawLine(x1 - 13, y1 + 12, x1 + 15, y1 - 12, WHITE);
            } else {
                /* Crit-Optics smart-laser / EMP lightning beam */
                DrawLine(x0, y0, x1, y1, fc);
                DrawLine(x0, y0 + 1, x1, y1 + 1, WHITE);
                DrawRectangle(x1 - 3, y1 - 3, 6, 6, COL_AMBER);
            }
        }
    }

    /* Pixel blood / spark / coolant particles */
    for (int i = 0; i < FAC_MAX_PARTICLES; i++) {
        const PixelParticle *p = &f->particles[i];
        if (!p->active) continue;
        int px = (int)(ox + p->x * scale);
        int py = (int)(oy + p->y * scale - p->z * scale * 0.5f);
        DrawRectangle(px, py, p->size + 1, p->size + 1, p->color);
    }

    /* Highlight selected guard in CCTV or active aim target in Top-Down Hijack */
    if (highlight_guard_idx >= 0 && highlight_guard_idx < f->guard_count) {
        const GuardObj *sg = &f->guards[highlight_guard_idx];
        int gx = (int)(ox + sg->base.x * scale);
        int gy = (int)(oy + sg->base.y * scale - scale * 0.48f);
        int br = (int)(scale * 0.65f);
        Color hc = (sg->state == GUARD_DEAD) ? COL_CRIMSON : COL_AMBER;
        DrawRectangleLines(gx - br, gy - br, br * 2, br * 2, hc);
        UiMicro(sg->callsign, gx - br, gy - br - 9, hc);
    }

    /* In Top-Down Hijack mode: draw aim laser + limb-target lock box on enemy in range! */
    if (show_aim_hud && f->fps.active && f->fps.hijacked_guard_idx >= 0) {
        const GuardObj *host = &f->guards[f->fps.hijacked_guard_idx];
        const GuardImplantSpec *sp = GuardGetImplantSpec(host->implant);
        int hx = (int)(ox + host->base.x * scale);
        int hy = (int)(oy + host->base.y * scale - scale * 0.35f);
        int ax = hx + (int)(cosf(host->base.angle) * scale * fminf(sp->range, 4.5f));
        int ay = hy + (int)(sinf(host->base.angle) * scale * fminf(sp->range, 4.5f));
        /* Crisp dotted pixel aim line */
        for (int k = 1; k <= 12; k++) {
            float u = (float)k / 12.0f;
            DrawRectangle(hx + (int)((ax - hx) * u), hy + (int)((ay - hy) * u), 2, 2,
                          (Color){sp->accent.r, sp->accent.g, sp->accent.b, 150});
        }
        /* Green host ring */
        DrawRectangleLines(hx - 12, hy + 4, 24, 10, COL_GREEN);
    }

    /* Optional CCTV filters */
    if (filter_mode == 1)      DrawRectangleRec(viewport, (Color){12, 58, 22, 65});
    else if (filter_mode == 2) DrawRectangleRec(viewport, (Color){62, 14, 72, 72});
    else if (filter_mode == 3) {
        for (int y = (int)viewport.y; y < (int)(viewport.y + viewport.height); y += 12) {
            DrawLine((int)viewport.x, y, (int)(viewport.x + viewport.width), y, (Color){72, 224, 248, 34});
        }
    }

    EndScissorMode();
}

void FacilityDrawCameraView(const Facility *f, int cam_idx, Rectangle feed, int filter_mode,
                            float time_sec, int selected_guard_idx) {
    if (cam_idx < 0 || cam_idx >= f->cam_count) cam_idx = 0;
    const FacilityRoom *rm = &f->rooms[f->cams[cam_idx].room_id];
    float cam_cx = (float)rm->x + (float)rm->w * 0.5f;
    float cam_cy = (float)rm->y + (float)rm->h * 0.5f;
    FacilityDrawTopDown(f, feed, cam_cx, cam_cy, 1.35f, filter_mode, time_sec, selected_guard_idx, false);
}

/* ==================== GUARD HIJACK CONTROLLER (TOP-DOWN FIRERED + 1P TOGGLE) ==================== */

bool FacilityStartHijack(Facility *f, int guard_idx) {
    if (guard_idx < 0 || guard_idx >= f->guard_count) return false;
    GuardObj *g = &f->guards[guard_idx];
    if (g->state == GUARD_DEAD || g->state == GUARD_KNOCKED_OUT) return false;

    if (f->fps.active && f->fps.hijacked_guard_idx >= 0 && f->fps.hijacked_guard_idx < f->guard_count) {
        GuardObj *old = &f->guards[f->fps.hijacked_guard_idx];
        if (old->state == GUARD_HIJACKED) old->state = GUARD_PATROL;
    }

    g->state = GUARD_HIJACKED;
    f->fps.active             = true;
    f->fps.first_person_mode  = false; /* Default: FireRed 3/4 Top-Down! Press V for 1P! */
    f->fps.hijacked_guard_idx = guard_idx;
    f->fps.target_limb        = LIMB_HEAD;
    f->fps.cam_x              = g->base.x;
    f->fps.cam_y              = g->base.y;
    f->fps.weapon_anim        = 0.0f;
    f->fps.weapon_cd          = 0.0f;
    f->fps.knockout_anim      = 0.0f;
    f->fps.ability_timer      = 0.0f;
    f->fps.damage_flash       = 0.0f;
    f->fps.hit_marker_t       = 0.0f;
    f->fps.fx_t               = 0.0f;
    snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed),
             "HIJACK TOP-DOWN: %s [%s] // LMB:MATAR  RMB/F:NOCAUTEAR  V:1P",
             g->callsign, g->role_title);
    f->fps.combat_feed_t = 4.5f;
    return true;
}

void FacilityStopHijack(Facility *f) {
    if (f->fps.hijacked_guard_idx >= 0 && f->fps.hijacked_guard_idx < f->guard_count) {
        GuardObj *g = &f->guards[f->fps.hijacked_guard_idx];
        if (g->state == GUARD_HIJACKED) g->state = GUARD_PATROL;
    }
    f->fps.active = false;
    f->fps.hijacked_guard_idx = -1;
}

static int find_aimed_guard(const Facility *f, const GuardObj *host, float max_range) {
    int best = -1;
    float best_score = 999.0f;
    float fx = cosf(host->base.angle);
    float fy = sinf(host->base.angle);

    for (int i = 0; i < f->guard_count; i++) {
        const GuardObj *g = &f->guards[i];
        if (g == host || g->state == GUARD_DEAD || g->state == GUARD_KNOCKED_OUT) continue;
        float dx = g->base.x - host->base.x;
        float dy = g->base.y - host->base.y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist > max_range || dist < 0.05f) continue;

        float dot = (dx / dist) * fx + (dy / dist) * fy;
        if (dot < 0.68f) continue;

        int steps = (int)(dist * 6.0f);
        bool blocked = false;
        for (int s = 1; s < steps; s++) {
            float t = (float)s / (float)steps;
            if (FacilityIsSolid(f, host->base.x + dx * t, host->base.y + dy * t)) {
                blocked = true;
                break;
            }
        }
        if (blocked) continue;

        float score = dist * (1.6f - dot);
        if (score < best_score) {
            best_score = score;
            best = i;
        }
    }
    return best;
}

void FacilityUpdateFPS(Facility *f, float dt, bool sfx_enabled, int *out_credits_delta, int *out_heat_delta) {
    if (!f->fps.active || f->fps.hijacked_guard_idx < 0) return;
    GuardObj *host = &f->guards[f->fps.hijacked_guard_idx];
    const GuardImplantSpec *sp = GuardGetImplantSpec(host->implant);

    if (out_credits_delta) *out_credits_delta = 0;
    if (out_heat_delta)    *out_heat_delta = 0;

    if (f->fps.weapon_anim > 0.0f)   f->fps.weapon_anim   = fmaxf(0.0f, f->fps.weapon_anim - dt * 3.8f);
    if (f->fps.weapon_cd > 0.0f)     f->fps.weapon_cd     = fmaxf(0.0f, f->fps.weapon_cd - dt);
    if (f->fps.knockout_anim > 0.0f) f->fps.knockout_anim = fmaxf(0.0f, f->fps.knockout_anim - dt * 3.2f);
    if (f->fps.damage_flash > 0.0f)  f->fps.damage_flash  = fmaxf(0.0f, f->fps.damage_flash - dt * 2.4f);
    if (f->fps.hit_marker_t > 0.0f)  f->fps.hit_marker_t  = fmaxf(0.0f, f->fps.hit_marker_t - dt * 3.0f);
    if (f->fps.combat_feed_t > 0.0f) f->fps.combat_feed_t = fmaxf(0.0f, f->fps.combat_feed_t - dt);
    if (f->fps.ability_timer > 0.0f) f->fps.ability_timer = fmaxf(0.0f, f->fps.ability_timer - dt);
    if (f->fps.fx_t > 0.0f)          f->fps.fx_t          = fmaxf(0.0f, f->fps.fx_t - dt * 4.2f);

    if (host->hp <= 0) {
        host->state = GUARD_DEAD;
        FacilityStopHijack(f);
        AudioPlay(SFX_BREACH_FAIL, sfx_enabled);
        return;
    }

    /* Toggle camera between Top-Down FireRed RPG and 1st-Person! */
    if (IsKeyPressed(KEY_V)) {
        f->fps.first_person_mode = !f->fps.first_person_mode;
        AudioPlay(SFX_SELECT, sfx_enabled);
        snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed),
                 f->fps.first_person_mode ? "CAMERA: 1A PESSOA (V PARA TOP-DOWN)" : "CAMERA: TOP-DOWN FIRERED (V PARA 1P)");
        f->fps.combat_feed_t = 2.0f;
    }

    float spd = (host->implant == IMPLANT_SANDEVISTAN && f->fps.ability_timer > 0.0f) ? 4.6f : 3.0f;
    float mx = 0.0f, my = 0.0f;

    if (!f->fps.first_person_mode) {
        /* POKÉMON FIRERED 8-DIRECTION TOP-DOWN MOVEMENT + 360° MOUSE AIM! */
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    my -= 1.0f;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  my += 1.0f;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  mx -= 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) mx += 1.0f;
        float len = hypotf(mx, my);
        if (len > 0.01f) {
            mx = (mx / len) * spd * dt;
            my = (my / len) * spd * dt;
            host->ko_stars_t += dt * 11.0f; /* Walk bob */
        }

        /* Aim directly toward custom pixel mouse cursor in world space! */
        Vector2 mp = GfxMousePos();
        float tile_scale = 1.45f;
        float scale = (float)TILE_PX * tile_scale;
        float ox = (float)VIRTUAL_W * 0.5f - f->fps.cam_x * scale;
        float oy = (float)VIRTUAL_H * 0.5f - f->fps.cam_y * scale;
        float hx = ox + host->base.x * scale;
        float hy = oy + host->base.y * scale - scale * 0.35f;
        if (mp.x >= 0 && mp.y >= 0) {
            host->base.angle = atan2f(mp.y - hy, mp.x - hx);
        }
    } else {
        /* 1ST-PERSON MOVEMENT & MOUSE LOOK */
        float turn = 0.0f;
        if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_Q)) turn -= 2.4f * dt;
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_E)) turn += 2.4f * dt;
        Vector2 mdelta = GetMouseDelta();
        if (fabsf(mdelta.x) > 0.01f && fabsf(mdelta.x) < 120.0f) turn += mdelta.x * 0.0055f;
        host->base.angle += turn;

        float fwd = 0.0f, strafe = 0.0f;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))   fwd += 1.0f;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) fwd -= 1.0f;
        if (IsKeyDown(KEY_A)) strafe -= 1.0f;
        if (IsKeyDown(KEY_D)) strafe += 1.0f;
        mx = (cosf(host->base.angle) * fwd - sinf(host->base.angle) * strafe) * spd * dt;
        my = (sinf(host->base.angle) * fwd + cosf(host->base.angle) * strafe) * spd * dt;
        if (fabsf(fwd) > 0.1f || fabsf(strafe) > 0.1f) f->fps.pitch_bob += dt * 9.5f;
    }

    float r = 0.26f;
    if (!FacilityIsSolid(f, host->base.x + mx + (mx > 0 ? r : -r), host->base.y)) host->base.x += mx;
    if (!FacilityIsSolid(f, host->base.x, host->base.y + my + (my > 0 ? r : -r))) host->base.y += my;

    /* Smooth FireRed camera follow */
    f->fps.cam_x += (host->base.x - f->fps.cam_x) * fminf(1.0f, dt * 10.0f);
    f->fps.cam_y += (host->base.y - f->fps.cam_y) * fminf(1.0f, dt * 10.0f);

    /* Interactive E key: Hack nearby terminal console OR jump neural link into aimed guard! */
    if (!f->fps.first_person_mode && IsKeyPressed(KEY_E)) {
        bool acted = false;
        for (int i = 0; i < f->prop_count; i++) {
            PropObj *p = &f->props[i];
            if (p->kind == PROP_TERM_CONSOLE && !p->hacked &&
                hypotf(p->base.x - host->base.x, p->base.y - host->base.y) < 1.55f) {
                p->hacked = true;
                acted = true;
                if (out_credits_delta) *out_credits_delta += 150;
                AudioPlay(SFX_BREACH_OK, sfx_enabled);
                snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed), "TERMINAL HACKEADO! +150 ED EXTRAIDOS");
                f->fps.combat_feed_t = 2.6f;
                break;
            }
        }
        if (!acted) {
            int next_g = find_aimed_guard(f, host, 6.0f);
            if (next_g >= 0) {
                FacilityStartHijack(f, next_g);
                AudioPlay(SFX_SCAN, sfx_enabled);
                return;
            }
        }
    }

    /* Cycle targeted limb for dismemberment (R or 1..4) */
    if (IsKeyPressed(KEY_R)) {
        BodyLimb order[4] = {LIMB_HEAD, LIMB_LEFT_ARM, LIMB_RIGHT_ARM, LIMB_LEGS};
        int cur = 0;
        for (int i = 0; i < 4; i++) if (f->fps.target_limb == order[i]) cur = i;
        f->fps.target_limb = order[(cur + 1) % 4];
        AudioPlay(SFX_MOVE, sfx_enabled);
    }
    if (IsKeyPressed(KEY_ONE))   { f->fps.target_limb = LIMB_HEAD;      AudioPlay(SFX_MOVE, sfx_enabled); }
    if (IsKeyPressed(KEY_TWO))   { f->fps.target_limb = LIMB_LEFT_ARM;  AudioPlay(SFX_MOVE, sfx_enabled); }
    if (IsKeyPressed(KEY_THREE)) { f->fps.target_limb = LIMB_RIGHT_ARM; AudioPlay(SFX_MOVE, sfx_enabled); }
    if (IsKeyPressed(KEY_FOUR))  { f->fps.target_limb = LIMB_LEGS;      AudioPlay(SFX_MOVE, sfx_enabled); }

    if (IsKeyPressed(KEY_LEFT_SHIFT) && f->fps.ability_timer <= 0.0f) {
        f->fps.ability_timer = 5.0f;
        AudioPlay(SFX_SCAN, sfx_enabled);
        snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed), "IMPLANT OVERCLOCK: %s!", sp->name);
        f->fps.combat_feed_t = 2.4f;
    }

    /* LEFT CLICK or SPACE: Lethal Implant Strike + Dismemberment! */
    if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE)) && f->fps.weapon_cd <= 0.0f) {
        f->fps.weapon_anim = 1.0f;
        f->fps.weapon_cd   = sp->cooldown;
        AudioPlay(SFX_SLASH, sfx_enabled);

        int tid = find_aimed_guard(f, host, sp->range);
        f->fps.fx_x  = host->base.x;
        f->fps.fx_y  = host->base.y;
        f->fps.fx_tx = host->base.x + cosf(host->base.angle) * fminf(sp->range, 2.2f);
        f->fps.fx_ty = host->base.y + sinf(host->base.angle) * fminf(sp->range, 2.2f);
        f->fps.fx_is_ko = false;
        f->fps.fx_t = 1.0f;

        if (tid >= 0) {
            GuardObj *target = &f->guards[tid];
            f->fps.fx_tx = target->base.x;
            f->fps.fx_ty = target->base.y;
            bool was_alive = (target->state != GUARD_DEAD && target->state != GUARD_KNOCKED_OUT);
            bool is_crit = (host->implant == IMPLANT_CRIT_OPTICS) ||
                           (f->fps.target_limb == LIMB_HEAD) ||
                           (f->fps.ability_timer > 0.0f);
            int dmg = sp->base_dmg;
            if (is_crit) dmg = (int)((float)dmg * sp->crit_mult);

            char log[96] = {0};
            bool severed = GuardApplyHit(target, &f->world, dmg, f->fps.target_limb, false,
                                         host->base.x, host->base.y, log, (int)sizeof(log));
            f->alert_level = 75;
            f->fps.hit_marker_t       = 0.45f;
            f->fps.last_hit_crit      = is_crit;
            f->fps.last_hit_dismember = severed;
            snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed), "%s", log);
            f->fps.combat_feed_t = 3.0f;

            if (severed) { f->fps.dismembers++; AudioPlay(SFX_DISMEMBER, sfx_enabled); }
            else if (is_crit) { AudioPlay(SFX_CRIT, sfx_enabled); }

            if (was_alive && target->state == GUARD_DEAD) {
                f->fps.kills++;
                if (out_credits_delta) *out_credits_delta += 220;
                if (out_heat_delta)    *out_heat_delta += 8;
            }
        }
    }

    /* RIGHT CLICK or F: Non-Lethal Knockout (Nocautear!) */
    if ((IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_F)) && f->fps.weapon_cd <= 0.0f) {
        f->fps.knockout_anim = 1.0f;
        f->fps.weapon_cd     = 0.45f;
        AudioPlay(SFX_KNOCKOUT, sfx_enabled);

        float ko_range = (host->implant == IMPLANT_EMP_PALM) ? 5.2f : 3.0f;
        int tid = find_aimed_guard(f, host, ko_range);
        if (tid >= 0) {
            GuardObj *target = &f->guards[tid];
            f->fps.fx_x = host->base.x; f->fps.fx_y = host->base.y;
            f->fps.fx_tx = target->base.x; f->fps.fx_ty = target->base.y;
            f->fps.fx_is_ko = true; f->fps.fx_t = 1.0f;

            bool was_up = (target->state != GUARD_KNOCKED_OUT && target->state != GUARD_DEAD);
            int ko_power = (host->implant == IMPLANT_SHOCK_KNUCKLES || host->implant == IMPLANT_EMP_PALM) ? 110 : 65;
            char log[96] = {0};
            bool ko_now = GuardApplyHit(target, &f->world, ko_power, LIMB_TORSO, true,
                                        host->base.x, host->base.y, log, (int)sizeof(log));
            f->fps.hit_marker_t = 0.4f;
            snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed), "%s", log);
            f->fps.combat_feed_t = 3.0f;

            if (was_up && ko_now) {
                f->fps.knockouts++;
                if (out_credits_delta) *out_credits_delta += 180;
                if (out_heat_delta)    *out_heat_delta += 2;
            }
        } else {
            snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed), "APROXIME-SE DO GUARDA PARA NOCAUTEAR (RMB / F)");
            f->fps.combat_feed_t = 1.8f;
        }
    }

    float world_dt = (host->implant == IMPLANT_SANDEVISTAN && f->fps.ability_timer > 0.0f) ? (dt * 0.35f) : dt;
    FacilityUpdate(f, world_dt);
}

/* First-person cyberware hands (shown when player toggles V -> 1P) */
static void draw_fps_cyberware_hands(const GuardObj *host, const FPSHijackState *fps, float t) {
    float bob_x = sinf(fps->pitch_bob) * 5.0f;
    float bob_y = fabsf(cosf(fps->pitch_bob)) * 5.0f;
    float slash = fps->weapon_anim;
    const GuardImplantSpec *sp = GuardGetImplantSpec(host->implant);

    if (host->implant == IMPLANT_MANTIS_BLADES || host->implant == IMPLANT_SANDEVISTAN) {
        int lx = (int)(78 + bob_x + slash * 115.0f);
        int ly = (int)(358 + bob_y - slash * 72.0f);
        int rx = (int)(562 + bob_x - slash * 115.0f);
        int ry = (int)(358 + bob_y - slash * 72.0f);
        DrawTriangle((Vector2){(float)lx - 26, (float)ly}, (Vector2){(float)lx + 8, (float)ly},
                     (Vector2){(float)lx + 54, (float)ly - 132}, (Color){52, 68, 86, 255});
        DrawTriangle((Vector2){(float)lx - 6, (float)ly - 22}, (Vector2){(float)lx + 12, (float)ly - 18},
                     (Vector2){(float)lx + 62, (float)ly - 146}, (Color){175, 206, 224, 255});
        DrawLine(lx + 10, ly - 20, lx + 62, ly - 146, sp->accent);
        DrawTriangle((Vector2){(float)rx - 8, (float)ry}, (Vector2){(float)rx + 26, (float)ry},
                     (Vector2){(float)rx - 54, (float)ry - 132}, (Color){52, 68, 86, 255});
        DrawTriangle((Vector2){(float)rx - 12, (float)ry - 18}, (Vector2){(float)rx + 6, (float)ry - 22},
                     (Vector2){(float)rx - 62, (float)ry - 146}, (Color){175, 206, 224, 255});
        DrawLine(rx - 10, ry - 20, rx - 62, ry - 146, sp->accent);
    } else {
        int gx = (int)(404 + bob_x);
        int gy = (int)(248 + bob_y + slash * 24.0f);
        DrawRectangle(gx, gy, 74, 34, (Color){26, 36, 48, 255});
        DrawRectangleLines(gx, gy, 74, 34, sp->accent);
        DrawRectangle(gx + 10, gy + 34, 26, 80, (Color){18, 26, 36, 255});
        (void)t;
    }
}

static void draw_1p_raycaster(const Facility *f, float time_sec) {
    const GuardObj *host = &f->guards[f->fps.hijacked_guard_idx];
    const GuardImplantSpec *sp = GuardGetImplantSpec(host->implant);

    DrawRectangleGradientV(0, 0, VIRTUAL_W, VIRTUAL_H / 2, (Color){6, 10, 18, 255}, (Color){14, 22, 34, 255});
    DrawRectangleGradientV(0, VIRTUAL_H / 2, VIRTUAL_W, VIRTUAL_H / 2, (Color){12, 18, 28, 255}, (Color){5, 9, 15, 255});

    const int NUM_RAYS = 160;
    const float FOV = 1.10f;
    static float zbuf[160];

    for (int col = 0; col < NUM_RAYS; col++) {
        float ray_ang = host->base.angle - FOV * 0.5f + ((float)col / (float)NUM_RAYS) * FOV;
        float rdx = cosf(ray_ang), rdy = sinf(ray_ang);
        int map_x = (int)floorf(host->base.x), map_y = (int)floorf(host->base.y);
        float delta_x = (fabsf(rdx) < 1e-5f) ? 1e5f : fabsf(1.0f / rdx);
        float delta_y = (fabsf(rdy) < 1e-5f) ? 1e5f : fabsf(1.0f / rdy);
        int step_x, step_y;
        float side_x, side_y;
        if (rdx < 0) { step_x = -1; side_x = (host->base.x - (float)map_x) * delta_x; }
        else         { step_x =  1; side_x = ((float)map_x + 1.0f - host->base.x) * delta_x; }
        if (rdy < 0) { step_y = -1; side_y = (host->base.y - (float)map_y) * delta_y; }
        else         { step_y =  1; side_y = ((float)map_y + 1.0f - host->base.y) * delta_y; }
        int side = 0;
        FacilityTile hit = TILE_WALL_CONCRETE;
        for (int s = 0; s < 32; s++) {
            if (side_x < side_y) { side_x += delta_x; map_x += step_x; side = 0; }
            else                 { side_y += delta_y; map_y += step_y; side = 1; }
            if (map_x < 0 || map_x >= FAC_GRID_W || map_y < 0 || map_y >= FAC_GRID_H) break;
            if (f->grid[map_y][map_x] != TILE_FLOOR && f->grid[map_y][map_x] != TILE_DOOR) {
                hit = f->grid[map_y][map_x];
                break;
            }
        }
        float raw = (side == 0) ? (side_x - delta_x) : (side_y - delta_y);
        float perp = fmaxf(0.08f, raw * cosf(ray_ang - host->base.angle));
        zbuf[col] = perp;
        int wh = (int)((float)VIRTUAL_H * 0.92f / perp);
        int y0 = (VIRTUAL_H - wh) / 2;
        float shade = (1.0f / (1.0f + perp * 0.24f)) * (side ? 0.76f : 1.0f);
        Color bc = (hit == TILE_WALL_GLASS) ? (Color){26, 72, 102, 255}
                 : (hit == TILE_WALL_SERVER ? (Color){18, 30, 44, 255} : (Color){44, 56, 72, 255});
        DrawRectangle(col * 4, y0, 4, wh, (Color){(unsigned char)(bc.r * shade), (unsigned char)(bc.g * shade), (unsigned char)(bc.b * shade), 255});
    }

    int aimed_idx = find_aimed_guard(f, host, sp->range);
    for (int i = 0; i < f->guard_count; i++) {
        const GuardObj *g = &f->guards[i];
        if (g == host) continue;
        float dx = g->base.x - host->base.x, dy = g->base.y - host->base.y;
        float dist = hypotf(dx, dy);
        if (dist < 0.25f) continue;
        float ang = atan2f(dy, dx) - host->base.angle;
        while (ang >  3.14159f) ang -= 6.28318f;
        while (ang < -3.14159f) ang += 6.28318f;
        if (fabsf(ang) > FOV * 0.7f) continue;
        float perp = dist * cosf(ang);
        float sx = (0.5f + ang / FOV) * (float)VIRTUAL_W;
        int col = (int)(sx / 4.0f);
        if (col < 0 || col >= NUM_RAYS || perp > zbuf[col] + 0.15f) continue;
        float sh = ((float)VIRTUAL_H * 0.90f) / perp;
        float sw = sh * 0.75f;
        Rectangle dst = {sx - sw * 0.5f, (float)VIRTUAL_H * 0.5f - sh * 0.48f, sw, sh};
        GuardDrawModularSprite(g, dst, WHITE, i == aimed_idx, f->fps.target_limb);
    }
    draw_fps_cyberware_hands(host, &f->fps, time_sec);
}

void FacilityDrawFPS(const Facility *f, float time_sec) {
    if (!f->fps.active || f->fps.hijacked_guard_idx < 0) return;
    const GuardObj *host = &f->guards[f->fps.hijacked_guard_idx];
    const GuardImplantSpec *sp = GuardGetImplantSpec(host->implant);

    int aimed_idx = find_aimed_guard(f, host, sp->range);

    if (!f->fps.first_person_mode) {
        /* FULL-SCREEN POKÉMON FIRERED 3/4 TOP-DOWN REALISTIC PIXEL-ART VIEW! */
        Rectangle vp = {0, 28, VIRTUAL_W, VIRTUAL_H - 46};
        FacilityDrawTopDown(f, vp, f->fps.cam_x, f->fps.cam_y, 1.45f, 0, time_sec, aimed_idx, true);
    } else {
        draw_1p_raycaster(f, time_sec);
    }

    if (f->fps.damage_flash > 0.01f) {
        DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, (Color){220, 24, 42, (unsigned char)(f->fps.damage_flash * 95)});
    }
    if (f->fps.ability_timer > 0.0f) {
        DrawRectangleLinesEx((Rectangle){2, 2, VIRTUAL_W - 4, VIRTUAL_H - 4}, 2.0f, sp->accent);
    }

    /* Top Neural Hijack HUD */
    DrawRectangle(0, 0, VIRTUAL_W, 28, (Color){5, 10, 18, 232});
    DrawRectangle(0, 28, VIRTUAL_W, 1, sp->accent);
    char htitle[96];
    snprintf(htitle, sizeof(htitle), "%s // HOST: %s // IMPLANT: %s",
             f->fps.first_person_mode ? "HIJACK 1P" : "TOP-DOWN HIJACK",
             host->callsign, sp->name);
    UiMicro(htitle, 10, 6, sp->accent);

    static const char *kZoneShort[LIMB_COUNT] = {"HEAD", "TORSO", "L-ARM", "R-ARM", "LEGS"};
    char zone_buf[72];
    snprintf(zone_buf, sizeof(zone_buf), "MEMBRO [1-4/R]: %s  |  KILLS:%d  KO:%d  DISM:%d",
             kZoneShort[f->fps.target_limb], f->fps.kills, f->fps.knockouts, f->fps.dismembers);
    UiMicro(zone_buf, 10, 17, COL_TEXT_DIM);

    char hpbuf[32];
    snprintf(hpbuf, sizeof(hpbuf), "HOST HP %d/%d", host->hp, host->max_hp);
    UiMicro(hpbuf, VIRTUAL_W - 130, 6, host->hp < 35 ? COL_CRIMSON : COL_GREEN);
    DrawRectangle(VIRTUAL_W - 130, 17, 118, 6, COL_PANEL_DARK);
    DrawRectangle(VIRTUAL_W - 129, 18, (116 * host->hp) / (host->max_hp > 0 ? host->max_hp : 1), 4,
                  host->hp < 35 ? COL_CRIMSON : COL_GREEN);

    /* Crisp Tactical Pixel Minimap */
    int mx = VIRTUAL_W - 92, my = 36;
    DrawRectangle(mx - 2, my - 2, 86, 64, (Color){5, 10, 18, 210});
    DrawRectangleLines(mx - 2, my - 2, 86, 64, COL_BORDER);
    for (int gy = 0; gy < FAC_GRID_H; gy++) {
        for (int gx = 0; gx < FAC_GRID_W; gx++) {
            if (f->grid[gy][gx] == TILE_FLOOR || f->grid[gy][gx] == TILE_DOOR) {
                DrawRectangle(mx + gx * 3, my + gy * 3, 3, 3, (Color){26, 44, 64, 255});
            }
        }
    }
    for (int i = 0; i < f->guard_count; i++) {
        const GuardObj *g = &f->guards[i];
        Color dc = (g == host) ? COL_GREEN : (g->state == GUARD_DEAD ? COL_TEXT_MUTED : (g->state == GUARD_KNOCKED_OUT ? COL_BLUE : COL_CRIMSON));
        DrawRectangle(mx + (int)(g->base.x * 3.0f), my + (int)(g->base.y * 3.0f), 3, 3, dc);
    }

    if (f->fps.combat_feed_t > 0.0f && f->fps.combat_feed[0] != '\0') {
        int fw = UiMicroWidth(f->fps.combat_feed) + 18;
        int fx = (VIRTUAL_W - fw) / 2;
        UiPanel((Rectangle){(float)fx, 34.0f, (float)fw, 16.0f}, COL_PANEL_DARK, COL_AMBER, COL_AMBER);
        UiMicro(f->fps.combat_feed, fx + 9, 39, COL_TEXT);
    }

    UiFooterHint("WASD:ANDAR  MOUSE:MIRAR  LMB:MATAR  RMB/F:NOCAUTE  E:HACK/PULAR  R:MEMBRO",
                 "V:TOP/1P  ESC:SAIR");
}

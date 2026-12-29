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

bool FacilityIsSolid(const Facility *f, float wx, float wy) {
    int gx = (int)floorf(wx);
    int gy = (int)floorf(wy);
    if (gx < 0 || gx >= FAC_GRID_W || gy < 0 || gy >= FAC_GRID_H) return true;
    FacilityTile t = f->grid[gy][gx];
    return (t != TILE_FLOOR && t != TILE_DOOR);
}

static void carve_room(Facility *f, int x, int y, int w, int h, FacilityTile wall_type) {
    for (int ry = y; ry < y + h && ry < FAC_GRID_H; ry++) {
        for (int rx = x; rx < x + w && rx < FAC_GRID_W; rx++) {
            if (rx == x || rx == x + w - 1 || ry == y || ry == y + h - 1) {
                if (f->grid[ry][rx] == TILE_VOID) f->grid[ry][rx] = wall_type;
            } else {
                f->grid[ry][rx] = TILE_FLOOR;
            }
        }
    }
}

static void carve_corridor(Facility *f, int x0, int y0, int x1, int y1) {
    int cx = x0, cy = y0;
    while (cx != x1) {
        if (cx > 1 && cx < FAC_GRID_W - 2 && cy > 1 && cy < FAC_GRID_H - 2) {
            f->grid[cy][cx] = TILE_FLOOR;
            if (f->grid[cy - 1][cx] == TILE_VOID) f->grid[cy - 1][cx] = TILE_WALL_CONCRETE;
            if (f->grid[cy + 1][cx] == TILE_VOID) f->grid[cy + 1][cx] = TILE_WALL_CONCRETE;
        }
        cx += (x1 > cx) ? 1 : -1;
    }
    while (cy != y1) {
        if (cx > 1 && cx < FAC_GRID_W - 2 && cy > 1 && cy < FAC_GRID_H - 2) {
            f->grid[cy][cx] = TILE_FLOOR;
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
        }
    }

    /* Procedurally generate 6 interconnected corporate rooms in a 3x2 sector layout */
    Color rcols[6] = {COL_CYAN, COL_GREEN, COL_AMBER, COL_VIOLET, COL_BLUE, COL_ORANGE};
    FacilityTile wtypes[6] = {
        TILE_WALL_GLASS, TILE_WALL_SERVER, TILE_WALL_CONCRETE,
        TILE_WALL_GLASS, TILE_WALL_SERVER, TILE_WALL_CONCRETE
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
        rm->id        = i;
        rm->x         = rx;
        rm->y         = ry;
        rm->w         = rw;
        rm->h         = rh;
        rm->cam_x     = rx + rw / 2;
        rm->cam_y     = ry + rh / 2;
        rm->light_col = rcols[i];
        snprintf(rm->name, sizeof(rm->name), "%s", kRoomTitles[i]);

        carve_room(f, rx, ry, rw, rh, wtypes[i]);
    }

    /* Connect rooms with wide walkable corridors */
    for (int i = 0; i < 5; i++) {
        carve_corridor(f, f->rooms[i].cam_x, f->rooms[i].cam_y,
                       f->rooms[i + 1].cam_x, f->rooms[i + 1].cam_y);
    }
    /* Cross-link top and bottom rows so loops exist for stealth flanking */
    carve_corridor(f, f->rooms[0].cam_x, f->rooms[0].cam_y, f->rooms[3].cam_x, f->rooms[3].cam_y);
    carve_corridor(f, f->rooms[1].cam_x, f->rooms[1].cam_y, f->rooms[4].cam_x, f->rooms[4].cam_y);

    /* Add procedural interior server pillars inside large rooms */
    for (int i = 0; i < f->room_count; i++) {
        FacilityRoom *rm = &f->rooms[i];
        if (rm->w >= 7 && rm->h >= 7 && (prng_next() % 2 == 0)) {
            f->grid[rm->y + 3][rm->x + 3] = TILE_WALL_SERVER;
        }
    }

    /* Mount 6 CCTV Camera objects (one per procedural room) */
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

    /* Spawn 8 realistic corporate guards with diverse unique cyberware implants */
    f->guard_count = 8;
    for (int i = 0; i < f->guard_count; i++) {
        int rid = i % f->room_count;
        FacilityRoom *rm = &f->rooms[rid];
        float ax = (float)(rm->x + 1) + 0.5f + (float)(i % 2) * 1.2f;
        float ay = (float)(rm->y + 1) + 0.5f;
        float bx = (float)(rm->x + rm->w - 2) + 0.5f;
        float by = (float)(rm->y + rm->h - 2) + 0.5f;
        if (FacilityIsSolid(f, ax, ay)) { ax = (float)rm->cam_x + 0.5f; ay = (float)rm->cam_y + 0.5f; }
        if (FacilityIsSolid(f, bx, by)) { bx = (float)rm->cam_x + 0.5f; by = (float)rm->cam_y + 0.5f; }

        /* Guarantee first 4 guards showcase Mantis Blades, Crit-Optics, Shock Knuckles, EMP Palm */
        GuardImplant imp = (i < IMPLANT_COUNT) ? (GuardImplant)i : (GuardImplant)(prng_next() % IMPLANT_COUNT);
        GuardObjInit(&f->guards[i], i, imp, rid, ax, ay, bx, by);
        EngineWorldAdd(&f->world, &f->guards[i].base);
    }

    f->fps.active             = false;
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
                float spd   = 0.8f + ((float)(prng_next() % 220)) / 100.0f;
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

/* ==================== REAL-TIME PROCEDURAL CCTV RENDERER ==================== */

void FacilityDrawCameraView(const Facility *f, int cam_idx, Rectangle feed, int filter_mode,
                            float time_sec, int selected_guard_idx) {
    if (cam_idx < 0 || cam_idx >= f->cam_count) cam_idx = 0;
    const FacilityRoom *rm = &f->rooms[f->cams[cam_idx].room_id];

    /* Zoom into the selected procedural corporate room + surrounding corridors */
    float view_tiles_w = 11.5f;
    float scale = feed.width / view_tiles_w;
    float cam_cx = (float)rm->x + (float)rm->w * 0.5f;
    float cam_cy = (float)rm->y + (float)rm->h * 0.5f;
    float ox = feed.x + feed.width * 0.5f - cam_cx * scale;
    float oy = feed.y + feed.height * 0.5f - cam_cy * scale;

    BeginScissorMode((int)feed.x, (int)feed.y, (int)feed.width, (int)feed.height);
    DrawRectangleRec(feed, (Color){4, 8, 14, 255});

    /* Draw procedural corporate architectural tiles in crisp pixel-art shading */
    for (int gy = 0; gy < FAC_GRID_H; gy++) {
        for (int gx = 0; gx < FAC_GRID_W; gx++) {
            float tx = ox + (float)gx * scale;
            float ty = oy + (float)gy * scale;
            if (tx + scale < feed.x || tx > feed.x + feed.width ||
                ty + scale < feed.y || ty > feed.y + feed.height) continue;

            int ix = (int)floorf(tx), iy = (int)floorf(ty);
            int isz = (int)ceilf(scale) + 1;
            FacilityTile t = f->grid[gy][gx];

            if (t == TILE_FLOOR || t == TILE_DOOR) {
                bool checker = ((gx + gy) & 1) == 0;
                Color fl = checker ? (Color){16, 24, 34, 255} : (Color){13, 20, 30, 255};
                DrawRectangle(ix, iy, isz, isz, fl);
                DrawRectangleLines(ix, iy, isz, isz, (Color){24, 36, 52, 160});
                /* Subtle specular reflection dot */
                if (((gx * 7 + gy * 13) % 5) == 0) {
                    DrawPixel(ix + isz / 2, iy + isz / 2, (Color){rm->light_col.r, rm->light_col.g, rm->light_col.b, 48});
                }
            } else if (t == TILE_WALL_CONCRETE) {
                DrawRectangle(ix, iy, isz, isz, (Color){32, 42, 56, 255});
                DrawRectangle(ix, iy, isz, 3, (Color){54, 68, 86, 255});
                DrawRectangle(ix, iy + isz - 3, isz, 3, (Color){14, 19, 28, 255});
                DrawRectangleLines(ix, iy, isz, isz, (Color){20, 28, 40, 255});
            } else if (t == TILE_WALL_GLASS) {
                DrawRectangle(ix, iy, isz, isz, (Color){18, 44, 64, 255});
                DrawRectangle(ix + 2, iy + 2, isz - 4, 2, COL_CYAN);
                DrawLine(ix + 2, iy + isz - 3, ix + isz - 3, iy + 2, (Color){120, 232, 255, 85});
                DrawRectangleLines(ix, iy, isz, isz, COL_TEAL);
            } else if (t == TILE_WALL_SERVER) {
                DrawRectangle(ix, iy, isz, isz, (Color){12, 18, 26, 255});
                DrawRectangleLines(ix, iy, isz, isz, COL_BORDER);
                /* Blinking server rack diodes */
                for (int r = 0; r < 3; r++) {
                    bool on = ((int)(time_sec * 4.0f) + gx + gy + r) % 3 != 0;
                    DrawRectangle(ix + 4, iy + 5 + r * 7, isz - 8, 2, on ? COL_CYAN : (Color){22, 40, 56, 255});
                    DrawPixel(ix + isz - 6, iy + 5 + r * 7, on ? COL_AMBER : COL_BORDER_DIM);
                }
            }
        }
    }

    /* Ambient room ceiling light pool */
    DrawCircleGradient((int)(ox + cam_cx * scale), (int)(oy + cam_cy * scale),
                       scale * 3.6f, (Color){rm->light_col.r, rm->light_col.g, rm->light_col.b, 38},
                       (Color){0, 0, 0, 0});

    /* Polymorphic EngineWorld 2D draw: renders severed limbs + realistic pixel-art guards live! */
    EngineWorldDraw2D(&f->world, ox, oy, scale);

    /* Particles */
    for (int i = 0; i < FAC_MAX_PARTICLES; i++) {
        if (!f->particles[i].active) continue;
        int px = (int)(ox + f->particles[i].x * scale);
        int py = (int)(oy + f->particles[i].y * scale);
        DrawRectangle(px, py, f->particles[i].size, f->particles[i].size, f->particles[i].color);
    }

    /* Highlight selected guard with neural hijack target bracket */
    if (selected_guard_idx >= 0 && selected_guard_idx < f->guard_count) {
        const GuardObj *sg = &f->guards[selected_guard_idx];
        int gx = (int)(ox + sg->base.x * scale);
        int gy = (int)(oy + sg->base.y * scale - scale * 0.35f);
        int br = (int)(scale * 0.65f);
        Color hc = (sg->state == GUARD_DEAD) ? COL_CRIMSON : COL_AMBER;
        DrawRectangleLines(gx - br, gy - br, br * 2, br * 2, hc);
        UiMicro(sg->callsign, gx - br, gy - br - 9, hc);
    }

    /* Filter overlays */
    if (filter_mode == 1) { /* NIGHT-VIS */
        DrawRectangleRec(feed, (Color){12, 58, 22, 65});
    } else if (filter_mode == 2) { /* THERMAL */
        DrawRectangleRec(feed, (Color){62, 14, 72, 72});
    } else if (filter_mode == 3) { /* DECRYPT */
        for (int y = (int)feed.y; y < (int)(feed.y + feed.height); y += 14) {
            DrawLine((int)feed.x, y, (int)(feed.x + feed.width), y, (Color){72, 224, 248, 34});
        }
    }

    EndScissorMode();
}

/* ==================== FIRST-PERSON GUARD HIJACK (3D RAYCASTER) ==================== */

bool FacilityStartHijack(Facility *f, int guard_idx) {
    if (guard_idx < 0 || guard_idx >= f->guard_count) return false;
    GuardObj *g = &f->guards[guard_idx];
    if (g->state == GUARD_DEAD || g->state == GUARD_KNOCKED_OUT) return false;

    /* Release any previously hijacked guard */
    if (f->fps.active && f->fps.hijacked_guard_idx >= 0 && f->fps.hijacked_guard_idx < f->guard_count) {
        GuardObj *old = &f->guards[f->fps.hijacked_guard_idx];
        if (old->state == GUARD_HIJACKED) old->state = GUARD_PATROL;
    }

    g->state = GUARD_HIJACKED;
    f->fps.active             = true;
    f->fps.hijacked_guard_idx = guard_idx;
    f->fps.target_limb        = LIMB_HEAD;
    f->fps.weapon_anim        = 0.0f;
    f->fps.weapon_cd          = 0.0f;
    f->fps.knockout_anim      = 0.0f;
    f->fps.ability_timer      = 0.0f;
    f->fps.damage_flash       = 0.0f;
    f->fps.hit_marker_t       = 0.0f;
    snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed),
             "NEURAL LINK: %s [%s] // LMB:KILL  RMB/F:NOCAUTE  R:MEMBRO",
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

/* Find best guard in front of hijacked host's crosshair within range */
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
        if (dot < 0.80f) continue; /* Within ~36 deg cone */

        /* Verify no solid wall blocks line of sight */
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

        float score = dist * (1.5f - dot);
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

    /* Host died -> sever neural link */
    if (host->hp <= 0) {
        host->state = GUARD_DEAD;
        FacilityStopHijack(f);
        AudioPlay(SFX_BREACH_FAIL, sfx_enabled);
        return;
    }

    /* Turning: Mouse horizontal delta (when hovering canvas) + Q/E or Left/Right arrows */
    float turn = 0.0f;
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_Q)) turn -= 2.4f * dt;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_E)) turn += 2.4f * dt;
    Vector2 mdelta = GetMouseDelta();
    if (fabsf(mdelta.x) > 0.01f && fabsf(mdelta.x) < 120.0f) {
        turn += mdelta.x * 0.0055f;
    }
    host->base.angle += turn;

    /* Movement: WASD / Up/Down */
    float fwd = 0.0f, strafe = 0.0f;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))   fwd += 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) fwd -= 1.0f;
    if (IsKeyDown(KEY_A)) strafe -= 1.0f;
    if (IsKeyDown(KEY_D)) strafe += 1.0f;

    float spd = (host->implant == IMPLANT_SANDEVISTAN && f->fps.ability_timer > 0.0f) ? 4.4f : 2.75f;
    float mx = (cosf(host->base.angle) * fwd - sinf(host->base.angle) * strafe) * spd * dt;
    float my = (sinf(host->base.angle) * fwd + cosf(host->base.angle) * strafe) * spd * dt;

    float r = 0.26f;
    if (!FacilityIsSolid(f, host->base.x + mx + (mx > 0 ? r : -r), host->base.y)) host->base.x += mx;
    if (!FacilityIsSolid(f, host->base.x, host->base.y + my + (my > 0 ? r : -r))) host->base.y += my;

    if (fabsf(fwd) > 0.1f || fabsf(strafe) > 0.1f) {
        f->fps.pitch_bob += dt * 9.5f;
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

    /* Implant Overclock (Shift) */
    if (IsKeyPressed(KEY_LEFT_SHIFT) && f->fps.ability_timer <= 0.0f) {
        f->fps.ability_timer = 5.0f;
        AudioPlay(SFX_SCAN, sfx_enabled);
        snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed),
                 "IMPLANT OVERCLOCK ACTIVE: %s!", sp->name);
        f->fps.combat_feed_t = 2.5f;
    }

    /* LEFT CLICK or SPACE: Lethal Implant Attack (Kills + Dismembers!) */
    if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE)) && f->fps.weapon_cd <= 0.0f) {
        f->fps.weapon_anim = 1.0f;
        f->fps.weapon_cd   = sp->cooldown;
        AudioPlay(SFX_SLASH, sfx_enabled);

        int tid = find_aimed_guard(f, host, sp->range);
        if (tid >= 0) {
            GuardObj *target = &f->guards[tid];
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
            f->fps.hit_marker_t      = 0.45f;
            f->fps.last_hit_crit     = is_crit;
            f->fps.last_hit_dismember = severed;
            snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed), "%s", log);
            f->fps.combat_feed_t = 3.0f;

            if (severed) {
                f->fps.dismembers++;
                AudioPlay(SFX_DISMEMBER, sfx_enabled);
            } else if (is_crit) {
                AudioPlay(SFX_CRIT, sfx_enabled);
            }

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

        float ko_range = (host->implant == IMPLANT_EMP_PALM) ? 5.2f : 2.9f;
        int tid = find_aimed_guard(f, host, ko_range);
        if (tid >= 0) {
            GuardObj *target = &f->guards[tid];
            bool was_up = (target->state != GUARD_KNOCKED_OUT && target->state != GUARD_DEAD);
            int ko_power = (host->implant == IMPLANT_SHOCK_KNUCKLES || host->implant == IMPLANT_EMP_PALM) ? 110 : 65;
            char log[96] = {0};
            bool ko_now = GuardApplyHit(target, &f->world, ko_power, LIMB_TORSO, true,
                                        host->base.x, host->base.y, log, (int)sizeof(log));
            f->fps.hit_marker_t = 0.4f;
            f->fps.last_hit_crit = false;
            f->fps.last_hit_dismember = false;
            snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed), "%s", log);
            f->fps.combat_feed_t = 3.0f;

            if (was_up && ko_now) {
                f->fps.knockouts++;
                if (out_credits_delta) *out_credits_delta += 180;
                if (out_heat_delta)    *out_heat_delta += 2; /* Much lower heat than lethal! */
            }
        } else {
            snprintf(f->fps.combat_feed, sizeof(f->fps.combat_feed), "APROXIME-SE DO GUARDA PARA NOCAUTEAR (RMB / F)");
            f->fps.combat_feed_t = 1.8f;
        }
    }

    /* Update rest of facility (enemy guards AI, flying severed limbs, sparks/blood!) */
    float world_dt = (host->implant == IMPLANT_SANDEVISTAN && f->fps.ability_timer > 0.0f) ? (dt * 0.35f) : dt;
    FacilityUpdate(f, world_dt);
}

/* Draw first-person cyberware hands & weapon matching the hijacked guard's unique implant */
static void draw_fps_cyberware_hands(const GuardObj *host, const FPSHijackState *fps, float t) {
    float bob_x = sinf(fps->pitch_bob) * 5.0f;
    float bob_y = fabsf(cosf(fps->pitch_bob)) * 5.0f;
    float slash = fps->weapon_anim;
    float ko    = fps->knockout_anim;
    const GuardImplantSpec *sp = GuardGetImplantSpec(host->implant);

    if (host->implant == IMPLANT_MANTIS_BLADES || host->implant == IMPLANT_SANDEVISTAN) {
        /* DUAL GLEAMING PIXEL-ART MANTIS BLADES (Garras Louva-a-Deus!) */
        int lx = (int)(78 + bob_x + slash * 115.0f);
        int ly = (int)(358 + bob_y - slash * 72.0f);
        int rx = (int)(562 + bob_x - slash * 115.0f);
        int ry = (int)(358 + bob_y - slash * 72.0f);

        /* Left cyber forearm + hinged mantis blade */
        DrawTriangle((Vector2){(float)lx - 26, (float)ly},
                     (Vector2){(float)lx + 8,  (float)ly},
                     (Vector2){(float)lx + 54, (float)ly - 132},
                     (Color){52, 68, 86, 255});
        DrawTriangle((Vector2){(float)lx - 6,  (float)ly - 22},
                     (Vector2){(float)lx + 12, (float)ly - 18},
                     (Vector2){(float)lx + 62, (float)ly - 146},
                     (Color){175, 206, 224, 255});
        DrawLine(lx + 10, ly - 20, lx + 62, ly - 146, sp->accent);
        DrawLine(lx + 11, ly - 20, lx + 63, ly - 146, WHITE);

        /* Right cyber forearm + hinged mantis blade */
        DrawTriangle((Vector2){(float)rx - 8,  (float)ry},
                     (Vector2){(float)rx + 26, (float)ry},
                     (Vector2){(float)rx - 54, (float)ry - 132},
                     (Color){52, 68, 86, 255});
        DrawTriangle((Vector2){(float)rx - 12, (float)ry - 18},
                     (Vector2){(float)rx + 6,  (float)ry - 22},
                     (Vector2){(float)rx - 62, (float)ry - 146},
                     (Color){175, 206, 224, 255});
        DrawLine(rx - 10, ry - 20, rx - 62, ry - 146, sp->accent);
        DrawLine(rx - 11, ry - 20, rx - 63, ry - 146, WHITE);

        if (slash > 0.35f) {
            /* Razor slash arc across center screen */
            DrawLine(210, 220, 430, 128, sp->accent);
            DrawLine(214, 224, 434, 132, WHITE);
        }
    } else if (host->implant == IMPLANT_CRIT_OPTICS || host->implant == IMPLANT_SUBDERMAL_ARMOR) {
        /* Smart-Gun / Tactical Carbine with laser sight */
        int gx = (int)(404 + bob_x);
        int gy = (int)(248 + bob_y + slash * 24.0f);
        DrawRectangle(gx, gy, 74, 34, (Color){26, 36, 48, 255});
        DrawRectangle(gx + 6, gy + 4, 62, 10, (Color){44, 58, 76, 255});
        DrawRectangleLines(gx, gy, 74, 34, sp->accent);
        DrawRectangle(gx + 10, gy + 34, 26, 80, (Color){18, 26, 36, 255});
        DrawRectangle(gx + 12, gy + 8, 28, 3, sp->accent);
        if (slash > 0.55f) {
            DrawCircle(320, 180, 14.0f * slash, (Color){255, 210, 110, 190});
            DrawLine(gx + 4, gy + 6, 320, 180, sp->accent);
        }
    } else {
        /* Hydraulic Shock Knuckles / EMP Palm Gauntlets */
        int punch = (int)((slash > ko ? slash : ko) * 68.0f);
        int lx = (int)(110 + bob_x + punch);
        int ly = (int)(278 + bob_y - punch);
        int rx = (int)(460 + bob_x - punch);
        int ry = (int)(278 + bob_y - punch);

        DrawRectangle(lx, ly, 62, 86, (Color){38, 46, 58, 255});
        DrawRectangleLines(lx, ly, 62, 86, sp->accent);
        DrawRectangle(lx + 8, ly + 8, 46, 14, sp->accent);

        DrawRectangle(rx, ry, 62, 86, (Color){38, 46, 58, 255});
        DrawRectangleLines(rx, ry, 62, 86, sp->accent);
        DrawRectangle(rx + 8, ry + 8, 46, 14, sp->accent);

        if (punch > 15) {
            float pulse = 0.6f + 0.4f * sinf(t * 25.0f);
            DrawCircleLines(320, 180, 22.0f * pulse, sp->accent);
        }
    }

    /* Non-lethal knockout lunge glove sweep */
    if (ko > 0.25f) {
        DrawCircleLines(320, 180, 32.0f * ko, COL_CYAN);
    }
}

void FacilityDrawFPS(const Facility *f, float time_sec) {
    if (!f->fps.active || f->fps.hijacked_guard_idx < 0) return;
    const GuardObj *host = &f->guards[f->fps.hijacked_guard_idx];
    const GuardImplantSpec *sp = GuardGetImplantSpec(host->implant);

    /* Ceiling & Wet Corporate Floor Gradient */
    DrawRectangleGradientV(0, 0, VIRTUAL_W, VIRTUAL_H / 2, (Color){6, 10, 18, 255}, (Color){14, 22, 34, 255});
    DrawRectangleGradientV(0, VIRTUAL_H / 2, VIRTUAL_W, VIRTUAL_H / 2, (Color){12, 18, 28, 255}, (Color){5, 9, 15, 255});

    /* Subtle floor perspective light strips */
    for (int y = VIRTUAL_H / 2 + 8; y < VIRTUAL_H; y += 14) {
        DrawRectangle(0, y, VIRTUAL_W, 1, (Color){28, 52, 74, 34});
    }

    /* Real-time 2.5D Pixel-Art Raycaster (160 columns x 4px wide = ultra fast & crisp!) */
    const int   NUM_RAYS = 160;
    const float FOV      = 1.10f;
    static float zbuf[160];

    for (int col = 0; col < NUM_RAYS; col++) {
        float ray_ang = host->base.angle - FOV * 0.5f + ((float)col / (float)NUM_RAYS) * FOV;
        float rdx = cosf(ray_ang);
        float rdy = sinf(ray_ang);

        int map_x = (int)floorf(host->base.x);
        int map_y = (int)floorf(host->base.y);
        float delta_x = (fabsf(rdx) < 1e-5f) ? 1e5f : fabsf(1.0f / rdx);
        float delta_y = (fabsf(rdy) < 1e-5f) ? 1e5f : fabsf(1.0f / rdy);

        int step_x, step_y;
        float side_x, side_y;
        if (rdx < 0) { step_x = -1; side_x = (host->base.x - (float)map_x) * delta_x; }
        else         { step_x =  1; side_x = ((float)map_x + 1.0f - host->base.x) * delta_x; }
        if (rdy < 0) { step_y = -1; side_y = (host->base.y - (float)map_y) * delta_y; }
        else         { step_y =  1; side_y = ((float)map_y + 1.0f - host->base.y) * delta_y; }

        int side = 0;
        FacilityTile hit_tile = TILE_WALL_CONCRETE;
        for (int step = 0; step < 36; step++) {
            if (side_x < side_y) { side_x += delta_x; map_x += step_x; side = 0; }
            else                 { side_y += delta_y; map_y += step_y; side = 1; }
            if (map_x < 0 || map_x >= FAC_GRID_W || map_y < 0 || map_y >= FAC_GRID_H) {
                hit_tile = TILE_WALL_CONCRETE;
                break;
            }
            FacilityTile t = f->grid[map_y][map_x];
            if (t != TILE_FLOOR && t != TILE_DOOR) {
                hit_tile = t;
                break;
            }
        }

        float raw_dist = (side == 0) ? (side_x - delta_x) : (side_y - delta_y);
        if (raw_dist < 0.08f) raw_dist = 0.08f;
        float perp = raw_dist * cosf(ray_ang - host->base.angle);
        if (perp < 0.08f) perp = 0.08f;
        zbuf[col] = perp;

        int wall_h = (int)((float)VIRTUAL_H * 0.92f / perp);
        int y0 = (VIRTUAL_H - wall_h) / 2;
        float shade = 1.0f / (1.0f + perp * 0.24f);
        if (side == 1) shade *= 0.76f;

        Color base_c = (hit_tile == TILE_WALL_GLASS) ? (Color){26, 72, 102, 255}
                     : (hit_tile == TILE_WALL_SERVER ? (Color){18, 30, 44, 255}
                     : (Color){44, 56, 72, 255});
        Color wc = {
            (unsigned char)(base_c.r * shade),
            (unsigned char)(base_c.g * shade),
            (unsigned char)(base_c.b * shade),
            255
        };

        int sx = col * 4;
        DrawRectangle(sx, y0, 4, wall_h, wc);

        /* Procedural pixel-art wall details (neon trim, server LEDs, panel seams) */
        float wall_u = (side == 0) ? (host->base.y + raw_dist * rdy) : (host->base.x + raw_dist * rdx);
        wall_u -= floorf(wall_u);
        int band = (int)(wall_u * 8.0f);

        if (band == 0) {
            DrawRectangle(sx, y0, 4, wall_h, (Color){0, 0, 0, 55});
        }
        if (hit_tile == TILE_WALL_SERVER && (band == 2 || band == 5)) {
            int led_y = y0 + wall_h / 3;
            bool blink = ((int)(time_sec * 5.0f) + map_x + map_y + band) % 3 != 0;
            DrawRectangle(sx, led_y, 4, 3, blink ? COL_CYAN : COL_BORDER);
            DrawRectangle(sx, led_y + wall_h / 5, 4, 3, blink ? COL_AMBER : COL_BORDER_DIM);
        } else if (hit_tile == TILE_WALL_GLASS && wall_h > 20) {
            DrawRectangle(sx, y0 + 2, 4, 3, (Color){72, 224, 248, (unsigned char)(190 * shade)});
            DrawRectangle(sx, y0 + wall_h - 4, 4, 2, (Color){72, 224, 248, (unsigned char)(120 * shade)});
        } else if (wall_h > 24) {
            DrawRectangle(sx, y0 + wall_h - 3, 4, 2, (Color){245, 178, 68, (unsigned char)(90 * shade)});
        }
    }

    /* Depth-sort and render realistic pixel-art Guard sprites in 3D space! */
    int order[FAC_MAX_GUARDS];
    float dists[FAC_MAX_GUARDS];
    int n_vis = 0;
    for (int i = 0; i < f->guard_count; i++) {
        const GuardObj *g = &f->guards[i];
        if (g == host) continue;
        float dx = g->base.x - host->base.x;
        float dy = g->base.y - host->base.y;
        order[n_vis] = i;
        dists[n_vis] = dx * dx + dy * dy;
        n_vis++;
    }
    for (int i = 0; i < n_vis - 1; i++) {
        for (int j = i + 1; j < n_vis; j++) {
            if (dists[j] > dists[i]) {
                float td = dists[i]; dists[i] = dists[j]; dists[j] = td;
                int   to = order[i]; order[i] = order[j]; order[j] = to;
            }
        }
    }

    int aimed_idx = find_aimed_guard(f, host, sp->range);

    for (int k = 0; k < n_vis; k++) {
        const GuardObj *g = &f->guards[order[k]];
        float dx = g->base.x - host->base.x;
        float dy = g->base.y - host->base.y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < 0.25f) continue;

        float ang = atan2f(dy, dx) - host->base.angle;
        while (ang >  3.14159f) ang -= 6.28318f;
        while (ang < -3.14159f) ang += 6.28318f;
        if (fabsf(ang) > FOV * 0.72f) continue;

        float perp = dist * cosf(ang);
        if (perp < 0.22f) continue;

        float screen_x = (0.5f + ang / FOV) * (float)VIRTUAL_W;
        int ray_col = (int)(screen_x / 4.0f);
        if (ray_col < 0) ray_col = 0;
        if (ray_col >= NUM_RAYS) ray_col = NUM_RAYS - 1;
        if (perp > zbuf[ray_col] + 0.15f) continue; /* Occluded by wall */

        float spr_h = ((float)VIRTUAL_H * 0.90f) / perp;
        float spr_w = spr_h * 0.75f;
        Rectangle dst = {screen_x - spr_w * 0.5f, (float)VIRTUAL_H * 0.5f - spr_h * 0.48f, spr_w, spr_h};

        float sh = fminf(1.0f, 1.25f / (1.0f + perp * 0.20f));
        Color tint = {
            (unsigned char)(255 * sh),
            (unsigned char)(255 * sh),
            (unsigned char)(255 * sh),
            255
        };

        bool is_aimed = (order[k] == aimed_idx);
        GuardDrawModularSprite(g, dst, tint,
                               is_aimed && (host->implant == IMPLANT_CRIT_OPTICS || true),
                               f->fps.target_limb);

        /* Overhead tactical HP / Implant bar on visible enemy guards */
        if (g->state != GUARD_DEAD && dist < 8.0f) {
            int bx = (int)(screen_x - 24);
            int by = (int)(dst.y - 14);
            if (by > 28) {
                const GuardImplantSpec *gsp = GuardGetImplantSpec(g->implant);
                UiMicro(g->state == GUARD_KNOCKED_OUT ? "NOCAUTEADO" : gsp->short_tag, bx, by - 9,
                        g->state == GUARD_KNOCKED_OUT ? COL_CYAN : gsp->accent);
                DrawRectangle(bx, by, 48, 4, COL_PANEL_DARK);
                int fill = (46 * g->hp) / (g->max_hp > 0 ? g->max_hp : 1);
                DrawRectangle(bx + 1, by + 1, fill, 2, g->state == GUARD_KNOCKED_OUT ? COL_BLUE : COL_CRIMSON);
            }
        }
    }

    /* Render severed limbs flying / lying on floor in 3D space! */
    for (int i = 0; i < f->debris_count; i++) {
        const SeveredLimbObj *d = &f->debris[i];
        float dx = d->base.x - host->base.x;
        float dy = d->base.y - host->base.y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < 0.2f || dist > 10.0f) continue;
        float ang = atan2f(dy, dx) - host->base.angle;
        while (ang >  3.14159f) ang -= 6.28318f;
        while (ang < -3.14159f) ang += 6.28318f;
        if (fabsf(ang) > FOV * 0.65f) continue;
        float perp = dist * cosf(ang);
        float sx = (0.5f + ang / FOV) * (float)VIRTUAL_W;
        int col = (int)(sx / 4.0f);
        if (col < 0 || col >= NUM_RAYS || perp > zbuf[col]) continue;

        Texture2D tex = AssetsGet(d->sprite_asset);
        if (tex.id != 0) {
            Rectangle src = GuardLimbSrcRect(d->limb, tex.width, tex.height);
            float sz = (95.0f / perp);
            float sy = (float)VIRTUAL_H * 0.5f + ((0.55f - d->base.z) * (float)VIRTUAL_H * 0.65f) / perp;
            Rectangle dst = {sx, sy, sz * 0.6f, sz * 0.6f * (src.height / src.width)};
            DrawTexturePro(tex, src, dst, (Vector2){dst.width * 0.5f, dst.height * 0.5f},
                           d->spin, (Color){220, 170, 175, 255});
        }
    }

    /* Render 3D sparks & blood/coolant pixel particles */
    for (int i = 0; i < FAC_MAX_PARTICLES; i++) {
        const PixelParticle *p = &f->particles[i];
        if (!p->active) continue;
        float dx = p->x - host->base.x;
        float dy = p->y - host->base.y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < 0.2f || dist > 9.0f) continue;
        float ang = atan2f(dy, dx) - host->base.angle;
        while (ang >  3.14159f) ang -= 6.28318f;
        while (ang < -3.14159f) ang += 6.28318f;
        if (fabsf(ang) > FOV * 0.65f) continue;
        float perp = dist * cosf(ang);
        int sx = (int)((0.5f + ang / FOV) * (float)VIRTUAL_W);
        int sy = (int)((float)VIRTUAL_H * 0.5f + ((0.55f - p->z) * (float)VIRTUAL_H * 0.65f) / perp);
        int sz = (int)fmaxf(2.0f, (float)p->size * 4.0f / perp);
        DrawRectangle(sx, sy, sz, sz, p->color);
    }

    /* First-person cyberware hands / Mantis Blades / Smart-Gun */
    draw_fps_cyberware_hands(host, &f->fps, time_sec);

    /* Damage / Sandevistan screen edge overlays */
    if (f->fps.damage_flash > 0.01f) {
        DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, (Color){220, 24, 42, (unsigned char)(f->fps.damage_flash * 95)});
    }
    if (f->fps.ability_timer > 0.0f) {
        DrawRectangleLinesEx((Rectangle){2, 2, VIRTUAL_W - 4, VIRTUAL_H - 4}, 2.0f, sp->accent);
    }

    /* Center Implant Reticle + Target Limb Selector */
    int cx = VIRTUAL_W / 2, cy = VIRTUAL_H / 2;
    Color rc = (aimed_idx >= 0) ? COL_AMBER : sp->accent;
    DrawLine(cx - 10, cy, cx - 3, cy, rc);
    DrawLine(cx + 3, cy, cx + 10, cy, rc);
    DrawLine(cx, cy - 10, cx, cy - 3, rc);
    DrawLine(cx, cy + 3, cx, cy + 10, rc);
    if (host->implant == IMPLANT_CRIT_OPTICS && aimed_idx >= 0) {
        /* Diamond Critical Lock-On HUD */
        DrawLine(cx, cy - 16, cx + 16, cy, COL_AMBER);
        DrawLine(cx + 16, cy, cx, cy + 16, COL_AMBER);
        DrawLine(cx, cy + 16, cx - 16, cy, COL_AMBER);
        DrawLine(cx - 16, cy, cx, cy - 16, COL_AMBER);
        UiMicro("2.5X CRIT LOCK", cx - 40, cy - 26, COL_AMBER);
    }
    if (f->fps.hit_marker_t > 0.0f) {
        Color hc = f->fps.last_hit_dismember ? COL_CRIMSON : (f->fps.last_hit_crit ? COL_AMBER : COL_TEXT);
        DrawLine(cx - 7, cy - 7, cx - 3, cy - 3, hc);
        DrawLine(cx + 7, cy - 7, cx + 3, cy - 3, hc);
        DrawLine(cx - 7, cy + 7, cx - 3, cy + 3, hc);
        DrawLine(cx + 7, cy + 7, cx + 3, cy + 3, hc);
    }

    /* Top Neural Hijack Cyber-HUD */
    DrawRectangle(0, 0, VIRTUAL_W, 28, (Color){5, 10, 18, 220});
    DrawRectangle(0, 28, VIRTUAL_W, 1, sp->accent);
    char htitle[96];
    snprintf(htitle, sizeof(htitle), "NEURAL HIJACK // HOST: %s // IMPLANT: %s", host->callsign, sp->name);
    UiMicro(htitle, 10, 6, sp->accent);

    static const char *kZoneShort[LIMB_COUNT] = {"HEAD", "TORSO", "L-ARM", "R-ARM", "LEGS"};
    char zone_buf[64];
    snprintf(zone_buf, sizeof(zone_buf), "AIM LIMB [1-4/R]: %s  |  KILLS:%d  KO:%d  DISM:%d",
             kZoneShort[f->fps.target_limb], f->fps.kills, f->fps.knockouts, f->fps.dismembers);
    UiMicro(zone_buf, 10, 17, COL_TEXT_DIM);

    /* Host HP bar top-right */
    char hpbuf[32];
    snprintf(hpbuf, sizeof(hpbuf), "HOST HP %d/%d", host->hp, host->max_hp);
    UiMicro(hpbuf, VIRTUAL_W - 130, 6, host->hp < 35 ? COL_CRIMSON : COL_GREEN);
    DrawRectangle(VIRTUAL_W - 130, 17, 118, 6, COL_PANEL_DARK);
    DrawRectangle(VIRTUAL_W - 129, 18, (116 * host->hp) / (host->max_hp > 0 ? host->max_hp : 1), 4,
                  host->hp < 35 ? COL_CRIMSON : COL_GREEN);

    /* Tactical Minimap top-right below HUD */
    int mx = VIRTUAL_W - 92, my = 36;
    DrawRectangle(mx - 2, my - 2, 86, 64, (Color){5, 10, 18, 200});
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

    /* Combat Feed Banner */
    if (f->fps.combat_feed_t > 0.0f && f->fps.combat_feed[0] != '\0') {
        int fw = UiMicroWidth(f->fps.combat_feed) + 18;
        int fx = (VIRTUAL_W - fw) / 2;
        UiPanel((Rectangle){(float)fx, 36.0f, (float)fw, 16.0f}, COL_PANEL_DARK, COL_AMBER, COL_AMBER);
        UiMicro(f->fps.combat_feed, fx + 9, 41, COL_TEXT);
    }

    UiFooterHint("WASD:MOVE  MOUSE/QE:LOOK  LMB:KILL  RMB/F:NOCAUTE  R:MEMBRO",
                 "SHIFT:OVERCLOCK  ESC:SAIR");
}

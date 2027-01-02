#include "engine/guard.h"
#include "engine/facility.h"
#include "assets.h"
#include "audio.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const GuardImplantSpec kImplantSpecs[IMPLANT_COUNT] = {
    [IMPLANT_MANTIS_BLADES] = {
        .name             = "MANTIS BLADES",
        .short_tag        = "MANTIS",
        .ability_desc     = "Garras Louva-a-Deus // Corte brutal + alto desmembramento",
        .base_dmg         = 48,
        .range            = 2.80f,
        .crit_mult        = 1.65f,
        .dismember_chance = 0.85f,
        .cooldown         = 0.34f,
        .is_ranged        = false,
        .accent           = COL_CYAN
    },
    [IMPLANT_CRIT_OPTICS] = {
        .name             = "CRIT-OPTICS MK.4",
        .short_tag        = "OPTICS",
        .ability_desc     = "Olhos Criticos // Smart-gun 2.5x ponto fraco",
        .base_dmg         = 34,
        .range            = 8.5f,
        .crit_mult        = 2.50f,
        .dismember_chance = 0.65f,
        .cooldown         = 0.40f,
        .is_ranged        = true,
        .accent           = COL_AMBER
    },
    [IMPLANT_SHOCK_KNUCKLES] = {
        .name             = "SHOCK KNUCKLES",
        .short_tag        = "SHOCK",
        .ability_desc     = "Soqueira Hidraulica // Nocaute instantaneo + impacto",
        .base_dmg         = 42,
        .range            = 2.50f,
        .crit_mult        = 1.50f,
        .dismember_chance = 0.55f,
        .cooldown         = 0.44f,
        .is_ranged        = false,
        .accent           = COL_ORANGE
    },
    [IMPLANT_EMP_PALM] = {
        .name             = "EMP PALM COILS",
        .short_tag        = "EMP",
        .ability_desc     = "Palma EMP // Arco eletrico + sobrecarga neural",
        .base_dmg         = 36,
        .range            = 6.4f,
        .crit_mult        = 1.85f,
        .dismember_chance = 0.45f,
        .cooldown         = 0.46f,
        .is_ranged        = true,
        .accent           = COL_VIOLET
    },
    [IMPLANT_SANDEVISTAN] = {
        .name             = "SANDEVISTAN v3",
        .short_tag        = "SANDY",
        .ability_desc     = "Acelerador Neural // Golpes ultra-rapidos + laminas",
        .base_dmg         = 40,
        .range            = 3.1f,
        .crit_mult        = 2.10f,
        .dismember_chance = 0.78f,
        .cooldown         = 0.22f,
        .is_ranged        = false,
        .accent           = COL_GREEN
    },
    [IMPLANT_SUBDERMAL_ARMOR] = {
        .name             = "SUBDERMAL TITAN",
        .short_tag        = "TITAN",
        .ability_desc     = "Blindagem Subdermica // Carabina tatica + tanque",
        .base_dmg         = 44,
        .range            = 7.5f,
        .crit_mult        = 1.75f,
        .dismember_chance = 0.72f,
        .cooldown         = 0.50f,
        .is_ranged        = true,
        .accent           = COL_CRIMSON
    }
};

static const char *kLimbNames[LIMB_COUNT] = {
    "HEAD", "TORSO", "LEFT ARM", "RIGHT ARM", "LEGS"
};

const GuardImplantSpec *GuardGetImplantSpec(GuardImplant imp) {
    if (imp < 0 || imp >= IMPLANT_COUNT) imp = IMPLANT_MANTIS_BLADES;
    return &kImplantSpecs[imp];
}

static AssetId sprite_for_implant(GuardImplant imp) {
    switch (imp) {
        case IMPLANT_MANTIS_BLADES:   return ASSET_GUARD_MANTIS;
        case IMPLANT_SANDEVISTAN:     return ASSET_GUARD_MANTIS;
        case IMPLANT_CRIT_OPTICS:     return ASSET_GUARD_OPTICS;
        case IMPLANT_SHOCK_KNUCKLES:  return ASSET_GUARD_HEAVY;
        case IMPLANT_SUBDERMAL_ARMOR: return ASSET_GUARD_HEAVY;
        case IMPLANT_EMP_PALM:        return ASSET_GUARD_EMP;
        default:                      return ASSET_GUARD_MANTIS;
    }
}

static bool has_line_of_sight(const Facility *f, float x0, float y0, float x1, float y1) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float dist = sqrtf(dx * dx + dy * dy);
    int steps = (int)(dist * 6.0f);
    if (steps < 2) return true;
    for (int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        if (FacilityIsSolid(f, x0 + dx * t, y0 + dy * t)) return false;
    }
    return true;
}

static void guard_update(GameObject *self, EngineWorld *world, float dt) {
    GuardObj *g = (GuardObj *)self;
    Facility *f = (Facility *)world->user_ctx;

    if (g->hit_flash > 0.0f) {
        g->hit_flash -= dt * 4.5f;
        if (g->hit_flash < 0.0f) g->hit_flash = 0.0f;
    }
    if (g->attack_cd > 0.0f) g->attack_cd -= dt;

    if (g->state == GUARD_DEAD) return;
    if (g->state == GUARD_KNOCKED_OUT) {
        g->ko_stars_t += dt;
        return;
    }
    if (g->state == GUARD_HIJACKED) {
        return;
    }

    if (f && f->fps.active && f->fps.hijacked_guard_idx >= 0) {
        GuardObj *host = &f->guards[f->fps.hijacked_guard_idx];
        if (host != g && host->state == GUARD_HIJACKED) {
            float dx = host->base.x - g->base.x;
            float dy = host->base.y - g->base.y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (f->alert_level > 15 && dist < 8.5f && has_line_of_sight(f, g->base.x, g->base.y, host->base.x, host->base.y)) {
                g->state = GUARD_COMBAT;
                g->base.angle = atan2f(dy, dx);
                const GuardImplantSpec *sp = GuardGetImplantSpec(g->implant);
                float move_spd = g->limb_severed[LIMB_LEGS] ? 0.35f : (g->speed * 1.15f);
                if (dist > sp->range * 0.78f) {
                    float nx = g->base.x + (dx / dist) * move_spd * dt;
                    float ny = g->base.y + (dy / dist) * move_spd * dt;
                    if (!FacilityIsSolid(f, nx, g->base.y)) g->base.x = nx;
                    if (!FacilityIsSolid(f, g->base.x, ny)) g->base.y = ny;
                } else if (g->attack_cd <= 0.0f) {
                    int dmg = sp->base_dmg / 3;
                    if (g->limb_severed[LIMB_LEFT_ARM] && g->limb_severed[LIMB_RIGHT_ARM]) dmg = 4;
                    else if (g->limb_severed[LIMB_LEFT_ARM] || g->limb_severed[LIMB_RIGHT_ARM]) dmg = (dmg * 2) / 3;
                    host->hp -= dmg;
                    f->fps.damage_flash = 0.65f;
                    g->attack_cd = sp->cooldown * 2.4f;
                    FacilitySpawnBurst(f, host->base.x, host->base.y, 0.55f, COL_AMBER, 5);
                }
                return;
            }
        }
    }

    float tx = g->going_to_b ? g->patrol_bx : g->patrol_ax;
    float ty = g->going_to_b ? g->patrol_by : g->patrol_ay;
    float dx = tx - g->base.x;
    float dy = ty - g->base.y;
    float d = sqrtf(dx * dx + dy * dy);
    if (d < 0.18f) {
        g->going_to_b = !g->going_to_b;
    } else {
        float spd = g->limb_severed[LIMB_LEGS] ? 0.25f : g->speed;
        float vx = (dx / d) * spd * dt;
        float vy = (dy / d) * spd * dt;
        g->base.angle = atan2f(dy, dx);
        g->ko_stars_t += dt * 7.5f; /* Reuse timer as crisp FireRed walk-bob phase */
        if (!f || !FacilityIsSolid(f, g->base.x + vx, g->base.y)) g->base.x += vx;
        if (!f || !FacilityIsSolid(f, g->base.x, g->base.y + vy)) g->base.y += vy;
    }
}

/* Crisp Pokémon FireRed 3/4 Top-Down realistic pixel-art character draw */
static void guard_draw_2d(const GameObject *self, const EngineWorld *world, float ox, float oy, float scale) {
    (void)world;
    const GuardObj *g = (const GuardObj *)self;
    const GuardImplantSpec *sp = GuardGetImplantSpec(g->implant);
    int sx = (int)floorf(ox + self->x * scale);
    int sy = (int)floorf(oy + self->y * scale);

    /* Crisp pixel elliptical ground shadow (signature FireRed grounding!) */
    int sw_sh = (int)(scale * 0.44f);
    int sh_sh = (int)(scale * 0.18f);
    if (g->state == GUARD_DEAD) {
        DrawRectangle(sx - sw_sh - 3, sy - sh_sh, (sw_sh + 3) * 2, sh_sh * 2 + 2, (Color){128, 14, 26, 185});
    } else {
        DrawRectangle(sx - sw_sh, sy - sh_sh / 2, sw_sh * 2, sh_sh, (Color){0, 0, 0, 125});
        DrawRectangle(sx - sw_sh + 2, sy - sh_sh / 2 - 1, (sw_sh - 2) * 2, sh_sh + 2, (Color){0, 0, 0, 95});
    }

    /* FireRed 2-frame vertical walk bob */
    int bob = 0;
    if (g->state == GUARD_PATROL || g->state == GUARD_COMBAT || g->state == GUARD_HIJACKED) {
        bob = (sinf(g->ko_stars_t) > 0.2f) ? -1 : 0;
    }

    /* Standing 3/4 sprite slightly taller than 1 tile (classic FireRed character proportion!) */
    float spr_h = scale * 1.62f;
    float spr_w = spr_h * 0.75f;
    Rectangle dst = {
        floorf((float)sx - spr_w * 0.5f),
        floorf((float)sy - spr_h * 0.86f + (float)bob),
        floorf(spr_w),
        floorf(spr_h)
    };
    Color tint = (g->state == GUARD_DEAD) ? (Color){165, 92, 98, 240}
               : (g->state == GUARD_KNOCKED_OUT ? (Color){126, 180, 224, 238} : WHITE);
    GuardDrawModularSprite(g, dst, tint, false, LIMB_TORSO);

    /* Knocked-out orbiting blue pixel stun stars */
    if (g->state == GUARD_KNOCKED_OUT) {
        for (int k = 0; k < 3; k++) {
            float a = g->ko_stars_t * 3.8f + (float)k * 2.09f;
            int px = sx + (int)(cosf(a) * 8.0f);
            int py = (int)dst.y + (int)(dst.height * 0.58f) + (int)(sinf(a) * 3.0f);
            DrawRectangle(px, py, 2, 2, (k == 0) ? COL_CYAN : COL_AMBER);
        }
    }

    /* Compact pixel HP bar & implant status pip above head */
    if (g->state != GUARD_DEAD) {
        int bw = 20;
        int bx = sx - bw / 2;
        int by = (int)dst.y - 6;
        Color bar_c = (g->state == GUARD_HIJACKED) ? COL_GREEN
                    : (g->state == GUARD_KNOCKED_OUT ? COL_BLUE : sp->accent);
        DrawRectangle(bx - 1, by - 1, bw + 2, 4, (Color){4, 8, 14, 210});
        int fill = (bw * g->hp) / (g->max_hp > 0 ? g->max_hp : 1);
        DrawRectangle(bx, by, fill, 2, bar_c);
    }
}

static const ObjectVTable kGuardVTable = {
    .update    = guard_update,
    .draw_2d   = guard_draw_2d,
    .on_damage = NULL,
    .destroy   = NULL
};

void GuardObjInit(GuardObj *g, int idx, GuardImplant imp, int room_id,
                  float ax, float ay, float bx, float by) {
    char nm[32];
    snprintf(nm, sizeof(nm), "SEC-%02d", idx + 1);
    GameObjectInit(&g->base, OBJ_GUARD, nm, ax, ay, &kGuardVTable);

    g->guard_index  = idx;
    g->implant      = imp;
    g->sprite_asset = sprite_for_implant(imp);
    g->state        = GUARD_PATROL;
    g->room_id      = room_id;

    snprintf(g->callsign, sizeof(g->callsign), "UNIT-%02d", idx + 1);
    snprintf(g->role_title, sizeof(g->role_title), "%s", GuardGetImplantSpec(imp)->name);

    g->max_hp   = (imp == IMPLANT_SUBDERMAL_ARMOR) ? 155 : (imp == IMPLANT_SHOCK_KNUCKLES ? 125 : 100);
    g->hp       = g->max_hp;
    g->stamina  = 100;
    g->armor    = (imp == IMPLANT_SUBDERMAL_ARMOR) ? 14 : 4;

    g->limb_hp[LIMB_HEAD]      = 42;
    g->limb_hp[LIMB_TORSO]     = g->max_hp;
    g->limb_hp[LIMB_LEFT_ARM]  = 34;
    g->limb_hp[LIMB_RIGHT_ARM] = 34;
    g->limb_hp[LIMB_LEGS]      = 44;
    for (int i = 0; i < LIMB_COUNT; i++) g->limb_severed[i] = false;

    g->patrol_ax  = ax;
    g->patrol_ay  = ay;
    g->patrol_bx  = bx;
    g->patrol_by  = by;
    g->going_to_b = true;
    g->speed      = (imp == IMPLANT_SANDEVISTAN) ? 1.85f : 1.15f;
    g->attack_cd  = 0.0f;
    g->hit_flash  = 0.0f;
    g->ko_stars_t = (float)idx * 1.1f;
}

bool GuardApplyHit(GuardObj *target, EngineWorld *world, int dmg, BodyLimb zone,
                   bool non_lethal, float from_x, float from_y, char *out_log, int log_sz) {
    if (!target || target->state == GUARD_DEAD || target->state == GUARD_KNOCKED_OUT) return false;
    Facility *f = world ? (Facility *)world->user_ctx : NULL;

    target->hit_flash = 1.0f;
    float dx = target->base.x - from_x;
    float dy = target->base.y - from_y;
    float d = sqrtf(dx * dx + dy * dy);
    if (d < 0.001f) { dx = 1.0f; dy = 0.0f; }
    else { dx /= d; dy /= d; }

    if (non_lethal) {
        target->stamina -= dmg;
        if (f) FacilitySpawnBurst(f, target->base.x, target->base.y, 0.7f, COL_CYAN, 12);
        if (target->stamina <= 0) {
            target->stamina = 0;
            target->state = GUARD_KNOCKED_OUT;
            if (out_log) snprintf(out_log, (size_t)log_sz, "%s NOCAUTEADO! (+STEALTH)", target->callsign);
            return true;
        }
        target->state = GUARD_COMBAT;
        if (out_log) snprintf(out_log, (size_t)log_sz, "STUN HIT %s (%d STAMINA)", target->callsign, target->stamina);
        return false;
    }

    int eff = dmg - target->armor / 3;
    if (eff < 10) eff = 10;
    if (zone == LIMB_HEAD) eff = (int)((float)eff * 1.45f);

    target->hp -= eff;
    target->limb_hp[zone] -= eff;

    bool severed_now = false;
    if (zone != LIMB_TORSO && !target->limb_severed[zone] && target->limb_hp[zone] <= 0) {
        target->limb_severed[zone] = true;
        severed_now = true;
        if (f) {
            float lz = (zone == LIMB_HEAD) ? 0.85f : (zone == LIMB_LEGS ? 0.25f : 0.62f);
            FacilitySpawnLimb(f, target->sprite_asset, zone,
                              target->base.x, target->base.y, lz,
                              dx + ((zone == LIMB_LEFT_ARM) ? -0.55f : 0.55f), dy);
            FacilitySpawnBurst(f, target->base.x, target->base.y, lz, COL_CRIMSON, 20);
            FacilitySpawnBurst(f, target->base.x, target->base.y, lz, COL_AMBER, 10);
        }
        if (zone == LIMB_HEAD) target->hp = 0;
        else target->hp -= 24;
    } else if (f) {
        FacilitySpawnBurst(f, target->base.x, target->base.y, 0.55f, COL_CRIMSON, 10);
    }

    if (target->hp <= 0) {
        target->hp = 0;
        target->state = GUARD_DEAD;
        if (out_log) {
            if (severed_now) {
                snprintf(out_log, (size_t)log_sz, "DESMEMBRAMENTO! %s [%s] ELIMINADO!",
                         target->callsign, kLimbNames[zone]);
            } else {
                snprintf(out_log, (size_t)log_sz, "%s ELIMINADO (-%d HP)", target->callsign, eff);
            }
        }
        return severed_now;
    }

    target->state = GUARD_COMBAT;
    if (out_log) {
        if (severed_now) {
            snprintf(out_log, (size_t)log_sz, "MEMBRO DECEPADO: %s %s!", target->callsign, kLimbNames[zone]);
        } else {
            snprintf(out_log, (size_t)log_sz, "HIT %s [%s] -%d HP", target->callsign, kLimbNames[zone], eff);
        }
    }
    return severed_now;
}

void GuardDrawModularSprite(const GuardObj *g, Rectangle dst, Color tint, bool show_weakpoint, BodyLimb target_zone) {
    Texture2D tex = AssetsGet(g->sprite_asset);
    if (tex.id == 0) return;

    if (g->hit_flash > 0.1f) {
        tint = (Color){255, 165, 165, tint.a};
    }

    if (g->state == GUARD_DEAD || g->state == GUARD_KNOCKED_OUT) {
        float fh = dst.height * 0.40f;
        Rectangle flat = {dst.x, dst.y + dst.height - fh, dst.width, fh};
        for (int i = 0; i < LIMB_COUNT; i++) {
            if (g->limb_severed[i]) continue;
            Rectangle src = GuardLimbSrcRect((BodyLimb)i, tex.width, tex.height);
            Rectangle part = {
                floorf(flat.x + (src.x / (float)tex.width) * flat.width),
                floorf(flat.y + (src.y / (float)tex.height) * flat.height),
                ceilf((src.width / (float)tex.width) * flat.width),
                ceilf((src.height / (float)tex.height) * flat.height)
            };
            DrawTexturePro(tex, src, part, (Vector2){0, 0}, 0.0f, tint);
        }
        return;
    }

    for (int i = 0; i < LIMB_COUNT; i++) {
        Rectangle src = GuardLimbSrcRect((BodyLimb)i, tex.width, tex.height);
        Rectangle part = {
            floorf(dst.x + (src.x / (float)tex.width) * dst.width),
            floorf(dst.y + (src.y / (float)tex.height) * dst.height),
            ceilf((src.width / (float)tex.width) * dst.width),
            ceilf((src.height / (float)tex.height) * dst.height)
        };
        if (g->limb_severed[i]) {
            int cx = (int)(part.x + part.width * 0.5f);
            int cy = (int)(part.y + part.height * 0.25f);
            DrawRectangle(cx - 2, cy - 2, 4, 4, COL_BLOOD);
            DrawPixel(cx + 1, cy - 1, COL_AMBER);
            continue;
        }
        DrawTexturePro(tex, src, part, (Vector2){0, 0}, 0.0f, tint);

        if (show_weakpoint && (BodyLimb)i == target_zone) {
            DrawRectangleLinesEx(part, 1.0f, COL_AMBER);
        }
    }
}

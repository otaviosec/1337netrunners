#include "engine/debris.h"
#include "engine/facility.h"
#include "assets.h"
#include <math.h>
#include <stdio.h>

Rectangle GuardLimbSrcRect(BodyLimb limb, int tex_w, int tex_h) {
    float fw = (float)tex_w;
    float fh = (float)tex_h;
    switch (limb) {
        case LIMB_HEAD:
            return (Rectangle){fw * 0.28f, 0.0f,       fw * 0.44f, fh * 0.22f};
        case LIMB_TORSO:
            return (Rectangle){fw * 0.31f, fh * 0.22f, fw * 0.38f, fh * 0.36f};
        case LIMB_LEFT_ARM:
            return (Rectangle){0.0f,       fh * 0.21f, fw * 0.31f, fh * 0.46f};
        case LIMB_RIGHT_ARM:
            return (Rectangle){fw * 0.69f, fh * 0.21f, fw * 0.31f, fh * 0.46f};
        case LIMB_LEGS:
            return (Rectangle){fw * 0.20f, fh * 0.58f, fw * 0.60f, fh * 0.42f};
        default:
            return (Rectangle){0, 0, fw, fh};
    }
}

static void limb_update(GameObject *self, EngineWorld *world, float dt) {
    SeveredLimbObj *d = (SeveredLimbObj *)self;
    Facility *f = (Facility *)world->user_ctx;

    d->life += dt;
    if (d->grounded) return;

    float nx = self->x + d->vx * dt;
    float ny = self->y + d->vy * dt;
    if (f && !FacilityIsSolid(f, nx, self->y)) self->x = nx;
    else d->vx *= -0.45f;
    if (f && !FacilityIsSolid(f, self->x, ny)) self->y = ny;
    else d->vy *= -0.45f;

    d->vz -= 6.8f * dt;
    self->z += d->vz * dt;
    d->spin += d->spin_vel * dt;

    if (self->z <= 0.02f) {
        self->z = 0.02f;
        if (fabsf(d->vz) > 0.7f) {
            d->vz = -d->vz * 0.38f;
            d->vx *= 0.55f;
            d->vy *= 0.55f;
            d->spin_vel *= 0.5f;
            if (f) FacilitySpawnBurst(f, self->x, self->y, 0.05f, COL_BLOOD, 4);
        } else {
            d->vx = d->vy = d->vz = 0.0f;
            d->spin_vel = 0.0f;
            d->grounded = true;
        }
    }
}

static void limb_draw_2d(const GameObject *self, const EngineWorld *world, float ox, float oy, float scale) {
    (void)world;
    const SeveredLimbObj *d = (const SeveredLimbObj *)self;
    float sx = ox + self->x * scale;
    float sy = oy + self->y * scale;
    /* Blood/coolant pool underneath severed limb */
    DrawCircle((int)sx, (int)sy, scale * 0.24f, (Color){140, 18, 32, 175});
    Texture2D tex = AssetsGet(d->sprite_asset);
    if (tex.id != 0) {
        Rectangle src = GuardLimbSrcRect(d->limb, tex.width, tex.height);
        float sz = scale * 0.52f;
        Rectangle dst = {sx, sy, sz, sz * (src.height / src.width)};
        DrawTexturePro(tex, src, dst, (Vector2){dst.width * 0.5f, dst.height * 0.5f},
                       d->spin, (Color){220, 190, 195, 255});
    } else {
        DrawRectangle((int)sx - 2, (int)sy - 2, 5, 4, COL_CRIMSON);
    }
}

static const ObjectVTable kLimbVTable = {
    .update    = limb_update,
    .draw_2d   = limb_draw_2d,
    .on_damage = NULL,
    .destroy   = NULL
};

void SeveredLimbInit(SeveredLimbObj *d, AssetId asset, BodyLimb limb,
                     float x, float y, float z, float dir_x, float dir_y) {
    GameObjectInit(&d->base, OBJ_DEBRIS_LIMB, "severed_limb", x, y, &kLimbVTable);
    d->base.z       = z;
    d->base.radius  = 0.14f;
    d->sprite_asset = asset;
    d->limb         = limb;
    d->vx           = dir_x * 2.2f;
    d->vy           = dir_y * 2.2f;
    d->vz           = 1.85f;
    d->spin         = 0.0f;
    d->spin_vel     = 340.0f;
    d->life         = 0.0f;
    d->grounded     = false;
}

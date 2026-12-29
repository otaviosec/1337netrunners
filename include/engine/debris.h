#ifndef ENGINE_DEBRIS_H
#define ENGINE_DEBRIS_H

#include "engine/object.h"
#include "assets_data.h"

typedef enum {
    LIMB_HEAD = 0,
    LIMB_TORSO,
    LIMB_LEFT_ARM,
    LIMB_RIGHT_ARM,
    LIMB_LEGS,
    LIMB_COUNT
} BodyLimb;

/* Detached cybernetic/body limb object with 3D ballistic bounce physics */
typedef struct {
    GameObject base;
    AssetId    sprite_asset;
    BodyLimb   limb;
    float      vx, vy, vz;
    float      spin;
    float      spin_vel;
    float      life;
    bool       grounded;
} SeveredLimbObj;

/* Lightweight pixel spark / blood / coolant particle */
typedef struct {
    bool  active;
    float x, y, z;
    float vx, vy, vz;
    float life;
    float max_life;
    Color color;
    int   size;
} PixelParticle;

void SeveredLimbInit(SeveredLimbObj *d, AssetId asset, BodyLimb limb,
                     float x, float y, float z, float dir_x, float dir_y);

/* Return exact normalized sprite sub-rect for a specific anatomical limb of a 96x128 guard sprite */
Rectangle GuardLimbSrcRect(BodyLimb limb, int tex_w, int tex_h);

#endif /* ENGINE_DEBRIS_H */

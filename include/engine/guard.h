#ifndef ENGINE_GUARD_H
#define ENGINE_GUARD_H

#include "engine/object.h"
#include "engine/debris.h"
#include "assets_data.h"

typedef enum {
    IMPLANT_MANTIS_BLADES = 0, /* Garras Louva-a-Deus: brutal close slash + high dismemberment */
    IMPLANT_CRIT_OPTICS,       /* Olhos de Acerto Critico: ranged smart-gun + 2.5x critical weakspots */
    IMPLANT_SHOCK_KNUCKLES,    /* Soqueira Hidraulica: instant knockout / heavy stun impact */
    IMPLANT_EMP_PALM,          /* Palma EMP: arc stun burst + cyberware overload */
    IMPLANT_SANDEVISTAN,       /* Acelerador Neural: ultra-fast reflex strikes + crit blade */
    IMPLANT_SUBDERMAL_ARMOR,   /* Blindagem Subdermica: heavy juggernaut armor + shotgun burst */
    IMPLANT_COUNT
} GuardImplant;

typedef enum {
    GUARD_PATROL = 0,
    GUARD_ALERT,
    GUARD_COMBAT,
    GUARD_KNOCKED_OUT,  /* Non-lethal knockout (Nocauteado) */
    GUARD_DEAD,         /* Eliminated / Dismembered */
    GUARD_HIJACKED      /* Under direct player 1st-person neural control! */
} GuardState;

typedef struct {
    const char *name;
    const char *short_tag;
    const char *ability_desc;
    int         base_dmg;
    float       range;
    float       crit_mult;
    float       dismember_chance;
    float       cooldown;
    bool        is_ranged;
    Color       accent;
} GuardImplantSpec;

/* GuardObj inherits from GameObject (base MUST be first member) */
typedef struct {
    GameObject   base;
    int          guard_index;
    char         callsign[24];
    char         role_title[28];
    GuardImplant implant;
    AssetId      sprite_asset;
    GuardState   state;

    int          hp;
    int          max_hp;
    int          stamina;      /* Drops to 0 on knockout */
    int          armor;

    /* Per-limb health & dismemberment flags */
    int          limb_hp[LIMB_COUNT];
    bool         limb_severed[LIMB_COUNT];

    /* Patrol waypoints & AI timers */
    float        patrol_ax, patrol_ay;
    float        patrol_bx, patrol_by;
    bool         going_to_b;
    float        speed;
    float        attack_cd;
    float        hit_flash;
    float        ko_stars_t;
    int          room_id;
} GuardObj;

const GuardImplantSpec *GuardGetImplantSpec(GuardImplant imp);

void GuardObjInit(GuardObj *g, int idx, GuardImplant imp, int room_id,
                  float ax, float ay, float bx, float by);

/* Apply lethal attack (can dismember targeted limb) or non-lethal knockout */
bool GuardApplyHit(GuardObj *target, EngineWorld *world, int dmg, BodyLimb zone,
                   bool non_lethal, float from_x, float from_y, char *out_log, int log_sz);

/* Draw realistic pixel-art guard sprite with missing severed limbs omitted cleanly! */
void GuardDrawModularSprite(const GuardObj *g, Rectangle dst, Color tint, bool show_weakpoint, BodyLimb target_zone);

#endif /* ENGINE_GUARD_H */

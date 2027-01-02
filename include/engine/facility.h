#ifndef ENGINE_FACILITY_H
#define ENGINE_FACILITY_H

#include "config.h"
#include "engine/object.h"
#include "engine/guard.h"
#include "engine/debris.h"
#include "engine/tileset.h"

#define FAC_MAX_PROPS 36

typedef enum {
    TILE_VOID = 0,
    TILE_FLOOR,
    TILE_WALL_CONCRETE,
    TILE_WALL_GLASS,
    TILE_WALL_SERVER,
    TILE_DOOR,
    TILE_TERMINAL_CORE
} FacilityTile;

typedef struct {
    int   id;
    int   x, y, w, h;
    char  name[28];
    int   cam_x, cam_y;
    Color light_col;
    TileSpriteId floor_tile;
} FacilityRoom;

typedef struct {
    GameObject base;
    PropKind   kind;
    bool       solid;
    bool       hacked;
} PropObj;

typedef struct {
    GameObject base;
    int        cam_index;
    int        room_id;
    char       label[24];
    float      sweep_angle;
    bool       intel_scanned;
} FacilityCamObj;

typedef struct {
    bool         active;
    bool         first_person_mode; /* false = 3/4 Top-Down FireRed RPG (Default!), true = 1P Raycaster */
    int          hijacked_guard_idx;
    BodyLimb     target_limb;
    float        cam_x, cam_y;
    float        pitch_bob;
    float        weapon_anim;
    float        weapon_cd;
    float        knockout_anim;
    float        ability_timer;
    float        damage_flash;
    float        hit_marker_t;
    bool         last_hit_crit;
    bool         last_hit_dismember;
    float        fx_x, fx_y, fx_tx, fx_ty, fx_t;
    bool         fx_is_ko;
    int          kills;
    int          knockouts;
    int          dismembers;
    char         combat_feed[96];
    float        combat_feed_t;
} FPSHijackState;

typedef struct {
    uint32_t       seed;
    int            corp_index;
    char           corp_name[36];
    char           floor_label[32];
    int            alert_level;

    FacilityTile   grid[FAC_GRID_H][FAC_GRID_W];
    TileSpriteId   floor_map[FAC_GRID_H][FAC_GRID_W];
    FacilityRoom   rooms[FAC_MAX_ROOMS];
    int            room_count;

    EngineWorld    world;
    PropObj        props[FAC_MAX_PROPS];
    int            prop_count;
    GuardObj       guards[FAC_MAX_GUARDS];
    int            guard_count;
    FacilityCamObj cams[MAX_CAMERAS];
    int            cam_count;

    SeveredLimbObj debris[FAC_MAX_DEBRIS];
    int            debris_count;
    PixelParticle  particles[FAC_MAX_PARTICLES];

    FPSHijackState fps;
} Facility;

void FacilityGenerate(Facility *f, uint32_t seed, int corp_index);
void FacilityUpdate(Facility *f, float dt);

void FacilitySpawnBurst(Facility *f, float x, float y, float z, Color c, int count);
void FacilitySpawnLimb(Facility *f, AssetId asset, BodyLimb limb,
                       float x, float y, float z, float dir_x, float dir_y);

bool FacilityIsSolid(const Facility *f, float wx, float wy);

/* FireRed-style 3/4 Top-Down realistic pixel-art renderer (shared by CCTV and Top-Down Hijack!) */
void FacilityDrawTopDown(const Facility *f, Rectangle viewport, float cam_wx, float cam_wy,
                         float tile_scale, int filter_mode, float time_sec,
                         int highlight_guard_idx, bool show_aim_hud);

/* Watchdog CCTV room view */
void FacilityDrawCameraView(const Facility *f, int cam_idx, Rectangle feed, int filter_mode,
                            float time_sec, int selected_guard_idx);

/* Guard Hijack controller (Top-Down FireRed RPG default + V toggle to 1P) */
bool FacilityStartHijack(Facility *f, int guard_idx);
void FacilityStopHijack(Facility *f);
void FacilityUpdateFPS(Facility *f, float dt, bool sfx_enabled, int *out_credits_delta, int *out_heat_delta);
void FacilityDrawFPS(const Facility *f, float time_sec);

#endif /* ENGINE_FACILITY_H */

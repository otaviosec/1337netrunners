#ifndef ENGINE_OBJECT_H
#define ENGINE_OBJECT_H

#include <stdbool.h>
#include <stdint.h>
#include "config.h"

typedef struct GameObject GameObject;
typedef struct EngineWorld EngineWorld;

typedef enum {
    OBJ_GENERIC = 0,
    OBJ_GUARD,
    OBJ_CAMERA,
    OBJ_DEBRIS_LIMB,
    OBJ_PROP,
    OBJ_WINDOW
} ObjectType;

/* Virtual method table for polymorphic C11 GameObjects */
typedef struct {
    void (*update)(GameObject *self, EngineWorld *world, float dt);
    void (*draw_2d)(const GameObject *self, const EngineWorld *world, float ox, float oy, float scale);
    void (*on_damage)(GameObject *self, EngineWorld *world, int dmg, int limb_zone, bool non_lethal);
    void (*destroy)(GameObject *self);
} ObjectVTable;

/* Base GameObject inherited via first-member struct composition */
struct GameObject {
    uint32_t            id;
    ObjectType          type;
    char                name[32];
    bool                active;
    bool                visible;
    float               x;
    float               y;
    float               z;
    float               angle;
    float               radius;
    const ObjectVTable *vtable;
};

struct EngineWorld {
    GameObject *objects[ENGINE_MAX_OBJECTS];
    int         count;
    uint32_t    next_id;
    void       *user_ctx; /* Back-pointer to Facility / GameState */
};

void        EngineWorldInit(EngineWorld *w, void *user_ctx);
void        EngineWorldClear(EngineWorld *w);
bool        EngineWorldAdd(EngineWorld *w, GameObject *obj);
void        EngineWorldUpdate(EngineWorld *w, float dt);
void        EngineWorldDraw2D(const EngineWorld *w, float ox, float oy, float scale);
GameObject *EngineWorldFindById(const EngineWorld *w, uint32_t id);

void        GameObjectInit(GameObject *obj, ObjectType type, const char *name,
                           float x, float y, const ObjectVTable *vt);

#endif /* ENGINE_OBJECT_H */

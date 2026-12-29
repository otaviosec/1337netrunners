#include "engine/object.h"
#include <stdio.h>
#include <string.h>

void EngineWorldInit(EngineWorld *w, void *user_ctx) {
    memset(w, 0, sizeof(*w));
    w->next_id  = 1;
    w->user_ctx = user_ctx;
}

void EngineWorldClear(EngineWorld *w) {
    for (int i = 0; i < w->count; i++) {
        GameObject *o = w->objects[i];
        if (o && o->vtable && o->vtable->destroy) {
            o->vtable->destroy(o);
        }
    }
    w->count = 0;
}

bool EngineWorldAdd(EngineWorld *w, GameObject *obj) {
    if (!w || !obj || w->count >= ENGINE_MAX_OBJECTS) return false;
    obj->id = w->next_id++;
    w->objects[w->count++] = obj;
    return true;
}

void EngineWorldUpdate(EngineWorld *w, float dt) {
    if (!w) return;
    for (int i = 0; i < w->count; i++) {
        GameObject *o = w->objects[i];
        if (o && o->active && o->vtable && o->vtable->update) {
            o->vtable->update(o, w, dt);
        }
    }
}

void EngineWorldDraw2D(const EngineWorld *w, float ox, float oy, float scale) {
    if (!w) return;
    for (int i = 0; i < w->count; i++) {
        const GameObject *o = w->objects[i];
        if (o && o->active && o->visible && o->vtable && o->vtable->draw_2d) {
            o->vtable->draw_2d(o, w, ox, oy, scale);
        }
    }
}

GameObject *EngineWorldFindById(const EngineWorld *w, uint32_t id) {
    if (!w) return NULL;
    for (int i = 0; i < w->count; i++) {
        if (w->objects[i] && w->objects[i]->id == id) return w->objects[i];
    }
    return NULL;
}

void GameObjectInit(GameObject *obj, ObjectType type, const char *name,
                    float x, float y, const ObjectVTable *vt) {
    memset(obj, 0, sizeof(*obj));
    obj->type    = type;
    obj->active  = true;
    obj->visible = true;
    obj->x       = x;
    obj->y       = y;
    obj->z       = 0.0f;
    obj->radius  = 0.30f;
    obj->vtable  = vt;
    if (name) snprintf(obj->name, sizeof(obj->name), "%s", name);
}

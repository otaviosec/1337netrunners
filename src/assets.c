#include "assets.h"
#include "data.h"
#include "engine/tileset.h"
#include <stddef.h>

static Texture2D s_textures[ASSET_COUNT];
static bool      s_loaded = false;

void AssetsLoad(void) {
    if (s_loaded) return;

    SetTextureFilter(GetFontDefault().texture, TEXTURE_FILTER_POINT);
    TilesetLoad();

    for (int i = 0; i < ASSET_COUNT; i++) {
        const EmbeddedAsset *ea = AssetDataGet((AssetId)i);
        if (!ea || !ea->data || ea->size == 0) continue;

        Image img = LoadImageFromMemory(".png", ea->data, (int)ea->size);
        if (img.data != NULL) {
            s_textures[i] = LoadTextureFromImage(img);
            SetTextureFilter(s_textures[i], TEXTURE_FILTER_POINT);
            SetTextureWrap(s_textures[i], TEXTURE_WRAP_CLAMP);
            UnloadImage(img);
        }
    }
    s_loaded = true;
}

void AssetsUnload(void) {
    if (!s_loaded) return;
    TilesetUnload();
    for (int i = 0; i < ASSET_COUNT; i++) {
        if (s_textures[i].id != 0) {
            UnloadTexture(s_textures[i]);
            s_textures[i].id = 0;
        }
    }
    s_loaded = false;
}

Texture2D AssetsGet(AssetId id) {
    if (id < 0 || id >= ASSET_COUNT) return (Texture2D){0};
    return s_textures[id];
}

Texture2D AssetsGetPortrait(Origin origin) {
    switch (origin) {
        case ORIGIN_CORP:     return s_textures[ASSET_PORTRAIT_CORP];
        case ORIGIN_ACADEMIC: return s_textures[ASSET_PORTRAIT_ACADEMIC];
        case ORIGIN_CRIMINAL: return s_textures[ASSET_PORTRAIT_CRIMINAL];
        case ORIGIN_POLICE:   return s_textures[ASSET_PORTRAIT_POLICE];
        default:              return s_textures[ASSET_PORTRAIT_CORP];
    }
}

Texture2D AssetsGetWallpaper(int idx) {
    const WallpaperInfo *w = DataGetWallpaper(idx);
    return AssetsGet(w->asset_id);
}

Texture2D AssetsGetGuardSprite(GuardImplant imp) {
    switch (imp) {
        case IMPLANT_MANTIS_BLADES:
        case IMPLANT_SANDEVISTAN:     return s_textures[ASSET_GUARD_MANTIS];
        case IMPLANT_CRIT_OPTICS:     return s_textures[ASSET_GUARD_OPTICS];
        case IMPLANT_SHOCK_KNUCKLES:
        case IMPLANT_SUBDERMAL_ARMOR: return s_textures[ASSET_GUARD_HEAVY];
        case IMPLANT_EMP_PALM:        return s_textures[ASSET_GUARD_EMP];
        default:                      return s_textures[ASSET_GUARD_MANTIS];
    }
}

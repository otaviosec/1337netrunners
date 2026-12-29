#ifndef ASSETS_H
#define ASSETS_H

#include "raylib.h"
#include "assets_data.h"
#include "types.h"

void      AssetsLoad(void);
void      AssetsUnload(void);
Texture2D AssetsGet(AssetId id);
Texture2D AssetsGetPortrait(Origin origin);
Texture2D AssetsGetWallpaper(int idx);
Texture2D AssetsGetGuardSprite(GuardImplant imp);

#endif /* ASSETS_H */

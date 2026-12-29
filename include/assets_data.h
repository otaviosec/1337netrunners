#ifndef ASSETS_DATA_H
#define ASSETS_DATA_H

#include <stddef.h>

typedef enum {
    ASSET_BG_TITLE,
    ASSET_BG_DESKTOP,
    ASSET_BG_CITYMAP,
    ASSET_CAM_ALLEY,
    ASSET_CAM_PLAZA,
    ASSET_CAM_DOCKS,
    ASSET_CAM_PRECINCT,
    ASSET_PORTRAIT_CORP,
    ASSET_PORTRAIT_ACADEMIC,
    ASSET_PORTRAIT_CRIMINAL,
    ASSET_PORTRAIT_POLICE,
    ASSET_GUARD_MANTIS,
    ASSET_GUARD_OPTICS,
    ASSET_GUARD_HEAVY,
    ASSET_GUARD_EMP,
    ASSET_COUNT
} AssetId;

typedef struct {
    const unsigned char *data;
    size_t size;
    const char *name;
} EmbeddedAsset;

const EmbeddedAsset *AssetDataGet(AssetId id);

#endif /* ASSETS_DATA_H */

#ifndef DATA_H
#define DATA_H

#include "config.h"
#include "types.h"

typedef struct {
    const char *name;
    const char *faction;
    const char *tagline;
    const char *bio;
    int         start_credits;
    int         start_cred;
    int         base_ram;
    int         base_ice;
    int         base_stealth;
} OriginInfo;

typedef struct {
    const char *name;
    const char *spec;
    int         bonus_ram;
    int         bonus_ice;
    int         bonus_stealth;
    int         bonus_credits;
} GearInfo;

typedef struct {
    AppId       id;
    const char *name;
    const char *short_name;
    const char *subtitle;
} AppInfo;

typedef struct {
    const char *name;
    const char *desc;
    AssetId     asset_id;
} WallpaperInfo;

typedef struct {
    const char *code;
    const char *name;
    const char *district;
    const char *owner;
    const char *ip;
    int         security;
    int         reward;
    int         cred_gain;
    int         heat_gain;
    int         map_x;
    int         map_y;
    int         links[2];
} NodeInfo;

typedef struct {
    const char *title;
    const char *fixer;
    const char *faction;
    const char *brief;
    const char *objective;
    int         target_node;
    int         target_corp;
    int         reward;
    int         cred_reward;
    int         faction_idx;
} MissionInfo;

typedef struct {
    const char *name;
    const char *category;
    const char *desc;
    int         price;
    int         bonus_ram;
    int         bonus_ice;
    int         bonus_stealth;
    int         heat_clear;
} ShopItemInfo;

typedef struct {
    const char *source;
    const char *headline;
    const char *body;
    const char *tag;
} NewsItem;

const OriginInfo    *DataGetOrigin(Origin o);
const GearInfo      *DataGetPC(Origin o, int idx);
const GearInfo      *DataGetCyber(Origin o, int idx);
const GearInfo      *DataGetImplant(Origin o, int idx);
const AppInfo       *DataGetApp(int idx);
const WallpaperInfo *DataGetWallpaper(int idx);
const NodeInfo      *DataGetNode(int idx);
const MissionInfo   *DataGetMission(int idx);
const ShopItemInfo  *DataGetShopItem(int idx);
const NewsItem      *DataGetNews(int idx);

#endif /* DATA_H */

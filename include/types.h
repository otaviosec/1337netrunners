#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>
#include "config.h"
#include "engine/facility.h"

typedef enum {
    SCREEN_TITLE = 0,
    SCREEN_OPTIONS,
    SCREEN_NETWORK,
    SCREEN_BACKGROUND,
    SCREEN_LOADOUT,
    SCREEN_DESKTOP,
    SCREEN_FPS_HIJACK   /* First-person neural body-hijack inside procedural corporate building */
} Screen;

typedef enum {
    OS_HACKOS = 0,      /* Parallel of Kali Linux */
    OS_DOORS,           /* Parallel of Windows */
    OS_FUJI,            /* Parallel of macOS */
    OS_COUNT
} OsProfile;

typedef enum {
    ORIGIN_CORP = 0,
    ORIGIN_ACADEMIC,
    ORIGIN_CRIMINAL,
    ORIGIN_POLICE,
    ORIGIN_COUNT
} Origin;

typedef enum {
    APP_NONE = -1,
    APP_MESSAGES = 0,
    APP_BROWSER,
    APP_DARKNET,
    APP_TERMINAL,
    APP_CAMERAS,
    APP_CITYMAP,
    APP_SETTINGS,       /* PC Personalization: Wallpaper + OS (HackOS/Doors/Fujin) + Cloud Save */
    APP_SOCIAL
} AppId;

typedef enum {
    CAM_FILTER_STD = 0,
    CAM_FILTER_NIGHTVIS,
    CAM_FILTER_THERMAL,
    CAM_FILTER_DECRYPT,
    CAM_FILTER_COUNT
} CamFilter;

typedef enum {
    CURSOR_POINTER = 0,
    CURSOR_HAND,
    CURSOR_TEXT,
    CURSOR_RETICLE,
    CURSOR_CROSSHAIR
} CursorStyle;

typedef enum {
    MISSION_AVAILABLE = 0,
    MISSION_ACTIVE,
    MISSION_COMPLETED
} MissionState;

typedef struct {
    OsProfile os_profile;
    int       wallpaper_idx;  /* 0..MAX_WALLPAPERS-1 */
    bool      crt_scanlines;
    bool      rain_fx;
    bool      sfx_enabled;
    int       difficulty;     /* 0 = Runner, 1 = Ghost, 2 = Black-ICE */
} Settings;

typedef struct {
    int  credits;        /* Eurodollars (ED) */
    int  cred;           /* Street Cred */
    int  ram;            /* Cyberdeck RAM */
    int  ice_break;      /* ICE-breaker power */
    int  stealth;        /* Trace stealth */
    int  heat;           /* 0..100 trace heat */
    int  faction_rep[4];
    bool owned_items[MAX_SHOP_ITEMS];
    int  hacks_done;
    int  intel_tagged;
    int  guards_killed;
    int  guards_knocked_out;
    int  limbs_severed;
} PlayerStats;

typedef struct {
    bool  active;
    bool  won;
    bool  failed;
    int   target_node;
    int   grid[MAX_BREACH_GRID][MAX_BREACH_GRID];
    bool  used[MAX_BREACH_GRID][MAX_BREACH_GRID];
    int   seq[MAX_BREACH_SEQ];
    int   seq_len;
    int   buffer[MAX_BREACH_BUFFER];
    int   buffer_len;
    int   buffer_cap;
    bool  select_row;
    int   active_index;
    int   cursor_r;
    int   cursor_c;
    float trace_timer;
    float trace_max;
    char  result_msg[96];
} BreachState;

typedef struct {
    char lines[MAX_TERM_LINES][96];
    int  line_count;
    char input[MAX_TERM_INPUT];
    int  input_len;
    int  selected_node;
} TerminalState;

typedef struct {
    int       active_cam;
    int       selected_guard;
    CamFilter filter;
    float     scan_progress;
    float     static_burst;
} CameraState;

typedef struct {
    int  active_tab;     /* 0=Home/Search, 1=NightWire, 2=Corp Intel, 3=Wallpapers, 4=Cloud */
    int  scroll;
    char url[64];
} BrowserState;

typedef struct {
    Screen        screen;
    Screen        prev_screen;
    Origin        origin;
    int           cursor;
    int           pc_choice;
    int           cyber_choice;
    int           implant_choice;
    bool          has_session;
    bool          quit_requested;

    Settings      settings;
    PlayerStats   stats;

    AppId         open_app;
    int           desktop_cursor;
    int           app_cursor;
    int           sub_cursor;

    MissionState  mission_states[MAX_MISSIONS];
    bool          node_breached[MAX_NODES];
    int           selected_node;

    /* Real-time procedural corporate facility + object-oriented world */
    Facility      facility;

    TerminalState term;
    BreachState   breach;
    CameraState   cam;
    BrowserState  browser;

    CursorStyle   cursor_style;

    /* Google Cloud / Firebase Auth display state bridged from browser JS */
    bool          cloud_signed_in;
    char          cloud_user[48];
    char          cloud_status[64];

    float         time_sec;
    float         screen_fade;
    float         toast_timer;
    char          toast[128];
    char          status[128];
    char          city_name[32];
} GameState;

#endif /* TYPES_H */

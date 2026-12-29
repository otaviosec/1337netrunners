#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>
#include "config.h"

typedef enum {
    SCREEN_TITLE = 0,
    SCREEN_OPTIONS,
    SCREEN_NETWORK,
    SCREEN_BACKGROUND,
    SCREEN_LOADOUT,
    SCREEN_DESKTOP
} Screen;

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
    MISSION_AVAILABLE = 0,
    MISSION_ACTIVE,
    MISSION_COMPLETED
} MissionState;

typedef struct {
    bool os_windows;     /* false = NightLinux 6.8, true = NightOS 11 */
    bool crt_scanlines;
    bool rain_fx;
    bool sfx_enabled;
    int  difficulty;     /* 0 = Runner, 1 = Ghost, 2 = Black-ICE */
} Settings;

typedef struct {
    int  credits;        /* Eurodollars (€$) */
    int  cred;           /* Street Cred / Reputation */
    int  ram;            /* Cyberdeck RAM capacity */
    int  ice_break;      /* ICE-breaker power */
    int  stealth;        /* Trace resistance */
    int  heat;           /* 0..100 trace heat */
    int  faction_rep[4]; /* Corp, Academic, Underworld, Corp-Sec (-100..100) */
    bool owned_items[MAX_SHOP_ITEMS];
    int  hacks_done;
    int  intel_tagged;
} PlayerStats;

typedef struct {
    bool active;
    bool won;
    bool failed;
    int  target_node;
    int  grid[MAX_BREACH_GRID][MAX_BREACH_GRID];
    bool used[MAX_BREACH_GRID][MAX_BREACH_GRID];
    int  seq[MAX_BREACH_SEQ];
    int  seq_len;
    int  buffer[MAX_BREACH_BUFFER];
    int  buffer_len;
    int  buffer_cap;
    bool select_row;     /* true = pick along current row, false = pick along col */
    int  active_index;   /* active row or col index */
    int  cursor_r;
    int  cursor_c;
    float trace_timer;
    float trace_max;
    char result_msg[96];
} BreachState;

typedef struct {
    char lines[MAX_TERM_LINES][96];
    int  line_count;
    char input[MAX_TERM_INPUT];
    int  input_len;
    int  selected_node;
    int  quick_cmd_cursor;
} TerminalState;

typedef struct {
    int       active_cam;
    CamFilter filter;
    float     pan_x;
    float     zoom;
    float     scan_progress;
    bool      scanned[MAX_CAMERAS];
    float     static_burst;
} CameraState;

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

    TerminalState term;
    BreachState   breach;
    CameraState   cam;

    float         time_sec;
    float         screen_fade;
    float         toast_timer;
    char          toast[128];
    char          status[128];
    char          city_name[32];
} GameState;

#endif /* TYPES_H */

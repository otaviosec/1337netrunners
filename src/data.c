#include "data.h"

static const OriginInfo kOrigins[ORIGIN_COUNT] = {
    [ORIGIN_CORP] = {
        .name          = "CORPORATE HEIR",
        .faction       = "KURODA CONGLOMERATE",
        .tagline       = "Money, clearance and inherited enemies.",
        .bio           = "Raised in the upper spires with executive subnet keys. High capital, lethal rivals.",
        .start_credits = 1800, .start_cred = 15, .base_ram = 12, .base_ice = 11, .base_stealth = 9
    },
    [ORIGIN_ACADEMIC] = {
        .name          = "ACADEMIC",
        .faction       = "NEO-U ARCHIVE",
        .tagline       = "Research credentials and neural theory.",
        .bio           = "Former cryptology fellow digging into black-budget AI vaults. High RAM & precision.",
        .start_credits = 950, .start_cred = 10, .base_ram = 15, .base_ice = 13, .base_stealth = 11
    },
    [ORIGIN_CRIMINAL] = {
        .name          = "CRIMINAL",
        .faction       = "UNDERWORLD SYNDICATE",
        .tagline       = "Street debts, ghost relays and raw grit.",
        .bio           = "Learned to crack corp ICE on salvaged hardware in rain-soaked back alleys.",
        .start_credits = 600, .start_cred = 25, .base_ram = 10, .base_ice = 14, .base_stealth = 15
    },
    [ORIGIN_POLICE] = {
        .name          = "PRIVATE-CORP POLICE",
        .faction       = "AEGIS CORP-SEC",
        .tagline       = "Tactical training and precinct overrides.",
        .bio           = "Ex-cybercrime responder with backdoor keys to city CCTV and guard neural links.",
        .start_credits = 1200, .start_cred = 20, .base_ram = 12, .base_ice = 13, .base_stealth = 12
    }
};

static const GearInfo kPCs[ORIGIN_COUNT][MAX_GEAR_CHOICES] = {
    [ORIGIN_CORP] = {
        {"AURELIA X9",   "Exec neural workstation // +4 RAM +2 ICE", 4, 2, 0, 0},
        {"VAULTBOOK",    "Encrypted titanium deck // +2 RAM +4 STL", 2, 0, 4, 0},
        {"HOME NODE",    "Dedicated rack cluster  // +3 RAM +3 ICE", 3, 3, 0, 0}
    },
    [ORIGIN_ACADEMIC] = {
        {"LAB STATION",  "Quantum sim rig         // +5 RAM +2 ICE", 5, 2, 0, 0},
        {"FIELD LAPTOP", "Shielded rugged deck    // +2 RAM +4 STL", 2, 1, 4, 0},
        {"CAMPUS TERM",  "High-bandwidth relay    // +3 RAM +3 ICE", 3, 3, 1, 0}
    },
    [ORIGIN_CRIMINAL] = {
        {"SCRAPBOX",     "Overclocked alley rig   // +5 ICE +1 RAM", 1, 5, 1, 0},
        {"GHOSTBOOK",    "Zero-telemetry laptop   // +5 STL +2 RAM", 2, 1, 5, 0},
        {"BURNER RIG",   "Disposable proxy array  // +3 ICE +3 STL", 1, 3, 3, 250}
    },
    [ORIGIN_POLICE] = {
        {"MILITEC ISSUE","Tactical breach console // +4 ICE +2 RAM", 2, 4, 1, 0},
        {"TACTICAL PAD", "Field surveillance deck // +3 STL +3 RAM", 3, 1, 3, 0},
        {"FORENSIC RIG", "Packet decryptor unit   // +3 RAM +3 ICE", 3, 3, 1, 0}
    }
};

static const GearInfo kCybers[ORIGIN_COUNT][MAX_GEAR_CHOICES] = {
    [ORIGIN_CORP] = {
        {"LUX SIM",      "Private penthouse grid  // +3 STL +300 ED", 1, 1, 3, 300},
        {"EXEC GRID",    "Low-latency fiber ring  // +3 RAM +2 ICE",  3, 2, 0, 0},
        {"GILDED ROOM",  "Proxy mirror sanctuary  // +4 STL +1 RAM",  1, 1, 4, 0}
    },
    [ORIGIN_ACADEMIC] = {
        {"THESIS LAB",   "Sandboxed neural sim    // +4 RAM +1 ICE",  4, 1, 1, 0},
        {"ARCHIVE SEA",  "Indexed deep data lake  // +2 RAM +3 ICE",  2, 3, 1, 0},
        {"OPEN SANDBOX", "Zero-log test harness   // +4 STL +2 RAM",  2, 0, 4, 0}
    },
    [ORIGIN_CRIMINAL] = {
        {"BACK ALLEY",   "Onion-routed dark mesh  // +4 STL +2 ICE",  0, 2, 4, 0},
        {"GHOST MARKET", "Black-market hub        // +2 ICE +350 ED", 1, 2, 1, 350},
        {"DEEP TUNNEL",  "Subway fiber tap        // +3 ICE +3 STL",  1, 3, 3, 0}
    },
    [ORIGIN_POLICE] = {
        {"MILITEC GRID", "Hardened corp-sec mesh  // +3 ICE +2 STL",  1, 3, 2, 0},
        {"BLUE WATCH",   "City surveillance loop  // +3 RAM +2 STL",  3, 1, 2, 0},
        {"EVIDENCE VAULT","Cold storage backdoor  // +2 RAM +3 ICE",  2, 3, 1, 0}
    }
};

static const GearInfo kImplants[ORIGIN_COUNT][MAX_GEAR_CHOICES] = {
    [ORIGIN_CORP] = {
        {"OPTIC HUD",    "AR telemetry overlay    // +2 ICE +2 STL",  1, 2, 2, 0},
        {"MEMORY ASSIST","Expanded buffer cache   // +4 RAM",         4, 0, 1, 0},
        {"NEURAL LINK",  "Direct jack latency cut // +3 ICE +2 RAM",  2, 3, 0, 0}
    },
    [ORIGIN_ACADEMIC] = {
        {"FOCUS LENS",   "Pattern daemon scanner  // +3 ICE +2 STL",  0, 3, 2, 0},
        {"COG BUFFER",   "Parallel thread cortex  // +5 RAM",         5, 0, 0, 0},
        {"NEURAL LINK",  "Direct jack latency cut // +2 RAM +3 ICE",  2, 3, 0, 0}
    },
    [ORIGIN_CRIMINAL] = {
        {"REFLEX PATCH", "Fast breach reaction    // +4 ICE +1 STL",  0, 4, 1, 0},
        {"GHOST ID",     "Spoofed biometric hash  // +5 STL",         0, 0, 5, 0},
        {"OPTIC HUD",    "AR telemetry overlay    // +2 RAM +2 ICE",  2, 2, 1, 0}
    },
    [ORIGIN_POLICE] = {
        {"TACTICAL EYE", "Threat & ICE highlight  // +3 ICE +2 STL",  0, 3, 2, 0},
        {"BIOMETRIC KEY","Precinct bypass chip    // +4 STL +1 RAM",  1, 0, 4, 0},
        {"REFLEX PATCH", "Fast breach reaction    // +3 ICE +2 RAM",  2, 3, 0, 0}
    }
};

static const AppInfo kApps[MAX_APPS] = {
    {APP_MESSAGES, "MESSAGES", "MSGS",  "Contracts, fixers & encrypted jobs"},
    {APP_BROWSER,  "NETFLOW",  "WEB",   "Full browser: news, corp wiki & wallpapers"},
    {APP_DARKNET,  "ONION-X",  "DARK",  "Black market decks, ICEbreakers & spoofers"},
    {APP_TERMINAL, "TERMINAL", "TERM",  "OS shell & Breach Protocol matrix"},
    {APP_CAMERAS,  "WATCHDOG", "CAMS",  "Procedural Corp CCTV & Neural Guard Hijack"},
    {APP_CITYMAP,  "CITY GRID","MAP",   "Night City districts & hackable nodes"},
    {APP_SETTINGS, "SYSTEM",   "CONF",  "Wallpaper, OS (HackOS/Doors/Fujin) & Cloud"},
    {APP_SOCIAL,   "TRACE/ID", "REP",   "Runner dossier, factions & combat stats"}
};

static const WallpaperInfo kWallpapers[MAX_WALLPAPERS] = {
    {"RAINY WINDOW",   "High-rise apartment window overlooking Night City", ASSET_BG_DESKTOP},
    {"SKYLINE ROOF",   "Brutalist megatowers & wet concrete reflections",   ASSET_BG_TITLE},
    {"SATELLITE GRID", "Nocturnal tactical map of Night City bay",          ASSET_BG_CITYMAP},
    {"NEON ALLEY",     "Midnight Kowloon noodle row & steam vents",         ASSET_CAM_ALLEY},
    {"CORP PLAZA",     "Kuroda Tower rain-slicked marble concourse",        ASSET_CAM_PLAZA},
    {"RUST DOCKS",     "East Bay shipping containers & gantry cranes",      ASSET_CAM_DOCKS},
    {"AEGIS CHECKPT",  "Armored corp-sec checkpoint & biometric gate",      ASSET_CAM_PRECINCT}
};

static const NodeInfo kNodes[MAX_NODES] = {
    {"LOTUS-04", "Black Lotus Relay",    "Neon Alley",        "Syndicate Mesh",  "10.44.8.19",    1, 450,  10, 8,  130, 252, {1, 3}},
    {"NEOU-ARC", "Neo-U Archive Node",   "Midtown Campus",    "Neo-University",  "172.16.90.4",   2, 700,  15, 12, 168, 112, {0, 3}},
    {"DOCK-P07", "Rust Docks Manifest",  "East Harbor",       "Pacific Freight", "192.168.77.21", 2, 850,  18, 14, 528, 186, {3, 4}},
    {"KRD-CORE", "Kuroda Tower Subnet",  "Corporate Citadel", "Kuroda Corp",     "10.0.1.254",    3, 1300, 28, 22, 242, 182, {1, 5}},
    {"AEGIS-09", "Precinct 09 Firewall", "North Bridge",      "Aegis Corp-Sec",  "10.99.0.11",    4, 1750, 35, 26, 364, 106, {2, 5}},
    {"GHOST-BB", "Ghost Backbone Vault", "Deep Bay Fiber",    "Unknown AI",      "0.0.13.37",     5, 2800, 60, 32, 394, 282, {3, 4}}
};

static const MissionInfo kMissions[MAX_MISSIONS] = {
    {
        "DEAD DROP IN SECTOR 04", "VEX // STREET BROKER", "UNDERWORLD",
        "Check Watchdog CCTV of the Black Lotus hub, hijack a Mantis guard or breach LOTUS-04.",
        "Breach LOTUS-04 or hijack guards via Watchdog", 0, 0, 500, 15, 2
    },
    {
        "STOLEN THESIS WEIGHTS", "DR. LIN // NEO-U FELLOW", "ACADEMIC",
        "Corporate auditors locked neural weights inside Neo-U Archive. Extract a clean mirror.",
        "Breach NEOU-ARC via City Grid or Terminal", 1, 1, 750, 20, 1
    },
    {
        "GHOST CARGO AT PIER 07", "KAIRO // HARBOR FIXER", "UNDERWORLD",
        "Unmarked mil-spec decks arrived at Rust Docks. Infiltrate the depot CCTV & scrub manifest.",
        "Breach DOCK-P07 or knock out depot guards", 2, 2, 950, 25, 2
    },
    {
        "KURODA LEDGER LEAK", "MIRA // EXEC WHISTLEBLOWER", "CORPORATE",
        "Kuroda Floor 44 hides offshore ledgers. Hijack a Crit-Optics guard or crack KRD-CORE.",
        "Breach KRD-CORE inside Kuroda Tower", 3, 3, 1500, 35, 0
    },
    {
        "BLIND THE WATCHTOWER", "SGT. VANCE // EX-AEGIS", "CORP-SEC",
        "Aegis Precinct 09 is running illegal facial sweeps. Hijack a patrol unit & breach AEGIS-09.",
        "Breach AEGIS-09 Firewall", 4, 4, 1900, 40, 3
    },
    {
        "THE GHOST IN THE WIRES", "0x00 // UNKNOWN SIGNAL", "DEEP NET",
        "Something woke up beneath Night City's bay cables. Breach the Ghost Backbone Vault.",
        "Upgrade Deck & Breach GHOST-BB", 5, 5, 3200, 75, 1
    }
};

static const ShopItemInfo kShop[MAX_SHOP_ITEMS] = {
    {"HYDRA ICEBREAKER v2", "DAEMON",   "Boosts breach buffer & hex match speed (+4 ICE)",  650,  0, 4, 0, 0},
    {"CRYOCORE RAM 32GB",   "HARDWARE", "Liquid-cooled neural bus module (+6 RAM)",         800,  6, 0, 0, 0},
    {"PHANTOM PROXY MESH",  "STEALTH",  "Bounces trace across 14 cities (+5 Stealth)",      750,  0, 0, 5, 0},
    {"ID SCRUBBER KIT",     "UTILITY",  "Wipes trace logs immediately (-45% Heat)",         400,  0, 0, 0, 45},
    {"BLACK-ICE BREAKER",   "DAEMON",   "Military zero-day exploit suite (+7 ICE, +2 RAM)", 1600, 2, 7, 0, 0},
    {"GHOST KERNEL PATCH",  "FIRMWARE", "Zero-footprint OS rootkit (+6 Stealth, +4 RAM)",   1450, 4, 1, 6, 20}
};

static const NewsItem kNews[MAX_NEWS] = {
    {"NIGHTWIRE // LIVE",  "ACID RAIN ADVISORY OVER DOWNTOWN CORRIDORS",
     "Atmospheric scrubbers at 62% capacity. Aerial traffic rerouted above Sector 04.", "WEATHER"},
    {"CORP-FEED // KURODA","KURODA DEPLOYS MANTIS-BLADE & CRIT-OPTICS SECURITY",
     "New procedural floor security grids feature neural-linked cyber-enforcers.", "SECURITY"},
    {"AEGIS DISPATCH",     "NEURAL HIJACK WARNING FOR CORP-SEC PERSONNEL",
     "Aegis advises guards to rotate neuro-keys after reports of rogue body-jacking.", "ALERT"},
    {"UNDERNET PULSE",     "HACKOS, DOORS & FUJIN KERNEL EXPLOITS LEAKED",
     "Runners customize desktops and route surveillance feeds directly to cyberdecks.", "TECH"},
    {"NEO-U BULLETIN",     "CRYPTOLOGY LAB LOCKED DOWN AFTER AUDIT DISPUTE",
     "Faculty warn that privatizing open neural research risks citywide ICE monoculture.", "SCIENCE"}
};

const OriginInfo    *DataGetOrigin(Origin o) { return &kOrigins[(o >= 0 && o < ORIGIN_COUNT) ? o : 0]; }
const GearInfo      *DataGetPC(Origin o, int i) { return &kPCs[(o >= 0 && o < ORIGIN_COUNT) ? o : 0][(i >= 0 && i < MAX_GEAR_CHOICES) ? i : 0]; }
const GearInfo      *DataGetCyber(Origin o, int i) { return &kCybers[(o >= 0 && o < ORIGIN_COUNT) ? o : 0][(i >= 0 && i < MAX_GEAR_CHOICES) ? i : 0]; }
const GearInfo      *DataGetImplant(Origin o, int i) { return &kImplants[(o >= 0 && o < ORIGIN_COUNT) ? o : 0][(i >= 0 && i < MAX_GEAR_CHOICES) ? i : 0]; }
const AppInfo       *DataGetApp(int i) { return &kApps[(i >= 0 && i < MAX_APPS) ? i : 0]; }
const WallpaperInfo *DataGetWallpaper(int i) { return &kWallpapers[(i >= 0 && i < MAX_WALLPAPERS) ? i : 0]; }
const NodeInfo      *DataGetNode(int i) { return &kNodes[(i >= 0 && i < MAX_NODES) ? i : 0]; }
const MissionInfo   *DataGetMission(int i) { return &kMissions[(i >= 0 && i < MAX_MISSIONS) ? i : 0]; }
const ShopItemInfo  *DataGetShopItem(int i) { return &kShop[(i >= 0 && i < MAX_SHOP_ITEMS) ? i : 0]; }
const NewsItem      *DataGetNews(int i) { return &kNews[(i >= 0 && i < MAX_NEWS) ? i : 0]; }

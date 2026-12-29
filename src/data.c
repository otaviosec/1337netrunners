#include "data.h"

static const OriginInfo kOrigins[ORIGIN_COUNT] = {
    [ORIGIN_CORP] = {
        .name          = "CORPORATE HEIR",
        .faction       = "KURODA CONGLOMERATE",
        .tagline       = "Money, clearance and inherited enemies.",
        .bio           = "Raised in the upper spires with executive subnet keys. High capital, lethal rivals.",
        .start_credits = 1800,
        .start_cred    = 15,
        .base_ram      = 12,
        .base_ice      = 11,
        .base_stealth  = 9
    },
    [ORIGIN_ACADEMIC] = {
        .name          = "ACADEMIC",
        .faction       = "NEO-U ARCHIVE",
        .tagline       = "Research credentials and neural theory.",
        .bio           = "Former cryptology fellow digging into black-budget AI vaults. High RAM & precision.",
        .start_credits = 950,
        .start_cred    = 10,
        .base_ram      = 15,
        .base_ice      = 13,
        .base_stealth  = 11
    },
    [ORIGIN_CRIMINAL] = {
        .name          = "CRIMINAL",
        .faction       = "UNDERWORLD SYNDICATE",
        .tagline       = "Street debts, ghost relays and raw grit.",
        .bio           = "Learned to crack corp ICE on salvaged hardware in rain-soaked back alleys.",
        .start_credits = 600,
        .start_cred    = 25,
        .base_ram      = 10,
        .base_ice      = 14,
        .base_stealth  = 15
    },
    [ORIGIN_POLICE] = {
        .name          = "PRIVATE-CORP POLICE",
        .faction       = "AEGIS CORP-SEC",
        .tagline       = "Tactical training and precinct overrides.",
        .bio           = "Ex-cybercrime responder with backdoor keys to city CCTV and patrol grids.",
        .start_credits = 1200,
        .start_cred    = 20,
        .base_ram      = 12,
        .base_ice      = 13,
        .base_stealth  = 12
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
    {APP_BROWSER,  "NETFLOW",  "WEB",   "Public net feeds & city headlines"},
    {APP_DARKNET,  "ONION-X",  "DARK",  "Black market decks, ICEbreakers & spoofers"},
    {APP_TERMINAL, "TERMINAL", "TERM",  "Fictional OS shell & Breach Protocol"},
    {APP_CAMERAS,  "WATCHDOG", "CAMS",  "Live CCTV, drones & thermal recon"},
    {APP_CITYMAP,  "CITY GRID","MAP",   "Night City districts & hackable nodes"},
    {APP_SOCIAL,   "TRACE/ID", "REP",   "Runner dossier, factions & trace heat"}
};

static const CameraInfo kCameras[MAX_CAMERAS] = {
    {
        .id           = "CAM-04",
        .district     = "SECTOR 04 // NEON ALLEY",
        .location     = "Kowloon Noodle Row - Backstreet",
        .target_label = "COURIER DROP // UMBRELLA CONTACT",
        .intel_note   = "Captured dead-drop hash for Black Lotus Relay.",
        .linked_node  = 0,
        .target_x     = 264,
        .target_y     = 112
    },
    {
        .id           = "CAM-09",
        .district     = "CORP PLAZA // KURODA TOWER",
        .location     = "South Concourse Hologram Gate",
        .target_label = "HOLO-PILLAR // EXEC KEY BEACON",
        .intel_note   = "Sniffed rotating token on Kuroda Lobby Subnet.",
        .linked_node  = 3,
        .target_x     = 286,
        .target_y     = 128
    },
    {
        .id           = "CAM-12",
        .district     = "EAST BAY // RUST DOCKS",
        .location     = "Pier 07 Automated Container Yard",
        .target_label = "CARGO CRANE // SMUGGLED CYBERWARE",
        .intel_note   = "Logged manifest transponder for Rust Docks Manifest.",
        .linked_node  = 2,
        .target_x     = 190,
        .target_y     = 134
    },
    {
        .id           = "CAM-17",
        .district     = "DISTRICT 09 // AEGIS PRECINCT",
        .location     = "Armored Gatehouse & Bio-Arch",
        .target_label = "BIO-SCANNER // PATROL OVERRIDE",
        .intel_note   = "Extracted Aegis Corp-Sec patrol keyframe.",
        .linked_node  = 4,
        .target_x     = 128,
        .target_y     = 96
    }
};

static const NodeInfo kNodes[MAX_NODES] = {
    {
        .code      = "LOTUS-04",
        .name      = "Black Lotus Relay",
        .district  = "Neon Alley",
        .owner     = "Syndicate Mesh",
        .ip        = "10.44.8.19",
        .security  = 1,
        .reward    = 450,
        .cred_gain = 10,
        .heat_gain = 8,
        .map_x     = 130,
        .map_y     = 252,
        .links     = {1, 3}
    },
    {
        .code      = "NEOU-ARC",
        .name      = "Neo-U Archive Node",
        .district  = "Midtown Campus",
        .owner     = "Neo-University",
        .ip        = "172.16.90.4",
        .security  = 2,
        .reward    = 700,
        .cred_gain = 15,
        .heat_gain = 12,
        .map_x     = 168,
        .map_y     = 112,
        .links     = {0, 3}
    },
    {
        .code      = "DOCK-P07",
        .name      = "Rust Docks Manifest",
        .district  = "East Harbor",
        .owner     = "Pacific Freight",
        .ip        = "192.168.77.21",
        .security  = 2,
        .reward    = 850,
        .cred_gain = 18,
        .heat_gain = 14,
        .map_x     = 528,
        .map_y     = 186,
        .links     = {3, 4}
    },
    {
        .code      = "KRD-CORE",
        .name      = "Kuroda Tower Subnet",
        .district  = "Corporate Citadel",
        .owner     = "Kuroda Corp",
        .ip        = "10.0.1.254",
        .security  = 3,
        .reward    = 1300,
        .cred_gain = 28,
        .heat_gain = 22,
        .map_x     = 242,
        .map_y     = 182,
        .links     = {1, 5}
    },
    {
        .code      = "AEGIS-09",
        .name      = "Precinct 09 Firewall",
        .district  = "North Bridge",
        .owner     = "Aegis Corp-Sec",
        .ip        = "10.99.0.11",
        .security  = 4,
        .reward    = 1750,
        .cred_gain = 35,
        .heat_gain = 26,
        .map_x     = 364,
        .map_y     = 106,
        .links     = {2, 5}
    },
    {
        .code      = "GHOST-BB",
        .name      = "Ghost Backbone Vault",
        .district  = "Deep Bay Fiber",
        .owner     = "Unknown AI",
        .ip        = "0.0.13.37",
        .security  = 5,
        .reward    = 2800,
        .cred_gain = 60,
        .heat_gain = 32,
        .map_x     = 394,
        .map_y     = 282,
        .links     = {3, 4}
    }
};

static const MissionInfo kMissions[MAX_MISSIONS] = {
    {
        .title       = "DEAD DROP IN SECTOR 04",
        .fixer       = "VEX // STREET BROKER",
        .faction     = "UNDERWORLD",
        .brief       = "A courier left encrypted keys in the Neon Alley mesh. Check CAM-04 and breach Black Lotus Relay.",
        .objective   = "Scan CAM-04 (optional +200 ED) & Breach LOTUS-04",
        .target_node = 0,
        .target_cam  = 0,
        .reward      = 500,
        .cred_reward = 15,
        .faction_idx = 2
    },
    {
        .title       = "STOLEN THESIS WEIGHTS",
        .fixer       = "DR. LIN // NEO-U FELLOW",
        .faction     = "ACADEMIC",
        .brief       = "Corporate auditors locked our open neural weights inside Neo-U Archive. Extract a clean mirror.",
        .objective   = "Breach NEOU-ARC via City Grid or Terminal",
        .target_node = 1,
        .target_cam  = -1,
        .reward      = 750,
        .cred_reward = 20,
        .faction_idx = 1
    },
    {
        .title       = "GHOST CARGO AT PIER 07",
        .fixer       = "KAIRO // HARBOR FIXER",
        .faction     = "UNDERWORLD",
        .brief       = "Unmarked mil-spec decks arrived at Rust Docks. Tag Pier 07 on CAM-12 and scrub the manifest.",
        .objective   = "Recon CAM-12 & Breach DOCK-P07",
        .target_node = 2,
        .target_cam  = 2,
        .reward      = 950,
        .cred_reward = 25,
        .faction_idx = 2
    },
    {
        .title       = "KURODA LEDGER LEAK",
        .fixer       = "MIRA // EXEC WHISTLEBLOWER",
        .faction     = "CORPORATE",
        .brief       = "Kuroda's downtown tower hides offshore slush ledgers. Scan the Plaza beacon and crack KRD-CORE.",
        .objective   = "Recon CAM-09 & Breach KRD-CORE",
        .target_node = 3,
        .target_cam  = 1,
        .reward      = 1500,
        .cred_reward = 35,
        .faction_idx = 0
    },
    {
        .title       = "BLIND THE WATCHTOWER",
        .fixer       = "SGT. VANCE // EX-AEGIS",
        .faction     = "CORP-SEC",
        .brief       = "Aegis Precinct 09 is running illegal facial sweeps. Scan CAM-17 and inject a blind-loop into AEGIS-09.",
        .objective   = "Recon CAM-17 & Breach AEGIS-09",
        .target_node = 4,
        .target_cam  = 3,
        .reward      = 1900,
        .cred_reward = 40,
        .faction_idx = 3
    },
    {
        .title       = "THE GHOST IN THE WIRES",
        .fixer       = "0x00 // UNKNOWN SIGNAL",
        .faction     = "DEEP NET",
        .brief       = "Something woke up beneath Night City's bay cables. Breach the Ghost Backbone Vault before Aegis seals it.",
        .objective   = "Upgrade Deck & Breach GHOST-BB",
        .target_node = 5,
        .target_cam  = -1,
        .reward      = 3200,
        .cred_reward = 75,
        .faction_idx = 1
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
    {
        "NIGHTWIRE // LIVE",
        "ACID RAIN ADVISORY OVER DOWNTOWN CORRIDORS",
        "Atmospheric scrubbers at 62% capacity. Aerial traffic rerouted above Sector 04.",
        "WEATHER"
    },
    {
        "CORP-FEED // KURODA",
        "KURODA CONGLOMERATE POSTS RECORD CYBERWARE EARNINGS",
        "Security chief denies rumors of unauthorized subnet probes inside South Plaza.",
        "MARKETS"
    },
    {
        "AEGIS DISPATCH",
        "NEW BIOMETRIC ARCHWAYS DEPLOYED AT PRECINCT 09",
        "Private-corp police urge citizens to keep neural IDs broadcasting during rain curfews.",
        "SECURITY"
    },
    {
        "UNDERNET PULSE",
        "UNIDENTIFIED SIGNAL DETECTED ON DEEP BAY FIBER",
        "Independent runners report anomalous 0.0.13.37 packets echoing from submerged relays.",
        "RUMOR"
    },
    {
        "NEO-U BULLETIN",
        "CRYPTOLOGY LAB LOCKED DOWN AFTER AUDIT DISPUTE",
        "Faculty warn that privatizing open neural research risks citywide ICE monoculture.",
        "SCIENCE"
    }
};

const OriginInfo *DataGetOrigin(Origin o) {
    if (o < 0 || o >= ORIGIN_COUNT) o = ORIGIN_CORP;
    return &kOrigins[o];
}

const GearInfo *DataGetPC(Origin o, int idx) {
    if (o < 0 || o >= ORIGIN_COUNT) o = ORIGIN_CORP;
    if (idx < 0 || idx >= MAX_GEAR_CHOICES) idx = 0;
    return &kPCs[o][idx];
}

const GearInfo *DataGetCyber(Origin o, int idx) {
    if (o < 0 || o >= ORIGIN_COUNT) o = ORIGIN_CORP;
    if (idx < 0 || idx >= MAX_GEAR_CHOICES) idx = 0;
    return &kCybers[o][idx];
}

const GearInfo *DataGetImplant(Origin o, int idx) {
    if (o < 0 || o >= ORIGIN_COUNT) o = ORIGIN_CORP;
    if (idx < 0 || idx >= MAX_GEAR_CHOICES) idx = 0;
    return &kImplants[o][idx];
}

const AppInfo *DataGetApp(int idx) {
    if (idx < 0 || idx >= MAX_APPS) idx = 0;
    return &kApps[idx];
}

const CameraInfo *DataGetCamera(int idx) {
    if (idx < 0 || idx >= MAX_CAMERAS) idx = 0;
    return &kCameras[idx];
}

const NodeInfo *DataGetNode(int idx) {
    if (idx < 0 || idx >= MAX_NODES) idx = 0;
    return &kNodes[idx];
}

const MissionInfo *DataGetMission(int idx) {
    if (idx < 0 || idx >= MAX_MISSIONS) idx = 0;
    return &kMissions[idx];
}

const ShopItemInfo *DataGetShopItem(int idx) {
    if (idx < 0 || idx >= MAX_SHOP_ITEMS) idx = 0;
    return &kShop[idx];
}

const NewsItem *DataGetNews(int idx) {
    if (idx < 0 || idx >= MAX_NEWS) idx = 0;
    return &kNews[idx];
}

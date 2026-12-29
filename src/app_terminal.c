#include "screens.h"
#include "audio.h"
#include "config.h"
#include "data.h"
#include "game.h"
#include "gfx.h"
#include "ui.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *kHexCodes[6] = {"1C", "55", "BD", "E9", "7A", "FF"};

static unsigned int s_rng = 0x51A7F00Du;
static int next_rand(int mod) {
    s_rng = s_rng * 1664525u + 1013904223u;
    return (int)((s_rng >> 12) % (unsigned int)mod);
}

void AppTerminalLog(GameState *g, const char *line) {
    if (!g || !line) return;
    TerminalState *t = &g->term;
    if (t->line_count >= MAX_TERM_LINES) {
        for (int i = 1; i < MAX_TERM_LINES; i++) {
            memcpy(t->lines[i - 1], t->lines[i], sizeof(t->lines[0]));
        }
        t->line_count = MAX_TERM_LINES - 1;
    }
    snprintf(t->lines[t->line_count], sizeof(t->lines[0]), "%s", line);
    t->line_count++;
}

void AppTerminalInit(GameState *g) {
    TerminalState *t = &g->term;
    memset(t, 0, sizeof(*t));
    memset(&g->breach, 0, sizeof(g->breach));

    AppTerminalLog(g, "1337-NETRUNNERS // CYBERDECK SHELL v2.4");
    AppTerminalLog(g, g->settings.os_windows
                       ? "KERNEL: NIGHTOS 11 NT-NEURAL // OK"
                       : "KERNEL: NIGHTLINUX 6.8-CYBER // OK");
    AppTerminalLog(g, "TYPE 'help', 'scan', 'breach 0' OR CLICK QUICK CMDS.");
}

/* Check if buffer contains seq as a contiguous subsequence */
static bool breach_sequence_matched(const BreachState *b) {
    if (b->buffer_len < b->seq_len) return false;
    for (int i = 0; i <= b->buffer_len - b->seq_len; i++) {
        bool ok = true;
        for (int j = 0; j < b->seq_len; j++) {
            if (b->buffer[i + j] != b->seq[j]) { ok = false; break; }
        }
        if (ok) return true;
    }
    return false;
}

void AppTerminalStartBreach(GameState *g, int node_idx) {
    if (node_idx < 0 || node_idx >= MAX_NODES) node_idx = 0;
    const NodeInfo *node = DataGetNode(node_idx);
    BreachState *b = &g->breach;
    memset(b, 0, sizeof(*b));

    b->active      = true;
    b->target_node = node_idx;
    b->select_row  = true;
    b->active_index = 0;
    b->cursor_r    = 0;
    b->cursor_c    = 0;

    /* Sequence length scales with node security (2..4), mitigated by ICE-breaker */
    int slen = 2 + (node->security >= 3 ? 1 : 0) + (node->security >= 5 ? 1 : 0);
    if (g->stats.ice_break >= 22 && slen > 2) slen--;
    if (slen > MAX_BREACH_SEQ) slen = MAX_BREACH_SEQ;
    b->seq_len = slen;

    /* Buffer size scales with RAM */
    b->buffer_cap = 4 + (g->stats.ram >= 18 ? 1 : 0) + (g->stats.ram >= 24 ? 1 : 0);
    if (b->buffer_cap > MAX_BREACH_BUFFER) b->buffer_cap = MAX_BREACH_BUFFER;

    /* Trace timer scales with Stealth and difficulty */
    float diff_pen = (float)g->settings.difficulty * 4.5f;
    float base_t = 24.0f + (float)g->stats.stealth * 0.7f - (float)node->security * 1.8f - diff_pen;
    /* Camera recon bonus gives extra breach window! */
    for (int c = 0; c < MAX_CAMERAS; c++) {
        if (DataGetCamera(c)->linked_node == node_idx && g->cam.scanned[c]) {
            base_t += 6.0f;
        }
    }
    if (base_t < 11.0f) base_t = 11.0f;
    b->trace_max   = base_t;
    b->trace_timer = base_t;

    /* Populate 4x4 grid with hex tokens */
    s_rng ^= (unsigned int)(g->time_sec * 1000.0f) + (unsigned int)(node_idx * 997);
    for (int r = 0; r < MAX_BREACH_GRID; r++) {
        for (int c = 0; c < MAX_BREACH_GRID; c++) {
            b->grid[r][c] = next_rand(6);
            b->used[r][c] = false;
        }
    }

    /* Guarantee a solvable alternating Row->Col->Row->Col path in the grid */
    int pr = 0;
    int pc = next_rand(MAX_BREACH_GRID);
    bool visited[MAX_BREACH_GRID][MAX_BREACH_GRID] = {{false}};
    for (int step = 0; step < b->seq_len; step++) {
        b->seq[step] = b->grid[pr][pc];
        visited[pr][pc] = true;
        if (step % 2 == 0) {
            /* Next pick is in column pc */
            int nr = (pr + 1 + next_rand(MAX_BREACH_GRID - 1)) % MAX_BREACH_GRID;
            for (int tries = 0; tries < 4 && visited[nr][pc]; tries++) nr = (nr + 1) % MAX_BREACH_GRID;
            pr = nr;
        } else {
            /* Next pick is in row pr */
            int nc = (pc + 1 + next_rand(MAX_BREACH_GRID - 1)) % MAX_BREACH_GRID;
            for (int tries = 0; tries < 4 && visited[pr][nc]; tries++) nc = (nc + 1) % MAX_BREACH_GRID;
            pc = nc;
        }
    }

    g->open_app = APP_TERMINAL;
    AudioPlay(SFX_SCAN, g->settings.sfx_enabled);
}

static void breach_pick_cell(GameState *g, int r, int c) {
    BreachState *b = &g->breach;
    if (!b->active || b->won || b->failed) return;
    if (r < 0 || r >= MAX_BREACH_GRID || c < 0 || c >= MAX_BREACH_GRID) return;
    if (b->used[r][c]) {
        AudioPlay(SFX_DENY, g->settings.sfx_enabled);
        return;
    }
    if (b->select_row && r != b->active_index) {
        AudioPlay(SFX_DENY, g->settings.sfx_enabled);
        return;
    }
    if (!b->select_row && c != b->active_index) {
        AudioPlay(SFX_DENY, g->settings.sfx_enabled);
        return;
    }

    b->used[r][c] = true;
    b->buffer[b->buffer_len++] = b->grid[r][c];
    b->select_row = !b->select_row;
    b->active_index = b->select_row ? r : c;
    b->cursor_r = r;
    b->cursor_c = c;
    AudioPlay(SFX_SELECT, g->settings.sfx_enabled);

    if (breach_sequence_matched(b)) {
        b->won = true;
        snprintf(b->result_msg, sizeof(b->result_msg), "ICE CRACKED // DAEMON UPLOADED!");
        AudioPlay(SFX_BREACH_OK, g->settings.sfx_enabled);
        GameCompleteNodeBreach(g, b->target_node);
    } else if (b->buffer_len >= b->buffer_cap) {
        b->failed = true;
        snprintf(b->result_msg, sizeof(b->result_msg), "BUFFER OVERFLOW // TRACE SPIKE +12%%");
        g->stats.heat += 12;
        if (g->stats.heat > 100) g->stats.heat = 100;
        AudioPlay(SFX_BREACH_FAIL, g->settings.sfx_enabled);
    }
}

static void execute_command(GameState *g, const char *raw) {
    char cmd[64];
    snprintf(cmd, sizeof(cmd), "%s", raw);
    for (int i = 0; cmd[i]; i++) cmd[i] = (char)tolower((unsigned char)cmd[i]);

    char echo[88];
    snprintf(echo, sizeof(echo), "> %s", raw);
    AppTerminalLog(g, echo);

    if (strcmp(cmd, "help") == 0) {
        AppTerminalLog(g, "CMDS: scan | status | whoami | clear | cams | map");
        AppTerminalLog(g, "      breach <0-5> (launch ICE matrix on node)");
    } else if (strcmp(cmd, "clear") == 0) {
        g->term.line_count = 0;
    } else if (strcmp(cmd, "whoami") == 0) {
        char buf[90];
        snprintf(buf, sizeof(buf), "RUNNER: %s // DECK: %s",
                 DataGetOrigin(g->origin)->name, DataGetPC(g->origin, g->pc_choice)->name);
        AppTerminalLog(g, buf);
    } else if (strcmp(cmd, "status") == 0) {
        char buf[90];
        snprintf(buf, sizeof(buf), "ED:%d CRED:%d RAM:%dG ICE:%d STL:%d HEAT:%d%%",
                 g->stats.credits, g->stats.cred, g->stats.ram,
                 g->stats.ice_break, g->stats.stealth, g->stats.heat);
        AppTerminalLog(g, buf);
    } else if (strcmp(cmd, "scan") == 0) {
        AppTerminalLog(g, "ID  CODE      IP            SEC  STATE");
        for (int i = 0; i < MAX_NODES; i++) {
            const NodeInfo *n = DataGetNode(i);
            char buf[90];
            snprintf(buf, sizeof(buf), "[%d] %-8s  %-13s L%d   %s",
                     i, n->code, n->ip, n->security,
                     g->node_breached[i] ? "OWNED" : "LOCKED");
            AppTerminalLog(g, buf);
        }
    } else if (strcmp(cmd, "cams") == 0) {
        g->open_app = APP_CAMERAS;
    } else if (strcmp(cmd, "map") == 0) {
        g->open_app = APP_CITYMAP;
    } else if (strncmp(cmd, "breach", 6) == 0) {
        int id = g->selected_node;
        if (cmd[6] == ' ' && isdigit((unsigned char)cmd[7])) {
            id = cmd[7] - '0';
        }
        if (id < 0 || id >= MAX_NODES) {
            AppTerminalLog(g, "ERR: NODE ID MUST BE 0..5");
        } else {
            AppTerminalStartBreach(g, id);
        }
    } else if (cmd[0] != '\0') {
        AppTerminalLog(g, "UNKNOWN CMD // TYPE 'help' OR CLICK QUICK CMDS");
    }
}

static void update_breach(GameState *g, float dt, Rectangle win) {
    BreachState *b = &g->breach;

    if (b->won || b->failed) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE) ||
            GfxClickedRect((Rectangle){win.x + 170, win.y + 236, 198, 26})) {
            b->active = false;
            AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        }
        return;
    }

    b->trace_timer -= dt;
    if (b->trace_timer <= 0.0f) {
        b->trace_timer = 0.0f;
        b->failed = true;
        snprintf(b->result_msg, sizeof(b->result_msg), "ICE TRACE COMPLETED // DISCONNECTED (+15%% HEAT)");
        g->stats.heat += 15;
        if (g->stats.heat > 100) g->stats.heat = 100;
        AudioPlay(SFX_BREACH_FAIL, g->settings.sfx_enabled);
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        b->active = false;
        AudioPlay(SFX_BACK, g->settings.sfx_enabled);
        return;
    }

    /* Keyboard navigation constrained to active row or column */
    if (b->select_row) {
        b->cursor_r = b->active_index;
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
            b->cursor_c = (b->cursor_c + 1) % MAX_BREACH_GRID;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
            b->cursor_c = (b->cursor_c + MAX_BREACH_GRID - 1) % MAX_BREACH_GRID;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
    } else {
        b->cursor_c = b->active_index;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
            b->cursor_r = (b->cursor_r + 1) % MAX_BREACH_GRID;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
            b->cursor_r = (b->cursor_r + MAX_BREACH_GRID - 1) % MAX_BREACH_GRID;
            AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
        }
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        breach_pick_cell(g, b->cursor_r, b->cursor_c);
        return;
    }

    /* Mouse click on 4x4 matrix cells */
    float gx = win.x + 28.0f;
    float gy = win.y + 62.0f;
    for (int r = 0; r < MAX_BREACH_GRID; r++) {
        for (int c = 0; c < MAX_BREACH_GRID; c++) {
            Rectangle cell = {gx + (float)c * 46.0f, gy + (float)r * 42.0f, 40.0f, 36.0f};
            bool eligible = (b->select_row && r == b->active_index) ||
                            (!b->select_row && c == b->active_index);
            if (eligible && !b->used[r][c] && GfxMouseInRect(cell)) {
                b->cursor_r = r;
                b->cursor_c = c;
            }
            if (GfxClickedRect(cell)) {
                breach_pick_cell(g, r, c);
                return;
            }
        }
    }
}

void AppTerminalUpdate(GameState *g, float dt, Rectangle win) {
    if (g->breach.active) {
        update_breach(g, dt, win);
        return;
    }

    TerminalState *t = &g->term;

    /* Printable character input */
    int ch = GetCharPressed();
    while (ch > 0) {
        if (ch >= 32 && ch <= 125 && t->input_len < MAX_TERM_INPUT - 1) {
            t->input[t->input_len++] = (char)ch;
            t->input[t->input_len] = '\0';
        }
        ch = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && t->input_len > 0) {
        t->input[--t->input_len] = '\0';
        AudioPlay(SFX_MOVE, g->settings.sfx_enabled);
    }

    if (IsKeyPressed(KEY_ENTER) && t->input_len > 0) {
        char copy[MAX_TERM_INPUT];
        snprintf(copy, sizeof(copy), "%s", t->input);
        t->input_len = 0;
        t->input[0] = '\0';
        AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
        execute_command(g, copy);
        return;
    }

    /* Clickable Quick Command Chips at bottom (super accessible for mouse/web!) */
    static const char *kQuickCmds[5] = {"scan", "breach 0", "breach 1", "status", "clear"};
    for (int i = 0; i < 5; i++) {
        Rectangle chip = {win.x + 12.0f + (float)i * 102.0f, win.y + win.height - 30.0f, 96.0f, 22.0f};
        if (GfxClickedRect(chip)) {
            AudioPlay(SFX_SELECT, g->settings.sfx_enabled);
            if (i == 1) {
                /* Launch breach on current active mission or selected node */
                int target = g->selected_node;
                for (int m = 0; m < MAX_MISSIONS; m++) {
                    if (g->mission_states[m] == MISSION_ACTIVE) {
                        target = DataGetMission(m)->target_node;
                        break;
                    }
                }
                AppTerminalStartBreach(g, target);
            } else {
                execute_command(g, kQuickCmds[i]);
            }
            return;
        }
    }
}

static void draw_breach(const GameState *g, Rectangle win) {
    const BreachState *b = &g->breach;
    const NodeInfo *node = DataGetNode(b->target_node);
    int wx = (int)win.x, wy = (int)win.y;

    DrawRectangle(wx, wy, (int)win.width, (int)win.height, (Color){4, 9, 16, 250});

    char hdr[80];
    snprintf(hdr, sizeof(hdr), "BREACH PROTOCOL // TARGET: %s (%s) // SEC L%d",
             node->code, node->ip, node->security);
    UiMicro(hdr, wx + 12, wy + 8, COL_AMBER);

    /* Trace Countdown Bar */
    float ratio = (b->trace_max > 0.0f) ? (b->trace_timer / b->trace_max) : 0.0f;
    Color tc = (ratio > 0.45f) ? COL_CYAN : (ratio > 0.22f ? COL_AMBER : COL_CRIMSON);
    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "TRACE: %.1FS", b->trace_timer);
    UiMicro(tbuf, wx + 12, wy + 24, tc);
    DrawRectangle(wx + 92, wy + 24, 428, 7, COL_PANEL_DARK);
    DrawRectangleLines(wx + 92, wy + 24, 428, 7, COL_BORDER);
    DrawRectangle(wx + 93, wy + 25, (int)(426.0f * ratio), 5, tc);

    /* Left: 4x4 Code Matrix */
    int gx = wx + 28, gy = wy + 62;
    UiMicro(b->select_row ? "PICK HEX FROM HIGHLIGHTED ROW" : "PICK HEX FROM HIGHLIGHTED COL",
            gx, gy - 14, COL_CYAN);

    /* Active row or column band highlight */
    if (!b->won && !b->failed) {
        if (b->select_row) {
            DrawRectangle(gx - 4, gy + b->active_index * 42 - 3, 4 * 46 + 2, 42, (Color){72, 224, 248, 28});
        } else {
            DrawRectangle(gx + b->active_index * 46 - 3, gy - 4, 46, 4 * 42 + 2, (Color){245, 178, 68, 28});
        }
    }

    for (int r = 0; r < MAX_BREACH_GRID; r++) {
        for (int c = 0; c < MAX_BREACH_GRID; c++) {
            Rectangle cell = {(float)(gx + c * 46), (float)(gy + r * 42), 40.0f, 36.0f};
            bool eligible = (!b->won && !b->failed) &&
                            ((b->select_row && r == b->active_index) || (!b->select_row && c == b->active_index));
            bool sel = (r == b->cursor_r && c == b->cursor_c);
            Color bg = b->used[r][c] ? (Color){8, 14, 22, 180}
                     : (sel && eligible ? (Color){22, 58, 86, 255}
                     : (eligible ? (Color){12, 30, 48, 240} : COL_PANEL_DARK));
            Color br = b->used[r][c] ? COL_BORDER_DIM
                     : (sel && eligible ? COL_AMBER : (eligible ? COL_CYAN : COL_BORDER));

            DrawRectangleRec(cell, bg);
            DrawRectangleLinesEx(cell, 1.0f, br);
            UiText(kHexCodes[b->grid[r][c]], (int)cell.x + 11, (int)cell.y + 13, 10,
                   b->used[r][c] ? COL_TEXT_MUTED : (sel && eligible ? COL_AMBER : COL_TEXT));
        }
    }

    /* Right: Target Daemon Sequence & Buffer */
    int rx = wx + 236;
    UiPanel((Rectangle){(float)rx, (float)gy, 286, 78}, COL_PANEL, COL_BORDER, COL_AMBER);
    UiMicro("TARGET DAEMON SEQUENCE:", rx + 10, gy + 10, COL_AMBER);
    for (int i = 0; i < b->seq_len; i++) {
        Rectangle box = {(float)(rx + 12 + i * 44), (float)(gy + 28), 36, 28};
        DrawRectangleRec(box, (Color){14, 28, 44, 255});
        DrawRectangleLinesEx(box, 1.0f, COL_AMBER);
        UiText(kHexCodes[b->seq[i]], (int)box.x + 9, (int)box.y + 9, 10, COL_TEXT);
    }
    UiMicro("MATCH THIS ORDER INSIDE BUFFER", rx + 10, gy + 63, COL_TEXT_DIM);

    UiPanel((Rectangle){(float)rx, (float)(gy + 90), 286, 78}, COL_PANEL, COL_BORDER, COL_CYAN);
    UiMicro("CYBERDECK BUFFER:", rx + 10, gy + 100, COL_CYAN);
    for (int i = 0; i < b->buffer_cap; i++) {
        Rectangle box = {(float)(rx + 12 + i * 42), (float)(gy + 118), 36, 28};
        bool filled = (i < b->buffer_len);
        DrawRectangleRec(box, filled ? (Color){16, 44, 58, 255} : COL_PANEL_DARK);
        DrawRectangleLinesEx(box, 1.0f, filled ? COL_GREEN : COL_BORDER_DIM);
        if (filled) {
            UiText(kHexCodes[b->buffer[i]], (int)box.x + 9, (int)box.y + 9, 10, COL_GREEN);
        }
    }
    UiMicro("CLICK CELLS OR ARROWS + ENTER", rx + 10, gy + 152, COL_TEXT_DIM);

    /* Outcome banner if finished */
    if (b->won || b->failed) {
        Color oc = b->won ? COL_GREEN : COL_CRIMSON;
        UiPanel((Rectangle){(float)(wx + 90), (float)(wy + 188), 358, 84},
                (Color){6, 12, 22, 248}, oc, oc);
        UiTextCentered(b->won ? "BREACH SUCCESSFUL" : "BREACH FAILED", wx + 269, wy + 200, 10, oc);
        int mw = UiMicroWidth(b->result_msg);
        UiMicro(b->result_msg, wx + 269 - mw / 2, wy + 218, COL_TEXT);
        UiButton((Rectangle){(float)(wx + 170), (float)(wy + 236), 198, 26},
                 "RETURN TO SHELL", "ENTER", true, oc);
    }
}

void AppTerminalDraw(const GameState *g, Rectangle win) {
    if (g->breach.active) {
        draw_breach(g, win);
        return;
    }

    int wx = (int)win.x, wy = (int)win.y;
    DrawRectangle(wx, wy, (int)win.width, (int)win.height, (Color){4, 10, 13, 248});

    const TerminalState *t = &g->term;
    for (int i = 0; i < t->line_count; i++) {
        Color lc = (t->lines[i][0] == '>') ? COL_CYAN
                 : (strstr(t->lines[i], "BREACHED") || strstr(t->lines[i], "COMPLETE") ? COL_GREEN
                 : (strstr(t->lines[i], "ERR") ? COL_CRIMSON : COL_TEXT_DIM));
        UiMicro(t->lines[i], wx + 12, wy + 10 + i * 14, lc);
    }

    /* Input command line */
    int iy = wy + (int)win.height - 56;
    DrawRectangle(wx + 10, iy, (int)win.width - 20, 20, (Color){7, 18, 22, 255});
    DrawRectangleLines(wx + 10, iy, (int)win.width - 20, 20, COL_GREEN);

    const char *prompt = g->settings.os_windows ? "C:\\RUNNER> " : "runner@night:~$ ";
    char line[96];
    bool blink = ((int)(g->time_sec * 2.5f) % 2) == 0;
    snprintf(line, sizeof(line), "%s%s%s", prompt, t->input, blink ? "_" : "");
    UiMicro(line, wx + 16, iy + 6, COL_GREEN);

    /* Quick clickable command chips */
    static const char *kChipLabels[5] = {"SCAN NET", "BREACH TARGET", "BREACH #1", "STATUS", "CLEAR"};
    for (int i = 0; i < 5; i++) {
        Rectangle chip = {win.x + 12.0f + (float)i * 102.0f, win.y + win.height - 30.0f, 96.0f, 22.0f};
        bool hov = GfxMouseInRect(chip);
        DrawRectangleRec(chip, hov ? COL_PANEL_HI : COL_PANEL);
        DrawRectangleLinesEx(chip, 1.0f, i == 1 ? COL_AMBER : (hov ? COL_CYAN : COL_BORDER));
        int tw = UiMicroWidth(kChipLabels[i]);
        UiMicro(kChipLabels[i], (int)chip.x + (int)chip.width / 2 - tw / 2, (int)chip.y + 7,
                i == 1 ? COL_AMBER : COL_TEXT);
    }
}

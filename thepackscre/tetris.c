#include "trpgui.h"
#include "tetris.h"

#define CELL 24

static unsigned char g_b[TH][TW];
static int g_piece, g_rot, g_x, g_y, g_next, g_score, g_lines, g_level, g_over, g_pause, g_best;
static unsigned g_seed;
static u64 g_drop;

static const u32 COLS[8] = { 0x20262E, 0x3FC7E0, 0xE8D43A, 0xA05CD8, 0x4FBF6A, 0xE0483E, 0x3F6FE0, 0xF09A3A };

static unsigned rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return (g_seed >> 16) & 0x7FFF; }

static void spawn(void)
{
    g_piece = g_next;
    g_next = (int)(rnd() % 7);
    g_rot = 0; g_x = 3; g_y = -1;
    if (!tt_fits(g_b, g_piece, g_rot, g_x, g_y)) { g_over = 1; if (g_score > g_best) g_best = g_score; }
}

static void reset(void)
{
    memset(g_b, 0, sizeof(g_b));
    g_score = g_lines = g_over = g_pause = 0;
    g_level = 1;
    g_next = (int)(rnd() % 7);
    spawn();
    g_drop = uptime_ms() + 600;
    ui.dirty = 1;
}

static void land(void)
{
    tt_lock(g_b, g_piece, g_rot, g_x, g_y);
    int n = tt_clear(g_b);
    static const int pts[5] = { 0, 100, 300, 500, 800 };
    g_score += pts[n] * g_level;
    g_lines += n;
    g_level = 1 + g_lines / 10;
    spawn();
}

static void cell(int ox, int oy, int c, int r, int piece)
{
    gui_fill(ox + c * CELL, oy + r * CELL, CELL - 1, CELL - 1, COLS[piece]);
}

static void draw(void)
{
    char t[64];
    ui.dirty = 0;
    gui_fill(0, 0, g_win_w, g_win_h, COL_BG);
    int ox = 16, oy = 16;
    gui_fill(ox - 2, oy - 2, TW * CELL + 4, TH * CELL + 4, 0x0E1116);
    for (int r = 0; r < TH; r++) for (int c = 0; c < TW; c++) cell(ox, oy, c, r, g_b[r][c]);
    if (!g_over) {
        unsigned short s = TT_SHAPES[g_piece][g_rot & 3];
        for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++)
            if (((s >> (15 - (r * 4 + c))) & 1) && g_y + r >= 0) cell(ox, oy, g_x + c, g_y + r, g_piece + 1);
    }
    int px = ox + TW * CELL + 24;
    ui_label_s(px, 16, "Tetris", COL_TEXT, 2);
    snprintf(t, sizeof(t), "Score  %d", g_score); ui_label(px, 64, t, COL_TEXT);
    snprintf(t, sizeof(t), "Best   %d", g_best); ui_label(px, 86, t, COL_TEXT);
    snprintf(t, sizeof(t), "Lines  %d", g_lines); ui_label(px, 108, t, COL_TEXT);
    snprintf(t, sizeof(t), "Level  %d", g_level); ui_label(px, 130, t, COL_TEXT);
    ui_label(px, 164, "Next", COL_DIM);
    gui_fill(px, 184, 4 * CELL + 8, 4 * CELL + 8, 0x0E1116);
    unsigned short s = TT_SHAPES[g_next][0];
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++)
        if ((s >> (15 - (r * 4 + c))) & 1) cell(px + 4, 188, c, r, g_next + 1);
    ui_label(px, 310, "Left Right  move", COL_DIM);
    ui_label(px, 330, "Up  turn", COL_DIM);
    ui_label(px, 350, "Down  faster", COL_DIM);
    ui_label(px, 370, "Space  drop", COL_DIM);
    ui_label(px, 390, "P  pause", COL_DIM);
    if (g_over) { ui_label_s(ox + 20, oy + 200, "Game over", 0xFFFFFF, 2); ui_label(ox + 40, oy + 240, "Enter: new game", 0xFFFFFF); }
    else if (g_pause) ui_label_s(ox + 50, oy + 200, "Paused", 0xFFFFFF, 2);
}

int main(void)
{
    g_seed = (unsigned)uptime_ms() | 1;
    if (gui_open(120, 40, 16 + TW * CELL + 24 + 4 * CELL + 40, TH * CELL + 56, "Tetris") != 0) return 1;
    reset();
    while (!ui_closed()) {
        ui_pump();
        int k = ui.key;
        if (g_over) { if (k == '\n' || k == '\r') reset(); }
        else if (k == 'p' || k == 'P') { g_pause = !g_pause; ui.dirty = 1; }
        else if (!g_pause) {
            if ((k == KEY_LEFT || k == 'a') && tt_fits(g_b, g_piece, g_rot, g_x - 1, g_y)) { g_x--; ui.dirty = 1; }
            else if ((k == KEY_RIGHT || k == 'd') && tt_fits(g_b, g_piece, g_rot, g_x + 1, g_y)) { g_x++; ui.dirty = 1; }
            else if (k == KEY_UP || k == 'w') {
                int nr = (g_rot + 1) & 3;
                static const int kick[3] = { 0, -1, 1 };
                for (int i = 0; i < 3; i++) if (tt_fits(g_b, g_piece, nr, g_x + kick[i], g_y)) { g_rot = nr; g_x += kick[i]; break; }
                ui.dirty = 1;
            }
            else if (k == KEY_DOWN || k == 's') { if (tt_fits(g_b, g_piece, g_rot, g_x, g_y + 1)) { g_y++; g_score++; } else land(); g_drop = uptime_ms() + 40; ui.dirty = 1; }
            else if (k == ' ') { while (tt_fits(g_b, g_piece, g_rot, g_x, g_y + 1)) { g_y++; g_score += 2; } land(); g_drop = uptime_ms() + 300; ui.dirty = 1; }
            if (uptime_ms() >= g_drop) {
                if (tt_fits(g_b, g_piece, g_rot, g_x, g_y + 1)) g_y++; else land();
                int d = 650 - g_level * 55;
                g_drop = uptime_ms() + (u64)(d < 80 ? 80 : d);
                ui.dirty = 1;
            }
        }
        if (ui.dirty) draw();
        app_yield();
    }
    return 0;
}

#include "trpgui.h"
#include "game2048.h"

static unsigned char g_b[16];
static int g_score, g_best, g_over;
static unsigned g_seed;

static unsigned rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return (g_seed >> 16) & 0x7FFF; }

static void spawn(void)
{
    int free_n = 0, idx[16];
    for (int i = 0; i < 16; i++) if (!g_b[i]) idx[free_n++] = i;
    if (free_n) g_b[idx[rnd() % (unsigned)free_n]] = rnd() % 10 ? 1 : 2;
}

static void reset(void)
{
    memset(g_b, 0, sizeof(g_b));
    g_score = g_over = 0;
    spawn(); spawn();
    ui.dirty = 1;
}

static u32 tile_col(int e)
{
    static const u32 c[] = { 0xCDC1B4, 0xEEE4DA, 0xEDE0C8, 0xF2B179, 0xF59563, 0xF67C5F, 0xF65E3B, 0xEDCF72, 0xEDCC61, 0xEDC850, 0xEDC53F, 0xEDC22E };
    return c[e > 11 ? 11 : e];
}

static void draw(void)
{
    ui.dirty = 0;
    gui_fill(0, 0, g_win_w, g_win_h, COL_BG);
    char t[64];
    ui_label_s(16, 12, "2048", COL_TEXT, 3);
    snprintf(t, sizeof(t), "Score %d   Best %d", g_score, g_best);
    ui_label(200, 18, t, COL_TEXT);
    ui_label(200, 40, "Arrow keys or W A S D", COL_DIM);
    int cell = 84, gap = 8, ox = 16, oy = 80;
    gui_fill(ox - gap, oy - gap, 4 * cell + 5 * gap, 4 * cell + 5 * gap, 0xBBADA0);
    for (int i = 0; i < 16; i++) {
        int x = ox + (i & 3) * (cell + gap), y = oy + (i >> 2) * (cell + gap);
        gui_fill(x, y, cell, cell, tile_col(g_b[i]));
        if (g_b[i]) {
            snprintf(t, sizeof(t), "%d", 1 << g_b[i]);
            int s = g_b[i] < 7 ? 3 : 2;
            int w = gui_text_w(t, s);
            ui_label_s(x + (cell - w) / 2, y + (cell - 16 * s) / 2, t, g_b[i] < 3 ? 0x776E65 : 0xF9F6F2, s);
        }
    }
    if (g_over) ui_label_s(ox + 60, oy + 150, "Game over", COL_BAD, 3);
    if (ui_button(ox, oy + 4 * cell + 3 * gap + 24, 120, 32, "New game")) reset();
}

int main(void)
{
    g_seed = (unsigned)uptime_ms() | 1;
    if (gui_open(120, 60, 400, 520, "2048") != 0) return 1;
    reset();
    while (!ui_closed()) {
        ui_pump();
        int k = ui.key, d = -1;
        if (k == KEY_LEFT || k == 'a' || k == 'A') d = 0;
        else if (k == KEY_RIGHT || k == 'd' || k == 'D') d = 1;
        else if (k == KEY_UP || k == 'w' || k == 'W') d = 2;
        else if (k == KEY_DOWN || k == 's' || k == 'S') d = 3;
        if (d >= 0 && !g_over) {
            int g = g2048_move(g_b, d);
            if (g >= 0) {
                g_score += g;
                if (g_score > g_best) g_best = g_score;
                spawn();
                if (!g2048_can_move(g_b)) g_over = 1;
            }
            ui.dirty = 1;
        }
        if (ui.dirty) draw();
        app_yield();
    }
    return 0;
}

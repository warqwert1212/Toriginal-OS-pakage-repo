#include "trpgui.h"

#define GW 24
#define GH 18
#define CELL 20

static unsigned char g_x[GW * GH], g_y[GW * GH];
static int g_len, g_dx, g_dy, g_nx, g_ny, g_fx, g_fy, g_score, g_best, g_over, g_pause;
static unsigned g_seed;
static u64 g_next;

static unsigned rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return (g_seed >> 16) & 0x7FFF; }

static int on_snake(int x, int y)
{
    for (int i = 0; i < g_len; i++) if (g_x[i] == x && g_y[i] == y) return 1;
    return 0;
}

static void food(void)
{
    do { g_fx = (int)(rnd() % GW); g_fy = (int)(rnd() % GH); } while (on_snake(g_fx, g_fy));
}

static void reset(void)
{
    g_len = 3;
    for (int i = 0; i < 3; i++) { g_x[i] = (unsigned char)(GW / 2 - i); g_y[i] = GH / 2; }
    g_dx = g_nx = 1; g_dy = g_ny = 0;
    g_score = g_over = g_pause = 0;
    food();
    g_next = uptime_ms() + 150;
    ui.dirty = 1;
}

static void tick(void)
{
    g_dx = g_nx; g_dy = g_ny;
    int hx = g_x[0] + g_dx, hy = g_y[0] + g_dy;
    if (hx < 0 || hy < 0 || hx >= GW || hy >= GH || on_snake(hx, hy)) { g_over = 1; return; }
    int ate = hx == g_fx && hy == g_fy;
    if (ate && g_len < GW * GH) g_len++;
    for (int i = g_len - 1; i > 0; i--) { g_x[i] = g_x[i - 1]; g_y[i] = g_y[i - 1]; }
    g_x[0] = (unsigned char)hx; g_y[0] = (unsigned char)hy;
    if (ate) { g_score++; if (g_score > g_best) g_best = g_score; food(); }
}

static void draw(void)
{
    char t[64];
    ui.dirty = 0;
    gui_fill(0, 0, g_win_w, g_win_h, COL_BG);
    snprintf(t, sizeof(t), "Score %d   Best %d   %s", g_score, g_best, g_pause ? "Paused" : "Arrow keys, P pauses");
    ui_label(12, 10, t, COL_TEXT);
    int ox = 12, oy = 36;
    gui_fill(ox, oy, GW * CELL, GH * CELL, 0x20262E);
    gui_fill(ox + g_fx * CELL + 3, oy + g_fy * CELL + 3, CELL - 6, CELL - 6, 0xE0483E);
    for (int i = 0; i < g_len; i++) gui_fill(ox + g_x[i] * CELL + 1, oy + g_y[i] * CELL + 1, CELL - 2, CELL - 2, i ? 0x4FBF6A : 0x8CF5A0);
    if (g_over) {
        ui_label_s(ox + 120, oy + 140, "Game over", 0xFFFFFF, 3);
        ui_label(ox + 150, oy + 200, "Press Enter to play again", 0xFFFFFF);
    }
}

int main(void)
{
    g_seed = (unsigned)uptime_ms() | 1;
    if (gui_open(120, 60, GW * CELL + 24, GH * CELL + 48, "Snake") != 0) return 1;
    reset();
    while (!ui_closed()) {
        ui_pump();
        int k = ui.key;
        if ((k == KEY_LEFT || k == 'a') && g_dx != 1) { g_nx = -1; g_ny = 0; }
        else if ((k == KEY_RIGHT || k == 'd') && g_dx != -1) { g_nx = 1; g_ny = 0; }
        else if ((k == KEY_UP || k == 'w') && g_dy != 1) { g_nx = 0; g_ny = -1; }
        else if ((k == KEY_DOWN || k == 's') && g_dy != -1) { g_nx = 0; g_ny = 1; }
        else if (k == 'p' && !g_over) { g_pause = !g_pause; ui.dirty = 1; }
        else if ((k == '\n' || k == '\r') && g_over) reset();
        if (!g_over && !g_pause && uptime_ms() >= g_next) {
            tick();
            int speed = 150 - g_score * 4;
            g_next = uptime_ms() + (u64)(speed < 55 ? 55 : speed);
            ui.dirty = 1;
        }
        if (ui.dirty) draw();
        app_yield();
    }
    return 0;
}

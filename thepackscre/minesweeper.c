#include "trpgui.h"

#define W 12
#define H 12
#define MINES 20
#define CELL 28

static unsigned char g_mine[W * H], g_open[W * H], g_flag[W * H];
static int g_first, g_over, g_won, g_left;
static unsigned g_seed;
static u64 g_t0;

static unsigned rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return (g_seed >> 16) & 0x7FFF; }

static int near(int x, int y)
{
    int n = 0;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int a = x + dx, b = y + dy;
        if ((dx || dy) && a >= 0 && b >= 0 && a < W && b < H) n += g_mine[b * W + a];
    }
    return n;
}

static void reset(void)
{
    memset(g_mine, 0, sizeof(g_mine)); memset(g_open, 0, sizeof(g_open)); memset(g_flag, 0, sizeof(g_flag));
    g_first = 1; g_over = g_won = 0; g_left = W * H - MINES;
    ui.dirty = 1;
}

static void place(int sx, int sy)
{
    for (int m = 0; m < MINES;) {
        int x = (int)(rnd() % W), y = (int)(rnd() % H);
        if (g_mine[y * W + x] || (x >= sx - 1 && x <= sx + 1 && y >= sy - 1 && y <= sy + 1)) continue;
        g_mine[y * W + x] = 1; m++;
    }
    g_t0 = uptime_ms();
}

static void flood(int x, int y)
{
    static int stack[W * H * 4];
    int sp = 0;
    stack[sp++] = y * W + x;
    while (sp) {
        int i = stack[--sp], cx = i % W, cy = i / W;
        if (g_open[i] || g_flag[i]) continue;
        g_open[i] = 1; g_left--;
        if (near(cx, cy)) continue;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            int a = cx + dx, b = cy + dy;
            if (a >= 0 && b >= 0 && a < W && b < H && !g_open[b * W + a] && sp < W * H * 4 - 1) stack[sp++] = b * W + a;
        }
    }
}

static void click(int x, int y, int right)
{
    int i = y * W + x;
    if (g_over || g_won) return;
    if (right) { if (!g_open[i]) g_flag[i] ^= 1; return; }
    if (g_flag[i] || g_open[i]) return;
    if (g_first) { place(x, y); g_first = 0; }
    if (g_mine[i]) { g_over = 1; return; }
    flood(x, y);
    if (g_left == 0) g_won = 1;
}

static void draw(void)
{
    static const u32 nc[] = { 0, 0x2F7DE1, 0x2E9E5B, 0xC7362F, 0x24307A, 0x7A1E1E, 0x1E7A7A, 0x000000, 0x6A7280 };
    char t[64];
    ui.dirty = 0;
    gui_fill(0, 0, g_win_w, g_win_h, COL_BG);
    int flags = 0;
    for (int i = 0; i < W * H; i++) flags += g_flag[i];
    u64 secs = g_first ? 0 : (uptime_ms() - g_t0) / 1000;
    snprintf(t, sizeof(t), "Mines left %d   Time %d   %s", MINES - flags, (int)(secs > 999 ? 999 : secs), g_over ? "BOOM" : g_won ? "You win!" : "Click to dig, right click to flag");
    ui_label(12, 10, t, COL_TEXT);
    int ox = 12, oy = 36;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int i = y * W + x, px = ox + x * CELL, py = oy + y * CELL;
        int show = g_open[i] || (g_over && g_mine[i]);
        gui_fill(px, py, CELL - 1, CELL - 1, show ? 0xE6E6E6 : 0xB4B9C2);
        if (g_flag[i] && !show) ui_label_s(px + 8, py + 6, "F", COL_BAD, 1);
        if (!show) continue;
        if (g_mine[i]) { gui_fill(px + 8, py + 8, 11, 11, g_over ? 0xC7362F : 0x1B1F27); continue; }
        int n = near(x, y);
        if (n) { char d[2] = { (char)('0' + n), 0 }; ui_label(px + 10, py + 6, d, nc[n]); }
    }
    if (ui_button(ox, oy + H * CELL + 10, 120, 30, "New game")) reset();
}

int main(void)
{
    g_seed = (unsigned)uptime_ms() | 1;
    if (gui_open(120, 60, W * CELL + 24, H * CELL + 100, "Minesweeper") != 0) return 1;
    reset();
    u64 last = 0;
    while (!ui_closed()) {
        ui_pump();
        int cx = (ui.mx - 12) / CELL, cy = (ui.my - 36) / CELL;
        int in = ui.mx >= 12 && ui.my >= 36 && cx < W && cy < H;
        if (in && ui.click) { click(cx, cy, 0); ui.dirty = 1; }
        if (in && ui.rclick) { click(cx, cy, 1); ui.dirty = 1; }
        if (!g_first && !g_over && !g_won && uptime_ms() - last > 1000) { last = uptime_ms(); ui.dirty = 1; }
        if (ui.dirty) draw();
        app_yield();
    }
    return 0;
}

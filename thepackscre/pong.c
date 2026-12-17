#include "trpgui.h"

#define W 640
#define H 400

static int g_py, g_ay, g_bx, g_by, g_vx, g_vy, g_ps, g_as, g_pause;
static u64 g_next;
static unsigned g_seed;

static unsigned rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return (g_seed >> 16) & 0x7FFF; }

static void serve(int dir)
{
    g_bx = W / 2; g_by = H / 2;
    g_vx = 4 * dir; g_vy = (int)(rnd() % 5) - 2;
    if (!g_vy) g_vy = 1;
}

static void reset(void)
{
    g_py = g_ay = H / 2 - 35; g_ps = g_as = 0; g_pause = 0;
    serve(1);
    ui.dirty = 1;
}

static void step(void)
{
    g_bx += g_vx; g_by += g_vy;
    if (g_by < 0) { g_by = 0; g_vy = -g_vy; }
    if (g_by > H - 10) { g_by = H - 10; g_vy = -g_vy; }
    if (g_vx < 0 && g_bx <= 24 && g_bx >= 10 && g_by + 10 >= g_py && g_by <= g_py + 70) {
        g_vx = -g_vx + 1; if (g_vx > 10) g_vx = 10;
        g_vy += (g_by + 5 - (g_py + 35)) / 10;
    }
    if (g_vx > 0 && g_bx >= W - 34 && g_bx <= W - 20 && g_by + 10 >= g_ay && g_by <= g_ay + 70) {
        g_vx = -g_vx - 1; if (g_vx < -10) g_vx = -10;
        g_vy += (g_by + 5 - (g_ay + 35)) / 10;
    }
    if (g_vy > 7) g_vy = 7;
    if (g_vy < -7) g_vy = -7;
    int target = g_by - 30;
    if (g_vx > 0) { if (g_ay < target - 6) g_ay += 4; else if (g_ay > target + 6) g_ay -= 4; }
    if (g_ay < 0) g_ay = 0;
    if (g_ay > H - 70) g_ay = H - 70;
    if (g_bx < -10) { g_as++; serve(1); }
    if (g_bx > W + 10) { g_ps++; serve(-1); }
}

static void draw(void)
{
    char t[32];
    ui.dirty = 0;
    gui_fill(0, 0, W, H, 0x10141B);
    for (int y = 0; y < H; y += 20) gui_fill(W / 2 - 1, y, 2, 10, 0x39414F);
    gui_fill(14, g_py, 10, 70, 0xD7DCE5);
    gui_fill(W - 24, g_ay, 10, 70, 0xD7DCE5);
    gui_fill(g_bx, g_by, 10, 10, 0xFFFFFF);
    snprintf(t, sizeof(t), "%d", g_ps); ui_label_s(W / 2 - 70, 16, t, 0xE0E6F0, 3);
    snprintf(t, sizeof(t), "%d", g_as); ui_label_s(W / 2 + 40, 16, t, 0xE0E6F0, 3);
    ui_label(10, H - 22, "Up / Down or W / S or mouse. P pauses.", 0x6A7280);
    if (g_pause) ui_label_s(W / 2 - 70, H / 2 - 20, "Paused", 0xFFFFFF, 3);
}

int main(void)
{
    g_seed = (unsigned)uptime_ms() | 1;
    if (gui_open(120, 40, W, H, "Pong") != 0) return 1;
    reset();
    while (!ui_closed()) {
        ui_pump();
        int k = ui.key;
        if (k == KEY_UP || k == 'w') g_py -= 22;
        else if (k == KEY_DOWN || k == 's') g_py += 22;
        else if (k == 'p') { g_pause = !g_pause; ui.dirty = 1; }
        if (ui.my > 0 && ui.mx > 0 && ui.mx < W) g_py = ui.my - 35;
        if (g_py < 0) g_py = 0;
        if (g_py > H - 70) g_py = H - 70;
        if (!g_pause && uptime_ms() >= g_next) { step(); g_next = uptime_ms() + 14; ui.dirty = 1; }
        if (ui.dirty) draw();
        app_yield();
    }
    return 0;
}

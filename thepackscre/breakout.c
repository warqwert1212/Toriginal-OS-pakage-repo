#include "trpgui.h"

#define BW 10
#define BH 6
#define CW 56
#define CHH 20
#define W (BW * CW)
#define H 480

static unsigned char g_brick[BH][BW];
static int g_px, g_bx, g_by, g_vx, g_vy, g_lives, g_score, g_best, g_left, g_state;
static u64 g_next;

static void serve(void)
{
    g_bx = g_px + 40; g_by = H - 60; g_vx = 3; g_vy = -4;
    g_state = 0;
}

static void reset(void)
{
    for (int r = 0; r < BH; r++) for (int c = 0; c < BW; c++) g_brick[r][c] = 1;
    g_left = BW * BH; g_lives = 3; g_score = 0; g_px = W / 2 - 40;
    serve();
    g_next = uptime_ms();
    ui.dirty = 1;
}

static void step(void)
{
    g_bx += g_vx; g_by += g_vy;
    if (g_bx < 0) { g_bx = 0; g_vx = -g_vx; }
    if (g_bx > W - 10) { g_bx = W - 10; g_vx = -g_vx; }
    if (g_by < 40) { g_by = 40; g_vy = -g_vy; }
    if (g_vy > 0 && g_by + 10 >= H - 30 && g_by + 10 <= H - 14 && g_bx + 10 >= g_px && g_bx <= g_px + 80) {
        g_vy = -g_vy;
        int off = g_bx + 5 - (g_px + 40);
        g_vx = off / 8;
        if (!g_vx) g_vx = off < 0 ? -1 : 1;
    }
    int r = (g_by - 60) / CHH, c = g_bx / CW;
    if (r >= 0 && r < BH && c >= 0 && c < BW && g_brick[r][c]) {
        g_brick[r][c] = 0; g_left--; g_score += 10 * (BH - r); g_vy = -g_vy;
        if (g_score > g_best) g_best = g_score;
        if (!g_left) g_state = 2;
    }
    if (g_by > H) { g_lives--; if (g_lives <= 0) g_state = 3; else serve(); }
}

static void draw(void)
{
    char t[64];
    ui.dirty = 0;
    gui_fill(0, 0, W, H, 0x10141B);
    snprintf(t, sizeof(t), "Score %d   Best %d   Lives %d", g_score, g_best, g_lives);
    ui_label(10, 12, t, 0xE0E6F0);
    static const u32 rc[BH] = { 0xE0483E, 0xF09A3A, 0xE8D43A, 0x4FBF6A, 0x3FC7E0, 0xA05CD8 };
    for (int r = 0; r < BH; r++) for (int c = 0; c < BW; c++)
        if (g_brick[r][c]) gui_fill(c * CW + 1, 60 + r * CHH + 1, CW - 2, CHH - 2, rc[r]);
    gui_fill(g_px, H - 30, 80, 12, 0xD7DCE5);
    gui_fill(g_bx, g_by, 10, 10, 0xFFFFFF);
    if (g_state == 0) ui_label(W / 2 - 100, H / 2, "Press Space or click to launch", 0xE0E6F0);
    if (g_state == 2) ui_label_s(W / 2 - 80, H / 2, "You win!", 0x6FD98D, 3);
    if (g_state == 3) ui_label_s(W / 2 - 100, H / 2, "Game over", 0xFF7B72, 3);
    if (g_state >= 2) ui_label(W / 2 - 90, H / 2 + 60, "Press Enter to play again", 0xE0E6F0);
}

int main(void)
{
    if (gui_open(120, 30, W, H, "Breakout") != 0) return 1;
    reset();
    while (!ui_closed()) {
        ui_pump();
        int k = ui.key;
        if (k == KEY_LEFT || k == 'a') { g_px -= 26; ui.dirty = 1; }
        else if (k == KEY_RIGHT || k == 'd') { g_px += 26; ui.dirty = 1; }
        if (ui.mx > 0 && ui.mx != 0 && ui.my > 0) { int nx = ui.mx - 40; if (nx != g_px && ui.click) g_px = nx; }
        if (g_px < 0) g_px = 0;
        if (g_px > W - 80) g_px = W - 80;
        if (g_state == 0) { g_bx = g_px + 35; if (k == ' ' || ui.click) { g_state = 1; g_next = uptime_ms(); } ui.dirty = 1; }
        else if (g_state == 1 && uptime_ms() >= g_next) { step(); g_next = uptime_ms() + 14; ui.dirty = 1; }
        else if (g_state >= 2 && (k == '\n' || k == '\r')) reset();
        if (ui.dirty) draw();
        app_yield();
    }
    return 0;
}

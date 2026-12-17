#include "trpgui.h"
#include "connect4.h"

#define CELL 64

static unsigned char g_b[C4W * C4H];
static int g_turn, g_over, g_hover = 3, g_wins, g_losses;
static u64 g_ai_at;

static void reset(void)
{
    memset(g_b, 0, sizeof(g_b));
    g_turn = 1; g_over = 0;
    ui.dirty = 1;
}

static void finish_move(int who)
{
    if (c4_win(g_b, who)) g_over = who; else if (c4_full(g_b)) g_over = 3;
    if (g_over == 1) g_wins++; else if (g_over == 2) g_losses++;
    g_turn = who == 1 ? 2 : 1;
    ui.dirty = 1;
}

static void draw(void)
{
    char t[80];
    ui.dirty = 0;
    gui_fill(0, 0, g_win_w, g_win_h, COL_BG);
    snprintf(t, sizeof(t), "You %d   Computer %d   %s", g_wins, g_losses,
             g_over == 1 ? "You win!" : g_over == 2 ? "Computer wins" : g_over == 3 ? "Draw" : g_turn == 1 ? "Your turn" : "Thinking...");
    ui_label(16, 12, t, COL_TEXT);
    int ox = 16, oy = 40;
    gui_fill(ox, oy, C4W * CELL, C4H * CELL, 0x2F5FBF);
    for (int r = 0; r < C4H; r++) for (int c = 0; c < C4W; c++) {
        int v = g_b[r * C4W + c];
        gui_fill(ox + c * CELL + 8, oy + r * CELL + 8, CELL - 16, CELL - 16, v == 1 ? 0xE0483E : v == 2 ? 0xF2D13A : 0xF3F3F3);
    }
    if (!g_over && g_turn == 1) gui_fill(ox + g_hover * CELL + 24, oy - 10, CELL - 48, 6, 0xE0483E);
    if (ui_button(ox, oy + C4H * CELL + 14, 120, 32, "New game")) reset();
    ui_label(ox + 140, oy + C4H * CELL + 22, "Click a column, or use arrows + Enter", COL_DIM);
}

int main(void)
{
    if (gui_open(120, 40, C4W * CELL + 32, C4H * CELL + 110, "Connect Four") != 0) return 1;
    reset();
    while (!ui_closed()) {
        ui_pump();
        int k = ui.key;
        if (ui.mx >= 16 && ui.mx < 16 + C4W * CELL && ui.my >= 40 && ui.my < 40 + C4H * CELL) {
            int c = (ui.mx - 16) / CELL;
            if (c != g_hover) { g_hover = c; ui.dirty = 1; }
        }
        if (!g_over && g_turn == 1) {
            int col = -1;
            if (k == KEY_LEFT && g_hover > 0) { g_hover--; ui.dirty = 1; }
            else if (k == KEY_RIGHT && g_hover < C4W - 1) { g_hover++; ui.dirty = 1; }
            else if (k == '\n' || k == ' ') col = g_hover;
            else if (ui.click && ui.my >= 40 && ui.my < 40 + C4H * CELL) col = (ui.mx - 16) / CELL;
            if (col >= 0 && col < C4W && c4_drop(g_b, col, 1) >= 0) { finish_move(1); g_ai_at = uptime_ms() + 350; }
        } else if (!g_over && g_turn == 2 && uptime_ms() >= g_ai_at) {
            int c = c4_best(g_b, 2, 6);
            if (c >= 0) { c4_drop(g_b, c, 2); finish_move(2); } else { g_over = 3; ui.dirty = 1; }
        }
        if (ui.dirty) draw();
        app_yield();
    }
    return 0;
}

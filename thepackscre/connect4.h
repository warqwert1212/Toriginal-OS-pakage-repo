#ifndef CONNECT4_H
#define CONNECT4_H
#define C4W 7
#define C4H 6

static int c4_drop(unsigned char b[C4W * C4H], int col, int who)
{
    if (col < 0 || col >= C4W) return -1;
    for (int r = C4H - 1; r >= 0; r--) if (!b[r * C4W + col]) { b[r * C4W + col] = (unsigned char)who; return r; }
    return -1;
}
static int c4_win(const unsigned char b[C4W * C4H], int who)
{
    static const int d[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, -1 } };
    for (int r = 0; r < C4H; r++)
        for (int c = 0; c < C4W; c++)
            for (int k = 0; k < 4; k++) {
                int n = 0;
                for (; n < 4; n++) {
                    int rr = r + d[k][1] * n, cc = c + d[k][0] * n;
                    if (rr < 0 || rr >= C4H || cc < 0 || cc >= C4W || b[rr * C4W + cc] != who) break;
                }
                if (n == 4) return 1;
            }
    return 0;
}
static int c4_full(const unsigned char b[C4W * C4H])
{
    for (int c = 0; c < C4W; c++) if (!b[c]) return 0;
    return 1;
}
static int c4_score(const unsigned char b[C4W * C4H], int me)
{
    int s = 0;
    for (int r = 0; r < C4H; r++) if (b[r * C4W + 3] == me) s += 3; else if (b[r * C4W + 3]) s -= 3;
    return s;
}
static int c4_search(unsigned char b[C4W * C4H], int depth, int who, int me, int alpha, int beta)
{
    int other = who == 1 ? 2 : 1;
    if (c4_win(b, me)) return 1000 + depth;
    if (c4_win(b, me == 1 ? 2 : 1)) return -1000 - depth;
    if (depth == 0 || c4_full(b)) return c4_score(b, me);
    static const int order[C4W] = { 3, 2, 4, 1, 5, 0, 6 };
    int best = who == me ? -100000 : 100000;
    for (int i = 0; i < C4W; i++) {
        int col = order[i];
        if (b[col]) continue;
        int r = c4_drop(b, col, who);
        int v = c4_search(b, depth - 1, other, me, alpha, beta);
        b[r * C4W + col] = 0;
        if (who == me) { if (v > best) best = v; if (best > alpha) alpha = best; }
        else { if (v < best) best = v; if (best < beta) beta = best; }
        if (alpha >= beta) break;
    }
    return best;
}
static int c4_best(unsigned char b[C4W * C4H], int me, int depth)
{
    static const int order[C4W] = { 3, 2, 4, 1, 5, 0, 6 };
    int best = -1, bv = -100000;
    for (int i = 0; i < C4W; i++) {
        int col = order[i];
        if (b[col]) continue;
        int r = c4_drop(b, col, me);
        int v = c4_search(b, depth - 1, me == 1 ? 2 : 1, me, -100000, 100000);
        b[r * C4W + col] = 0;
        if (v > bv) { bv = v; best = col; }
    }
    return best;
}
#endif

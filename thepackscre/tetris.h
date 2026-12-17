#ifndef TETRIS_H
#define TETRIS_H
#define TW 10
#define TH 20

static const unsigned short TT_SHAPES[7][4] = {
    { 0x0F00, 0x2222, 0x00F0, 0x4444 },
    { 0x6600, 0x6600, 0x6600, 0x6600 },
    { 0x4E00, 0x4640, 0x0E40, 0x4C40 },
    { 0x6C00, 0x4620, 0x06C0, 0x8C40 },
    { 0xC600, 0x2640, 0x0C60, 0x4C80 },
    { 0x8E00, 0x6440, 0x0E20, 0x44C0 },
    { 0x2E00, 0x4460, 0x0E80, 0xC440 },
};

static int tt_fits(const unsigned char b[TH][TW], int piece, int rot, int x, int y)
{
    unsigned short s = TT_SHAPES[piece][rot & 3];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++) {
            if (!((s >> (15 - (r * 4 + c))) & 1)) continue;
            int bx = x + c, by = y + r;
            if (bx < 0 || bx >= TW || by >= TH) return 0;
            if (by >= 0 && b[by][bx]) return 0;
        }
    return 1;
}

static void tt_lock(unsigned char b[TH][TW], int piece, int rot, int x, int y)
{
    unsigned short s = TT_SHAPES[piece][rot & 3];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (((s >> (15 - (r * 4 + c))) & 1) && y + r >= 0 && y + r < TH && x + c >= 0 && x + c < TW) b[y + r][x + c] = (unsigned char)(piece + 1);
}

static int tt_clear(unsigned char b[TH][TW])
{
    int cleared = 0;
    for (int r = TH - 1; r >= 0;) {
        int full = 1;
        for (int c = 0; c < TW; c++) if (!b[r][c]) { full = 0; break; }
        if (!full) { r--; continue; }
        for (int k = r; k > 0; k--) for (int c = 0; c < TW; c++) b[k][c] = b[k - 1][c];
        for (int c = 0; c < TW; c++) b[0][c] = 0;
        cleared++;
    }
    return cleared;
}
#endif

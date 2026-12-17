#ifndef GAME2048_H
#define GAME2048_H
/* 4x4 board of exponents (0 empty, 1 = 2, 2 = 4 ...). dir: 0 left 1 right 2 up 3 down. Returns points gained, -1 if nothing moved. */
static int g2048_move(unsigned char b[16], int dir)
{
    int gained = 0, moved = 0;
    for (int line = 0; line < 4; line++) {
        int idx[4];
        for (int i = 0; i < 4; i++) {
            if (dir == 0) idx[i] = line * 4 + i;
            else if (dir == 1) idx[i] = line * 4 + 3 - i;
            else if (dir == 2) idx[i] = i * 4 + line;
            else idx[i] = (3 - i) * 4 + line;
        }
        unsigned char t[4] = { 0, 0, 0, 0 };
        int n = 0, merged_last = 0;
        for (int i = 0; i < 4; i++) {
            unsigned char v = b[idx[i]];
            if (!v) continue;
            if (n && t[n - 1] == v && !merged_last) { t[n - 1]++; gained += 1 << t[n - 1]; merged_last = 1; }
            else { t[n++] = v; merged_last = 0; }
        }
        for (int i = 0; i < 4; i++) {
            if (b[idx[i]] != t[i]) moved = 1;
            b[idx[i]] = t[i];
        }
    }
    return moved ? gained : -1;
}
static int g2048_can_move(const unsigned char b[16])
{
    for (int i = 0; i < 16; i++) {
        if (!b[i]) return 1;
        if ((i & 3) < 3 && b[i] == b[i + 1]) return 1;
        if (i < 12 && b[i] == b[i + 4]) return 1;
    }
    return 0;
}
#endif

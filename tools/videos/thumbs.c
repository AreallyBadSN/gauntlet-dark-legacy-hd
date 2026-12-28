#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mpv.h"
static u8 F[FRAME] __attribute__((aligned(32)));
static u32 be(const u8* p) { return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
/* thumbs file.hd thumbs.out audio.out : per film frame 160x120 Y,U,V means; the sound as it is played */
int main(int c, char** v) {
    FILE* f = fopen(v[1], "rb"); fseek(f, 0, 2); long n = ftell(f), o = 0xA000; rewind(f); u8* b; posix_memalign((void**)&b, 32, n + 64); if (fread(b, 1, n, f) != n) return 2;
    FILE *t = fopen(v[2], "wb"), *a = fopen(v[3], "wb"); mpv* m = calloc(1, sizeof(mpv)); u32 frames = be(b + 32), k = 0; static u8 T[3][120][160]; mpv_init(m, F);
    while (o < n) {
        const u8* r = b + o; u32 z = be(r), au = be(r + 4), vi = be(r + 8), no = be(r + 12); int x, y, i, j;
        if (no == ~0u) { o += z; continue; }
        if (no != k) { printf("frame number %u instead of %u\n", no, k); return 1; }
        mpv_picture(m, r + 32); if (m->err) { printf("error %d in frame %u\n", m->err, k); return 1; }
        for (y = 0; y < 120; y++) for (x = 0; x < 160; x++) {
            int s = 0, u = 0, w = 0; const u8* p = MPV_Y(m) + m->yo[x] + 2 * y * YS; for (i = 0; i < 32; i++) s += p[i]; p += YS; for (i = 0; i < 32; i++) s += p[i];
            p = MPV_C(m) + m->co[x >> 1] + y * CS + (x & 1) * 4; for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) { u += p[i * 8 + j]; w += p[2 * CH + i * 8 + j]; }
            T[0][y][x] = s / 64; T[1][y][x] = u / 16; T[2][y][x] = w / 16;
        }
        fwrite(T, 1, sizeof T, t); fwrite(r + 32 + ((vi + 31) & ~31u), 1, au, a); k++; o += z;
    }
    printf("%u of %u frames\n", k, frames); return k != frames;
}

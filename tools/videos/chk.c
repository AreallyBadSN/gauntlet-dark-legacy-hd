#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "mpv.h"
extern s32 st_up, st_dn, st_h;
static u8 F[FRAME] __attribute__((aligned(32))), lin[PW*PH*3/2], ref[PW*PH*3/2];
int main(int c, char** v) {      /* chk pics.bin ref.yuv : pics.bin = u32le size + payload ...; compares with ffmpeg's pictures */
    FILE* f = fopen(v[1], "rb"); FILE* g = c > 2 ? fopen(v[2], "rb") : 0; mpv* m = calloc(1, sizeof(mpv)); unsigned z; long n = 0, bad = 0; double t = 0;
    static u8 b[1 << 20] __attribute__((aligned(32))); mpv_init(m, F);
    while (fread(&z, 4, 1, f) == 1) {
        memset(b, 0, sizeof b); if (fread(b, 1, z, f) != z) return 2;
        double t0 = clock(); mpv_picture(m, b); t += clock() - t0;
        if (m->err) { printf("picture %ld error %d\n", n, m->err); return 1; }
        if (g) {
            u8* q = lin; int p, x, y;
            for (p = 0; p < 3; p++) {
                int w = p ? PW / 2 : PW, h = p ? PH / 2 : PH, st = p ? CS : YS; const u8* a = p ? MPV_C(m) + (p - 1) * 2 * CH : MPV_Y(m);
                for (y = 0; y < h; y++) for (x = 0; x < w; x++) *q++ = a[(p ? m->co : m->yo)[x >> 3] + (y >> 2) * st + (y & 3) * 8 + (x & 7)];
            }
            if (fread(ref, 1, sizeof ref, g) != sizeof ref) { printf("reference too short at %ld\n", n); return 1; }
            if (memcmp(ref, lin, sizeof ref)) { if (!bad) { long i = 0; while (ref[i] == lin[i]) i++; printf("picture %ld differs at %ld\n", n, i); } bad++; }
        }
        n++;
    }
    printf("%ld pictures, %ld differ, vectors up %.1f down %.1f sideways %.1f, %.2f ms each\n", n, bad, -st_up / 2., st_dn / 2., st_h / 2., t / CLOCKS_PER_SEC * 1000 / n);
    return bad != 0;
}

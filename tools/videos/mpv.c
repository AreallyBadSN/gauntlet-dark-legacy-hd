#include "mpv.h"
#include "tab.h"
#ifdef __PPC__
#define LD32(p) (*(const u32*)(p))
#define ST32(p,v) (*(u32*)(p) = (v))
#else
static inline u32 LD32(const void* p) { u32 v; __builtin_memcpy(&v, p, 4); return __builtin_bswap32(v); }
static inline void ST32(void* p, u32 v) { v = __builtin_bswap32(v); __builtin_memcpy(p, &v, 4); }
#endif
#define PEEK(m) (LD32((m)->b + ((m)->bp >> 3)) << ((m)->bp & 7))
static inline u32 bits(mpv* m, s32 n) { u32 v = PEEK(m) >> (32 - n); m->bp += n; return v; }

void mpv_init(mpv* m, u8* mem) {
    s32 i; u32* p = (u32*)mem;
    m->mem = mem; m->pos = 0; m->err = 0;
    for (i = 0; i < 64; i++) { m->qi[i] = QI[i]; m->qn[i] = 16; m->blk[i] = 0; }
    for (i = 0; i < MBW * 2 + 4; i++) { s32 c = i < MBW * 2 ? i : MBW * 2 - 1; m->yo[i] = c < MBW ? c * 32 : YH + (c - MBW) * 32; }
    for (i = 0; i < MBW + 4; i++) { s32 c = i < MBW ? i : MBW - 1; m->co[i] = c < MBW / 2 ? c * 32 : CH + (c - MBW / 2) * 32; }
    for (i = 0; i < 2 * YH / 4; i++) *p++ = 0;
    for (i = 0; i < 4 * CH / 4; i++) *p++ = 0x80808080;
}

/* ---- prediction: w tiles wide, h rows high (8 or 16), from position x,y (half pixels) */
#define M1 0x7F7F7F7Fu
#define M2 0x00FF00FFu
#define AVG(a,b) (((a) | (b)) - (((a) ^ (b)) >> 1 & M1))
static void pred(mpv* m, const u8* s, u8* d, const u32* off, s32 tc, s32 row, u32 stride, s32 x, s32 y, s32 w, s32 h) {
    s32 ix = x >> 1, iy = y >> 1, fx = x & 1, fy = y & 1, i, j, k; const u32* o = off + (ix >> 3); const u8* t;
    d += (row >> 2) * stride; s += (iy >> 2) * stride; h >>= 2;
    if (!(x & 15) && !(y & 7)) {              /* whole tiles */
        for (i = 0; i < w; i++) {
            const u32* a = (const u32*)(s + o[i]); u32* b = (u32*)(d + off[tc + i]);
            for (j = 0; j < h; j++, a += stride / 4, b += stride / 4) {
                u32 v0 = a[0], v1 = a[1], v2 = a[2], v3 = a[3];
                b[0] = v0; b[1] = v1; b[2] = v2; b[3] = v3; v0 = a[4]; v1 = a[5]; v2 = a[6]; v3 = a[7]; b[4] = v0; b[5] = v1; b[6] = v2; b[7] = v3;
            }
        }
        return;
    }
    k = ((iy & 3) + fy + 3) >> 2;             /* one more row of tiles? */
    {   /* gather all rows of the tiles that are touched: 24 bytes per row */
        s32 e = (ix & 7) + fx ? w : w - 1, n = h + k;
        for (i = 0; i <= e; i++) {
            const u32* a = (const u32*)(s + o[i]); u32* q = m->tmp + 2 * i;
            for (j = 0; j < n; j++, a += stride / 4, q += 24) {
                u32 v0 = a[0], v1 = a[1], v2 = a[2], v3 = a[3];
                q[0] = v0; q[1] = v1; q[6] = v2; q[7] = v3; v0 = a[4]; v1 = a[5]; v2 = a[6]; v3 = a[7]; q[12] = v0; q[13] = v1; q[18] = v2; q[19] = v3;
            }
        }
    }
    t = (const u8*)m->tmp + (iy & 3) * 24 + (ix & 7);
    for (i = 0; i < 2 * w; i++, t += 4) {     /* columns of four pixels */
        const u8* p = t; u8* q = d + off[tc + (i >> 1)] + (i & 1) * 4;
        if (!fy) {
            if (!fx) for (j = 0; j < h; j++, p += 96, q += stride) {
                u32 a = LD32(p), b = LD32(p + 24), c = LD32(p + 48), e = LD32(p + 72);
                ST32(q, a); ST32(q + 8, b); ST32(q + 16, c); ST32(q + 24, e);
            } else for (j = 0; j < h; j++, p += 96, q += stride) {
                u32 a = LD32(p), b = LD32(p + 1); ST32(q, AVG(a, b)); a = LD32(p + 24); b = LD32(p + 25); ST32(q + 8, AVG(a, b));
                a = LD32(p + 48); b = LD32(p + 49); ST32(q + 16, AVG(a, b)); a = LD32(p + 72); b = LD32(p + 73); ST32(q + 24, AVG(a, b));
            }
        } else if (!fx) {
            u32 a = LD32(p), b;
            for (j = 0; j < h; j++, p += 96, q += stride) {
                b = LD32(p + 24); ST32(q, AVG(a, b)); a = LD32(p + 48); ST32(q + 8, AVG(a, b));
                b = LD32(p + 72); ST32(q + 16, AVG(a, b)); a = LD32(p + 96); ST32(q + 24, AVG(a, b));
            }
        } else {
            u32 a = LD32(p), b = LD32(p + 1), l0 = (a & M2) + (b & M2), h0 = (a >> 8 & M2) + (b >> 8 & M2), l1, h1;
#define STEP(P, Q, L0, H0, L1, H1) a = LD32(P); b = LD32((P) + 1); L1 = (a & M2) + (b & M2) + 0x00020002; H1 = (a >> 8 & M2) + (b >> 8 & M2) + 0x00020002; \
            ST32(Q, (L0 + L1) >> 2 & M2 | ((H0 + H1) << 6 & ~M2)); L1 -= 0x00020002; H1 -= 0x00020002
            for (j = 0; j < h; j++, p += 96, q += stride) {
                STEP(p + 24, q, l0, h0, l1, h1); STEP(p + 48, q + 8, l1, h1, l0, h0); STEP(p + 72, q + 16, l0, h0, l1, h1); STEP(p + 96, q + 24, l1, h1, l0, h0);
            }
        }
    }
}
static void predict(mpv* m, s32 mx, s32 my, s32 h, s32 v) {
    s32 ch = h / 2, cv = v / 2;
    pred(m, m->ry, m->cy, m->yo, mx * 2, my * 16, YS, mx * 32 + h, my * 32 + v, 2, 16);
    pred(m, m->rc, m->cc, m->co, mx, my * 8, CS, mx * 16 + ch, my * 16 + cv, 1, 8);
    pred(m, m->rc + 2 * CH, m->cc + 2 * CH, m->co, mx, my * 8, CS, mx * 16 + ch, my * 16 + cv, 1, 8);
}

/* ---- inverse DCT, bit for bit like FFmpeg's simple_idct (8 bit) */
#define W1 22725
#define W2 21407
#define W3 19266
#define W4 16383
#define W5 12873
#define W6 8867
#define W7 4520
static inline s32 clip(s32 v) { return (v & ~255) ? (~v >> 31) & 255 : v; }
static void rows(s32* r, s32 n) {                 /* n: rows that hold something */
    s32 a0, a1, a2, a3, b0, b1, b2, b3;
    for (; n; n >>= 1, r += 8) {
        s32 c1, c2, c3, c4, c5, c6, c7;
        if (!(n & 1)) continue;
        c1 = r[1]; c2 = r[2]; c3 = r[3]; c4 = r[4]; c5 = r[5]; c6 = r[6]; c7 = r[7];
        if (!(c1 | c2 | c3 | c4 | c5 | c6 | c7)) { a0 = (s16)(r[0] * 8); r[0] = r[1] = r[2] = r[3] = r[4] = r[5] = r[6] = r[7] = a0; continue; }
        a0 = W4 * r[0] + (1 << 10); a1 = a0; a2 = a0; a3 = a0;
        a0 += W2 * c2; a1 += W6 * c2; a2 -= W6 * c2; a3 -= W2 * c2;
        b0 = W1 * c1 + W3 * c3; b1 = W3 * c1 - W7 * c3; b2 = W5 * c1 - W1 * c3; b3 = W7 * c1 - W5 * c3;
        if (c4 | c5 | c6 | c7) {
            a0 += W4 * c4 + W6 * c6; a1 += -W4 * c4 - W2 * c6; a2 += -W4 * c4 + W2 * c6; a3 += W4 * c4 - W6 * c6;
            b0 += W5 * c5 + W7 * c7; b1 += -W1 * c5 - W5 * c7; b2 += W7 * c5 + W3 * c7; b3 += W3 * c5 - W1 * c7;
        }
        r[0] = (a0 + b0) >> 11; r[7] = (a0 - b0) >> 11; r[1] = (a1 + b1) >> 11; r[6] = (a1 - b1) >> 11;
        r[2] = (a2 + b2) >> 11; r[5] = (a2 - b2) >> 11; r[3] = (a3 + b3) >> 11; r[4] = (a3 - b3) >> 11;
    }
}
/* columns, straight into the picture. used: rows that hold something; add: 0 = write, 1 = add to what is there */
#define COL(n) \
        s32 c1 = c[8], c2 = c[16], c3 = c[24], a0 = W4 * (c[0] + ((1 << 19) / W4)), a1 = a0, a2 = a0, a3 = a0, b0, b1, b2, b3; \
        a0 += W2 * c2; a1 += W6 * c2; a2 -= W6 * c2; a3 -= W2 * c2; \
        b0 = W1 * c1 + W3 * c3; b1 = W3 * c1 - W7 * c3; b2 = W5 * c1 - W1 * c3; b3 = W7 * c1 - W5 * c3; \
        if (n) { \
            s32 c4 = c[32], c5 = c[40], c6 = c[48], c7 = c[56]; \
            a0 += W4 * c4 + W6 * c6; a1 += -W4 * c4 - W2 * c6; a2 += -W4 * c4 + W2 * c6; a3 += W4 * c4 - W6 * c6; \
            b0 += W5 * c5 + W7 * c7; b1 += -W1 * c5 - W5 * c7; b2 += W7 * c5 + W3 * c7; b3 += W3 * c5 - W1 * c7; \
        }
static void put(u8* d, u32 stride, s32* c, s32 hi) {
    s32 i, v; u8* e = d + stride;
    for (i = 0; i < 8; i++, c++, d++, e++) {
        COL(hi)
        v = (a0 + b0) >> 20; d[0] = clip(v); v = (a1 + b1) >> 20; d[8] = clip(v); v = (a2 + b2) >> 20; d[16] = clip(v); v = (a3 + b3) >> 20; d[24] = clip(v);
        v = (a3 - b3) >> 20; e[0] = clip(v); v = (a2 - b2) >> 20; e[8] = clip(v); v = (a1 - b1) >> 20; e[16] = clip(v); v = (a0 - b0) >> 20; e[24] = clip(v);
    }
}
static void add(u8* d, u32 stride, s32* c, s32 hi) {
    s32 i, v; u8* e = d + stride;
    for (i = 0; i < 8; i++, c++, d++, e++) {
        COL(hi)
        v = d[0] + ((a0 + b0) >> 20); d[0] = clip(v); v = d[8] + ((a1 + b1) >> 20); d[8] = clip(v); v = d[16] + ((a2 + b2) >> 20); d[16] = clip(v); v = d[24] + ((a3 + b3) >> 20); d[24] = clip(v);
        v = e[0] + ((a3 - b3) >> 20); e[0] = clip(v); v = e[8] + ((a2 - b2) >> 20); e[8] = clip(v); v = e[16] + ((a1 - b1) >> 20); e[16] = clip(v); v = e[24] + ((a0 - b0) >> 20); e[24] = clip(v);
    }
}
/* only the first row holds something: all rows of the result are alike */
static void flat(u8* d, u32 stride, const s32* c, s32 intra) {
    s32 i, k, v[8], t; u32 x, y;
    for (i = 0; i < 8; i++) v[i] = (W4 * (c[i] + ((1 << 19) / W4))) >> 20;
    if (intra) {
        x = clip(v[0]) << 24 | clip(v[1]) << 16 | clip(v[2]) << 8 | clip(v[3]); y = clip(v[4]) << 24 | clip(v[5]) << 16 | clip(v[6]) << 8 | clip(v[7]);
        for (k = 0; k < 2; k++, d += stride) { ST32(d, x); ST32(d + 4, y); ST32(d + 8, x); ST32(d + 12, y); ST32(d + 16, x); ST32(d + 20, y); ST32(d + 24, x); ST32(d + 28, y); }
        return;
    }
    for (i = 0; i < 8; i++, d++) {
        u8* e = d + stride; s32 z = v[i];
        if (!z) continue;
        t = d[0] + z; d[0] = clip(t); t = d[8] + z; d[8] = clip(t); t = d[16] + z; d[16] = clip(t); t = d[24] + z; d[24] = clip(t);
        t = e[0] + z; e[0] = clip(t); t = e[8] + z; e[8] = clip(t); t = e[16] + z; e[16] = clip(t); t = e[24] + z; e[24] = clip(t);
    }
}
static void single(u8* d, u32 stride, s32 c, s32 intra) {     /* one value for the whole block */
    s32 v = (W4 * ((s16)(c * 8) + ((1 << 19) / W4))) >> 20, k, j; u32 x;
    if (intra) {
        x = clip(v) * 0x01010101u;
        for (k = 0; k < 2; k++, d += stride) { ST32(d, x); ST32(d + 4, x); ST32(d + 8, x); ST32(d + 12, x); ST32(d + 16, x); ST32(d + 20, x); ST32(d + 24, x); ST32(d + 28, x); }
        return;
    }
    if (!v) return;
    {   /* four pixels at once, with saturation; darker = brighter on the inverted picture */
        u32 n = v < 0 ? ~0u : 0, a = (u32)(v < 0 ? -v : v); a = (a > 255 ? 255 : a) * 0x00010001u;
        for (k = 0; k < 2; k++, d += stride) for (j = 0; j < 8; j++) {
            u32 p = LD32(d + 4 * j) ^ n, l = (p & M2) + a, h = (p >> 8 & M2) + a, o;
            o = l >> 8 & 0x00010001; l |= (o << 8) - o; o = h >> 8 & 0x00010001; h |= (o << 8) - o;
            p = (l & M2) | (h & M2) << 8; ST32(d + 4 * j, p ^ n);
        }
    }
}
static void clear(s32* b, u32 used) {
    for (; used; used >>= 1, b += 8) if (used & 1) b[0] = b[1] = b[2] = b[3] = b[4] = b[5] = b[6] = b[7] = 0;
}
static void block(mpv* m, s32 k, s32 intra, u8* d, u32 stride) {
    s32* b = m->blk; s32 n = 0, used = 0, q = m->q, lv; const u8* qm = m->qn; u32 bp, e, w; const u8* base = m->b;
    if (intra) {
        s32 c = k > 3 ? k - 3 : 0, z, v; e = PEEK(m);
        e = c ? T_dc[e >> 24] : T_dl[e >> 25]; m->bp += e >> 8; z = e & 255;
        if (z) { v = bits(m, z); if (!(v >> (z - 1))) v -= (1 << z) - 1; m->dc[c] += v; }
        b[0] = m->dc[c] * 8; n = 1; used = 1; qm = m->qi;
    }
    bp = m->bp;
    for (;;) {
        w = LD32(base + (bp >> 3)) << (bp & 7);
        if (n == 0 && w >> 31) e = 2 << 16 | 1;                          /* first coefficient: 1s */
        else { e = T_c1[w >> 22]; if (!e) e = T_c2[(w >> 16) & 511]; if ((e & 0xFFFF) == 0xFF00) { bp += 2; break; } }
        if (!e) { m->err = 1; break; }
        if (e == 6 << 16) {                                             /* escape */
            n += w >> 20 & 63; lv = (s32)(w << 12) >> 24; bp += 20;
            if (lv == 0) { lv = LD32(base + (bp >> 3)) << (bp & 7) >> 24; bp += 8; }
            else if (lv == -128) { lv = (s32)(LD32(base + (bp >> 3)) << (bp & 7) >> 24) - 256; bp += 8; }
            if (n > 63) { m->err = 2; break; }
            { s32 z = ZZ[n], a = lv < 0 ? -lv : lv; a = intra ? (a * q * qm[z]) >> 3 : ((2 * a + 1) * q * qm[z]) >> 4; a = (a - 1) | 1; b[z] = lv < 0 ? -a : a; used |= 1 << (z >> 3); }
        } else {
            u32 l = e >> 16; s32 z, a;
            n += e >> 8 & 255; bp += l;
            if (n > 63) { m->err = 3; break; }
            z = ZZ[n]; a = e & 255; a = intra ? (a * q * qm[z]) >> 3 : ((2 * a + 1) * q * qm[z]) >> 4; a = (a - 1) | 1;
            b[z] = (w >> (32 - l) & 1) ? -a : a; used |= 1 << (z >> 3);
        }
        n++;
    }
    m->bp = bp;
    if (!intra && !used) return;
    if (n == 1 && (used & 1) && b[0] | intra) {      /* nothing but the first value */
        single(d, stride, b[0], intra); b[0] = 0; return;
    }
    rows(b, used);
    if (used == 1) flat(d, stride, b, intra);
    else if (intra) put(d, stride, b, used >> 4);
    else add(d, stride, b, used >> 4);
    clear(b, used);
}
static s32 vec(mpv* m, s32 v) {
    u32 e = T_mv[PEEK(m) >> 21]; s32 c = (s32)(e & 255) - 64, f = m->fsz, d, lim = 16 << f;
    m->bp += e >> 8; d = c;
    if (c && f) { d = (((c < 0 ? -c : c) - 1) << f) + (s32)bits(m, f) + 1; if (c < 0) d = -d; }
    v += d; if (v >= lim) v -= 2 * lim; else if (v < -lim) v += 2 * lim;
    return v;
}
#ifdef STAT
s32 st_up, st_dn, st_h;
#endif
static void slice(mpv* m, s32 my) {            /* two rows of macroblocks */
    s32 a = -1, t, intra, k, cbp, first = 1, last = my + 1; u32 e;
    m->mh = m->mv = 0; m->dc[0] = m->dc[1] = m->dc[2] = 128; m->q = bits(m, 5);
    while (bits(m, 1)) m->bp += 8;
    while (PEEK(m) >> 9) {
        s32 inc = 0, n;
        for (;;) { e = T_ai[PEEK(m) >> 21]; if (!e) { m->err = 4; return; } m->bp += e >> 8; e &= 255; if (e == 34) continue; if (e == 35) { inc += 33; continue; } inc += e; break; }
        if (inc > 1) { m->dc[0] = m->dc[1] = m->dc[2] = 128; m->mh = m->mv = 0; }
        if (first && inc != 1) { m->err = 5; return; }
        first = 0;
        for (n = inc; ; n--) {
            if (++a == MBW) { a = 0; if (++my > last) { m->err = 5; return; } }
            if (n == 1) break;
            predict(m, a, my, 0, 0);
        }
        e = PEEK(m); e = m->type == 1 ? T_ti[e >> 30] : T_tp[e >> 26]; if (!e) { m->err = 7; return; }
        m->bp += e >> 8; t = e & 255; intra = t & 1;
        if (t & 16) m->q = bits(m, 5);
        if (intra) { m->mh = m->mv = 0; }
        else {
            m->dc[0] = m->dc[1] = m->dc[2] = 128;
            if (t & 8) { m->mh = vec(m, m->mh); m->mv = vec(m, m->mv); } else m->mh = m->mv = 0;
#ifdef STAT
            if (m->mv < st_up) st_up = m->mv; if (m->mv > st_dn) st_dn = m->mv; if (m->mh > st_h) st_h = m->mh; if (-m->mh > st_h) st_h = -m->mh;
#endif
            predict(m, a, my, m->mh, m->mv);
        }
        cbp = intra ? 63 : 0;
        if (t & 2) { e = T_cbp[PEEK(m) >> 23]; m->bp += e >> 8; cbp = e & 255; }
        if (cbp) {
            u32 r = my * 4 * YS;
            for (k = 0; k < 4; k++) if (cbp & (32 >> k)) block(m, k, intra, m->cy + r + (k >> 1) * 2 * YS + m->yo[2 * a + (k & 1)], YS);
            r = my * 2 * CS + m->co[a];
            if (cbp & 2) block(m, 4, intra, m->cc + r, CS);
            if (cbp & 1) block(m, 5, intra, m->cc + 2 * CH + r, CS);
        }
        if (m->err) return;
    }
    if (a != MBW - 1 || my != last) m->err = 6;
}
s32 mpv_picture(mpv* m, const u8* p) {
    const u32* t = (const u32*)(p + 4); s32 i;
    m->err = 0; m->type = p[0];
    if (!m->type) return 0;
    m->fsz = p[1]; m->ry = MPV_Y(m); m->rc = MPV_C(m); m->pos ^= 1; m->cy = MPV_Y(m); m->cc = MPV_C(m);
    m->b = p;
    for (i = 0; i < SLICES; i++) {                /* moving up: from the top; moving down: from the bottom */
        s32 r = m->pos ? SLICES - 1 - i : i;
        m->bp = (r ? LD32(t + r - 1) : 4 + 4 * SLICES) * 8;
        slice(m, 2 * r);
        if (m->err) break;
    }
    return 1;
}

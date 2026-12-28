/* sDrawGeom spends about 300 steps on every corner point. This does the same work in about 90:
 * read the point, turn it, light it, put it in the list that pbDrawVerts sends to the graphics chip.
 * Mirror-like surfaces (environment maps) still take the old way. Walls and floors carry their light in a second colour set. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int s32; typedef short s16; typedef signed char s8; typedef float f32;
typedef struct { u32 c; f32 u, v, u2, v2, x, y, z; u8 kick, cull, pad[2]; } vtx;      /* 0x24 */
typedef struct { f32 pos[3], fall, col[4]; } plight;
#define ST ((f32*)0x802C5430)
#define OUT ((vtx*)(0x802C5430 + 0x1A8))
#define UVS ((f32*)(0x80128290 + 0xF0))
#define ACT (*(volatile u32*)0x80002FA4)       /* pictures between two frames of a moving model */
#define PRELIT (*(u8*)0x80345040)
#define COLOURS (*(const u8**)0x8010D3D0)       /* second colour set of this strip */
#define NL (*(u32*)0x80345044)
#define NLC (*(s32*)0x80345048)
#define ZB (*(f32*)0x8034506C)
extern void an_vtx(f32* pos, u32 v, u32* data);
static const f32 T[32] = { -15/15.f,-14/15.f,-13/15.f,-12/15.f,-11/15.f,-10/15.f,-9/15.f,-8/15.f,-7/15.f,-6/15.f,-5/15.f,-4/15.f,-3/15.f,-2/15.f,-1/15.f,0,
    1/15.f,2/15.f,3/15.f,4/15.f,5/15.f,6/15.f,7/15.f,8/15.f,9/15.f,10/15.f,11/15.f,12/15.f,13/15.f,14/15.f,15/15.f,16/15.f };
static inline u32 le16(const u8* p) { return __builtin_bswap16(*(const u16*)p); }
static inline f32 cl(f32 a) { a = a < 0 ? 0 : a; return a > 255 ? 255 : a; }
void fast(const u8* p, const u8* n, const u8* t, u32 cnt, u32 pf, u32 cf, u32 flat, u32* data) {
    const f32 *M = (f32*)((u8*)ST + 0x1F88), *L = (f32*)((u8*)ST + 0x1FC8), *A = (f32*)((u8*)ST + 0x1F48), *B = (f32*)((u8*)ST + 0x1F78);
    f32 su = UVS[0] * (1 / 32768.f), sv = UVS[1] * (1 / 32768.f), ou = UVS[4], ov = UVS[5], dz = ZB * (-1 / 8388735.f);
    vtx* o = OUT; u32 v, act = ACT; f32 b[20]; const u8* k = PRELIT ? COLOURS : 0;
    for (v = 0; v < cnt; v++, o++) {
        f32 x, y, z, a, c, e, d, q[4]; u32 h = le16(n); s32 i, w[4]; n += 2;
        a = T[h & 31]; c = T[h >> 5 & 31]; e = T[h >> 10 & 31];
        if (pf == 0x6A) { x = (s8)p[0]; y = (s8)p[1]; z = (s8)p[2]; p += 3; }
        else if (pf == 0x69) { x = (s16)le16(p); y = (s16)le16(p + 2); z = (s16)le16(p + 4); p += 6; }
        else { x = (s32)__builtin_bswap32(*(u32*)p); y = (s32)__builtin_bswap32(*(u32*)(p + 4)); z = (s32)__builtin_bswap32(*(u32*)(p + 8)); p += 12; }
        if (act) {
            b[0] = x; b[1] = y; b[2] = z; b[16] = a; b[17] = c; b[18] = e; an_vtx(b, v, data);
            x = b[0]; y = b[1]; z = b[2]; a = b[16]; c = b[17]; e = b[18];
        }
        x *= 1 / 128.f; y *= 1 / 128.f; z *= 1 / 128.f;
        if (cf == 0x66) { o->u = t[0] * su + ou; o->v = t[1] * sv + ov; t += 2; }
        else {
            o->u = le16(t) * su + ou; o->v = le16(t + 2) * sv + ov;
            if (cf == 0x6D) { o->u2 = le16(t + 4) * (1 / 32768.f); o->v2 = le16(t + 6) * (1 / 32768.f); t += 4; }
            t += 4;
        }
        o->x = M[0] * x + M[1] * y + M[2] * z + M[3]; o->y = M[4] * x + M[5] * y + M[6] * z + M[7]; o->z = -(M[8] * x + M[9] * y + M[10] * z + M[11] + dz);
        if (k) {
            u32 m = le16(k); k += 2;
            q[0] = cl(B[0] * (s32)((m & 31) << 3)); q[1] = cl(B[1] * (s32)((m >> 2) & 0xF8)); q[2] = cl(B[2] * (s32)((m >> 7) & 0xF8)); q[3] = B[3];
        } else {
            d = L[0] * a + L[1] * c + L[2] * e; d = d < 0 ? 0 : d; d = d > 1 ? 1 : d;
            q[0] = cl(A[0] * d + B[0]); q[1] = cl(A[1] * d + B[1]); q[2] = cl(A[2] * d + B[2]); q[3] = A[3] * d + B[3];
        }
        if (NL) {
            const plight* l = (plight*)NL;
            for (i = NLC; i > 0; i--, l++) {
                f32 X = l->pos[0] - x, Y = l->pos[1] - y, Z = l->pos[2] - z, r = X * X + Y * Y + Z * Z, f = 1 - l->fall * r, g = X * a + Y * c + Z * e;
                if (g > 0 && f > 0) { g = g * l->col[3] * f / r; g = g > 1 ? 1 : g; q[0] += l->col[0] * g; q[1] += l->col[1] * g; q[2] += l->col[2] * g; }
            }
            q[0] = cl(q[0]); q[1] = cl(q[1]); q[2] = cl(q[2]);
        }
        for (i = 0; i < 4; i++) w[i] = (s32)q[i];
        o->c = w[0] << 24 | w[1] << 16 | w[2] << 8 | (w[3] & 255);
        flat = !(u8)flat; o->kick = h >> 15; o->cull = flat;
    }
}

/* pbDrawVerts: same output, but the address of the graphics pipe is set again for every point. Dolphin then knows it while it translates
 * the loop and writes straight into the pipe; with an address from outside the loop every single write is a slow detour. */
extern void GXSetCullMode(s32), GXBegin(s32, s32, s32);
#define CULL (*(s32*)0x8034503C)
#define CULLT ((s32*)0x801283B0)
#define VF (*(s32*)0x80345038)
void draw(s32 n, const vtx* v) {
    s32 c;
    if (n < 3) return;
    c = v->cull + 1; if (c != CULL) { CULL = c; GXSetCullMode(CULLT[c]); }
    GXBegin(0x98, 0, n);
    if (VF == 1) do {
        volatile f32* p; __asm__ volatile("lis %0,0xCC01" : "=b"(p)); p -= 0x2000;
        *p = v->x; *p = v->y; *p = v->z; *(volatile u32*)p = v->c; *p = v->u; *p = v->v; *p = v->u2; *p = v->v2; v++;
    } while (--n);
    else do {
        volatile f32* p; __asm__ volatile("lis %0,0xCC01" : "=b"(p)); p -= 0x2000;
        *p = v->x; *p = v->y; *p = v->z; *(volatile u32*)p = v->c; *p = v->u; *p = v->v; v++;
    } while (--n);
}

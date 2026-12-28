/* HD movie player for Gauntlet Dark Legacy (GUNE5D). Every HD movie file starts with this program; the patch in the game loads it
 * to a fixed address and calls hd_play with the opened file. Returns 1 when the movie was played, 0 when nothing was done. */
#include "mpv.h"
#define W(a) (*(volatile s32*)(a))
#define B(a) (*(volatile u8*)(a))
typedef struct { u32 cb[12]; u32 start, length, callback; } FILEINFO;
typedef struct { u32 d[8]; } TEXOBJ;
extern s32 DVDReadAsyncPrio(FILEINFO*, void*, s32, s32, void*, s32);
extern void* AllocHiMem(u32, u32); extern void ResetAllocTot(void);
extern void* memcpy(void*, const void*, u32); extern void* memset(void*, s32, u32);
extern void DCFlushRange(void*, u32), GXInvalidateTexAll(void), GXDrawDone(void), VIWaitForRetrace(void);
extern void SetMultiPassTextureParams(s32), SetCullMode(s32), SetPerspectiveMode(s32), SetViewportHeight(f32), SetVertexFormat(s32), fn_800C6AB4(s32);
extern void GXSetChanMatColor(s32, const void*), GXSetZMode(u32, u32, u32), GXBegin(u32, u32, u32);
extern void GXInitTexObj(TEXOBJ*, void*, u32, u32, u32, u32, u32, u32), GXLoadTexObj(TEXOBJ*, u32);
extern void GXSetNumTexGens(u32), GXSetTexCoordGen2(u32, u32, u32, u32, u32, u32), GXSetNumTevStages(u32), GXSetTevOrder(u32, u32, u32, u32);
extern void GXSetTevColorIn(u32, u32, u32, u32, u32), GXSetTevColorOp(u32, u32, u32, u32, u32, u32);
extern void GXSetTevAlphaIn(u32, u32, u32, u32, u32), GXSetTevAlphaOp(u32, u32, u32, u32, u32, u32);
extern void GXSetTevKColor(u32, const void*), GXSetTevKColorSel(u32, u32), GXSetTevKAlphaSel(u32, u32), GXSetTevOp(u32, u32);
extern void DEMOSwapBuffers(void), DEMODoneRender(void), sysResetService(void);
extern u32 pbPulseTime(void);
extern u8* G3DGetPadStatusBuffer(void);
extern void adsPoll(void), AudioStreamStop(void);
extern s32 sndCmd16(s32), sndCmd17(s32, s32), sndCmdA(s32, s32, s32, void*);
#define SECONDS W(0x80345150)          /* milliseconds, set by pbPulseTime */
#define REDRAW  B(0x80344A5D)
#define VOLUME  W(0x80343B4C)

#define RING  0x80000                  /* read-ahead buffer; no record crosses a multiple of its size */
#define ARING 0x20000                  /* sound waiting to be played */
#define ABUF  0xC000
#define BLOCK 0x8000
#define DATA  0xA000                   /* start of the records in the file */
typedef struct { u32 frames, rate, scale, audio, w, h, ring, bytes, start, need, pad[6]; } HDR;
/* filled in by the packer. start: place of the records on the disc, 0 = in this file; need: bytes to read before the movie starts */
extern const volatile HDR hdr;
typedef struct { u32 size, audio, video, no, pad[4]; } REC;    /* + picture (rounded up to 32) + sound; no = -1: filler */

static mpv M;
static FILEINFO* F;
static TEXOBJ T[2][6];
#define H hdr
static u8 *ring, *aring, *abuf;
static volatile u32 done, use;         /* bytes read; bytes used up */
static volatile s32 busy, fail;
static u32 total, len, ap, aw, ar, atotal, aoff, arem, areq; static s32 aon;

#ifdef DBG
u32 dbg[16];                           /* loops, pictures, decode ticks: sum, longest; loop ticks: longest; late, waited for data */
static inline u32 tick(void) { u32 v; __asm__ volatile("mftb %0" : "=r"(v)); return v; }
#define D(x) x
#else
#define D(x)
#endif
/* ---- reading, always one block ahead in the background */
static void next(void);
static void cb(s32 r, void* fi) { if (r < 0) fail = 1; else done += len; busy = 0; next(); }
static void next(void) {
    u32 n, e;
    if (busy || fail || done >= total) return;
    n = total - done; if (n > BLOCK) n = BLOCK;
    e = RING - (done & (RING - 1)); if (n > e) n = e;
    if (done + n - use > RING) return;
    busy = 1; len = n;
    if (!DVDReadAsyncPrio(F, ring + (done & (RING - 1)), n, DATA + done, cb, 2)) { busy = 0; fail = 1; }
}
/* ---- sound: copied out of the records as soon as they are there */
static void demux(void) {
    while (ap + 32 <= done) {
        REC* r = (REC*)(ring + (ap & (RING - 1))); u32 n = r->audio;
        if (ap + r->size > done) return;
        if (n) {
            const u8* s = (const u8*)r + 32 + ((r->video + 31) & ~31u); u32 o = aw & (ARING - 1), k = ARING - o;
            if (aw - ar + n > ARING) return;
            if (k > n) k = n;
            memcpy(aring + o, s, k); if (n > k) memcpy(aring, s + k, n - k);
            aw += n;
        }
        ap += r->size;
    }
}
static s32 sound(u32 n) {              /* n bytes into the transfer buffer */
    u32 o = ar & (ARING - 1), k = ARING - o;
    if (aw - ar < n) return 0;
    if (k > n) k = n;
    memcpy(abuf, aring + o, k); if (n > k) memcpy(abuf + k, aring, n - k);
    ar += n; return 1;
}
static void pump(void) {
    if (!aon) return;
    adsPoll();
    if (arem) {
        s32 n = (W(0x80320B10) - W(0x80320B28)) & ~15;     /* free room in the driver's ring */
        if (n > (s32)arem) n = arem;
        if (n > 0) arem -= sndCmd17((s32)(abuf + areq) - arem, n);
    }
    if (!arem) {
        areq = atotal - aoff; if (areq > ABUF) areq = ABUF;
        if (sound(areq)) { arem = areq; aoff += areq; }
    }
}
static void sound_start(void) {
    demux();
    if (!atotal) return;
    sndCmd16(ABUF);
    if (!sound(ABUF)) return;
    aon = 1; areq = 0; aoff = arem = ABUF;
    arem -= sndCmd17((s32)abuf, ABUF / 2); arem -= sndCmd17((s32)(abuf + ABUF / 2), ABUF / 2);
    areq = ABUF;
    pump();
    sndCmdA(VOLUME, 0, 1, (void*)0x80321328);
}
/* ---- picture: YCbCr to RGB in the texture stages, like the SDK's THP player */
static const u32 white = 0xFFFFFFFF, K[3] = { 0x0000E258, 0xB30000B6, 0xFF00FF80 };
#define FIFO8  (*(volatile u8*)0xCC008000)
#define FIFO32 (*(volatile u32*)0xCC008000)
#define FIFOF  (*(volatile f32*)0xCC008000)
static void bp(u32 v) { FIFO8 = 0x61; FIFO32 = v; }
static void setup(void) {
    s32 i;
    SetMultiPassTextureParams(0); SetCullMode(0); SetPerspectiveMode(0); SetViewportHeight(1.0f); SetVertexFormat(2); fn_800C6AB4(1);
    GXSetChanMatColor(4, &white); GXSetZMode(1, 6, 1);
    GXSetNumTexGens(2); GXSetTexCoordGen2(0, 1, 4, 60, 0, 125); GXSetTexCoordGen2(1, 1, 4, 60, 0, 125);
    GXSetNumTevStages(4);
    GXSetTevOrder(0, 1, 1, 255); GXSetTevColorIn(0, 15, 8, 14, 2); GXSetTevColorOp(0, 0, 0, 0, 0, 0); GXSetTevAlphaIn(0, 7, 4, 6, 1); GXSetTevAlphaOp(0, 1, 0, 0, 0, 0);
    GXSetTevOrder(1, 1, 2, 255); GXSetTevColorIn(1, 15, 8, 14, 0); GXSetTevColorOp(1, 0, 0, 1, 0, 0); GXSetTevAlphaIn(1, 7, 4, 6, 0); GXSetTevAlphaOp(1, 1, 0, 0, 0, 0);
    GXSetTevOrder(2, 0, 0, 255); GXSetTevColorIn(2, 15, 8, 12, 0); GXSetTevColorOp(2, 0, 0, 0, 1, 0); GXSetTevAlphaIn(2, 4, 7, 7, 0); GXSetTevAlphaOp(2, 0, 0, 0, 1, 0);
    GXSetTevOrder(3, 255, 255, 255); GXSetTevColorIn(3, 1, 0, 14, 15); GXSetTevColorOp(3, 0, 0, 0, 1, 0); GXSetTevAlphaIn(3, 7, 7, 7, 6); GXSetTevAlphaOp(3, 0, 0, 0, 1, 0);
    for (i = 0; i < 3; i++) GXSetTevKColor(i, &K[i]);
    GXSetTevKColorSel(0, 12); GXSetTevKAlphaSel(0, 28); GXSetTevKColorSel(1, 13); GXSetTevKAlphaSel(1, 29); GXSetTevKColorSel(3, 14); GXSetTevKAlphaSel(3, 0);
    bp(0xE20877A6); bp(0xE300078E); bp(0xE300078E); bp(0xE300078E);      /* C0 = -90, 0, -114, 135 */
}
static void restore(void) {            /* what the game's own start-up code sets once */
    GXSetTevKColor(0, (void*)0x803472B0); GXSetTevKColor(1, &white); GXSetTevKColor(2, &white);
    GXSetTevKColorSel(0, 6); GXSetTevKAlphaSel(0, 0); GXSetTevKColorSel(1, 6); GXSetTevKAlphaSel(1, 28); GXSetTevKColorSel(3, 6);
    bp(0xE20FF0FF); bp(0xE30FF0FF); bp(0xE30FF0FF); bp(0xE30FF0FF);
    GXSetTevOrder(3, 3, 3, 4); GXSetTevColorIn(3, 0, 0, 0, 0); GXSetTevColorOp(3, 0, 0, 0, 0, 0); GXSetTevAlphaIn(3, 0, 0, 0, 0); GXSetTevAlphaOp(3, 0, 0, 0, 0, 0);
    GXSetTevOrder(2, 255, 255, 4); GXSetTevOp(2, 4); GXSetTevAlphaIn(2, 7, 5, 0, 7); GXSetTevAlphaOp(2, 0, 0, 0, 1, 0);
    GXSetTexCoordGen2(1, 1, 5, 60, 0, 125); GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetTevOrder(0, 0, 0, 4); GXSetNumTexGens(1); GXSetTevOp(0, 0); GXSetTevColorOp(0, 0, 0, 1, 1, 0); GXSetTevColorIn(0, 15, 10, 8, 15); GXSetNumTevStages(1);
}
static void draw(void) {
    static const f32 X[2][6] = { { -1, 0, 0, 0, -1, -1 }, { 0, 1, 1, 1, 0, 0 } }, U[6] = { 0, 1, 1, 1, 0, 0 }, V[6] = { 1, 1, 0, 0, 0, 1 };
    s32 h, i;
    GXInvalidateTexAll();
    for (h = 0; h < 2; h++) {
        TEXOBJ* t = &T[M.pos][3 * h];
        GXLoadTexObj(t, 0); GXLoadTexObj(t + 1, 1); GXLoadTexObj(t + 2, 2);
        GXBegin(0x90, 0, 6);
        for (i = 0; i < 6; i++) { FIFOF = X[h][i]; FIFOF = 1 - 2 * V[i]; FIFOF = -0.5f; FIFOF = U[i]; FIFOF = V[i]; }
    }
}
/* Dolphin recognises a texture by a few samples; make sure that a new picture is never taken for an old one */
static u32 stamp_n; static s32 stamped;
static void stamp(void) {
    s32 h; u32 k;
    stamped ^= 1; k = 0x01010101 & ((stamp_n & 1) * 0xFF | (stamp_n >> 1 & 1) * 0xFF00 | (stamp_n >> 2 & 1) * 0xFF0000 | (stamp_n >> 3 & 1) * 0xFF000000u);
    for (h = 0; h < 2; h++) {
        *(u32*)(MPV_Y(&M) + h * YH) ^= k; *(u32*)(MPV_C(&M) + h * CH) ^= k; *(u32*)(MPV_C(&M) + (2 + h) * CH) ^= k;
    }
}
static s32 picture(void) {             /* the next picture: 1 = shown, 0 = not there yet, -1 = end */
    REC* r;
    for (;;) {
        if (use >= total) return -1;
        r = (REC*)(ring + (use & (RING - 1)));
        if (use + 32 > done || use + r->size > done || use >= ap) return fail ? -1 : 0;
        if (r->no != ~0u) break;
        use += r->size;
    }
    if (((u8*)r)[32]) {
        GXDrawDone();                  /* the graphics chip still reads the last picture */
        if (stamped) stamp();
        D(u32 q = tick();) mpv_picture(&M, (u8*)r + 32); D(q = tick() - q; dbg[1]++; dbg[2] += q; if (q > dbg[3]) dbg[3] = q; if (M.err) dbg[7]++;)
        stamp_n++; stamp();
        DCFlushRange(MPV_Y(&M), 2 * YH - YM); DCFlushRange(MPV_C(&M), 4 * CH - CM);
    }
    use += r->size;
    return 1;
}
s32 hd_play(FILEINFO* file) {
    u8 old[48]; u8 *mem, *pad; s32 i, j, stop = 0; u32 last, now, t = 0, n = 0;
    extern u8 __bss_start[], __bss_end[];
    memset(__bss_start, 0, (u32)(__bss_end - __bss_start));
    if (H.w != PW || H.h != PH || H.ring != RING) return 0;
    F = file; total = H.bytes; atotal = H.audio;
    if (H.start) { F->start = H.start - DATA; F->length = DATA + total; }
    mem = AllocHiMem(FRAME + RING + ARING + ABUF, 0);
    ring = mem + FRAME; aring = ring + RING; abuf = aring + ARING;
    mpv_init(&M, mem); DCFlushRange(mem, FRAME);
    for (i = 0; i < 2; i++) for (j = 0; j < 2; j++) {
        M.pos = i;
        GXInitTexObj(&T[i][3 * j], MPV_Y(&M) + j * YH, PW / 2, PH, 1, 0, 0, 0);
        GXInitTexObj(&T[i][3 * j + 1], MPV_C(&M) + j * CH, PW / 4, PH / 2, 1, 0, 0, 0);
        GXInitTexObj(&T[i][3 * j + 2], MPV_C(&M) + (2 + j) * CH, PW / 4, PH / 2, 1, 0, 0, 0);
    }
    M.pos = 0;
    next();
    while (!fail && done < total && done < H.need) VIWaitForRetrace();
    setup();
    pad = G3DGetPadStatusBuffer(); memcpy(old, pad, 48);
    sound_start();
    pbPulseTime(); last = SECONDS;
    while (stop < 3) {
        if (stop) stop++;
        next(); demux();
        /* the picture that belongs to this moment; when late, at most two at once */
        j = 0;
        for (i = 0; i < 2 && t * H.rate >= (n + 1) * (H.scale * 1000); i++) {
            j = picture();
            D(if (i) dbg[5]++; if (!j) dbg[6]++;)
            if (j <= 0) break;
            n++;
        }
        if (j < 0 && (fail || t * H.rate > H.frames * (H.scale * 1000))) break;    /* over, or the disc cannot be read */
        if (REDRAW) { setup(); REDRAW = 0; }
        sysResetService();
        for (i = 0; i < 4; i++) {
            u8 *a = pad + 12 * i, *b = old + 12 * i;
            if (!a[10] && !b[10] && (a[0] | a[1]) && !(b[0] | b[1])) { stop++; setup(); }
            memcpy(b, a, 12);
        }
        DEMOSwapBuffers();
        draw();
        DEMODoneRender(); GXSetZMode(1, 6, 1);
        next(); demux(); pump();
        pbPulseTime(); now = SECONDS; i = now - last; last = now;
        D(dbg[0]++; if ((u32)i > dbg[4]) dbg[4] = i; dbg[8] = t; dbg[9] = n; dbg[10] = done - use;)
        t += i > 200 ? 17 : i;
    }
    AudioStreamStop();
    use = done + RING * 4; total = 0;  /* no more reads */
    while (busy) VIWaitForRetrace();
    GXDrawDone(); restore();
    ResetAllocTot();
    return 1;
}

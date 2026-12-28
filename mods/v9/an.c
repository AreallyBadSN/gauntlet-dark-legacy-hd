/* Smoother animations for Gauntlet Dark Legacy (GUNE5D) at 60 FPS.
 * Poses are evaluated between the 1/30 s animation frames, sequences keep the length they have at 30 FPS,
 * scrolling and fading textures move on every frame.  The game logic keeps seeing whole frames. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int s32; typedef short s16; typedef signed char s8; typedef float f32;
typedef struct { char name[32]; s16 numframes, framerate, repeat, fixpos, ntexmods, flags; void* texmods; } seqrec;
typedef struct {
    seqrec* seq; void* hdr; void* ohdr; s16 numseqs, animseq, numframes; s8 setpanim; u8 flags;
    f32 transfrac, frame; s16 animseq0, active; f32 starttime, transtime, animscale, seqscale, atime; s16 repeat; u16 stage;
} animinfo;
typedef struct { s32 a, b; s16 curkey, prevkey; s32 keynum; f32 v[36]; } animdata;
typedef struct { s16 flag, scrollIdx; char n1[32], n2[32]; s32 tex, src; s16 frames, start; s32 rate, counter; } texmod;
#define CLOCK (*(volatile f32*)0x80344584)
#define SPF   (*(f32*)0x803441A8)
#define INF   (*(u32*)0x80344580)
#define ODD   (*(u32*)0x80344E6C & 1)
extern s32 GetAnimAngXYZVal(f32, animdata*, f32*, void*, s32, s32, s32);
extern void DoTexModSeqSub(s32, texmod*, s32), DoTexModSub_body(texmod*);
extern void MBTreeSetUVScaleAdd(f32, f32, f32, f32, s32, s32), MBTreeSetAlpha(s32, s32, s32);
extern f32 CalcTexScroll(f32, f32, f32, s32, f32*);
extern s32 DoAnimateTreeFrame(void*, s32, s32, s32);

#define part (*(volatile f32*)0x80002FA0)      /* set while a part of a boss copies the pose of its parent (low memory, zero at start) */

/* where the animation really is, for an animinfo that was advanced in this frame */
static f32 now(animinfo* i) {
    f32 f = i->frame, t;
    if (i->atime != CLOCK) return f + part;
    if (i->transfrac != 0 || (i->stage & 0xFF) == 0xFF) return f;
    t = (i->atime - i->starttime) / (i->seqscale * SPF);
    if (!(t > f - 0.76f && t < f + 0.76f)) return f;
    return t < 0 ? 0 : t;
}
/* 0..1 while a repeated sequence runs from its last picture to its first one, else 0 */
static f32 closing(animinfo* i) {
    f32 last = i->numframes - 1, o = now(i) - last, s = i->seqscale;
    if (!i->repeat || i->numframes < 2 || o <= 0.01f) return 0;
    o /= (s32)((last + 0.5f) * s + 0.99f) / s - last;
    return o < 1 ? o : 0;
}
static f32 clampf(f32 t, s32 n) { f32 m = n - 1; return t > m ? m : t; }

s32 an_eval(f32 frame, animdata* d, f32* pose, void* key, s32 flags, s32 ks, s32 nf, animinfo* i) {
    f32 over = closing(i); s32 ok, k;
    ok = GetAnimAngXYZVal(clampf(now(i), nf), d, pose, key, flags, ks, nf);
    if (ok && over > 0 && !(flags & 0x4000) && !(i->seq[i->animseq].fixpos & 1)) {
        animdata s; f32 p[12];                  /* the loop runs on: on the way to its first frame */
        s.curkey = -1; s.prevkey = 0; s.keynum = -1;
        GetAnimAngXYZVal(0, &s, p, key, flags, ks, nf);
        for (k = 0; k < 11; k++) {
            f32 e = p[k] - pose[k];
            if (k < 3) { if (e > 3.14159265f) e -= 6.28318531f; else if (e < -3.14159265f) e += 6.28318531f; }
            if ((k & 3) != 3 && e < 0.5f && e > -0.5f) pose[k] += e * over;
        }
    }
    return ok;
}

/* ------------------------------------------------------------------ models that are swapped picture by picture */
typedef struct { u16 qwc, tex, lm; s16 lod; } sub;
typedef struct rom { f32 inv, rad; u32 flags; s32 nsub; sub s0; sub* subs; u32* data; s32 nvert, ntri, id; void* def; struct rom* good; struct rom* bad; u32 near, un; } rom;
typedef struct { f32 mat[16], scale[4]; u16 id; s8 type; u8 alpha; f32 zs; u32 alt; s16 ch; u8 sh, slot; u32 flags, color; s16 zm, amb; u32 index; rom* rom; void *parent, *child, *next; } mbobj;
typedef struct { char name[32]; s32 tex; s16 frames, start; } oanim;
typedef struct { mbobj* o; rom* a; rom* b; rom* c; rom* d; rom* e; rom* f; f32 t, u; s32 n; } slot;    /* a>b by t (e before a, f after b); the pose before the change: c>d by u, n steps to go */
#ifdef DBG
#define NSLOT 100
#else
#define NSLOT 150
#endif
typedef struct { u32* d; u32 i, end; s32 k; rom* r; f32 w; u8* pos; u8* nrm; u8* uv; u32 cnt, fmt, st, cf, cs; } src;
typedef struct { slot s[NSLOT]; src v[3]; u32* data; s32 nv, k; f32 w; u32 ring; } state;
#define G (*(state*)0x80326F60)
#define ACT (*(volatile s32*)0x80002FA4)       /* number of extra pictures for the model that is being drawn */
#define MIX 4                                  /* pictures between two moves */
extern void DoObjAnimation(oanim*, mbobj*, s32, s32);
extern u32* pbDrawObject(f32*, mbobj*, u32*);
extern u32 DoAnimation(void*, animinfo*, f32*, f32*, f32*), AnimateTree(f32, animinfo*, s32, s32, s32);
#define SW(p) __builtin_bswap32(*(u32*)(p))

/* the original call shows picture "frame"; remember what lies between this picture and the next one */
void an_obj(oanim* a, mbobj* o, s32 seq, s32 frame, animinfo* i) {
    f32 t = clampf(now(i), i->numframes), over = closing(i); s32 f, n = i->flags >> 4, k, hid = o->flags & 1, last, loop; slot *p = 0; rom* old = o->rom; slot z;
    if (o->slot && o->slot <= NSLOT) { p = &G.s[o->slot - 1]; if (p->o != o || p->a != old) p = 0; }
    if (i->seq[i->animseq].flags & 1) { t = i->numframes - 1 - t; over = 0; }
    f = (s32)t; t -= f; a += seq;
    DoObjAnimation(a - seq, o, seq, f);
    z.o = o; z.a = o->rom; z.b = z.c = z.d = z.e = z.f = 0; z.t = z.u = 0; z.n = 0;
    if (a->tex < 0 || !o->index) goto none;
    f -= a->start; last = a->frames - 1;
    if (last > 0 && f >= 0 && f <= last) {
        loop = i->repeat && a->start == 0 && last == i->numframes - 1;
        if (over > 0 && loop && f == last) t = over;                    /* the loop runs on to its first picture */
        if (t > 0.01f && (f < last || loop)) {
            z.t = t; z.b = z.a + (f < last ? 1 : -last);
            if (f > 0) z.e = z.a - 1; else if (loop) z.e = z.a + last;
            k = f + 2; if (k > last) k = loop ? k - last - 1 : f;
            if (k != f) z.f = z.a + (k - f);
        }
    }
    if (n && !hid) {
        if (n == MIX) {                                                 /* a new move starts: from here */
            z.c = old; z.n = n;
            if (p) { if (p->n > 2) { z.c = p->c; z.d = p->d; z.u = p->u; } else { z.d = p->b; z.u = p->t; } }
        } else if (p && p->n) { z.c = p->c; z.d = p->d; z.u = p->u; z.n = n; }
    }
    if (!z.b && !z.c) goto none;
    if (!p) {                                                           /* a free place in the list */
        for (k = NSLOT; ; k--) {
            mbobj* q;
            if (!k) goto none;
            if (++G.ring > NSLOT) G.ring = 1;
            p = &G.s[G.ring - 1]; q = p->o;
            if (!q || q->slot != G.ring || q->rom != p->a) break;
        }
        o->slot = G.ring;
    }
    *p = z;
    return;
none: o->slot = 0;
}

/* one packet of corner points, same steps as sDrawGeom */
static u32 pkt(src* s) {
    u32 *d = s->d, i = s->i, c, st, step, h;
    if (i >= s->end || !d[i]) return 0;
    c = SW(d + i + 1); s->pos = (u8*)(d + i + 6); i += 5; h = ((u8*)(d + i))[3];
    if (h == 0x69) { i += (((c + 1) * 0x30 + 0x1F) >> 5) + 1; st = 6; }
    else if (h == 0x6A) { i += (((c + 1) * 0x18 + 0x1F) >> 5) + 1; st = 3; }
    else { i += (c + 1) * 3 + 1; st = 12; }
    s->fmt = h; s->st = st; s->nrm = (u8*)(d + i + 1);
    step = (((c << 4) + 0x1F) >> 5) + 1; i += step; h = SW(d + i);
    if ((h & 0xFFF) == 3) { i += step; h = SW(d + i); }
    h >>= 24; s->uv = (u8*)(d + i + 1); s->cf = h;
    if (h == 0x6D) { s->cs = 8; i += c * 2 + 1; } else if (h == 0x66) { s->cs = 2; i += step; } else { s->cs = 4; i += c + 1; }
    s->i = i + 1; s->cnt = c;
    return c;
}
static void sub_start(src* s, s32 k) {          /* go to part k (parts follow each other) */
    rom* r = s->r;
    if (k == 0) s->d = r->data; else s->d += (k == 1 ? r->s0.qwc : r->subs[k - 2].qwc) << 2;
    s->i = 2; s->end = ((SW(s->d) & 0xFFFF) + 1) * 4;
}
static inline s32 s16le(u8* p) { return (s16)__builtin_bswap16(*(u16*)p); }
static inline void point(src* s, s32* o) {
    u8* p = s->pos;
    if (s->fmt == 0x69) { o[0] = s16le(p); o[1] = s16le(p + 2); o[2] = s16le(p + 4); }
    else if (s->fmt == 0x6A) { o[0] = (s8)p[0]; o[1] = (s8)p[1]; o[2] = (s8)p[2]; }
    else { o[0] = SW(p); o[1] = SW(p + 4); o[2] = SW(p + 8); }
    s->pos = p + s->st;
}
/* do two pictures have the same corner points in the same order, and would the model keep its size half way between them? */
static s32 same(rom* a, rom* b) {
    src x, y; s32 k, p[6], q[6]; u32 n, c, j, sh = ((b - a) + 3) * 2; f32 e = 0, w = 0;
    if (sh > 12) { if (a->good == b) return 1; if (a->bad == b) return 0; }
    else if ((n = a->near >> sh & 3)) return n - 1;                       /* looked at before */
    if (a->nsub != b->nsub) goto no;
    x.r = a; y.r = b;
    for (k = 0; k < a->nsub; k++) {
        if (k == 0 ? a->s0.tex != b->s0.tex : a->subs[k - 1].tex != b->subs[k - 1].tex) goto no;
        sub_start(&x, k); sub_start(&y, k);
        for (;;) {
            c = pkt(&x); n = pkt(&y);
            if (c != n || (c && x.cf != y.cf)) goto no;
            if (!c) break;
            for (j = 0, n = c * x.cs; j < n; j++) if (x.uv[j] != y.uv[j]) goto no;
            for (j = 0; j < c; j++) {
                if ((x.nrm[2 * j + 1] ^ y.nrm[2 * j + 1]) & 0x80) goto no;
                for (n = 0; n < 3; n++) { p[3 + n] = p[n]; q[3 + n] = q[n]; }
                point(&x, p); point(&y, q);
                for (n = 0; j && n < 3; n++) { f32 u = p[n] - p[3 + n], v = q[n] - q[3 + n]; w += u * u + v * v; u -= v; e += u * u; }
            }
        }
        if (x.i < x.end && x.d[x.i]) goto no;                           /* an empty packet in between */
    }
    if (e > w * 0.8f) goto no;                                          /* turned too far: a straight line would squeeze it */
    if (sh > 12) a->good = b; else a->near |= 2 << sh;
    return 1;
no: if (sh > 12) a->bad = b; else a->near |= 1 << sh;
    return 0;
}
static void add(rom* r, f32 w) { src* s = &G.v[G.nv]; if (w < 0.002f && w > -0.002f) return; s->r = r; s->w = w; G.w -= w; G.nv++; }
u32* an_draw(f32* m, mbobj* o, u32* buf) {
    u32* r; slot* p;
    if (o->slot && o->slot <= NSLOT && (p = &G.s[o->slot - 1])->o == o && p->a == o->rom && o->index) {
        rom* a = p->a; f32 c = p->c && same(a, p->c) ? p->n * (1.0f / (MIX + 1)) : 0, t = p->b && same(a, p->b) ? p->t : 0;
        G.nv = 0; G.k = -1; G.data = 0; G.w = 1;
        if (c > 0) {
            f32 u = p->d && same(a, p->d) ? p->u : 0;
            add(p->c, c * (1 - u)); add(p->d, c * u); add(p->b, (1 - c) * t);
        } else if (t > 0) {                                             /* a curve through four pictures */
            f32 r = 1 - t, e = -0.5f * t * r * r, f = -0.5f * t * t * r, b = t - 2 * f + e;
            if (p->e && same(a, p->e)) add(p->e, e); else b -= e;
            if (p->f && same(a, p->f)) add(p->f, f); else b += 2 * f;
            add(p->b, b);
        }
        ACT = G.nv;
    }
#ifdef DBG
    if (ACT) { u32* w_ = (u32*)0x80002FA8; w_[2] = (u32)o; if (w_[0] == (u32)o) { u32* z_ = (u32*)(0x80326F60 + 6464); s32 k; w_[1] = 0; z_[0] = (u32)p->a; z_[1] = G.nv; *(f32*)&z_[2] = G.w; for (k = 0; k < G.nv; k++) { z_[3 + 2 * k] = (u32)G.v[k].r; *(f32*)&z_[4 + 2 * k] = G.v[k].w; } } }
#endif
    r = pbDrawObject(m, o, buf); ACT = 0; return r;
}
/* called for every corner point of such a model */
__attribute__((hot)) void an_vtx(f32* pos, u32 v, u32* data) {
    s32 n = G.nv, k; f32 x, y, z, a, b, c, w = G.w; f32* nr = pos + 16;
    if (v == 0) {
        if (data != G.data) { G.data = data; G.k++; for (k = 0; k < n; k++) sub_start(&G.v[k], G.k); }
        for (k = 0; k < n; k++) pkt(&G.v[k]);
    }
    x = pos[0] * w; y = pos[1] * w; z = pos[2] * w; a = nr[0] * w; b = nr[1] * w; c = nr[2] * w;
    for (k = 0; k < n; k++) {
        src* s = &G.v[k]; u32 h; f32 m; s32 i[3]; w = s->w;
        point(s, i);
        x += w * i[0]; y += w * i[1]; z += w * i[2];
        h = __builtin_bswap16(*(u16*)s->nrm); s->nrm += 2; m = w * (1 / 15.0f);
        a += m * ((s32)(h & 31) - 15); b += m * ((s32)((h >> 5) & 31) - 15); c += m * ((s32)((h >> 10) & 31) - 15);
    }
#ifdef DBG
    { u32* w_ = (u32*)0x80002FA8; if (w_[0] && w_[0] == w_[2] && w_[1] < 105) { f32* q = (f32*)(0x80326F60 + 5200) + 3 * w_[1]++; q[0] = x; q[1] = y; q[2] = z; } }
#endif
    pos[0] = x; pos[1] = y; pos[2] = z; nr[0] = a; nr[1] = b; nr[2] = c;
}

/* ------------------------------------------------------------------ from one move to the next without a jump */
static f32 rsq(f32 x) { double e, d = x; __asm__("frsqrte %0,%1" : "=f"(e) : "f"(d)); e *= 1.5 - 0.5 * d * e * e; e *= 1.5 - 0.5 * d * e * e; e *= 1.5 - 0.5 * d * e * e; return (f32)e; }
/* people and monsters only: their data lives in fixed tables */
static s32 being(void* p) { u32 a = (u32)p; return a - 0x80241204u < 44544 || a - 0x80251C18u < 22900 || a - 0x80275AE0u < 52592; }
u32 an_step(f32 time, animinfo* i, s32 seq, s32 frame, s32 mode) {
    f32 last = i->atime; s32 old = i->animseq, held = (i->stage & 0xFF) == 0xFF, n = i->flags >> 4; u32 r;
    r = AnimateTree(time, i, seq, frame, mode);
    if (r & 1) n = being(i) && time == 0 && CLOCK - last < 0.06f && last > 0 && (i->animseq != old || held || (r & 2)) ? MIX : 0;
    else if (n) n--;
    i->flags = (i->flags & 15) | n << 4;
    return r;
}
u32 an_bone(void* d, animinfo* i, f32* m, f32* sc, f32* off) {
    s32 n = i->flags >> 4, j, k; f32 o[16], q[9], w, x, y, z, s; u32 r;
    if (!n) return DoAnimation(d, i, m, sc, off);
    for (j = 0; j < 15; j++) o[j] = m[j];
    r = DoAnimation(d, i, m, sc, off);
    s = 1.0f / (n + 1);
    for (j = 12; j < 15; j++) m[j] = o[j] + (m[j] - o[j]) * s;
    for (j = 0; j < 3; j++) for (k = 0; k < 3; k++) q[3 * j + k] = m[4 * j] * o[4 * k] + m[4 * j + 1] * o[4 * k + 1] + m[4 * j + 2] * o[4 * k + 2];
    w = 1 + q[0] + q[4] + q[8];
    if (w < 0.01f) return r;                                            /* half a turn: no way is shorter */
    x = rsq(w); w *= x * 0.5f; x *= 0.5f * s;                           /* turn from the old to the new direction, a part of it */
    z = (q[1] - q[3]) * x; y = (q[6] - q[2]) * x; x = (q[5] - q[7]) * x; w = 1 - s + s * w;
    s = rsq(w * w + x * x + y * y + z * z); w *= s; x *= s; y *= s; z *= s;
    q[0] = 1 - 2 * (y * y + z * z); q[1] = 2 * (x * y + w * z); q[2] = 2 * (x * z - w * y);
    q[3] = 2 * (x * y - w * z); q[4] = 1 - 2 * (x * x + z * z); q[5] = 2 * (y * z + w * x);
    q[6] = 2 * (x * z + w * y); q[7] = 2 * (y * z - w * x); q[8] = 1 - 2 * (x * x + y * y);
    for (j = 0; j < 3; j++) for (k = 0; k < 3; k++) m[4 * j + k] = q[3 * j] * o[k] + q[3 * j + 1] * o[4 + k] + q[3 * j + 2] * o[8 + k];
    return r;
}

/* a boss part that copies its parent: same position between the frames */
s32 an_part(void* tree, s32 seq, s32 frame, s32 recurse, animinfo* parent) {
    s32 r;
    part = clampf(now(parent), parent->numframes) - frame;
    r = DoAnimateTreeFrame(tree, seq, frame, recurse);
    part = 0;
    return r;
}

/* scrolling and fading that belongs to a sequence */
void an_seqtex(s32 node, texmod* tm, s32 frame, animinfo* i) {
    f32 t = clampf(now(i), i->numframes), f, s;
    if (!tm || tm->src > -2 || tm->src < -5) { DoTexModSeqSub(node, tm, frame); return; }
    t -= (f32)(s32)(0.5f + i->frame);
    if (i->seq[i->animseq].flags & 1) t = -t;
    f = frame - tm->start + t;                  /* frame with its fraction */
    if (tm->src >= -3) {
        f32 sc, n = tm->frames, r = tm->rate;
        s = CalcTexScroll(f, r, n, frame, &sc);
        if (r == 0 && n != 0) s += t / n;
        if (tm->src == -3) MBTreeSetUVScaleAdd(1, 0, sc, s, node, 1); else MBTreeSetUVScaleAdd(sc, s, 1, 0, node, 1);
    } else {
        f32 n = tm->frames, a = (f <= 0 || n <= 0) ? 0 : f >= n ? 1 : f / n;
        if (tm->src == -4) a = 1 - a;
        MBTreeSetAlpha(node, (s32)(a * 255), 1);
    }
}

/* textures that scroll all the time (water, lava, portals): move on every frame, same speed */
void an_scroll(texmod* tm) {
    s32 r = tm->rate, k; f32 n, s, *uv;
    DoTexModSub_body(tm);                       /* counts on every second frame */
    if (tm->tex < 0 || (tm->src != -2 && tm->src != -3) || *(u32*)0x800187F4 != 0x4BFEA08C) return;
    if (r < 1) r = 1;
    k = ((INF - ODD) >> 1) % r;
    s = tm->counter + (k + (ODD ? 0.5f : 0)) / r; n = tm->frames;
    if (n < 0) { s = -s; }
    uv = (f32*)(0x802C2E28 + tm->scrollIdx * 16);
    uv[tm->src == -3 ? 3 : 1] = n != 0 ? s / (n < 0 ? -n : n) : 0;
}

/* Background memory card save for Gauntlet Dark Legacy (GUNE5D).
 * Runs the game's own card worker thread while the game keeps going. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int s32;
#define W(a) (*(volatile s32*)(a))
extern void OSInitMutex(void*), OSInitCond(void*), OSResumeThread(void*);
extern void OSCreateThread(void*, void*, void*, void*, u32, s32, s32);
extern void cardThreadMain(void);
extern s32 cardSubmitCommand(s32, s32, s32, void*, s32);
extern s32 CARDOpen(s32, const char*, void*), CARDClose(void*), CARDGetStatus(s32, s32, void*);
extern void* memcpy(void*, const void*, u32);
extern void player_store_in_save(void*), VIWaitForRetrace(void);
extern s32 PlayerWriteSaveFile(s32, s32), vmu_directory_exists(void), FileSystemReading(void);
extern void DrawTextKeepScale(float, s32, s32, s32, u32, const char*, ...);

#define CARD    0x80321A70            /* the game's card worker control block */
#define CMD     W(CARD + 0x20)
#define RESULT  W(CARD + 0x30)
#define MBASE   W(0x80344F48)
#define MUSED   W(0x80344F44)
#define MLIMIT  W(0x80344F40)
#define HITOT   W(0x80344F18)
#define LOADER  W(0x80343C30)
#define FRAME   W(0x80344580)
#define PL(i)   ((u8*)0x80275AE0 + (i) * 0x335C)
#define FILELEN 5172
#define RECOFF  0x5840
#define RECLEN  41544
/* reserved block: stack | card work area | file image | per-player copies | status */
#define M_WORK  0x2000
#define M_IMG   0xC000
#define M_PL    0x1C000
#define M_PLSZ  0x1450
#define M_STAT  0x21200
#define M_INFO  0x21280
#define M_SIZE  0x21400

typedef struct {
    s32 state, wait;
    u32 req, busy, done, failed, automask;
    u8* mem; s32 delta;
    s32 armed, timer, msg;
    s32 slot[4], last[4];
    s32 rd, rdt;                                /* read finished; frame of the last read or write */
} BG;
#define RECORD ((u8*)W(0x80343C74))         /* the game's own copy of the save file */
#define G ((volatile BG*)0x80002F40)

static void dirent(u8* p, u8* d) {              /* one line of the save list: level, class, name */
    ((s32*)d)[0] = *(u16*)(p + 0xA8E); ((s32*)d)[1] = W(p + 0xC);
    ((s32*)d)[2] = W(p + 0xA80); ((s32*)d)[3] = W(p + 0xA84);
}
static s32 direct_save(s32 i, s32 slot) {       /* the game's own blocking save, but with one card write instead of two */
    u8* p = PL(i);
    player_store_in_save(p);
    dirent(p, (u8*)0x80274578 + slot * 16);
    return PlayerWriteSaveFile(i, slot);
}
static u32 checksum(u8* r) { u32 s = 0; s32 n; for (n = 0; n < RECLEN; n++) s += r[n]; return s; }

static void write_out(void) {
    u8* m = G->mem; u8* rec = m + M_IMG + RECOFF; u32 q = G->req; s32 i;
    G->req = 0; G->busy |= q;
    for (i = 0; i < 4; i++) if (q >> i & 1) {
        u8* s = m + M_PL + i * M_PLSZ;
        memcpy(rec + 40 + G->slot[i] * FILELEN, s, FILELEN);
        memcpy(rec + 41416 + G->slot[i] * 16, s + 0x1440, 16);
    }
    memcpy(rec + 8, (void*)0x80274E80, 32);     /* options */
    W(rec) = 0; W(rec) = checksum(rec);
    W(CARD + 0x60) = 0; W(CARD + 0x64) = 0;     /* no icon list to refresh */
    cardSubmitCommand(0, 7, (s32)(m + M_STAT), m + M_IMG, 0);
    G->state = 5;
}

void bg_step(void) {                            /* once per frame, in every game mode */
    u8* m = G->mem; s32 r;
    if (G->state == 0) return;
    if (G->state >= 3 && G->state <= 7 && RESULT == -1) return;
    r = RESULT;
    switch (G->state) {
    case 1:
        OSInitMutex((void*)CARD); OSInitMutex((void*)(CARD + 0x48)); OSInitCond((void*)(CARD + 0x18));
        OSCreateThread((void*)0x80321760, cardThreadMain, 0, m + M_WORK, M_WORK, 18, 1);
        OSResumeThread((void*)0x80321760);
        G->state = 2; return;
    case 2:
        if (CMD != -1 || (++G->wait & 31) != 1) return;
        cardSubmitCommand(0, 1, 0, m + M_WORK, 0);
        G->state = 3; return;
    case 3:
        if (r != 0) {                           /* after loading a save state the card is "put back in": try for 4 s */
            if (G->wait > 224) goto fail;
            G->state = 2; return;
        }
        if (CARDOpen(0, (const char*)0x8011D550, m + M_INFO) != 0) goto fail;
        r = W(m + M_INFO + 4);
        CARDClose(m + M_INFO);
        if (CARDGetStatus(0, r, m + M_STAT) != 0 || W(m + M_STAT + 0x20) != 0x10000) goto fail;
        cardSubmitCommand(0, 6, r, m + M_IMG, 0);
        G->state = 4; return;
    case 4: {
        u8* rec = m + M_IMG + RECOFF; u32 c = W(rec);
        if (r < 0 || W(rec + 4) != 0x4F4B4150) goto fail;
        W(rec) = 0;
        if (checksum(rec) != c) goto fail;
        W(rec) = c; memcpy(RECORD, rec, RECLEN); G->rd = 1; G->rdt = FRAME;
        if (G->req) { write_out(); return; }
        goto unmount;
    }
    case 5:
        if (r < 0) goto fail;
        G->done |= G->busy & ~G->automask; G->busy = 0;
        memcpy(RECORD, m + M_IMG + RECOFF, RECLEN); G->rdt = FRAME;
        if (G->req) { write_out(); return; }
        goto unmount;
    case 6:
        cardSubmitCommand(0, 8, 0, 0, 0);       /* let the worker finish */
        G->state = 7; return;
    case 7:
        G->wait = 3; G->state = 8; return;
    case 8:
        if (G->wait > 0) { G->wait--; return; }
        if (HITOT) return;                      /* memory borrowed at the top: give ours back later */
        if (G->req) { G->state = 1; return; }
        MLIMIT += G->delta;
        if (G->automask) { if (!(G->failed & G->automask)) G->msg = 120; G->automask = 0; }
        G->state = 0; return;
    }
    return;
fail:
    G->failed |= G->busy | G->req; G->busy = 0; G->req = 0;
unmount:
    cardSubmitCommand(0, 2, 0, 0, 0);
    G->state = 6;
}

void bg_wait(void) {                            /* before anything else touches the card or the memory */
    s32 n;
    for (n = 0; G->state && n < 1800; n++) { bg_step(); VIWaitForRetrace(); }
    if (G->state) { MLIMIT += G->delta; G->state = 0; G->failed |= G->busy | G->req; G->busy = G->req = 0; }
}

static s32 begin(void) {                        /* reserve memory and start: 1 ok, 0 not possible, -1 try again next frame */
    u32 top, q;
    if (G->state) return 1;
    if (vmu_directory_exists() < 1 || MLIMIT - MUSED < 0x30000) return 0;
    if (FileSystemReading() || HITOT || LOADER >= 0) return -1;
    top = MBASE + MLIMIT; q = (top - M_SIZE) & ~63u;
    G->delta = top - q; G->mem = (u8*)q; MLIMIT -= G->delta;
    G->req = G->busy = G->wait = 0; G->rd = 0; G->state = 1;
    return 1;
}
static s32 request(s32 i, s32 slot) {           /* same answers as begin() */
    u8* p = PL(i); u8* s; s32 r;
    if ((u32)slot > 7 || W(p + 0x334C) || W(p + 0x3350)) return 0;
    r = begin();
    if (r <= 0) return r;
    W(p + 0x3358) = slot;
    player_store_in_save(p);
    s = G->mem + M_PL + i * M_PLSZ;
    memcpy(s, p + 0xA80, FILELEN);
    dirent(p, s + 0x1440); dirent(p, (u8*)0x80274578 + slot * 16);
    p[0xA8B] = 1;
    G->slot[i] = slot; G->req |= 1u << i;
    return 1;
}
static s32 read_card(void) {                    /* fresh copy of the save file in RECORD, about 0.25 s */
    s32 n;
    if ((u32)(FRAME - G->rdt) < 60) return 1;   /* just read or written */
    bg_wait();
    if (begin() <= 0) return 0;
    for (n = 0; G->state && !G->rd && n < 600; n++) { bg_step(); VIWaitForRetrace(); }
    return G->rd;                               /* the clean-up goes on in the background */
}
void bg_list(s32 a, s32 b) {                    /* before the menu lists the save slots */
    if ((W(0x80343C78) & 1) && !a && !b && read_card()) W(0x80343C78) &= ~1;
}
s32 bg_load(s32 a, s32 b, s32 n, void* dst) {   /* "Load": 1 = done, 0 = use the game's own way */
    if (a || b || (u32)n > 7 || !read_card()) return 0;
    memcpy(dst, RECORD + 40 + n * FILELEN, FILELEN);
    return 1;
}

s32 bg_menu(s32 i, s32 slot) {                  /* "Save" in the menu: -1 still writing, 1 done, 0 failed */
    u32 b = 1u << i; s32 r;
    if ((u32)(FRAME - G->last[i]) > 5) { G->done &= ~b; G->failed &= ~b; }
    G->last[i] = FRAME;
    if (G->done & b) { G->done &= ~b; return 1; }
    if (G->failed & b) { G->failed &= ~b; return direct_save(i, slot); }
    if ((G->req | G->busy) & b) return -1;
    r = request(i, slot);
    if (r == 0) return direct_save(i, slot);
    return -1;
}

static void say(const char* t) { DrawTextKeepScale(1.2f, -432, 24, 1, 0xFFFFFF, t); }

void bg_play(void) {                            /* once per frame while playing: auto-save after a level */
    s32 i, w = W(0x803448D0);
    if (W(0x803449A0)) return;
    if (w != 13) {
        if (w != 12) { G->armed = 1; G->timer = 0; }
    } else if (G->armed && W(0x80002F3C) == 1) {   /* set by the separate auto-save switch */
        if (W(0x80344568) | W(0x803447BC) | W(0x803443B4) | W(0x80344770) | W(0x80344A98) | W(0x803447B8)) G->timer = 0;
        else if (++G->timer >= 60 && vmu_directory_exists() > 0) {      /* no card: wait until it is back */
            for (i = 0; i < 4; i++) {
                u8* p = PL(i); s32 c = W(p + 0x3358), r;
                if (W(p + 0xE8) != 1 || (u32)c > 7) continue;
                if (W(p + 0xA80) != W(0x80274580 + c * 16) || W(p + 0xA84) != W(0x80274584 + c * 16)) continue;  /* only over a save with the same name */
                r = request(i, c);
                if (r < 0) return;              /* something is loading: try again next frame */
                if (r > 0) G->automask |= 1u << i; else direct_save(i, c);
            }
            G->armed = 0; G->timer = 0;
        }
    }
    if (G->failed & ~G->req && G->state == 0) {
        for (i = 0; i < 4; i++) if (G->failed >> i & 1) { G->failed &= ~(1u << i); if (W(PL(i) + 0xE8) == 1) direct_save(i, G->slot[i]); }
    }
    if (G->automask) say("Saving...");
    else if (G->msg > 0) { G->msg--; say("Game Saved"); }
}

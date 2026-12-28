/* HD videos: a movie file on the disc may start with its own player instead of the usual AVI header (the HD version of the disc).
 * If so, load that player and let it play; otherwise the game plays the movie as before.
 * The movies are 4:3 pictures. The game now always runs in 16:9, so while a movie plays the picture is made a quarter higher
 * (a thin strip at the top and the bottom is cut off) and people keep their shape instead of getting wide. */
typedef unsigned char u8; typedef unsigned int u32; typedef int s32;
#define W(a) (*(volatile u32*)(a))
#define HDBASE 0x81500000
#define HDTOP  0x817A8000
#define HDSIZE 0xA000
typedef struct { u32 cb[12]; u32 start, length, callback; } FILEINFO;
extern s32 DVDConvertPathToEntrynum(const char*), DVDOpen(const char*, FILEINFO*), DVDClose(FILEINFO*), DVDGetCommandBlockStatus(void*);
extern s32 DVDReadAsyncPrio(FILEINFO*, void*, s32, s32, void*, s32);
extern void SetPerspectiveMode(s32), MBEndFrame(void);
extern s32 orig_movie(const char*);
extern void DCFlushRange(void*, u32), ICInvalidateRange(void*, u32);
s32 hd_try(const char* name) {
    static const char dir[] = "Gauntlet/VQMovies/"; char path[64]; FILEINFO f; char* p = path; const char* q; s32 s, r = 0;
    if (W(0x80344F48) + W(0x80344F44) > HDBASE || W(0x80344F48) + W(0x80344F40) < HDTOP) return 0;
    for (q = dir; *q; ) *p++ = *q++;
    for (q = name; *q && p < path + 58; ) *p++ = *q++;
    p[0] = '.'; p[1] = 'a'; p[2] = 'v'; p[3] = 'i'; p[4] = 0;
    if (DVDConvertPathToEntrynum(path) < 0 || !DVDOpen(path, &f)) return 0;
    W(HDBASE + 4) = 0;
    if (f.length >= HDSIZE && DVDReadAsyncPrio(&f, (void*)HDBASE, HDSIZE, 0, 0, 2)) {
        while ((s = DVDGetCommandBlockStatus(&f)) > 0 && s <= 3) ;
        if (!s && W(HDBASE + 4) == 0x48445031) {
            DCFlushRange((void*)HDBASE, HDSIZE); ICInvalidateRange((void*)HDBASE, HDSIZE);
            r = ((s32 (*)(FILEINFO*))HDBASE)(&f);
        }
    }
    DVDClose(&f);
    return r;
}

#define FLATH 0x8025EE38        /* height factor of the matrix for flat pictures (1.0) */
#define PMODE 0x803450A8        /* matrix in use: 0 flat, 1 3D */
static void height(u32 f) { u32 m = W(PMODE); W(FLATH) = f; W(PMODE) = 2; SetPerspectiveMode(m == 1); }
s32 movie(const char* name) {
    s32 r;
    height(0x3FA00000);
    r = hd_try(name);
    if (!r) r = orig_movie(name);
    height(0x3F800000);
    return r;
}

/* The very first picture (the legal text) is drawn only twice and then stays while the game loads. Dolphin needs a few frames to
 * swap in an HD picture, so the small original was seen the whole time. Keep drawing for a moment: black first, then fade in. */
static inline u32 tb(void) { u32 v; __asm__ volatile("mftb %0" : "=r"(v)); return v; }
void first_screen(u8* last) {                                   /* last of the four parts of the picture, 0x38 bytes each */
    u32 t0 = tb(), t, v, i;
    do {
        t = (tb() - t0) >> 8;                                   /* 158203 per second */
        v = t < 55000 ? 0 : (t - 55000) >> 9; if (v > 128) v = 128;
        for (i = 0; i < 4; i++) W(last - 0x38 * i + 0x1C) = 0x80000000 | v * 0x010101;
        MBEndFrame();
    } while (t < 364000);                                       /* 2.3 seconds */
}

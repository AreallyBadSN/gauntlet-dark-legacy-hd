/* Small MPEG-1 decoder (I and P pictures) that keeps its pictures as GameCube I8 textures: 8x4 tiles, left and right half apart.
 * VLC tables from pl_mpeg (MIT licence, (c) Dominic Szablewski); inverse DCT identical to FFmpeg's "simple" integer IDCT (LGPL algorithm by Michael Niedermayer). */
#ifndef MPV_H
#define MPV_H
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef signed char s8; typedef short s16; typedef int s32; typedef float f32;
#define PW 1280
#define PH 960
#define MBW (PW/16)
#define MBH (PH/16)
/* Pictures are decoded "in place": the memory holds one picture plus MARGIN rows. A new picture is written MARGIN rows higher
 * (from top to bottom) or lower (from bottom to top) than the one it is predicted from, so vectors may reach MARGIN-33 rows. */
#define MARGIN 96
#define SLICES (MBH/2)            /* two rows of macroblocks each */
#define YS (PW/2*4)               /* bytes per row of tiles in one half */
#define CS (PW/4*4)
#define YH (PW/2*(PH+MARGIN))     /* room for one half of the brightness plane */
#define CH (PW/4*((PH+MARGIN)/2)) /* room for one half of a colour plane */
#define FRAME (2*YH+4*CH)         /* YL YR UL UR VL VR */
#define YM (PW/2*MARGIN)          /* the shift in bytes */
#define CM (PW/4*(MARGIN/2))
typedef struct mpv {
    const u8* b; u32 bp;          /* bit position */
    u8* mem; s32 pos;             /* pos 1: the picture lies MARGIN rows down */
    u8 *cy, *cc; const u8 *ry, *rc;
    s32 type, fsz, q, dc[3], mh, mv, err;
    u8 qi[64], qn[64];
    s32 blk[64];
    u32 yo[MBW*2+4], co[MBW+4];   /* tile column -> offset */
    u32 tmp[6*24];
} mpv;
void mpv_init(mpv* m, u8* mem);   /* mem: FRAME bytes, 32-byte aligned; becomes a black picture */
/* data: u8 type (0 = repeat, 1 = I, 2 = P), u8 f_code - 1, u16 0, u32 end offset of each of the SLICES slices, then the slices, each followed by 4 zero bytes */
s32 mpv_picture(mpv* m, const u8* data);   /* 1 = a new picture is there */
#define MPV_Y(m) ((m)->mem + ((m)->pos ? YM : 0))
#define MPV_C(m) ((m)->mem + 2*YH + ((m)->pos ? CM : 0))
#endif

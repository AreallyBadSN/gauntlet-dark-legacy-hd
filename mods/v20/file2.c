/* Gauntlet Dark Legacy (GUNE5D, Rev. 1), v17: two files at a time, and both sides of the music in step */
typedef unsigned u32;typedef int s32;typedef unsigned char u8;
/* The game can hold only one file open. While the tower music plays, that is the music, and new clothes for a hero could not be loaded:
   the game went on with the old model and crashed. If the one place is taken, the file is now read directly from the disc. */
typedef struct{u32 cb[12];u32 start,len;void*call;}DVDFileInfo;
extern s32 DVDOpen(const char*,DVDFileInfo*),DVDClose(DVDFileInfo*),sDvdReadSync(DVDFileInfo*,void*,s32,s32);
extern void*memcpy(void*,const void*,u32);extern void ErrorPrintf(const char*,...),DCInvalidateRange(void*,u32);
s32 f_read(const char*path,s32 want,u8*dst,const char*err){
    DVDFileInfo f;u8 raw[0x840],*tmp=(u8*)(((u32)raw+31)&~31u);s32 len,off=0,n;
    if(!DVDOpen(path,&f)){ErrorPrintf(err,path);return -1;}
    len=(f.len+15)&~15;if(want>0&&want<len)len=want;
    if(!((u32)dst&31)){                                                      /* straight to its place, all but the last few bytes */
        n=len&~31;if(n>(s32)f.len)n=f.len&~31;
        if(n){DCInvalidateRange(dst,n);if(sDvdReadSync(&f,dst,n,0)!=n){DVDClose(&f);return -1;}off=n;}
    }
    while(off<len){
        s32 k=len-off,r;if(k>0x800)k=0x800;
        r=(k+31)&~31;DCInvalidateRange(tmp,r);if(sDvdReadSync(&f,tmp,r,off)!=r){DVDClose(&f);return -1;}
        memcpy(dst+off,tmp,k);off+=k;
    }
    DVDClose(&f);return len;
}
/* Music in stereo: the left half of the next piece goes to the sound memory first, the right half waits in a queue. With the faster
   processor the game had already put the piece after that into the same buffer, so the right side played 0.15 seconds ahead of the left.
   Now it waits until both have arrived (about 0.1 thousandths of a second). */
extern void ARQPostRequest(void*,u32,u32,u32,u32,u32,u32,void(*)(void));
#define DONE (*(volatile u8*)0x80345268)
static inline u32 now(void){u32 t;__asm__ volatile("mftb %0":"=r"(t));return t;}
static inline u32 msr(void){u32 t;__asm__ volatile("mfmsr %0":"=r"(t));return t;}
void f_post(void*rq,u32 own,u32 type,u32 prio,u32 src,u32 dst,u32 n,void(*cb)(void)){
    u32 t;
    if(!cb||!(msr()&0x8000)){ARQPostRequest(rq,own,type,prio,src,dst,n,cb);return;}
    DONE=0;ARQPostRequest(rq,own,type,prio,src,dst,n,cb);
    for(t=now();!DONE&&now()-t<200000;);                                    /* 5 ms at most */
}

/* 10  The voice of a hero who joins while the music plays. The game can hold only one sound file open, and that is the music; so far it had to
       stop the music first. If the one place is taken, the voice file is now read through a second, small buffer at the top of the free memory. */
typedef unsigned u32;typedef int s32;typedef unsigned char u8;
typedef struct{u32 cb[12];u32 start,len;void*call;}DVDFileInfo;
typedef struct{s32 fd,start,size,remaining,bsize,avail;u8*cur;u32 res[9];u8 buf[4];}FB;          /* as in the game: the buffer starts at 0x40 */
extern FB*FileBufStart(u32*);extern s32 FileBufReopen(FB*),FileBufClose(FB*),sceRead(s32,void*,s32),DVDOpen(const char*,DVDFileInfo*),DVDClose(DVDFileInfo*),sDvdReadSync(DVDFileInfo*,void*,s32,s32);
extern void DCInvalidateRange(void*,u32);
#define W(a) (*(volatile s32*)(a))
#define MBASE W(0x80344F48)
#define MUSED W(0x80344F44)
#define MLIMIT W(0x80344F40)
#define HITOT W(0x80344F18)
#define MYFD 0x4D594644
#define BUF 0x8000
#define HEAD 160                                /* before the buffer: disc file, place in it, borrowed bytes, FB */
s32 b_room(void){return MLIMIT-MUSED>0x40000&&!HITOT;}
FB*b_start(u32*desc){
    u32 top,q;FB*f;
    if(!((FB*)0x802FE0A0)->cur)return FileBufStart(desc);                    /* no music: as before */
    if(!b_room())return 0;
    top=MBASE+MLIMIT;q=(top-HEAD-BUF)&~31u;
    if(!DVDOpen((const char*)desc[0],(DVDFileInfo*)q))return 0;
    W(q+64)=0;W(q+68)=top-q;MLIMIT-=top-q;
    f=(FB*)(q+HEAD-0x40);f->fd=MYFD;f->start=0;f->size=f->remaining=((DVDFileInfo*)q)->len;f->bsize=BUF;f->avail=0;f->cur=f->buf;
    return f;
}
s32 b_reopen(FB*f){return f->fd==MYFD?1:FileBufReopen(f);}
s32 b_close(FB*f){
    u32 q=(u32)f+0x40-HEAD;
    if(f->fd!=MYFD)return FileBufClose(f);
    DVDClose((DVDFileInfo*)q);f->fd=-1;MLIMIT+=W(q+68);return 1;
}
s32 b_read(s32 fd,u8*buf,s32 n){
    u32 q=(u32)buf-HEAD;s32 r=(n+31)&~31;
    if(fd!=MYFD)return sceRead(fd,buf,n);
    DCInvalidateRange(buf,r);if(sDvdReadSync((DVDFileInfo*)q,buf,r,W(q+64))!=r)return -1;
    W(q+64)+=n;return n;
}

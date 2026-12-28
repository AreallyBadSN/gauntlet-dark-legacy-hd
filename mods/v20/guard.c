/* Dolphin with "dual core": the signal that the graphics chip has finished a picture can get lost (above all in save states made at that
   moment); the game then waits for it for ever. Called at every screen refresh, in place of the wake-up of the threads that wait for it. */
typedef unsigned u32;typedef unsigned short u16;typedef unsigned char u8;
#define W(a) (*(volatile u32*)(a))
#define N ((volatile u32*)0x80008780)          /* refreshes since the wait began, nudges, released waits, refreshes with an idle graphics chip */
#define QUEUE 0x803455B4                         /* threads that wait in GXDrawDone */
#define DONE (*(volatile u8*)0x803455B0)
extern void OSWakeupThread(void*);
void t_vi(void*q){
    u32 n,i;
    OSWakeupThread(q);
    if(!W(QUEUE)||DONE){N[0]=N[3]=0;return;}
    if((*(volatile u16*)0xCC000000&12)==12){    /* everything is drawn; after 8 refreshes in a row the signal is certainly lost */
        n=N[3]+1;if(n>8)n=1;
        N[3]=n;if(n<8)return;
        DONE=1;OSWakeupThread((void*)QUEUE);N[0]=N[3]=0;N[2]++;return;
    }
    N[3]=0;n=N[0]+1;if(n>9999)n=1;
    N[0]=n;if(n<30||n%10)return;
    for(i=0;i<8;i++)W(0xCC008000)=0;            /* half a second without an end: 32 bytes "do nothing" wake the graphics thread */
    N[1]++;
}

/* 14  A hero who leaves in the middle of a double attack. The two heroes of a double attack hang together: one is held by the hand of the other.
       When the model of one of them was taken away in this moment, the other one was thrown away with it, his place in memory got used again, and the
       parts of a hero could end up hanging on themselves: endless recursion, crash. In a fight that can't happen (nobody can be hurt during a double
       attack), only when somebody leaves the game. Now the two let go of each other first. */
#include "g.h"
#define PARTNER(p) (*(u8**)((p)+0x6B8))
#define HOLD(p) (*(s16*)((p)+0x964))
extern void PlayerUnsetGrabbed(u8*,s32),remove_player_geo(s32);
void t_leave(s32 i){
    u8*p=PL(i),*q=PARTNER(p);
    if(q){
        if(HOLD(q)&0x20)PlayerUnsetGrabbed(q,1);
        if(HOLD(p)&0x20)PlayerUnsetGrabbed(p,1);
        HOLD(q)&=~0xF0;HOLD(p)&=~0xF0;PARTNER(q)=0;PARTNER(p)=0;
    }
    remove_player_geo(i);
}

#include "g.h"
#define LEGY 26
static s32 room(s32 i,u8*it){                                             /* can this player carry one more? */
    u8*p=PL(i);PU*s;s32 k=I(it,0x44);
    if(k==1)return I(p,0x1EB8)<lbl_803448A4_;
    if(k==3)return I(p,0x1EBC)<lbl_803448A0_;
    return !((s=shopslot(i,it))&&cnt(s)>=3);
}
void t_legend(s32 i){
    u8*p=PL(i);s32 sel=I(p,0xA68),fl=I(lbl_802897D0,336+i*768+4*sel);u8*it=lbl_80344C14_+sel*80;const char*t;
    if(sel==0)t="*XExit";
    else if(I(p,0x1EC4)>=I(it,0x48)&&room(i,it))t=fl&4?"*XBuy *OSell":"*XBuy";
    else t=fl&4?"*OSell":"";
    DrawTextKeepScale(0.41f,-lbl_80122F40[i],LEGY,6,0xFFFFFF,t);
}
void t_price(char*b,u8*p,u8*it){sprintf(b,room((p-gPlayers)/0x335C,it)?"*X%d":"Full",I(it,0x48));}
const char exitb[]="*TEXIT";

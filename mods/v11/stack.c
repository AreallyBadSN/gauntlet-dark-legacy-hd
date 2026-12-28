#include "g.h"
static PU*held(u8*p,s32 ty,u32 fl){PU*s=SL(p);s32 j;for(j=0;j<11;j++,s++)if(s->t!=0.0f&&s->ty==ty&&s->fl==fl)return s;return 0;}
s32 t_add(u8*p,s32 ty,u32 fl,f32 amt,f32 sec){
    PU*s=held(p,ty,fl);f32 str=sec*F(lbl_80282930[I(p,0)],0x58);s32 ok=1,timed=str>0.0f&&ty!=7&&ty!=8;
    full=0;
    if(!s||single(ty,fl)){
        orig_add(p,ty,fl,amt,sec);
        if(timed&&!single(ty,fl)&&(s=held(p,ty,fl)))s->add=str;           /* remember the time of one */
        return 1;
    }
    if(ty==7||ty==8){if(cnt(s)>=3)ok=0;else{s->add+=amt;s->t+=str;}}
    else if(s->t<0.0f||str<0.0f){
        if(uses(ty,fl)==0.0f||s->add<0.0f||amt<0.0f){orig_add(p,ty,fl,amt,sec);return 1;}
        if(cnt(s)>=3)ok=0;else{s->add+=amt;s->t=str;}
    }else if(s->add>=4.4f&&str<0.5f*s->add)s->t+=str;                                   /* the few safe seconds after coming back */
    else{
        if(s->add<str)s->add=str;
        if(cnt(s)>=3)ok=0;else s->t+=str;
        if(fl&8)*(f32*)&lbl_80344B20_=s->t;
    }
    if(!ok&&gGameMode_==MG_SHOP)full=FULL;
    return ok;
}
s32 t_sell(u8*p,s32 j){                                                   /* 1 = one of several sold, 0 = that was the last */
    PU*s=SL(p)+j;f32 u;
    if(j<0)return 1;
    if(cnt(s)<2)return 0;
    if(s->ty==7||s->ty==8){u=s->t*4.0f/s->add;s->add-=4.0f;s->t-=u;}
    else if(s->t<0.0f)s->add-=uses(s->ty,s->fl);
    else s->t-=s->add;
    return 1;
}
/* ---- item titles ---- */
void t_label(s32 i){
    u8*tb=lbl_802757E0+i*40;const char*l=*(const char**)(tb+0x24);u8*p=PL(i);char b[64];s32 sel=I(tb,0),n,x,y,w;f32 sc=0.45f;
    if(!l||sel<0)return;
    n=cnt(SL(p)+sel);sprintf(b,n>1?"%s x%d":"%s",l,n);
    MBSetFont(6);MBSetFontScaleSpace(sc,sc);w=MBFontStringWidth(b);MBSetFontScaleSpace(1.0f,1.0f);
    x=I(tb,0xC)+12;n=x>394?508-x:114;if(w>n)sc=sc*n/w;
    y=I(tb,0x14)-25+128-I(tb,8);
    if(p[0x1E0+sel]==2)DrawGlowText(sc,x,y,b);else DrawTextKeepScale(sc,x,y,6,0xFFFFFF,b);
}
void t_cnt(u8*p,u8*it,s32 y,s32 a,s32 sel,s32 xc){
    s32 i=(p-gPlayers)/0x335C,n,m;PU*s=I(it,0x48)>0?shopslot(i,it):0;char b[8];
    if(!s||(n=cnt(s))<2)return;
    sprintf(b,"x%d",n);
    if(sel)DrawGlowText(0.42f,xc-31,y+17,b);
    else if((m=DrawTextKeepScale(0.42f,xc-31,y+17,6,0,b)))MBFontMsgSetAlpha(m,a);
}

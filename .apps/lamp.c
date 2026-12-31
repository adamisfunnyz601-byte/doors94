#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
/* Lamplighter: walk the house and keep every lamp alive */
MAIN{Win*w=a->open("Lamplighter",360,420,0);Ev e;int L[36],px,py,turn,over,best=0;u32 r=12345;
 new: for(int i=0;i<36;i++)L[i]=0;for(int i=0;i<4;i++)L[i*11%36]=20;px=py=2;turn=over=0;
 for(;;){while(a->event(w,&e)){int dx=0,dy=0;
   if(e.type==2){dx=e.key==277?1:e.key==275?-1:0;dy=e.key==280?1:e.key==272?-1:0;}
   if(e.type==1){if(IN(e,130,384,100,24))goto new;int x=(e.x-12)/56,y=(e.y-40)/56;if(e.y>=40&&x<6&&y<6){int u=x-px,v=y-py;if(u*u+v*v==1)dx=u,dy=v;}}
   if(!over&&(dx||dy)&&px+dx>=0&&px+dx<6&&py+dy>=0&&py+dy<6){px+=dx;py+=dy;turn++;if(L[py*6+px])L[py*6+px]=20;
     for(int i=0;i<36;i++)if(L[i]&&!--L[i])over=1;
     if(turn%9==0){r=r*1103515245u+turn;int i=(r>>16)%36;if(!L[i])L[i]=20;}if(turn>best)best=turn;}}
  a->fill(w,0,0,w->w,w->h,0x1c1830);char s[40],d[12];scpy(s,over?"A lamp went out! Turns ":"Keep lamps lit. Turns ",40);num(d,turn);scat(s,d,40);scat(s,"  best ",40);num(d,best);scat(s,d,40);a->text(w,8,12,s,0xfff4dc);
  for(int i=0;i<36;i++){int x=12+(i%6)*56,y=40+(i/6)*56;a->fill(w,x,y,52,52,0x3a3058);if(L[i]){int g=L[i]*11;a->fill(w,x+16,y+10,20,24,(g<<16)|((g*3/4)<<8)|0x20);a->fill(w,x+22,y+34,8,12,0x806850);num(d,L[i]);a->text(w,x+2,y+2,d,0xffffff);}}
  a->icon(w,22+px*56,50+py*56,0);button(a,w,130,384,100,"New game");a->sleep(60);}}

#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
MAIN{static const u32 col[]={0x101010,0xffffff,0xc03040,0xe89040,0xf0d860,0x309060,0x3060b0,0x804890};
 u8 px[16000];for(int i=0;i<16000;i++)px[i]=1;char p[104];scpy(p,arg[0]?arg:"C:\\Documents\\picture.pic",104);
 a->read(p,px,16000);Win*w=a->open("Paint",496,370,0);Ev e;int c=0,lx=0,ly=0;const char*st="";
 for(;;){while(a->event(w,&e))if(e.type==1||e.type==3){
   if(e.y<32){if(e.x<200&&e.type==1)c=(e.x-8)/24;if(IN(e,210,4,60,24)&&e.type==1)for(int i=0;i<16000;i++)px[i]=1;
     if(IN(e,276,4,60,24)&&e.type==1)st=a->write(p,px,16000,0)?"Saved":"Failed";continue;}
   int x=(e.x-8)/3,y=(e.y-40)/3;if(e.type==1)lx=x,ly=y;int dx=x-lx,dy=y-ly,n=(dx<0?-dx:dx)>(dy<0?-dy:dy)?(dx<0?-dx:dx):(dy<0?-dy:dy);
   for(int i=0;i<=n;i++){int X=lx+(n?dx*i/n:0),Y=ly+(n?dy*i/n:0);if(X>=0&&X<160&&Y>=0&&Y<100&&c>=0&&c<8)px[Y*160+X]=c;}lx=x;ly=y;}
  a->fill(w,0,0,w->w,w->h,0xd9b98a);for(int i=0;i<8;i++){a->fill(w,8+i*24,6,20,20,col[i]);if(i==c)a->fill(w,8+i*24,27,20,3,0x201830);}
  button(a,w,210,4,60,"Clear");button(a,w,276,4,60,"Save");a->text(w,350,8,st,0x201830);
  for(int y=0;y<100;y++)for(int x=0;x<160;){int n=1;while(x+n<160&&px[y*160+x+n]==px[y*160+x])n++;a->fill(w,8+x*3,40+y*3,n*3,3,col[px[y*160+x]&7]);x+=n;}
  a->sleep(60);}}

#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
MAIN{Win*w=a->open("Character Map",400,230,0);Ev e;char s[40];int n=0;s[0]=0;const char*st="";
 for(;;){while(a->event(w,&e))if(e.type==1){if(IN(e,8,196,60,24)){n=0;s[0]=0;}else if(IN(e,74,196,60,24))st=a->write("C:\\Documents\\chars.txt",s,n,0)?"Saved chars.txt":"Failed";
    else{int c=32+(e.x-8)/24+((e.y-8)/24)*16;if(e.x>=8&&e.x<392&&e.y>=8&&e.y<152&&n<38)s[n++]=c,s[n]=0;}}
  a->fill(w,0,0,w->w,w->h,0xfffaf0);for(int i=0;i<95;i++){char c[2]={32+i,0};a->text(w,16+(i%16)*24,12+(i/16)*24,c,0);}
  a->text(w,8,168,s,0x7a2848);button(a,w,8,196,60,"Clear");button(a,w,74,196,60,"Save");a->text(w,144,200,st,0);a->sleep(60);}}

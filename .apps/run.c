#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
MAIN{Win*w=a->open("Run",340,110,0);Ev e;char q[32];int n=0;q[0]=0;const char*st="Type a program name, then Enter";
 for(;;){while(a->event(w,&e))if(e.type==2){if(e.key=='\b'){if(n)q[--n]=0;}else if(e.key=='\n'){char p[40];scpy(p,q,36);scat(p,".exe",40);if(a->spawn(p,""))a->quit();st="Not found";}
     else if(e.key>32&&e.key<127&&n<30)q[n++]=e.key,q[n]=0;}
  a->fill(w,0,0,w->w,w->h,0xf0ddb8);a->text(w,12,14,st,0);a->fill(w,12,44,310,26,0xffffff);a->text(w,18,49,q,0);a->sleep(50);}}

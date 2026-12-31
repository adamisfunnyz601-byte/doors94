#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
MAIN{Win*w=a->open("System Info",500,320,0);Ev e;for(;;){while(a->event(w,&e));u32 in[9];a->info(in);
 a->fill(w,0,0,w->w,w->h,0xfffaf0);a->text(w,12,10,"Doors 94 beta",0x7a2848);static const char*l[]={"Free memory (KB)","Used memory (KB)","Uptime (s)"};
 for(int i=0;i<3;i++){char d[12];num(d,in[i]);a->text(w,12,40+i*20,l[i],0);a->text(w,200,40+i*20,d,0);}
 char s[80];for(int i=0;i<10&&a->device(i,s);i++)a->text(w,12,108+i*18,s,0x201830);a->sleep(500);}}

#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
MAIN{Win*w=a->open("Control Panel",360,170,0);Ev e;for(;;){u32 in[9];a->info(in);
 while(a->event(w,&e))if(e.type==1){if(IN(e,12,50,200,24))a->setjitter(!in[3]);if(IN(e,12,84,200,24))a->spawn("devmgr.exe","");if(IN(e,12,118,200,24))a->spawn("sysinfo.exe","");}
 a->fill(w,0,0,w->w,w->h,0xfffaf0);a->text(w,12,14,"User:",0);a->text(w,60,14,a->user(),0x7a2848);
 button(a,w,12,50,200,in[3]?"Screen jitter: on":"Screen jitter: off");button(a,w,12,84,200,"Devices");button(a,w,12,118,200,"System info");a->sleep(100);}}

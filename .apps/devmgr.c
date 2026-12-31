#include "api.h"
__attribute__((section(".start"))) void _start(API*a,char*arg){
 Win*w=a->open("Device Manager",560,340,0);Ev e;Proc p[MAXT];static const char*drv[]={"kbd.sys","mouse.sys"};
 for(;;){int n=a->procs(p),pid[2]={0,0};for(int i=0;i<n;i++)for(int k=0;k<2;k++)if(seq(p[i].name,drv[k]))pid[k]=p[i].pid;
  while(a->event(w,&e))if(e.type==1)for(int k=0;k<2;k++)if(IN(e,430,8+k*30,100,24)){if(pid[k])a->kill(pid[k]);else a->spawn(drv[k],"");}
  a->fill(w,0,0,w->w,w->h,0xfffaf0);
  for(int k=0;k<2;k++){a->icon(w,6,4+k*30,6);a->text(w,46,12+k*30,k?"PS/2 mouse - mouse.sys":"PS/2 keyboard - kbd.sys",0);
   a->text(w,270,12+k*30,pid[k]?"running":"stopped",pid[k]?0x208040:0xb02020);button(a,w,430,8+k*30,100,pid[k]?"Disable":"Enable");}
  char s[80];for(int i=0;i<12&&a->device(i,s);i++)a->text(w,12,80+i*20,s,0x201830);
  a->sleep(300);}}

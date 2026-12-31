#include "api.h"
__attribute__((section(".start"))) void _start(API*a,char*arg){
 Win*w=a->open("Task Manager",430,400,0);Ev e;int sel=-1;Proc p[MAXT];
 for(;;){int n=a->procs(p);
  while(a->event(w,&e))if(e.type==1){if(IN(e,8,w->h-30,100,24)){if(sel>0)a->kill(sel);sel=-1;}
    else{int i=(e.y-26)/18;if(e.y>=26&&i<n)sel=p[i].pid;}}
  a->fill(w,0,0,w->w,w->h,0xfffaf0);a->text(w,8,6,"PID  Process            CPU%  Mem KB",0x7a2848);
  for(int i=0;i<n;i++){int y=26+i*18;char s[12];if(p[i].pid==sel)a->fill(w,0,y,w->w,18,0xf4c890);
   num(s,p[i].pid);a->text(w,8,y+1,s,0);a->text(w,48,y+1,p[i].name,0);num(s,p[i].cpu);a->text(w,200,y+1,s,0);num(s,p[i].mem);a->text(w,256,y+1,s,0);}
  button(a,w,8,w->h-30,100,"End task");a->sleep(200);}}

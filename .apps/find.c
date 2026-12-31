#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
MAIN{Win*w=a->open("Find files",460,320,0);Ev e;char q[32];int n=0;q[0]=0;
 for(;;){while(a->event(w,&e))if(e.type==2){if(e.key=='\b'){if(n)q[--n]=0;}else if(e.key>=32&&e.key<127&&n<30)q[n++]=e.key,q[n]=0;}
  a->fill(w,0,0,w->w,w->h,0xfffaf0);a->text(w,8,8,"Name contains:",0);a->fill(w,130,4,300,24,0xf0ddb8);a->text(w,136,8,q,0);
  Ent*E=a->ents();int y=36;for(int i=0;i<MAXF&&n&&y<w->h-16;i++)if(E[i].name[0])for(const char*s=E[i].name;*s;s++){int k=0;while(q[k]&&(s[k]|32)==(q[k]|32))k++;
     if(!q[k]){a->text(w,8,y,E[i].name,0x201830);y+=18;break;}}
  a->sleep(100);}}

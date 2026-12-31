#include "api.h"
__attribute__((section(".start"))) void _start(API*a,char*arg){
 char t[8000],path[104];scpy(path,arg[0]?arg:"C:\\Documents\\note.txt",104);
 int n=a->read(path,t,7999);if(n<0)n=0;Win*w=a->open(path,460,320,0);Ev e;const char*st="F2 saves";
 for(;;){
  while(a->event(w,&e)){
   if((e.type==1&&IN(e,6,4,60,24))||(e.type==2&&e.key==19))st=a->write(path,t,n,0)?"Saved":"Save failed";
   else if(e.type==2){if(e.key=='\b'){if(n)n--;}else if(((e.key>=32&&e.key<127)||e.key=='\n')&&n<7999)t[n++]=e.key;st="Edited";}}
  a->fill(w,0,0,w->w,w->h,0xffffff);a->fill(w,0,0,w->w,32,0xf0ddb8);button(a,w,6,4,60,"Save");a->text(w,80,8,st,0x604060);
  int x=6,y=38;for(int i=0;i<n;i++){if(t[i]=='\n'||x>w->w-14){x=6;y+=16;if(t[i]=='\n')continue;}char c[2]={t[i],0};a->text(w,x,y,c,0);x+=8;}
  a->fill(w,x,y,2,16,0x7a2848);a->sleep(50);}}

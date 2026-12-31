#include "api.h"
__attribute__((section(".start"))) void _start(API*a,char*arg){
 Win*w=a->open("Setup",1024,768,FULL);Ev e;int step=0,n[3]={0},jit=1,f=0,bad=0;char key[24]="",user[24]="",pc[24]="";
 char*box[]={key,user,pc};
 for(;;){
  while(a->event(w,&e)){
   int go=0;
   if(e.type==2){char*s=box[step==0?0:1+f];int l=slen(s);
    if(e.key=='\n')go=1;else if(e.key=='\t')f^=1;else if(e.key=='\b'){if(l)s[l-1]=0;}else if(e.key>=32&&e.key<127&&l<(step?20:19)){s[l]=e.key;s[l+1]=0;}}
   if(e.type==1){if(IN(e,572,520,140,24))go=1;if(step==1){if(IN(e,312,290,400,28))f=0;if(IN(e,312,370,400,28))f=1;if(IN(e,312,430,300,24))jit^=1;}}
   if(go){ if(step==0){if(seq(key,"4679-2618-4819-3813"))step=1,bad=0;else bad=1;}
    else if(step==1&&user[0]&&pc[0]){step=2;}
    else if(step==3)a->power(0); }}
  a->icon(w,0,0,-1);
  a->fill(w,282,170,460,400,0x2b2440);a->fill(w,285,173,454,394,0xf0ddb8);a->icon(w,300,186,0);
  a->text(w,345,194,"Doors 94 Beta Setup",0x401830);
  if(step==0){a->text(w,312,250,"Enter your beta key, with dashes:",0x241a30);a->fill(w,312,290,400,28,0xffffff);a->text(w,320,296,key,0);
   if(bad)a->text(w,312,335,"That beta key is not valid.",0xb02020);button(a,w,572,520,140,"Next");}
  if(step==1){a->text(w,312,265,"Your name (Tab switches box):",0x241a30);a->fill(w,312,290,400,28,0xffffff);a->text(w,320,296,user,0);
   a->text(w,312,345,"Computer name:",0x241a30);a->fill(w,312,370,400,28,0xffffff);a->text(w,320,376,pc,0);
   a->text(w,f?300:300,f?376:296,">",0xb02020);
   a->text(w,312,434,jit?"[x] Screen jitter effect":"[ ] Screen jitter effect",0x241a30);button(a,w,572,520,140,"Install");a->text(w,312,480,"Install ERASES the whole first disk!",0xb02020);}
  if(step==2){a->text(w,312,300,"Writing boot sector, kernel and\nSystem32 to the disk...",0x241a30);a->sleep(600);
   step=a->install(user,pc,jit)?3:4;continue;}
  if(step==3){a->text(w,312,300,"Installed. Doors 94 now boots\nfrom your disk.",0x241a30);button(a,w,572,520,140,"Restart");}
  if(step==4)a->text(w,312,300,"No hard disk found. Add a disk\nof 32 MB or more and restart.",0xb02020);
  a->sleep(40);}}

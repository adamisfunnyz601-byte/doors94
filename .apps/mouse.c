#include "api.h"
__attribute__((section(".start"))) void _start(API*a,char*arg){
 int n=0,p[3];
 for(;;){int c=a->rawmouse();if(c<0){a->sleep(10);continue;}
  if(n==0&&!(c&8))continue;p[n++]=c;
  if(n==3){n=0;int dx=p[1]-((p[0]&16)?256:0),dy=p[2]-((p[0]&32)?256:0);a->postmouse(dx,-dy,p[0]&7);}}}

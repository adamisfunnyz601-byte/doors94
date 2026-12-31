#include "api.h"
__attribute__((section(".start"))) void _start(API*a,char*arg){
 static const char lo[]="\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
 static const char hi[]="\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
 int shift=0,ext=0;
 for(;;){int c=a->rawkey();if(c<0){a->sleep(10);continue;}
  if(c==0xE0){ext=1;continue;}int up=c&128,k=c&127;ext=0;
  if(k==42||k==54){shift=!up;continue;}
  if(k==29||k==56){a->postkey(up?-(k+128):-k);continue;}
  if(up)continue;
  if(k==1)a->postkey(-1); if(k==60)a->postkey(19);        /* F2 = save */
  if(k==72||k==75||k==77||k==80)a->postkey(200+k);
  if(k<58){int ch=(shift?hi:lo)[k];if(ch)a->postkey(ch);}}}

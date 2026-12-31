#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
static const short S[16]={0,105,208,309,407,500,588,669,743,809,866,914,951,978,995,1000};
static int sn(int i){i%=60;if(i<=15)return S[i];if(i<=30)return S[30-i];return -sn(i-30);}
static void hand(API*a,Win*w,int m,int len,u32 c){for(int r=0;r<len;r++)a->fill(w,110+sn(m)*r/1000,110-sn(m+15)*r/1000,3,3,c);}
MAIN{Win*w=a->open("Clock",222,250,0);Ev e;for(;;){while(a->event(w,&e));u32 in[9];a->info(in);char t[8];a->timestr(t);
  int h=(t[0]-'0')*10+t[1]-'0',m=(t[3]-'0')*10+t[4]-'0';a->fill(w,0,0,w->w,w->h,0xfff4dc);
  for(int i=0;i<12;i++)a->fill(w,109+sn(i*5)*96/1000,109-sn(i*5+15)*96/1000,5,5,0x7a2848);
  hand(a,w,h%12*5+m/12,55,0x201830);hand(a,w,m,80,0x201830);hand(a,w,in[5],88,0xc05040);a->text(w,90,226,t,0x201830);a->sleep(200);}}

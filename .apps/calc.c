#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
MAIN{Win*w=a->open("Calculator",216,250,0);Ev e;int acc=0,cur=0,op=0,fresh=1,err=0;static const char*k="789/456*123-C0=+";
 for(;;){while(a->event(w,&e)){int c=0;if(e.type==2)c=e.key=='\n'?'=':e.key;if(e.type==1&&e.y>=44){int i=(e.x-8)/50+((e.y-44)/50)*4;if(i>=0&&i<16&&e.x>=8&&e.x<208)c=k[i];}
   if(c>='0'&&c<='9'){if(fresh)cur=0,fresh=0;if(cur<100000000)cur=cur*10+c-'0';}
   else if(c=='C'||c=='c')acc=cur=op=err=0,fresh=1;
   else if(c=='+'||c=='-'||c=='*'||c=='/'||c=='='){
     if(op&&!fresh){if(op=='+')err|=__builtin_add_overflow(acc,cur,&acc);if(op=='-')err|=__builtin_sub_overflow(acc,cur,&acc);if(op=='*')err|=__builtin_mul_overflow(acc,cur,&acc);
       if(op=='/'){if(cur&&!(cur==-1&&acc<-2147483647))acc/=cur;else err=1;}}else if(!op||!fresh)acc=cur;
     cur=acc;op=c=='='?0:c;fresh=1;}}
  a->fill(w,0,0,w->w,w->h,0xf0ddb8);a->fill(w,8,8,200,28,0xffffff);char s[16];if(cur<0){s[0]='-';num(s+1,-(u32)cur);}else num(s,cur);
  a->text(w,200-slen(s)*8,14,err?"Error":s,0);for(int i=0;i<16;i++){char l[2]={k[i],0};button(a,w,8+(i%4)*50,44+(i/4)*50,46,l);}a->sleep(50);}}

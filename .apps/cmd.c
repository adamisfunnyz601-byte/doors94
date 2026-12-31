#include "api.h"
#define MAIN __attribute__((section(".start"))) void _start(API*a,char*arg)
typedef struct{char s[24][76];int n;char cwd[104];}T;
static void out(T*t,const char*s){do{if(t->n==24){for(int i=0;i<23;i++)scpy(t->s[i],t->s[i+1],76);t->n--;}
 int k=0;while(*s&&*s!='\n'&&k<75)t->s[t->n][k++]=*s++;t->s[t->n++][k]=0;if(*s=='\n')s++;}while(*s);}
static void outn(T*t,const char*l,u32 v,const char*u){char b[80],d[12];scpy(b,l,80);num(d,v);scat(b,d,80);scat(b,u,80);out(t,b);}
static void path(T*t,const char*in,char*o){
 if(!in[0]){scpy(o,t->cwd,104);return;}
 if(seq(in,"..")){scpy(o,t->cwd,104);int l=slen(o);while(l>2&&o[l]!='\\')l--;o[l>2?l:2]=0;return;}
 if(seq(in,"\\")){scpy(o,"C:",104);return;}
 if(in[1]==':'){scpy(o,in,104);return;}
 scpy(o,t->cwd,104);scat(o,"\\",104);scat(o,in,104);}
static int child(const char*n,const char*d){int l=slen(d);for(int i=0;i<l;i++)if(n[i]!=d[i])return 0;if(n[l]!='\\')return 0;
 for(n+=l+1;*n;n++)if(*n=='\\')return 2;return 1;}
static int has(const char*s,const char*f){for(;*s;s++){int i=0;while(f[i]&&(s[i]|32)==(f[i]|32))i++;if(!f[i])return 1;}return 0;}
static int number(const char**p){int v=0,neg=0;while(**p==' ')(*p)++;if(**p=='-')neg=1,(*p)++;while(**p>='0'&&**p<='9')v=v*10+*(*p)++-'0';return neg?-v:v;}
static void run(API*a,Win*w,T*t,char*line){
 char*c=line,*x=line,*y;while(*x&&*x!=' ')x++;if(*x)*x++=0;
 char raw[80];scpy(raw,x,80);y=x;while(*y&&*y!=' ')y++;if(*y)*y++=0;
 char p[104],q[104],buf[2000];path(t,x,p);path(t,y,q);Ent*E=a->ents();int i=a->find(p);u32 in[9];a->info(in);
 if(!c[0])return;
 if(seq(c,"help")){out(t,"files:  dir ls cd pwd type cat copy move ren del mkdir rmdir touch write\n        append find tree size wc\nsystem: tasklist taskkill start mem uptime ver date time whoami\n        devices drivers jitter reboot shutdown\nother:  echo cls calc rand color title history help exit");}
 else if(seq(c,"dir")||seq(c,"ls")){int n=0;for(int k=0;k<MAXF;k++)if(E[k].name[0]&&child(E[k].name,p)==1){char l[104];scpy(l,E[k].dir?"<DIR> ":"      ",104);scat(l,E[k].name+slen(p)+1,104);out(t,l);n++;}outn(t,"",n," item(s)");}
 else if(seq(c,"tree")){for(int k=0;k<MAXF;k++)if(E[k].name[0]&&child(E[k].name,p))out(t,E[k].name);}
 else if(seq(c,"cd")){if(!x[0]||(p[2]==0)||(i>=0&&E[i].dir))scpy(t->cwd,p,104);else out(t,"No such folder");}
 else if(seq(c,"pwd"))out(t,t->cwd);
 else if(seq(c,"type")||seq(c,"cat")||seq(c,"wc")){int n=a->read(p,buf,1999);if(n<0||(i>=0&&E[i].dir))out(t,"No such file");
   else{buf[n]=0;if(c[0]=='w'){int l=0;for(int k=0;k<n;k++)l+=buf[k]=='\n';outn(t,"lines: ",l,"");outn(t,"bytes: ",n,"");}else out(t,buf);}}
 else if(seq(c,"copy")){static const int max=2000;if(i<0||E[i].dir||!y[0]||E[i].size>max)out(t,"copy needs a file under 2000 bytes and a new name");
   else{int n=a->read(p,buf,max);out(t,a->find(q)<0&&a->write(q,buf,n,0)?"Copied":"Copy failed");}}
 else if(seq(c,"move")||seq(c,"ren"))out(t,y[0]&&a->move(p,q)?"Done":"Failed");
 else if(seq(c,"del")||seq(c,"rmdir")){if(x[0]&&i>=0&&(c[0]=='r')==E[i].dir){a->del(p);out(t,"Deleted");}else out(t,"Not found");}
 else if(seq(c,"mkdir")||seq(c,"touch")){out(t,x[0]&&i<0&&a->write(p,"",0,c[0]=='m')?"Created":"Failed");}
 else if(seq(c,"write")||seq(c,"append")){int n=c[0]=='a'?a->read(p,buf,1900):0;if(n<0)n=0;buf[n]=0;scat(buf,raw+slen(x)+(y[0]?1:0),2000);scat(buf,"\n",2000);
   out(t,x[0]&&a->write(p,buf,slen(buf),0)?"Saved":"Failed");}
 else if(seq(c,"find")){for(int k=0;k<MAXF;k++)if(x[0]&&E[k].name[0]&&has(E[k].name,x))out(t,E[k].name);}
 else if(seq(c,"size")){if(i>=0)outn(t,"",E[i].size," bytes");else out(t,"Not found");}
 else if(seq(c,"tasklist")){Proc pr[MAXT];int n=a->procs(pr);for(int k=0;k<n;k++){char d[12],l[60];num(d,pr[k].pid);scpy(l,d,60);scat(l,"  ",60);scat(l,pr[k].name,60);out(t,l);}}
 else if(seq(c,"taskkill")){const char*s=x;out(t,a->kill(number(&s))?"Ended":"No such task");}
 else if(seq(c,"start")){char n[40];scpy(n,x,36);if(!has(n,"."))scat(n,".exe",40);if(!a->spawn(n,y[0]?q:""))out(t,"Cannot start that");}
 else if(seq(c,"mem")){outn(t,"used ",in[1]," KB");outn(t,"free ",in[0]," KB");}
 else if(seq(c,"uptime"))outn(t,"up ",in[2]," seconds");
 else if(seq(c,"ver"))out(t,"Doors 94 beta");
 else if(seq(c,"date")){outn(t,"day ",in[6],"");outn(t,"month ",in[7],"");outn(t,"year ",in[8],"");}
 else if(seq(c,"time")){a->timestr(p);out(t,p);}
 else if(seq(c,"whoami"))out(t,a->user());
 else if(seq(c,"devices")){char s[80];for(int k=0;k<12&&a->device(k,s);k++)out(t,s);}
 else if(seq(c,"drivers"))out(t,"kbd.sys and mouse.sys (files)\ndisplay and disk (built into kernel)");
 else if(seq(c,"jitter")){a->setjitter(seq(x,"on"));out(t,seq(x,"on")?"Jitter on":"Jitter off");}
 else if(seq(c,"echo"))out(t,raw);
 else if(seq(c,"cls"))t->n=0;
 else if(seq(c,"calc")){const char*s=raw;int v=number(&s);while(*s){while(*s==' ')s++;char op=*s;if(!op)break;s++;int u=number(&s);
     if(op=='+')v+=u;else if(op=='-')v-=u;else if(op=='*')v*=u;else if(op=='/'&&u&&!(u==-1&&v<-2147483647))v/=u;else{out(t,"Bad sum");return;}}
   outn(t,v<0?"= -":"= ",v<0?-v:v,"");}
 else if(seq(c,"rand")){static const char*z="";outn(t,z,(in[2]*1103515245u+in[5]*12345u)%100," (0-99)");}
 else if(seq(c,"title"))scpy(w->title,raw,60);
 else if(seq(c,"reboot"))a->power(0); else if(seq(c,"shutdown"))a->power(1);
 else out(t,"Unknown command. Type help.");}
MAIN{
 T t;t.n=0;scpy(t.cwd,"C:",104);Win*w=a->open("Terminal",640,440,0);Ev e;char line[80],last[80];int l=0,green=1;last[0]=0;
 out(&t,"Doors 94 Terminal. Type help.");
 for(;;){
  while(a->event(w,&e))if(e.type==2){
   if(e.key=='\n'){line[l]=0;char s[190];scpy(s,t.cwd,190);scat(s,"> ",190);scat(s,line,190);out(&t,s);
     if(seq(line,"exit")){Proc pr[MAXT];(void)pr;a->quit();}
     if(seq(line,"color"))green^=1;else if(seq(line,"history"))out(&t,last);else{scpy(last,line,80);run(a,w,&t,line);}l=0;}
   else if(e.key=='\b'){if(l)l--;}else if(e.key==272){scpy(line,last,80);l=slen(line);}
   else if(e.key>=32&&e.key<127&&l<70)line[l++]=e.key;}
  u32 fg=green?0x90f0a0:0xffd890;a->fill(w,0,0,w->w,w->h,0x141024);int y=4,first=t.n-(w->h-28)/16;if(first<0)first=0;
  for(int i=first;i<t.n;i++,y+=16)a->text(w,6,y,t.s[i],fg);
  line[l]=0;char s[190];scpy(s,t.cwd,190);scat(s,"> ",190);scat(s,line,190);scat(s,"_",190);a->text(w,6,y,s,0xffffff);a->sleep(50);}}

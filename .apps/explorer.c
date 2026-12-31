#include "api.h"
static int parent_is(const char*name,const char*dir){int n=slen(dir);for(int i=0;i<n;i++)if(name[i]!=dir[i])return 0;
 if(name[n]!='\\')return 0;for(name+=n+1;*name;name++)if(*name=='\\')return 0;return 1;}
static int ends(const char*s,const char*x){int a=slen(s),b=slen(x);return a>=b&&seq(s+a-b,x);}
static void files(API*a,const char*start){
 char path[104];scpy(path,start,104);Win*w=a->open(path,520,360,0);Ev e;int sel=-1,serial=1;
 for(;;){
  Ent*E=a->ents();int cols=(w->w-10)/120,list[MAXF],n=0;if(cols<1)cols=1;
  for(int i=0;i<MAXF;i++)if(E[i].name[0]&&parent_is(E[i].name,path))list[n++]=i;
  while(a->event(w,&e))if(e.type==1){
   if(IN(e,6,4,50,24)){int l=slen(path);while(l>2&&path[l]!='\\')l--;path[l>2?l:2]=0;sel=-1;}
   else if(IN(e,62,4,100,24)||IN(e,168,4,100,24)){int dir=e.x<162;char p[104];
    do{char d[12];num(d,serial++);scpy(p,path,104);scat(p,dir?"\\folder":"\\file",104);scat(p,d,104);if(!dir)scat(p,".txt",104);}while(a->find(p)>=0);
    a->write(p,"",0,dir);}
   else if(IN(e,274,4,70,24)){if(sel>=0&&E[sel].name[0]){char*s=E[sel].name;const char*b=s;for(const char*q=s;*q;q++)if(*q=='\\')b=q+1;
     int bin=1;for(int i=0;i<12;i++)if(s[i]!="C:\\Recycled\\"[i]){bin=0;break;}
     if(bin)a->del(s);else{char p[104],d[12];int k=0;scpy(p,"C:\\Recycled\\",104);scat(p,b,104);
      while(a->find(p)>=0&&k<50){num(d,++k);scpy(p,"C:\\Recycled\\",104);scat(p,d,104);scat(p,b,104);}
      a->move(s,p);}}sel=-1;}
   else for(int k=0;k<n;k++)if(IN(e,10+(k%cols)*120,38+(k/cols)*62,112,58)){int i=list[k];
     if(sel!=i){sel=i;break;} sel=-1;            /* second click opens */
     if(E[i].dir)scpy(path,E[i].name,104);
     else if(ends(E[i].name,".exe")){if(ends(E[i].name,"setup.exe")||ends(E[i].name,"logsvc.exe"))break;a->spawn(E[i].name,"");}
     else if(ends(E[i].name,".pic"))a->spawn("paint.exe",E[i].name);
     else if(!ends(E[i].name,".sys")&&!ends(E[i].name,".bin"))a->spawn("notepad.exe",E[i].name);break;}}
  scpy(w->title,path,64);if(!path[2])scpy(w->title,"Disk (C:)",64);
  a->fill(w,0,0,w->w,w->h,0xfffaf0);a->fill(w,0,0,w->w,32,0xf0ddb8);
  button(a,w,6,4,50,"Up");button(a,w,62,4,100,"New folder");button(a,w,168,4,100,"New file");button(a,w,274,4,70,"Delete");
  for(int k=0;k<n;k++){Ent*f=E+list[k];int x=10+(k%cols)*120,y=38+(k/cols)*62;const char*nm=f->name+slen(path)+1;char s[15];scpy(s,nm,15);
   if(list[k]==sel)a->fill(w,x,y,112,56,0xf4c890);
   a->icon(w,x+40,y+2,f->dir?1:ends(nm,".exe")?3:ends(nm,".sys")?6:2);a->text(w,x+56-slen(s)*4,y+36,s,0x201830);}
  a->sleep(60);}}
typedef struct{const char*n,*p,*a;int sub;}Item;
static const Item M[5][9]={
 {{"Programs  >",0,0,1},{"Documents","explorer.exe","C:\\Documents",0},{"Control Panel","control.exe","",0},{"Find files","find.exe","",0},
  {"Run...","run.exe","",0},{"Help","notepad.exe","C:\\Doors\\help.txt",0},{"Restart","@r","",0},{"Shut down","@s","",0}},
 {{"Accessories >",0,0,2},{"Games       >",0,0,3},{"System      >",0,0,4},{"Terminal","cmd.exe","",0},{"Explorer","explorer.exe","C:",0}},
 {{"Notepad","notepad.exe","",0},{"Paint","paint.exe","",0},{"Calculator","calc.exe","",0},{"Clock","clock.exe","",0},{"Character Map","charmap.exe","",0}},
 {{"Lamplighter","lamp.exe","",0}},
 {{"Task Manager","taskmgr.exe","",0},{"Device Manager","devmgr.exe","",0},{"System Info","sysinfo.exe","",0}}};
__attribute__((section(".start"))) void _start(API*a,char*arg){
 if(arg[0]){files(a,arg);}
 Win*d=a->open("desktop",1024,736,DESK),*b=a->open("taskbar",1024,32,BAR),*m[3]={0,0,0};Ev e;int id[3],depth=0,bw=140;
 static const char*name[]={"My Disk","Documents","Recycle Bin","Terminal","Notepad","Paint"};
 static const char*prog[]={"explorer.exe","explorer.exe","explorer.exe","cmd.exe","notepad.exe","paint.exe"};
 static const char*args[]={"C:","C:\\Documents","C:\\Recycled","","",""};static const int ic[]={4,1,1,3,2,2};
 for(;;){
  Win*l[MAXW];int n=a->windows(l);bw=n>6?860/n:140;
  while(a->event(d,&e))if(e.type==1){depth=0;for(int i=0;i<6;i++)if(IN(e,10,14+i*76,96,64))a->spawn(prog[i],args[i]);}
  while(a->event(b,&e))if(e.type==1){if(e.x<90){depth=depth?0:1;id[0]=0;}else{int i=(e.x-96)/bw;if(i<n)a->focus(l[i]);depth=0;}}
  for(int L=0;L<3;L++)if(m[L])while(a->event(m[L],&e))if(e.type==1){int i=(e.y-2)/24;const Item*t=&M[id[L]][i];
     if(i<0||i>8||!t->n)continue;
     if(t->sub){for(int k=L+1;k<3;k++)if(m[k]){a->close(m[k]);m[k]=0;}id[L+1]=t->sub;depth=L+2;}
     else{if(t->p[0]=='@')a->power(t->p[1]=='s');else a->spawn(t->p,t->a);depth=0;}break;}
  for(int L=0;L<3;L++){
   if(L>=depth){if(m[L]){a->close(m[L]);m[L]=0;}continue;}
   int c=0;while(c<9&&M[id[L]][c].n)c++;
   if(!m[L]){m[L]=a->open("menu",180,c*24+4,FULL);m[L]->x=L*180;m[L]->y=736-c*24-4;}
   a->fill(m[L],0,0,180,c*24+4,0x2b2440);a->fill(m[L],1,1,178,c*24+2,0xf0ddb8);a->fill(m[L],1,1,8,c*24+2,0x7a2848);
   for(int i=0;i<c;i++)a->text(m[L],18,6+i*24,M[id[L]][i].n,0x201830);}
  a->icon(d,0,0,-1);
  for(int i=0;i<6;i++){a->icon(d,42,16+i*76,ic[i]);int x=58-slen(name[i])*4;a->fill(d,x-2,52+i*76,slen(name[i])*8+4,16,0x2b2440);a->text(d,x,52+i*76,name[i],0xfff4dc);}
  a->fill(b,0,0,1024,32,0xd9b98a);a->fill(b,0,0,1024,2,0xfff4dc);button(a,b,4,4,86,"  Doors");a->icon(b,4,0,0);
  for(int i=0;i<n;i++){char s[16];scpy(s,l[i]->title,(bw-10)/8+1>16?16:(bw-10)/8+1);button(a,b,96+i*bw,4,bw-6,s);}
  char t[8];a->timestr(t);a->text(b,968,8,t,0x201830);
  a->sleep(50);}}

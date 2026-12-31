#include "api.h"
#define SW 1024
#define SH 768
#define IMG ((u8*)0x600000)
#define FS0 1024
#define SLOT 256
extern void soft(),irq0(),irq1(),irq12(),fault(),yield();
static inline void outb(u16 p,u8 v){asm volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline u8 inb(u16 p){u8 v;asm volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void outl(u16 p,u32 v){asm volatile("outl %0,%1"::"a"(v),"Nd"(p));}
static inline u32 inl(u16 p){u32 v;asm volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static inline u32 lock(){u32 f;asm volatile("pushf; pop %0; cli":"=r"(f));return f;}
static inline void unlock(u32 f){if(f&0x200)asm volatile("sti");}
void*memcpy(void*d,const void*s,u32 n){void*r=d;asm volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory");return r;}
void*memset(void*d,int c,u32 n){void*r=d;asm volatile("rep stosb":"+D"(d),"+c"(n):"a"(c):"memory");return r;}
static void blit32(u32*d,const u32*s,int n){asm volatile("rep movsl":"+D"(d),"+S"(s),"+c"(n)::"memory");}

/* ---- tasks and heap ---- */
typedef struct { int pid,alive; u32 esp,ticks,last,wake; int cpu; char name[32],arg[104]; void*stack; } Task;
static Task T[MAXT]; static int cur,nextpid=1; volatile u32 ticks;
typedef struct Blk { u32 size; int owner; struct Blk*next; u32 pad; } Blk;
static Blk*heap=(Blk*)0x1000000;
static void*alloc(u32 n,int owner){u32 f=lock();n=(n+15)&~15;
 for(Blk*b=heap;b;b=b->next){
  while(b->owner<0&&b->next&&b->next->owner<0){b->size+=16+b->next->size;b->next=b->next->next;}
  if(b->owner<0&&b->size>=n){ if(b->size>n+64){Blk*c=(Blk*)((u8*)(b+1)+n);c->size=b->size-n-16;c->owner=-1;c->next=b->next;b->next=c;b->size=n;}
   b->owner=owner;memset(b+1,0,n);unlock(f);return b+1;}}
 unlock(f);return 0;}
static u32 pick(){
 for(int k=1;k<=MAXT;k++){int i=(cur+k)%MAXT;if(i!=1&&T[i].alive&&ticks>=T[i].wake){cur=i;return T[i].esp;}}
 cur=1;return T[1].esp;}
u32 swtch(u32 esp){T[cur].esp=esp;return pick();}
u32 sched(u32 esp){
 T[cur].esp=esp;T[cur].ticks++;ticks++;
 if(ticks%100==0)for(int i=0;i<MAXT;i++){T[i].cpu=T[i].ticks-T[i].last;if(T[i].cpu>100)T[i].cpu=100;T[i].last=T[i].ticks;}
 return pick();}
static void ksleep(int ms){T[cur].wake=ticks+ms/10+1;while(ticks<T[cur].wake)yield();}
static Win W[MAXW]; static int Z[MAXW],nz;
static void zremove(int w){int j=0;for(int i=0;i<nz;i++)if(Z[i]!=w)Z[j++]=Z[i];nz=j;}
static void wclose(Win*w){u32 f=lock();if(w->used){zremove(w-W);w->used=0;for(Blk*b=heap;b;b=b->next)if((u32*)(b+1)==w->px)b->owner=-1;}unlock(f);}
static void reap(int i){T[i].alive=0;for(int w=0;w<MAXW;w++)if(W[w].used&&W[w].owner==T[i].pid)wclose(W+w);
 for(Blk*b=heap;b;b=b->next)if(b->owner==T[i].pid)b->owner=-1;}
static int kkill(int pid){u32 f=lock();for(int i=2;i<MAXT;i++)if(T[i].alive&&T[i].pid==pid){reap(i);unlock(f);if(i==cur)for(;;)yield();return 1;}unlock(f);return 0;}
static int mktask(const char*name,void(*fn)(void*,char*),void*a,const char*arg){u32 f=lock();
 for(int i=1;i<MAXT;i++)if(!T[i].alive){
  Task*t=T+i;if(!t->stack)t->stack=alloc(32768,0);
  t->pid=nextpid++;scpy(t->name,name,32);scpy(t->arg,arg?arg:"",104);
  u32*s=(u32*)((u8*)t->stack+32768);*--s=(u32)t->arg;*--s=(u32)a;*--s=0;
  *--s=0x202;*--s=8;*--s=(u32)fn;for(int r=0;r<8;r++)*--s=0;
  t->esp=(u32)s;t->ticks=t->last=t->wake=t->cpu=0;t->alive=1;unlock(f);return t->pid;}
 unlock(f);return 0;}
void onfault(){ if(cur<2){for(;;)asm("cli;hlt");} reap(cur); }

/* ---- disk (ATA PIO) and filesystem ---- */
static int ata_wait(int drq){for(int i=0;i<2000000;i++){u8 s=inb(0x1F7);if(!(s&0x80)&&(!drq||(s&8)))return !(s&1);}return 0;}
static int ata(u32 lba,void*buf,int write){u16*p=buf;
 if(!ata_wait(0))return 0;
 outb(0x1F6,0xE0|(lba>>24));outb(0x1F2,1);outb(0x1F3,lba);outb(0x1F4,lba>>8);outb(0x1F5,lba>>16);outb(0x1F7,write?0x30:0x20);
 if(!ata_wait(1))return 0;
 int n=256;if(write){asm volatile("rep outsw":"+S"(p),"+c"(n):"d"((u16)0x1F0));outb(0x1F7,0xE7);return ata_wait(0);}
 asm volatile("rep insw":"+D"(p),"+c"(n):"d"((u16)0x1F0):"memory");return 1;}
static struct { char magic[8],user[32],pc[32]; int jitter; u8 pad[436]; } SB;
static Ent E[MAXF]; static int installed,hasdisk;
static void sync(){for(int i=0;i<32;i++)ata(FS0+1+i,(u8*)E+i*512,1);}
static int kfind(const char*p){for(int i=0;i<MAXF;i++)if(E[i].name[0]&&seq(E[i].name,p))return i;return -1;}
static int kread(const char*p,void*buf,int max){u32 f=lock();int i=kfind(p),n=-1;u8 s[512];
 if(i>=0){n=E[i].size<max?E[i].size:max;for(int o=0;o<n;o+=512){ata(FS0+64+i*SLOT+o/512,s,0);memcpy((u8*)buf+o,s,n-o<512?n-o:512);}}
 unlock(f);return n;}
static int kwrite(const char*p,const void*buf,int n,int dir){u32 f=lock();int i=kfind(p);u8 s[512];
 if(i<0)for(i=0;i<MAXF&&E[i].name[0];i++);
 if(i>=MAXF||n>SLOT*512||slen(p)>103){unlock(f);return 0;}
 for(int o=0;o<n;o+=512){memset(s,0,512);memcpy(s,(u8*)buf+o,n-o<512?n-o:512);ata(FS0+64+i*SLOT+o/512,s,1);}
 scpy(E[i].name,p,104);E[i].size=n;E[i].dir=dir;sync();unlock(f);return 1;}
static int kdel(const char*p){u32 f=lock();int i=kfind(p);
 if(i>=0&&E[i].dir){int n=slen(p);for(int j=0;j<MAXF;j++){int k=0;while(k<n&&E[j].name[k]==p[k])k++;if(k==n&&E[j].name[n]=='\\')E[j].name[0]=0;}}
 if(i>=0){E[i].name[0]=0;sync();}unlock(f);return i>=0;}

static int under(const char*n,const char*d){int k=0;while(d[k]&&n[k]==d[k])k++;return !d[k]&&n[k]=='\\';}
static int kmove(const char*a,const char*b){u32 f=lock();int i=kfind(a),ok=0;char par[104];scpy(par,b,104);
 int l=slen(par);while(l>2&&par[l]!='\\')l--;par[l]=0;
 if(i>=0&&kfind(b)<0&&slen(b)<104&&!under(b,a)&&(l<=2||kfind(par)>=0)){int n=slen(a);
  for(int j=0;j<MAXF;j++)if(E[j].name[0]&&under(E[j].name,a)){char t[208];scpy(t,b,208);scat(t,E[j].name+n,208);scpy(E[j].name,t,104);}
  scpy(E[i].name,b,104);sync();ok=1;}
 unlock(f);return ok;}
/* program archive appended to the image: [name 16][size 4][data] ..., marked "DPAK" */
extern u8 __end_image[];
static u8*archive(){u32 n=*(u32*)(IMG+IMGBYTES-4);return IMG+n;}
static u8*packed(const char*name,u32*size){u8*p=archive();
 while(*p){*size=*(u32*)(p+16);if(seq((char*)p,name))return p+20;p+=20+*size;}return 0;}
static const char*base(const char*p){const char*r=p;for(;*p;p++)if(*p=='\\')r=p+1;return r;}
static const char*PROGS[]={"explorer.exe","setup.exe","notepad.exe","taskmgr.exe","devmgr.exe","logsvc.exe","kbd.sys","mouse.sys","cmd.exe","calc.exe","paint.exe","clock.exe","charmap.exe","control.exe","sysinfo.exe","find.exe","run.exe","lamp.exe",0};
static API api;
static int kspawn(const char*name,const char*arg){
 const char*b=base(name);int k=0;while(PROGS[k]&&!seq(PROGS[k],b))k++;if(!PROGS[k])return 0;
 u8*slot=(u8*)(0x800000+k*0x40000);int running=0;u32 f=lock();
 for(int i=2;i<MAXT;i++)if(T[i].alive&&seq(T[i].name,b))running=1;
 if(!running){ memset(slot,0,0x40000); u32 n;u8*p;char path[104]="C:\\Doors\\System32\\";scat(path,b,104);
  if(installed){if(kread(path,slot,0x40000)<=0){unlock(f);return 0;}}
  else{if(!(p=packed(b,&n))){unlock(f);return 0;}memcpy(slot,p,n);} }
 unlock(f);return mktask(b,(void(*)(void*,char*))slot,&api,arg);}

static void mkdir_(const char*p){if(kfind(p)<0)kwrite(p,"",0,1);}
static void sysfiles(){
 static const char*d[]={"C:\\Doors","C:\\Doors\\System32","C:\\Documents","C:\\Programs","C:\\Recycled",0};
 for(int i=0;d[i];i++)mkdir_(d[i]);
 for(int i=0;PROGS[i];i++){u32 n;u8*p=packed(PROGS[i],&n);char path[104]="C:\\Doors\\System32\\";scat(path,PROGS[i],104);if(p)kwrite(path,p,n,0);}
 static const char help[]="DOORS 94 HELP\n\nDoors button: menu. Ctrl+Esc: Task Manager.\nExplorer: click twice to open. Delete moves to the Recycle Bin;\ndeleting inside the bin is permanent.\nTerminal: type help.\nRecovery: spam F12 while booting.\n";
 kwrite("C:\\Doors\\help.txt",help,sizeof help-1,0);
 kwrite("C:\\Doors\\kernel.bin",IMG+2048,IMGBYTES-2048,0);}
static int kinstall(const char*user,const char*pc,int jit){
 if(!hasdisk)return 0;u32 f=lock();
 for(int i=0;i<IMGBYTES/512;i++)ata(i,IMG+i*512,1);
 memset(E,0,sizeof E);sync();sysfiles();
 static const char hi[]="Welcome to Doors 94 beta.\nEdit this file and press Save.\n";
 kwrite("C:\\Documents\\welcome.txt",hi,sizeof hi-1,0);
 memset(&SB,0,512);scpy(SB.magic,"DOORS94",8);scpy(SB.user,user,32);scpy(SB.pc,pc,32);SB.jitter=jit;ata(FS0,&SB,1);
 installed=1;unlock(f);return 1;}

/* ---- graphics ---- */
static u32 *back=(u32*)0x200000,*wall=(u32*)0x500000-0, *fb; static int pitch;
#define FONT ((u8*)0x1000)
static const u8 BAY[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
static u32 mix(u32 a,u32 b,int t,int x,int y){ /* t 0..256, ordered dither into 6-bit steps */
 int d=BAY[y&3][x&3]*2,r=0;for(int s=0;s<24;s+=8){int va=a>>s&255,vb=b>>s&255,v=va+(vb-va)*t/256+d-15;v=v<0?0:v>255?255:v;r|=(v&0xF0)<<s;}return r;}
typedef struct { u32*px; int w,h,stride; } Surf;
static void rect(Surf s,int x,int y,int w,int h,u32 c){if(x<0)w+=x,x=0;if(y<0)h+=y,y=0;if(x+w>s.w)w=s.w-x;if(y+h>s.h)h=s.h-y;
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)s.px[(y+j)*s.stride+x+i]=c;}
static void text(Surf s,int x,int y,const char*t,u32 c,int z){int x0=x;
 for(;*t;t++){if(*t=='\n'){x=x0;y+=16*z;continue;}for(int j=0;j<16;j++)for(int i=0;i<8;i++)if(FONT[(u8)*t*16+j]&(128>>i))rect(s,x+i*z,y+j*z,z,z,c);x+=8*z;}}
/* quad with vertical edges: left x0 (top a0,bottom b0) to right x1 (top a1,bottom b1) */
static void slab(Surf s,int x0,int a0,int b0,int x1,int a1,int b1,u32 c0,u32 c1){
 for(int x=x0;x<x1;x++){int t=(x-x0)*256/(x1-x0),a=a0+(a1-a0)*t/256,b=b0+(b1-b0)*t/256;
  for(int y=a;y<b;y++)if(x>=0&&y>=0&&x<s.w&&y<s.h)s.px[y*s.stride+x]=mix(c0,c1,t,x,y);}}
static void door(Surf s,int x,int y,int u){ /* half-open 3D door, 32u x 32u */
 slab(s,x+5*u,y+2*u,y+30*u,x+25*u,y+2*u,y+30*u,0x8a5a3a,0x4a2c20);
 slab(s,x+7*u,y+4*u,y+30*u,x+23*u,y+4*u,y+30*u,0xfff2a8,0xe07838);
 slab(s,x+7*u,y+5*u,y+30*u,x+16*u,y+8*u,y+32*u,0xc96a3c,0x6e2f28);
 slab(s,x+16*u,y+8*u,y+32*u,x+18*u,y+7*u,y+31*u,0x4a1f1c,0x2a1010);
 /* top edge of the open door */
 slab(s,x+7*u,y+5*u,y+6*u,x+16*u,y+8*u,y+9*u,0xffd0a0,0xf0a870);
 slab(s,x+16*u,y+8*u,y+9*u,x+18*u,y+7*u,y+8*u,0xf0a870,0xc08060);
 rect(s,x+13*u,y+18*u,2*u,2*u,0xffe070);}
static void icon(Surf s,int x,int y,int k){ /* 0 door 1 folder 2 text 3 program 4 computer 5 tasks 6 chip */
 if(k==0){door(s,x,y,1);return;}
 if(k==1){slab(s,x+3,y+6,y+12,x+14,y+6,y+12,0xc98a30,0xe0a840);slab(s,x+3,y+10,y+27,x+29,y+10,y+27,0xffe9a0,0xc8802c);return;}
 if(k==2){slab(s,x+7,y+3,y+29,x+25,y+3,y+29,0xffffff,0xb8b0d0);for(int i=9;i<26;i+=4)rect(s,x+10,y+i,12,1,0x403860);return;}
 if(k==4){slab(s,x+4,y+4,y+23,x+28,y+4,y+23,0xf0e0c0,0x907860);slab(s,x+7,y+7,y+20,x+25,y+7,y+20,0x60d0c0,0x203870);rect(s,x+9,y+25,14,4,0x806850);return;}
 slab(s,x+3,y+5,y+28,x+29,y+5,y+28,0xd8d0e8,0x605880);rect(s,x+5,y+7,22,4,0x283878);
 if(k==5)for(int i=0;i<5;i++)rect(s,x+7+i*4,y+25-(i*5%11+3),3,i*5%11+3,0x208050);
 if(k==6){rect(s,x+10,y+14,12,11,0x206048);for(int i=11;i<22;i+=3){rect(s,x+i,y+12,1,2,0x222222);rect(s,x+i,y+25,1,2,0x222222);}}}
static void wallpaper(){Surf s={wall,SW,SH,SW};
 for(int y=0;y<SH;y++)for(int x=0;x<SW;x++)wall[y*SW+x]=y<430?mix(0x1c1850,0xd06070,y*256/430,x,y):mix(0xffb060,0xd06070,(y-430)*2>256?256:(y-430)*2,x,y);
 for(int i=0;i<140;i++){u32 r=(i+7)*2654435761u;r^=r>>13;r*=1274126177u;int x=(r>>4)%SW,y=(r>>18)%260;rect(s,x,y,2,2,0xfff0d0);}
 for(int x=0;x<SW;x++){int a=(x%600)-300;int h1=470+a*a/900,b=((x+260)%520)-260,h2=560+b*b/800;
  for(int y=h1;y<SH;y++)wall[y*SW+x]=mix(0x584080,0x281c48,(y-h1)*256/300,x,y);
  for(int y=h2;y<SH;y++)wall[y*SW+x]=mix(0x205048,0x081818,(y-h2)*256/220,x,y);}
 slab(s,690,520,600,800,520,600,0x50304a,0x30182c);slab(s,680,520,522,745,470,522,0x903848,0x903848);slab(s,745,470,522,810,520,522,0x682838,0x682838);
 door(s,729,540,2);rect(s,702,540,18,16,0xffd870);rect(s,770,540,18,16,0xffd870);}
static int jit(){return (int)((ticks*1103515245u>>16)%5)-2;}
static void present(int dx){for(int y=0;y<SH;y++){u32*d=(u32*)((u8*)fb+y*pitch);if(dx>0)blit32(d+dx,back+y*SW,SW-dx);else blit32(d,back+y*SW-dx,SW+dx);}}

/* ---- input ---- */
static u8 kq[64],mq[192];static volatile int kh,kt,mh,mt;static int mx=512,my=384,mb,drag,dox,doy;
void onkey(){u8 c=inb(0x60);kq[kh++%64]=c;outb(0x20,0x20);}
void onmouse(){mq[mh++%192]=inb(0x60);outb(0xA0,0x20);outb(0x20,0x20);}
static int rawkey(){return kt==kh?-1:kq[kt++%64];}
static int rawmouse(){return mt==mh?-1:mq[mt++%192];}
static void push(Win*w,Ev e){w->q[w->qh++%64]=e;}
static void focus(Win*w){u32 f=lock();int i=w-W;zremove(i);Z[nz++]=i;w->min=0;unlock(f);}
static Win*top(){for(int i=nz-1;i>=0;i--){Win*w=W+Z[i];if(!w->min&&!(w->flags&(DESK|BAR)))return w;}return 0;}
static int ctrl,alt; static Win*grab;
static void postkey(int c){
 if(c==-29){ctrl=1;return;} if(c==-157){ctrl=0;return;} if(c==-56){alt=1;return;} if(c==-184){alt=0;return;}
 if(c==-1&&ctrl){kspawn("taskmgr.exe","");return;}
 Win*w=top();if(w&&c>0)push(w,(Ev){2,0,0,c});}
static void postmouse(int dx,int dy,int b){u32 f=lock();
 mx+=dx;my+=dy;mx=mx<0?0:mx>SW-1?SW-1:mx;my=my<0?0:my>SH-1?SH-1:my;
 int down=(b&1)&&!(mb&1);mb=b;
 if(!(b&1))drag=0,grab=0;
 else if(!down&&!drag&&grab&&grab->used)push(grab,(Ev){3,mx-grab->x,my-grab->y,0});
 if(drag){Win*w=top();if(w){ if(drag==1){w->x=mx-dox;w->y=my-doy;if(w->y<24)w->y=24;if(w->y>SH-60)w->y=SH-60;}
   else{w->w=mx-w->x+dox;w->h=my-w->y+doy;w->w=w->w<240?240:w->w>SW?SW:w->w;w->h=w->h<140?140:w->h>700?700:w->h;}}}
 else if(down){Win*hit=0;int part=0;
  for(int i=nz-1;i>=0&&!hit;i--){Win*w=W+Z[i];if(w->min)continue;int fr=!(w->flags&(FULL|DESK|BAR));
   if(mx>=w->x-(fr?3:0)&&mx<w->x+w->w+(fr?3:0)&&my>=w->y-(fr?24:0)&&my<w->y+w->h+(fr?3:0)){hit=w;
    if(fr&&my<w->y)part=mx>w->x+w->w-22?3:mx>w->x+w->w-44?4:1; else if(fr&&mx>w->x+w->w-16&&my>w->y+w->h-16)part=2;}}
  if(hit){ if(!(hit->flags&(DESK|BAR)))focus(hit);
   if(part==1){drag=1;dox=mx-hit->x;doy=my-hit->y;} else if(part==2){drag=2;dox=hit->x+hit->w-mx;doy=hit->y+hit->h-my;}
   else if(part==3)kkill(hit->owner); else if(part==4)hit->min=1;
   else{grab=hit;push(hit,(Ev){1,mx-hit->x,my-hit->y,0});}}}
 unlock(f);}

/* ---- API ---- */
static Win*wopen(const char*title,int w,int h,int flags){u32 f=lock();
 for(int i=0;i<MAXW;i++)if(!W[i].used){Win*n=W+i;memset(n,0,sizeof*n);n->px=alloc(SW*SH*4,0);if(!n->px)break;
  n->w=w;n->h=h;n->flags=flags;n->used=1;n->owner=T[cur].pid;scpy(n->title,title,64);
  if(flags&BAR)n->y=SH-h; else if(!(flags&(FULL|DESK))){n->x=110+(nextpid*37)%300;n->y=60+(nextpid*29)%180;}
  if(flags&DESK){for(int k=nz;k>0;k--)Z[k]=Z[k-1];Z[0]=i;nz++;}else Z[nz++]=i;
  unlock(f);return n;}
 unlock(f);kkill(T[cur].pid);for(;;)yield();}
static Surf surf(Win*w){return (Surf){w->px,w->w,w->h,SW};}
static void afill(Win*w,int x,int y,int cw,int ch,u32 c){rect(surf(w),x,y,cw,ch,c);}
static void atext(Win*w,int x,int y,const char*t,u32 c){text(surf(w),x,y,t,c,1);}
static void aicon(Win*w,int x,int y,int k){if(k<0)blit32(w->px+y*SW+x,wall,0);else icon(surf(w),x,y,k);
 if(k==-1)for(int j=0;j<w->h;j++)blit32(w->px+j*SW,wall+j*SW,w->w);}
static int event(Win*w,Ev*e){if(w->qt==w->qh)return 0;if(w->qh-w->qt>64)w->qt=w->qh-64;*e=w->q[w->qt++%64];return 1;}
static int procs(Proc*p){int n=0;for(int i=0;i<MAXT;i++)if(T[i].alive){Proc*q=p+n++;q->pid=T[i].pid;q->alive=1;q->cpu=T[i].cpu;scpy(q->name,T[i].name,32);
  q->mem=i?32:0;for(Blk*b=heap;b;b=b->next)if(b->owner==T[i].pid)q->mem+=b->size/1024;
  for(int w=0;w<MAXW;w++)if(W[w].used&&W[w].owner==T[i].pid)q->mem+=SW*SH*4/1024;}return n;}
static Ent*ents(){return E;}
static int windows(Win**o){int n=0;for(int i=0;i<MAXW;i++)if(W[i].used&&!(W[i].flags&(DESK|BAR|FULL)))o[n++]=W+i;return n;}
static int cmos(int r){outb(0x70,r);int v=inb(0x71);return (v&15)+(v>>4)*10;}
static void timestr(char*s){int h=cmos(4),m=cmos(2);s[0]='0'+h/10;s[1]='0'+h%10;s[2]=':';s[3]='0'+m/10;s[4]='0'+m%10;s[5]=0;}
static void power(int off){if(off){asm volatile("outw %0,%1"::"a"((u16)0x2000),"Nd"((u16)0x604));}outb(0x64,0xFE);}
static char diskname[41];
static int device(int n,char*o){const char*h="0123456789abcdef";
 if(n==0){scpy(o,"Display: VBE framebuffer 1024x768x32 (built into kernel)",80);return 1;}
 if(n==1){scpy(o,"Disk: ",80);scat(o,hasdisk?diskname:"none",80);scat(o," (ATA PIO, built in)",80);return 1;}
 int k=2;for(u32 a=0;a<256*8;a++){outl(0xCF8,0x80000000|(a<<8));u32 id=inl(0xCFC);if((u16)id==0xFFFF)continue;
  if(k++==n){outl(0xCF8,0x80000000|(a<<8)|8);u32 c=inl(0xCFC)>>24;scpy(o,"PCI ????:????  ",80);
   for(int i=0;i<4;i++){o[4+i]=h[(id>>(12-i*4))&15];o[9+i]=h[(id>>(28-i*4))&15];}
   scat(o,c==1?"storage controller":c==2?"network adapter (no driver yet)":c==3?"display adapter":c==6?"system bridge":"other device",80);return 1;}}
 return 0;}
static const char*user(){return SB.user;}
static void info(u32*o){u32 fr=0,us=0,n=0;for(Blk*b=heap;b;b=b->next)*(b->owner<0?&fr:&us)+=b->size/1024;for(int i=0;i<MAXF;i++)if(E[i].name[0])n++;
 o[0]=fr;o[1]=us;o[2]=ticks/100;o[3]=SB.jitter;o[4]=n;o[5]=cmos(0);o[6]=cmos(7);o[7]=cmos(8);o[8]=2000+cmos(9);}
static void quit(){kkill(T[cur].pid);}
static void setjitter(int v){u32 f=lock();SB.jitter=v;if(installed)ata(FS0,&SB,1);unlock(f);}
static void asleep(int ms){ksleep(ms);}

/* ---- boot ---- */
static void wait_write(){while(inb(0x64)&2);}
static void mouse_cmd(u8 c){wait_write();outb(0x64,0xD4);wait_write();outb(0x60,c);for(int i=0;i<100000&&!(inb(0x64)&1);i++);inb(0x60);}
static struct { u16 lo,sel; u8 z,type; u16 hi; } idt[256];
static void gate(int n,void(*f)()){idt[n].lo=(u32)f;idt[n].sel=8;idt[n].type=0x8E;idt[n].hi=(u32)f>>16;}
static void interrupts(){
 for(int i=0;i<32;i++)gate(i,fault);gate(32,irq0);gate(64,soft);gate(33,irq1);gate(44,irq12);
 struct{u16 l;u32 b;}__attribute__((packed))d={sizeof idt-1,(u32)idt};asm volatile("lidt %0"::"m"(d));
 outb(0x20,0x11);outb(0xA0,0x11);outb(0x21,32);outb(0xA1,40);outb(0x21,4);outb(0xA1,2);outb(0x21,1);outb(0xA1,1);
 outb(0x21,0xF8);outb(0xA1,0xEF);outb(0x43,0x36);outb(0x40,11931&255);outb(0x40,11931>>8);}
static void pit_wait(){ /* ~10ms using PIT channel 2 */
 outb(0x61,(inb(0x61)&~2)|1);outb(0x43,0xB0);outb(0x42,11931&255);outb(0x42,11931>>8);while(!(inb(0x61)&0x20));}
static int splash(){Surf s={back,SW,SH,SW};int f12=0;
 for(int t=0;t<60;t++){
  rect(s,0,0,SW,SH,0x0c0a1c);door(s,416,180,6);text(s,416,400,"Doors 94",0xfff0d0,3);text(s,480,455,"beta",0xd07060,2);
  rect(s,362,520,300,14,0x302850);for(int i=0;i<6;i++){int x=(t*5+i*14)%290;rect(s,364+x,522,10,10,0xffb060);}
  text(s,364,700,"Press F12 several times for Recovery",0x807898,1);
  ticks=t*7;present(t%23<3?jit():0);
  for(int i=0;i<3;i++){pit_wait();while(inb(0x64)&1){u8 st=inb(0x64),c=inb(0x60);if(!(st&0x20)&&c==0x58)f12++;}}}
 ticks=0;return f12>=3;}
static void recovery(){Surf s={back,SW,SH,SW};
 rect(s,0,0,SW,SH,0x102868);door(s,80,80,3);text(s,200,100,"Doors 94 Recovery",0xffffff,3);
 text(s,200,240,installed?"1  Continue booting\n\n2  Repair or update system (keeps your documents)\n\n3  Erase the installation and run Setup again\n\n4  Restart":"Doors 94 is not installed yet.\n\n1  Continue to Setup\n\n4  Restart",0xffe9a0,1);present(0);
 for(;;){if(!(inb(0x64)&1))continue;u8 c=inb(0x60);
  if(c==2)return; if(c==5)power(0);
  if(c==3&&installed){for(int i=0;i<IMGBYTES/512;i++)ata(i,IMG+i*512,1);sysfiles();text(s,200,460,"System files restored. Press 1.",0x90ffb0,1);present(0);}
  if(c==4&&installed){memset(&SB,0,512);ata(FS0,&SB,1);installed=0;return;}}}
static void idle(void*a,char*b){for(;;)asm("sti;hlt");}
static void cursor(Surf s){
 for(int y=0;y<24;y++){int w=y<17?y*2/3+1:0;for(int x=0;x<w;x++){int X=mx+x,Y=my+y;
   if(X+4<SW&&Y+5<SH&&((x+y)&1))s.px[(Y+5)*SW+X+4]=0x101010;
   if(X<SW&&Y<SH)s.px[Y*SW+X]=(x==0||x==w-1||y==16)?0x1a1030:mix(0xffffff,0xc05870,x*256/w,X,Y);}}
 slab(s,mx+4,my+14,my+19,mx+10,my+22,my+26,0xffd0b0,0x703050);}
static void compose(){Surf s={back,SW,SH,SW};static u32 jt;
 while(1){u32 f=lock();blit32(back,wall,SW*SH);Win*t=top();
  for(int pass=0;pass<2;pass++)for(int i=0;i<nz;i++){Win*w=W+Z[i];if(w->min||((w->flags&BAR)!=0)!=pass)continue;
   if(!(w->flags&(FULL|DESK|BAR))){rect(s,w->x-3,w->y-24,w->w+6,w->h+27,0x2b2440);rect(s,w->x-2,w->y-23,w->w+4,w->h+25,0xd9b98a);
    slab(s,w->x,w->y-21,w->y-2,w->x+w->w,w->y-21,w->y-2,w==t?0x7a2848:0x605868,w==t?0xe89050:0xa8a0b0);
    text(s,w->x+4,w->y-19,w->title,0xffffff,1);
    rect(s,w->x+w->w-20,w->y-20,18,17,0xfff4dc);text(s,w->x+w->w-15,w->y-20,"x",0x401020,1);
    rect(s,w->x+w->w-42,w->y-20,18,17,0xfff4dc);text(s,w->x+w->w-37,w->y-22,"_",0x401020,1);}
   for(int j=0;j<w->h;j++){int Y=w->y+j;if(Y<0||Y>=SH)continue;int x0=w->x<0?-w->x:0,x1=w->x+w->w>SW?SW-w->x:w->w;
    if(x1>x0)blit32(back+Y*SW+w->x+x0,w->px+j*SW+x0,x1-x0);}
   if(!(w->flags&(FULL|DESK|BAR)))for(int k=4;k<14;k+=4)rect(s,w->x+w->w-k,w->y+w->h-14+k,k-2,2,0x605070);}
  cursor(s);unlock(f);
  present(installed&&SB.jitter&&(++jt%90)<4?jit():0);ksleep(30);}}
void kmain(){
 fb=(u32*)*(u32*)0x500;pitch=*(int*)0x504;
 heap->size=0x6000000;heap->owner=-1;heap->next=0;
 wall=alloc(SW*SH*4,0);
 outb(0x3F6,2);outb(0x1F6,0xA0);outb(0x1F7,0xEC);
 if(inb(0x1F7)!=0&&inb(0x1F7)!=0xFF&&ata_wait(1)){u16 id[256];for(int i=0;i<256;i++)asm volatile("inw %1,%0":"=a"(id[i]):"Nd"((u16)0x1F0));
  hasdisk=1;for(int i=0;i<20;i++){diskname[i*2]=id[27+i]>>8;diskname[i*2+1]=id[27+i];}for(int i=39;i>=0&&diskname[i]==' ';i--)diskname[i]=0;
  ata(FS0,&SB,0);installed=seq(SB.magic,"DOORS94");if(installed)for(int i=0;i<32;i++)ata(FS0+1+i,(u8*)E+i*512,0);}
 wallpaper();
 if(splash())recovery();
 api=(API){wopen,wclose,afill,atext,aicon,event,asleep,kspawn,kkill,procs,ents,kfind,kread,kwrite,kdel,rawkey,rawmouse,postkey,postmouse,windows,focus,timestr,power,device,kinstall,user,kmove,info,setjitter,quit};
 wait_write();outb(0x64,0xA8);wait_write();outb(0x64,0x20);while(!(inb(0x64)&1));u8 cfg=inb(0x60)|3;cfg&=~0x20;
 wait_write();outb(0x64,0x60);wait_write();outb(0x60,cfg);mouse_cmd(0xF6);mouse_cmd(0xF4);
 T[0].alive=1;T[0].pid=0;scpy(T[0].name,"kernel+compositor",32);
 mktask("idle",idle,0,"");
 interrupts();
 kspawn("kbd.sys","");kspawn("mouse.sys","");
 if(installed){kspawn("logsvc.exe","");kspawn("explorer.exe","");}else kspawn("setup.exe","");
 asm("sti");compose();}

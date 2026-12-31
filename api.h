typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef struct { int type,x,y,key; } Ev;              /* 1 click, 2 key */
typedef struct Win { int x,y,w,h,flags,used,min,owner; char title[64]; u32*px; Ev q[64]; int qh,qt; } Win;
typedef struct { char name[104]; u32 size; u32 dir; u8 pad[16]; } Ent;   /* 128 bytes */
typedef struct { int pid,alive,cpu; u32 mem; char name[32]; } Proc;
#define FULL 1
#define DESK 2
#define BAR 4
#define MAXF 128
#define MAXT 32
#define MAXW 24
typedef struct {
 Win*(*open)(const char*,int,int,int); void(*close)(Win*);
 void(*fill)(Win*,int,int,int,int,u32); void(*text)(Win*,int,int,const char*,u32);
 void(*icon)(Win*,int,int,int); int(*event)(Win*,Ev*); void(*sleep)(int);
 int(*spawn)(const char*,const char*); int(*kill)(int); int(*procs)(Proc*);
 Ent*(*ents)(void); int(*find)(const char*); int(*read)(const char*,void*,int);
 int(*write)(const char*,const void*,int,int); int(*del)(const char*);
 int(*rawkey)(void); int(*rawmouse)(void); void(*postkey)(int); void(*postmouse)(int,int,int);
 int(*windows)(Win**); void(*focus)(Win*); void(*timestr)(char*); void(*power)(int);
 int(*device)(int,char*); int(*install)(const char*,const char*,int); const char*(*user)(void);
 int(*move)(const char*,const char*); void(*info)(u32*); void(*setjitter)(int); void(*quit)(void);
} API;
static inline int slen(const char*s){int n=0;while(s[n])n++;return n;}
static inline int seq(const char*a,const char*b){while(*a&&*a==*b)a++,b++;return *a==*b;}
static inline void scpy(char*d,const char*s,int max){while(*s&&--max>0)*d++=*s++;*d=0;}
static inline void scat(char*d,const char*s,int max){int n=slen(d);scpy(d+n,s,max-n);}
static inline void num(char*d,u32 v){char t[12];int n=0;do t[n++]='0'+v%10;while(v/=10);while(n)*d++=t[--n];*d=0;}
static inline void button(API*a,Win*w,int x,int y,int wd,const char*s){
 a->fill(w,x,y,wd,24,0x2b2440);a->fill(w,x,y,wd-2,22,0xfff4dc);a->fill(w,x+2,y+2,wd-4,20,0xd9b98a);
 a->text(w,x+(wd-slen(s)*8)/2,y+4,s,0x241a30);}
#define IN(e,X,Y,W,H) ((e).x>=(X)&&(e).x<(X)+(W)&&(e).y>=(Y)&&(e).y<(Y)+(H))

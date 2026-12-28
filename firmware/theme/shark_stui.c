/* A clean, minimal look for the Uniden R7. The code that talks to Uniden's firmware comes from shimbimmy's SHIMRADAR JET (MIT license); all drawing is new. */
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef int8_t s8; typedef uint32_t u32; typedef int16_t s16;
typedef struct{ const u8*d; const u16*o; u8 lo,hi,h,up; } Font;
#include "assets.h"
#include "v259_clear_font.h"
#define HD(s) s          /* marks text set in the headline letters, so gen.py makes just those */
#define MZ __attribute__((minsize,noinline))
#define NI __attribute__((noinline))
/* our memory: the 256 bytes above the stack that the jet theme uses too */
#define ST ((volatile u8*)0x20001f00)
#define ALERT ST[8]                         /* 0 none, 1 radar band, 2 laser, 3 camera, 4 limit warning. +128: covered by volume, a menu or a message */
#define FREQ (*(volatile u16*)0x20001f0e)
#define TK (*(volatile u16*)0x20001f04)
#define LINE ((u8*)0x20001f10)              /* one row, 176 dots: colour << 4 | brightness */
#define DEMO (*(volatile u8*)0x20001fc1)
#define SHOWN (*(volatile u16*)0x20001fc2)  /* alert pictures drawn */
#define QUIETN (*(volatile u8*)0x20001fc5)
#define GATE (*(volatile u16*)0x20001fc6)
#define SHUT 0xA55A
#define OUTN (*(volatile u8*)0x20001fc8)
#define GAUGE (*(volatile u8*)0x20001fcd)
#define CLR (*(volatile u8*)0x20001fce)
#define AGE (*(volatile u8*)0x20001fcc)     /* pictures since this alert came up: its card grows with it */
#define NIGHT (*(volatile u8*)0x20001fcb)   /* 0 day ... 4 night */
#define LEVEL (*(volatile u8*)0x20001fc0)   /* length of the strength bar now, in dots */
#define PARK (*(volatile u16*)0x20001efc)   /* pictures the car has stood still */
#define GREET (*(volatile u8*)0x20001efe)   /* 1 once the time-of-day greeting has shown this power cycle */
#define SHIFT (*(volatile u8*)0x20001fcf)   /* burn-in guard */
#define PACK ((volatile u8*)0x20001fd0)
#define MS (*(volatile u16*)0x20000486)
#define RAW ((volatile u8*)0x200005c2)      /* GPS: fix, year, month, day, hour, minute in UTC */
#define CFG ((volatile u8*)0x2000128c)
#define GPS ((volatile u8*)0x20000610)
#define delay ((void(*)(int))0x8018c71)
#define key ((int(*)(void))0x800bde1)
void lcd_x(int); void lcd_y(int); void lcd_px(int);
#define lcd_go ((void(*)(void))0x8020f05)
static void cover(void){ int a=ST[8]; if(a) ST[8]=a|128; }
static int clampi(int v,int a,int b){ return v<a?a:v>b?b:v; }
#define CALL(a) ((int(*)())((a)|1))
#define B8(a) (*(volatile u8*)(a))
#define RING ((volatile u8*)0x20000818)       /* write place, read place, then the bytes. at +0x84: how far into a message stock has read, -1 between messages */
#define PULSES (*(volatile u8*)0x2000182d)
#define LASERON (*(volatile u8*)0x20001295)
__attribute__((minsize,noinline)) static int waiting(void){ int r=RING[1]; while(RING[0]!=r&&RING[r+2]==0xa0&&RING[0x84]>127) r=r+1&127; return (PULSES>8&&LASERON==1)||(RING[0]!=r&&(RING[0x84]<128||(u8)(RING[r+2]-0x81)<9)); }
#define BANDSEEN (*(volatile u32*)0x20000033|*(volatile u32*)0x2000003b|*(volatile u16*)0x20000024)       /* signal bars per band: X K Ka 6, MRCD - 8 9. then the laser's flag */
static int seen(void){ CALL(0x8019fe4)(); CALL(0x8019e98)(); CALL(0x80177e0)(); return BANDSEEN; }
void boot_wait(int n){ for(;n>0&&!seen();n-=20)delay(20); }          /* the 200 ms stock waits after film and self test. not when a signal is there */
int cut(void){ return seen()|key()|!*(volatile u32*)0x40004860|!*(volatile u32*)0x40004864; }          /* stock's key() sees volume and menu, the last two are mute and mark */
#define CUT 128
/* ---- painting: one row at a time ---- */
NI static void clr(void){ for(int i=0;i<44;i++) ((u32*)LINE)[i]=0; }
static void dab(int x,int hue,int v){ if((unsigned)x<176&&v>(LINE[x]&15)) LINE[x]=hue<<4|(v>15?15:v); }
NI static void out(int y){ if(GATE==SHUT)return; lcd_x(0); lcd_y(y); lcd_go(); int sh=SHIFT&1; int n=NIGHT; const u16*p=pal[n>4?0:n]; volatile u8*d=(volatile u8*)0x60010000; for(int x=0;x<176;x++){ int i=x-sh; unsigned c=p[LINE[i<0?0:i]]; *d=c>>8; *d=c; } }
static const u8*glyph(const Font*f,int c){ if(c<f->lo||c>f->hi)return 0; int o=f->o[c-f->lo]; return o==65535?0:f->d+o; }
NI static int width(const Font*f,const char*s){ int w=0; for(;*s;s++){ const u8*g=glyph(f,*s); if(g)w+=g[1]; } return w; }
/* base: the row the letters stand on. k: brightness, 0-16 */
NI static int text(const Font*f,const char*s,int x,int base,int y,int hue,int k){ int r=y-base+f->up, in=(unsigned)r<f->h; for(;*s;s++){ const u8*g=glyph(f,*s); if(!g)continue; int w=g[0]; if(in){ const u8*p=g+2+r*((w+1)>>1); for(int i=0;i<w;i++){ int v=i&1?p[i>>1]&15:p[i>>1]>>4; if(v) dab(x-1+i,hue,v*k+8>>4); } } x+=g[1]; } return x; }
static void rtext(const Font*f,const char*s,int xe,int base,int y,int hue,int k){ text(f,s,xe-width(f,s),base,y,hue,k); }
static char*put(char*p,int v){ char t[6]; int n=0; do{t[n++]='0'+v%10;v/=10;}while(v&&n<6); while(n)*p++=t[--n]; *p=0; return p; }
static char*cat(char*p,const char*s){ while(*s)*p++=*s++; *p=0; return p; }
static int root(int n){ int r=0; for(int b=1<<9;b;b>>=1) if((r+b)*(r+b)<=n) r+=b; return r; }
/* a rounded box. X0, X1: sixteenths of a dot. y0 to y1-1. r: corners */
NI static void rr(int X0,int y0,int X1,int y1,int r,int y,int hue,int v){ if(y<y0||y>=y1||v<1)return; int d=y-y0<y1-1-y?y-y0:y1-1-y; if(d<r){ int R=r*16, q=(r-d)*16-8, in=R-root(R*R-q*q); X0+=in; X1-=in; } for(int x=X0>>4;x*16<X1;x++){ int a=x*16<X0?X0:x*16, b=x*16+16>X1?X1:x*16+16; if(b>a) dab(x,hue,(b-a)*v+8>>4); } }
static int wave(int t){ t&=63; return t<32?t:63-t; }          /* 0-31 and back */
static int smooth(int v){ v=clampi(v,0,256); return v*v*(768-2*v)>>16; }
/* a capsule: how far it is filled, in dots */
static void capsule(int x0,int y0,int x1,int y1,int fill,int y,int hue,int k){ int r=y1-y0>>1; rr(x0*16,y0,x1*16,y1,r,y,GREY,4); if(fill>0) rr(x0*16,y0,(x0+(fill<y1-y0?y1-y0:fill))*16,y1,r,y,hue,k); }
/* the card behind an alert or a message grows from a pill round its first line. the words never wait for it */
NI static void sheet(int n,int y,int hue,int v){ int k=smooth(n*256/6); rr(32-(k>>3),2-(k>>7),(174<<4)+(k>>3),28+(k>>3),14,y,hue,v); }
static int spd(void){ return GPS[0]==1?GPS[4]:0; }
static const char*unit(void){ return CFG[0xc0]!=1?"km/h":"mph"; }
/* ---- home ---- */
static int days(int m,int y){ static const u8 d[12]={31,28,31,30,31,30,31,31,30,31,30,31}; return d[m-1]+(m==2&&!(y&3)); }
/* the date where you are: the GPS sends it in UTC, stock has already worked out the local time */
MZ static char*date(char*q){ int y=RAW[1],m=RAW[2],d=RAW[3]; if(y<25||y>79||m<1||m>12||d<1||d>31||RAW[4]>23||RAW[5]>59){ *q=0; return q; } int e=GPS[1]*60+GPS[2]-RAW[4]*60-RAW[5];
  if(e>780){ if(!--d){ if(!--m){ m=12; y--; } d=days(m,y); } } else if(e<-720){ if(++d>days(m,y)){ d=1; if(++m>12){ m=1; y++; } } }
  static const char wn[7][5]={"Sun ","Mon ","Tue ","Wed ","Thu ","Fri ","Sat "}, mn[12][5]={"Jan ","Feb ","Mar ","Apr ","May ","Jun ","Jul ","Aug ","Sep ","Oct ","Nov ","Dec "}; static const u8 t[12]={0,3,2,5,0,3,5,1,4,6,2,4}; int Y=2000+y-(m<3); int w=(Y+Y/4-Y/100+Y/400+t[m-1]+d)%7;
  return put(cat(cat(q,wn[w]),mn[m-1]),d); }
NI static void nopack(void){ for(int i=0;i<12;i++)PACK[i]=0; }
static void tick(int n){ TK+=n; }
static void nightset(void){ if(GPS[0]!=1)return; int y=RAW[1],m=RAW[2],d=RAW[3]; if(y<25||y>79||m<1||m>12||d<1||d>31||RAW[4]>23||RAW[5]>59)return; for(int i=1;i<m;i++) d+=days(i,y); int t=(RAW[4]*60+RAW[5]+TZMIN)%1440, a=sunt[d/10][0], b=sunt[d/10][1], q=t<a?a-t:t>b?t-b:0; NIGHT=clampi((q+9)/10,0,4); }
#define STILL 1200          /* a minute of pictures */
/* one scanline of the front-on car, centred, hue WHITE, brightness scaled by bri/16 */
NI static void carline(int y,int bri){ int r=y-CY; if((unsigned)r>=CARH)return; const u8*row=car+r*((CARW+1)>>1);
  for(int x=0;x<CARW;x++){ int v=x&1?row[x>>1]&15:row[x>>1]>>4; if(!v)continue; int k=v*bri>>4; if(k) dab(CX+x,WHITE,k>15?15:k); } }
/* once GPS has a fix: the car that was sitting fades away, dissolving into the home screen */
MZ static void ignite(void){ int u=0, T=640;
  while(u<T){ MS=0; if(cut())return; int bri=13-13*u/T;
    for(int y=0;y<60;y++){ clr(); if(bri)carline(y,bri); out(y); if((y&15)==15&&cut())return; }
    int m=MS,d=m<18?20-m:2; delay(d); u+=m+d; } }
/* the M4 Competition badge, written straight into the row as palette bytes (so it dims with night mode) */
NI static void badgeline(int y){
  static const s8 offsets[8][2]={{0,0},{2,0},{2,2},{0,2},{-2,2},{-2,0},{-2,-2},{0,-2}};
  unsigned t=TK, phase=t/600, rem=t%600;
  if(rem>300) rem=600-rem;
  unsigned bri=16-rem/50;
  int x0=3+offsets[phase&7][0], r=y-34-offsets[phase&7][1];
  if((unsigned)r>=BADGEH)return;
  const u8*p=badge+r*BADGEW;
  for(int x=0;x<BADGEW;x++){
    unsigned b=p[x], v=b&15;
    if(v) LINE[x0+x]=(b&0xf0)|((v*bri+8)>>4);
  }
}
/* dim M stripes filling the top-right corner */
static void cornerline(int y){ for(int x=150;x<176;x++){ int s=(176-x)+y; if(s>=26)continue; int k=s/9, hue=k==0?MLB:k==1?MDB:RED; dab(x,hue,4); } }
void my_scan(int f){ (void)f; if(GPS[0]==1&&!GREET){ GREET=1; nightset(); ignite(); }
  if(GPS[0]!=1){ int y=0; for(;y<60;y++){ clr(); carline(y,13); out(y); if((y&15)==15&&cut())break; } return; }
  int cut=SHIFT; tick(1); int t=TK; SHIFT=(t>>11)&3; int dn=SHIFT>>1, a=ALERT&127; AGE=0;
  if(a){ OUTN=0; nopack(); if(a<3)CLR=34; ALERT=0; } int cl=CLR; if(cl>34)cl=0; if(cl)CLR=cl-1; if(!(t&31))nightset();
  int fix=GPS[0]==1, v=spd(), top=CFG[0xc0]!=1?160:100, g=GAUGE, want=clampi(v*168/top,0,168); if(g>168)g=0; g+=(want-g)/6+(want>g)-(want<g); GAUGE=g;
  char sp[8],tm[8],dt[24]; put(sp,v); *tm=0; *dt=0; const char*ap=""; if(fix&&GPS[1]<24&&GPS[2]<60){ int H=GPS[1],M=GPS[2]; char*q=put(tm,H%12?H%12:12); *q++=':'; *q++='0'+M/10; *q++='0'+M%10; *q=0; ap=H>11?"PM":"AM"; date(dt); }
  int fl=B8(0x2000018e), qu=CFG[0xd7]==1||fl==2||fl==5; int md=(B8(0x2000035c)==0&&CFG[0xc9]==1)?1:CFG[0xc9]==0?2:0; static const char*const mn[3]={"Highway","City","Advanced"}; const char*st=qu?"Quiet":fl==9?"Blocked":mn[md]; int sh=qu?CYAN:fl==9?AMBER:GREY;
  int sx=3, usp=sx+width(&f_spd,sp)+3, ck=cl>28?(34-cl)*4:cl<8?cl*2:16, gl=t*2%72; if(ck>16)ck=16;
  for(int z=0;z<60;z++){ int y=z+dn>59?59:z+dn; clr();
    badgeline(y); cornerline(y);
    text(&f_spd,sp,sx,26,y,WHITE,16); text(&f_txt,unit(),usp,25,y,GREY,16);
    { int e=172-width(&f_txt,ap); text(&f_txt,ap,e,14,y,GREY,16); rtext(&f_num,tm,e-3,21,y,WHITE,16);
      rtext(&f_txt,dt,172,33,y,WHITE,13);
      if(cl) { rr(112*16,34,176*16,52,5,y,GREEN,ck>>2); rtext(&f_clear,"CLEAR",171,49,y,GREEN,ck); }                      /* the clear flash, in the mode slot */
      else rtext(&f_txt,st,172,45,y,sh,sh==GREY?13:16); }
    if(y>53&&y<57){ rr(100*16,54,172*16,57,1,y,GREY,4); int fw=g*72/168; if(fw>1) rr(100*16,54,(100+fw)*16,57,1,y,WHITE,11);
      for(int x=0;x<72;x++){ int q=x-gl; if(q<0)q+=72; if(q>36)q=72-q; if(q<15) dab(100+x,WHITE,(15-q)*(x<fw?16:6)/15); } }   /* a wrapping sweep so the screen is never still: burn-in and liveness */
    out(z); if(cut<CUT&&waiting()){ cut=2*CUT; break; } }          /* a signal does not wait. never two pictures in a row, so the screen can not stand still */
  SHIFT=cut>CUT?CUT:0; }
/* ---- alerts ---- */
#define NEXTBEEP ((void(*)(void))0x8023235)
static void outbeep(int y){ out(y); NEXTBEEP(); }
static inline __attribute__((always_inline)) void pack(void){ const volatile u8*q=(const volatile u8*)0x2000122c; for(int k=0;k<3;k++){ volatile u8*s=PACK+k*4; if(q[k*8]){ s[0]=q[k*8];s[1]=q[k*8+1]>8?8:q[k*8+1];s[2]=q[k*8+2];s[3]=15; } else if(s[3]) s[3]--; } }
static int flags(int w){ return w==3||w==8?1:w==4||w==6||w==7?2:w==2||w==5?3:w==9?4:0; }
static int hueof(int code){ return code==1?GREEN:code==2?AMBER:code<=4?RED:CYAN; }          /* list codes: X, K, Ka, Ka POP, MRCD, Gatso */
static const char*mutetxt(int raw,int fl){ return fl==1?raw==3?"Muted location":"Auto muted":fl==2?"Muted":fl==3?"Silent":fl==4?"Blocked":""; }
static void scene(int t,int n){ int b=ST[10],lv=ST[11],dr=ST[12],mu=ST[13],f=FREQ; if(lv>8)lv=8; pack(); int raw=B8(0x2000018e), fl=flags(raw); if(!fl&&mu)fl=2;
  int hue=b==7?RED:b==6||b==8?AMBER:b==5?GREEN:CYAN, bh=fl?GREY:hue; const char*nm=b==7?HD("Ka"):b==6?HD("K"):b==5?HD("X"):b==8?HD("POP"):b==10?"MRCD":b==11?HD("RT3"):HD("RT4");
  int tg=lv*20, sm=LEVEL; if(n<2||sm>160)sm=tg; else { int e=tg-sm; sm+=e/2+(e>0)-(e<0); } LEVEL=sm;          /* the first picture has the whole bar at once */
  char fr[8]; *fr=0; if(f>9999&&b<11){ char*q=put(fr,f/1000); *q++='.'; f%=1000; *q++='0'+f/100; *q++='0'+f/10%10; *q++='0'+f%10; *q=0; }
  char sp[12]; *sp=0; if(GPS[0]==1){ char*q=put(sp,spd()); *q++=' '; cat(q,unit()); } const char*mt=mutetxt(raw,fl); int bob=wave(t*(2+lv/2))*3>>5, pk=fl?16:lv>7?11+(wave(t*8)*5>>5):15;
  static const char cn[9][5]={"","X","K","Ka","Ka","","MRCD","RT3","RT4"};
  for(int y=0;y<60;y++){ clr(); sheet(n,y,bh,fl?2:3); if(y<30){ text(b==10?&f_mid:&f_head,nm,9,b==10?21:24,y,hue,16); if(*fr) rtext(&f_num,fr,137,23,y,fl?GREY:BRIGHT,16); else if(b>10) rtext(&f_mid,"Gatso",134,21,y,BRIGHT,16);
      if(dr==1||dr==2) text(&f_arr,dr==1?"U":"D",141,dr==1?27-bob:26+bob,y,bh,16); else if(dr==3){ text(&f_arr,"L",142-bob,27,y,bh,16); text(&f_arr,"R",156+bob,27,y,bh,16); } }
    else if(y<43){ text(&f_txt,sp,9,38,y,BRIGHT,11); if(fl!=1){ int x=60; for(int k=0;k<3;k++){ volatile u8*s=PACK+k*4; if(!s[3]||s[0]>8||!s[0])continue; int c=fl?GREY:hueof(s[0]); x=text(&f_txt,cn[s[0]],x,38,y,c,16)+3; int d=s[2]; if(d==1||d==2){ text(&f_ar2,d==1?"U":"D",x,39,y,c,16); x+=9; } else { text(&f_ar2,"L",x,39,y,c,16); text(&f_ar2,"R",x+6,39,y,c,16); x+=11; } x+=5; } }
      rtext(&f_txt,mt,167,38,y,fl==4?AMBER:CYAN,16); }
    else capsule(8,45,168,54,sm,y,bh,pk);
    outbeep(y); } }
MZ static void laser(int t,int nn){ int raw=B8(0x2000018e), mu=ST[13]||flags(raw), id=ST[11]; static const u8 nm[21]={0,0,12,3,5,8,10,8,14,16,18,20,23,26,5,28,30,31,34,31,37};
  char n[14]; int k=0; if(id<21&&CFG[0xa]!=1){ const char*p=(const char*)(0x8010b00+nm[id]*4); for(;p[k]&&k<13;k++) n[k]=p[k]=='_'?'-':p[k]; } n[k]=0; int hue=mu?GREY:RED, bg=mu?3:4+(wave(t*7)*4>>5);
  char sp[12]; *sp=0; if(GPS[0]==1){ char*q=put(sp,spd()); *q++=' '; cat(q,unit()); }
  for(int y=0;y<60;y++){ clr(); sheet(nn,y,hue,bg); text(&f_las,"Laser",11,34,y,BRIGHT,16); if(mu) rtext(&f_txt,"Muted",166,34,y,CYAN,16); text(&f_txt,n,12,50,y,BRIGHT,16); rtext(&f_txt,sp,166,50,y,BRIGHT,16); outbeep(y); } }
MZ static void camera(int t,int nn){ int lim=ALERT==4, k=ST[10], d=lim?spd():FREQ/10*10, hue=lim||k==2?RED:k?AMBER:CYAN, far=ST[12]?2000:600; if(!lim&&!d)d=10; char n[8]; put(n,d); if(!lim&&d>9990)*n=0; const char*un=lim?unit():ST[12]?"ft":"m"; int xx=d>999?3:7, xe=d>999?171:167, w=width(&f_big,n), p=lim?160:clampi(160-d*160/far,9,160), pk=lim?6+(wave(t*7)*9>>5):15;
  char sp[12]; *sp=0; if(!lim&&GPS[0]==1&&d<1000){ char*q=put(sp,spd()); *q++=' '; cat(q,unit()); }
  for(int y=0;y<60;y++){ clr(); sheet(nn,y,hue,3); text(&f_big,n,xx,39,y,BRIGHT,16); if(*n) text(&f_txt,un,xx+w+3,39,y,BRIGHT,11);
    rtext(&f_txt,lim?"Over limit":k==2?"Red light":k?"Speed":"Marked",xe,15,y,hue,16); if(!lim) rtext(&f_txt,k?"camera":"spot",xe,26,y,hue,16); rtext(&f_txt,sp,xe,39,y,BRIGHT,11);
    capsule(8,46,168,53,p,y,hue,pk); outbeep(y); } }
static void show(void){ int t=++SHOWN, n=AGE; if(n<8)AGE=++n; if(ALERT==2) laser(t,n); else if(ALERT>2) camera(t,n); else scene(t,n); }
static int quiet(void){ int q=QUIETN+1; if(q>200)q=200; QUIETN=q; return q; }          /* alert calls since the heartbeat last drew */
static void my_band(int b,int lv,int dr,int f,int mute){ if(lv<1)lv=1;          /* stock's level runs out about a second before the alert does: never an empty bar while it still warns */
  int nu=ALERT!=1||ST[10]!=b||ST[12]!=dr||ST[13]!=mute; if(ALERT!=1) nopack(); ST[10]=b;ST[11]=lv;ST[12]=dr;ST[13]=mute;FREQ=f;ALERT=1; int q=quiet(); if(DEMO)return; if(q>5||nu) show(); }
static void my_laser(int mute){ int nu=ALERT!=2||ST[13]!=mute; ST[11]=B8(0x2000002a); ST[13]=mute; ALERT=2; int q=quiet(); if(!DEMO) if(nu||q>3) show(); }
void my_alert(int a);
/* self test, in place of the stock routine: its calls, its voices or tones, its times */
static int selftest(void){ static const u16 fr[4]={10520,24150,34700,65535}, pa[4]={60,1,135,1050}; static const u8 pg[4]={6,5,4,2}, vo[4]={3,4,5,2}, wt[4]={18,17,24,15}, cf[4]={0xeb,0xec,0xed,0xf1};
  if(cut())return 1; CALL(0x800b918)(); CALL(0x8012d1c)(2); for(int i=0;i<15;i++){ delay(50); if(cut())return 1; } CALL(0x8024810)();
  for(int n=0;n<4;n++){ int g=CFG[1]==1, tn=CFG[cf[n]], k=CALL(0x801e502)(tn), v=CFG[5]==1, W=v?wt[n]:k, las=n==3, i=0; *(volatile u8*)0x2000018c=g?pg[n]:4; *(volatile u8*)0x2000187c=21;
    CALL(0x801265c)(las?4:n+5,las?-1:fr[n],las?1:8,las?0:n+1); *(volatile u8*)0x2000018e=1; DEMO=1; my_alert(g?pa[n]:135);
    int T=50*W+100*k+280, u=0; while(u<T){ if(cut()){ (*(void(**)(void))0x200000ac)(); CALL(0x80291c4)(); return 1; } if(i<3&&u>=i*(50*k+36)){ int q=k*35; *(volatile u8*)0x20000131=i==2?W:k; if(i++==2&&v) CALL(0x8029144)(vo[n]); else { CALL(0x8029144)(CALL(0x801e4b0)(tn)); *(volatile u32*)0x40004928=0; *(volatile u16*)0x20000338=q<50?50:q; *(volatile u8*)0x20000336=1; } } MS=0; int s=u*20/T; if(s>10)s=20-s; if(!las) ST[11]=clampi(s,1,8); show(); int e=MS, d=e<47?50-e:3; if(d>T-u-e)d=T-u-e; if(d<0)d=0; delay(d); u+=e+d; } }
  return 0; }
MZ int my_self(void){ int r=selftest(); DEMO=0; ALERT=0; return r; }
MZ void my_state(volatile u8*s,int r7,int lvl){ int k=s[0], l=B8(0x20000310), e=B8(0x2000018e);
  if(l!=k){ if((k==2&&!B8(0x20000315)&&B8(0x20000318)!=3)||(k==3&&l!=3&&!B8(0x20000315)&&B8(0x20000318)!=2)) CALL(0x800ccd0)(); r7=CALL(0x8012628)(k,l)!=1; B8(0x20000310)=k; }
  if(r7==1){ B8(0x2000030f)=0; B8(0x2000030e)=0; if(!CFG[0xdb]&&lvl==-1&&!CALL(0x800ed48)(k)){ CALL(0x800ee54)(); CALL(0x8012a50)(B8(0x2000018c)); CALL(0x8012bf0)(-1); CALL(0x80133f0)(); } }
  B8(0x2000015b)=0; int z=r7==1&&(k==5||k==6||(k>9&&k<13)); if(e==2){ if(B8(0x20000160)==1){ B8(0x20000311)=!B8(0x20000311); z=1; } } else B8(0x20000311)=0;
  if(z){ B8(0x20000160)=0; *(volatile u16*)0x20000162=0; }
  if(k==2||k==3) B8(0x2000018e)=k==2&&s[4]==2&&B8(0x2000033b)==1?5:B8(0x20000315)||B8(0x20000318)!=5-k?1:k+4;
  if(k==4){ int w=*(volatile int*)(s+4); if(w==1)B8(0x2000030f)=0; else if(!w)B8(0x2000030f)=1; int n=B8(0x2000030e)+1; if(n==5){ n=0; B8(0x2000030f)=!B8(0x2000030f); } B8(0x2000030e)=n; }
  if(k==10) *(volatile int*)(s+8)-=5000;
  CALL(0x800f2b8)(); }
extern void stock_alert(int); extern void stock_frame(int,int,int); extern void stock_flag(int);
void my_alert(int a){ volatile u8*s=(volatile u8*)0x2000145c; int k=s[0], sub=s[4]; if(k==2&&sub>2) return;
  if(k<2||k>12||k==9){ stock_alert(a); return; }
  GATE=SHUT; stock_alert(a); GATE=0; *(volatile u8*)0x2000030d=0;          /* stock would put its own speed box back, over our picture, a moment after an alert starts */
  int w=*(volatile u8*)0x2000018e, mu=w==3||w==8;
  if(k==4) my_laser(mu); else if(k>4){ int f=*(volatile int*)(s+8); if(k>=10&&f>28000)f-=5000; my_band(k,s[4],s[12],f,mu); }
  else { int nu=ALERT!=(k==2?3:4)||ST[10]!=sub, q=QUIETN+1; QUIETN=q>200?200:q; ALERT=k==2?3:4; ST[10]=sub; ST[12]=s[8]; FREQ=*(volatile u16*)(s+6); if(nu||q>5) show(); }
  *(volatile u8*)0x2000015b=1; }                                   /* stock stops the heartbeat here; keep it for the animation */
void my_frame(int a,int b,int c){ if(CFG[0xd1]!=1){ stock_frame(a,b,c); return; } GATE=SHUT; stock_frame(a,b,c); GATE=0; }
void my_flag(int a){ if(CFG[0xd1]!=1) stock_flag(a); }
/* ---- menus and messages ---- */
#define MSG ((volatile u8*)0x2000146c)
/* the name of the menu item, in stock's own letters */
MZ static void glyphs(int y,int y0){ int n=*(volatile int*)(MSG+0x2c),w=0,r=y-y0; if((unsigned)r>23)return; if(n>18)n=18; const u8*F=(const u8*)0x8035700; for(int i=0;i<n;i++) w+=F[MSG[i]*49]; int x=(176-w)/2; if(x<1)x=1; for(int i=0;i<n;i++){ const u8*g=F+MSG[i]*49; int m=g[1+r*2]<<8|g[2+r*2]; for(int j=0;j<g[0];j++) if(m&0x8000>>j) dab(x+j,WHITE,15); x+=g[0]; } }
/* the same in our letters, if they have them all and it is not too long */
static const Font*words(char*q){ int n=*(volatile int*)(MSG+0x2c); if(n>31)n=31; if(n<0)n=0; int i=0; for(;i<n;i++){ q[i]=MSG[i]+32; if(MSG[i]>94||!glyph(&f_mid,q[i])) return 0; } q[i]=0; return width(&f_mid,q)<=170?&f_mid:width(&f_txt,q)<=172?&f_txt:0; }
static void inkreset(void){ int*x=*(int**)0x20000154; x[0]=0; x[1]=((int*)0x20000184)[1]; }
/* kinds: 0 gps found, 1 gps lost, 2 self test, 3 mute memory, 4 auto mute memory, 5 asks whether to delete a mute memory, 6 mute on, 7 mute off, 8 a mute memory is deleted */
#define PRESSED ((int(*)(void))0x800bccd)()      /* any button down, the check stock makes for the second press */
#define HELD (*(volatile u8*)0x20000324)      /* 1 until the button has been let go. set before drawing, because the card watches the button while it draws */
MZ static void card(int kind){ static const char*const head[9]={HD("GPS found"),HD("No GPS"),HD("Self test"),HD("Muted here"),HD("Auto muted"),HD("Delete mute?"),HD("Muted"),HD("Sound on"),HD("Deleted")}, *const sub[9]={"Connected","Still searching","Checking bands and sound","Saved to mute memory","Saved to mute memory","Press Mute again to delete","Still watching","Alerts will sound","This signal will alert again"}; int c=kind==1||kind==5?AMBER:kind>2&&kind<7?CYAN:GREEN, f=*(volatile u16*)0x20000086;
  char fr[12]; const char*s=sub[kind]; if(kind==4&&f>9999){ char*q=put(fr,f/1000); *q++='.'; f%=1000; *q++='0'+f/100; *q++='0'+f/10%10; *q++='0'+f%10; cat(q," GHz"); s=fr; }
  if(kind>4)HELD=1; for(int p=0;p<=12;p+=1+(kind==1&&p<8&&p&1)){ MS=0; int k=p<4?4+p*3:16, w=smooth(p*256/12)*156>>8;
    for(int y=0;y<60;y++){ clr(); sheet(p,y,c,2); text(&f_head,head[kind],10,25,y,WHITE,k); if(p>1) text(&f_txt,s,11,39,y,c,k); capsule(10,47,166,51,w,y,c,15);
      out(y); if(kind>4&&(y&31)==25){ if(!PRESSED)HELD=0; else if(!HELD)return; } }
    if(kind==2?cut():key())return; int d=(kind==2?47:28)-MS; delay(d<2?2:d); } }          /* a step takes as long however fast it is drawn; delay() starts the counter over */
MZ void my_menu(int page){ inkreset(); cover(); OUTN=0; tick(2);
  int gps=MSG[0]=='G'-32&&MSG[1]=='P'-32&&MSG[2]=='S'-32, st=MSG[0]=='S'-32&&MSG[1]=='e'-32&&MSG[2]=='l'-32&&page==2, no=0; int n=*(volatile int*)(MSG+0x2c); for(int i=0;i+1<n&&i<17;i++) if((MSG[i]=='N'-32&&MSG[i+1]=='o'-32)||(MSG[i]=='O'-32&&MSG[i+1]=='f'-32)) no=1;
  int mm=0; if(n>10&&n<17&&MSG[n-1]=='y'-32) mm=MSG[0]=='M'-32?3:MSG[0]=='A'-32?4:0; if(n==16&&MSG[4]=='M'-32&&MSG[15]=='?'-32) mm=5; if((n==7||n==8)&&MSG[1]=='u'-32) mm=n-1; if(page==4)mm=8; if(page==4||(page==2&&(gps||st||mm))){ card(mm?mm:st?2:no?1:0); return; }
  int own=page==3, set=page==1||own, pos=((int(*)(int))0x800f115)(CFG[0])*10/11, bars=set&&(own||*(volatile u8*)0x200002e8==1);          /* stock works the position out in the code we skip */
  char wb[32]; const Font*wf=words(wb);
  for(int y=0;y<60;y++){ clr(); if(set) text(&f_txt,"Settings",4,12,y,GREY,16); if(bars) capsule(92,6,172,10,clampi(pos,4,80),y,WHITE,14); if(!own){ if(wf) text(wf,wb,88-width(wf,wb)/2,38,y,WHITE,16); else glyphs(y,22); } out(y); } }
#define CARDN 7                               /* 50 ms steps a card takes, as in patch.py */
void my_del(void){ volatile u8*n=(volatile u8*)0x20000131; if(!*n)*n=CARDN+10; CALL(0x800c47c)(); CALL(0x8012d1c)(4); B8(0x2000032e)=0; }
__attribute__((naked)) void t_del(void){ __asm__("bl my_del\n movs r4,%0\n b.w del_end"::"i"(CARDN)); }
void my_item(void){ my_menu(3); volatile u32*c=(volatile u32*)0x20000184, *pen=*(volatile u32*volatile*)0x20000154; c[0]=c[1]=pen[1]=0xffff; pen[0]=0; }
MZ void my_vol(int lv,int tmp){ inkreset(); cover(); OUTN=0; tick(2); if(lv>8)lv=8; char n[4]; put(n,lv); for(int y=0;y<60;y++){ clr(); text(&f_head,lv?HD("Volume"):HD("Muted"),4,23,y,WHITE,16); if(tmp) rtext(&f_txt,"Temporary",154,23,y,GREY,16); rtext(&f_num,n,172,23,y,WHITE,16); capsule(4,36,172,52,lv*21,y,WHITE,15); out(y); } }
void my_bg(int x,int y,int w,int h,unsigned p){ (void)x;(void)w;(void)h;(void)p; if(GATE==SHUT) return; cover(); clr(); for(y=0;y<60;y++) out(y); }
#define MARK (*(volatile u16*)0x20001ef8)
MZ u32 my_spot(int k){ volatile u8*b=(volatile u8*)0x2000066c; int m=MARK, e=(b[0x96]&127|(b[0x97]&127)<<7)*18/5, x=m<1080?0:m-1080; if(k==2) MARK=e+1080; if(k!=2||!m||e>x+216||e<x-216) B8(0x20000045)=k; return 0x2000066c; }
MZ unsigned long long my_fix(void){ int m=MARK, v=GPS[0]==1?GPS[4]:0; MARK=m>v?m-v:0; return 0x2000007f00000001ull; }
/* ---- start-up: the car fades in and sits while the radar board wakes; it waits there until GPS, then the headlights fire ---- */
MZ void boot_anim(void){ for(volatile u32*p=(volatile u32*)0x20001ef8;p<(volatile u32*)0x20001fe0;) *p++=0;
  MARK=0; int u=0, set=0;
  while(u<1500){ if(u>=1260&&!set){ set=1; CALL(0x8016f18)(); CALL(0x80168a0)(); }
    MS=0; if(cut())break; int e=smooth(u*256/420)>>4; if(e>13)e=13;
    int y=0; for(;y<60;y++){ clr(); carline(y,e); out(y); if((y&15)==15&&cut())break; } if(y<60)break;
    int d=MS<34?36-MS:2, m=MS; delay(d); u+=m+d; }
  TK=0; }
static int soundleft(int w){ const volatile int*q=(const volatile int*)0x20000340; int i=q[0], r=0; if(i==q[1])return w?0:99; do{ r+=*(volatile int*)(0x200016c8+12*i); i=i<29?i+1:0; }while(i!=q[1]&&r<99&&*(volatile s16*)(0x200016c6+12*i)<0); return r; }
#define BEAT (*(volatile u16*)0x2000015e)          /* stock's count to the next heartbeat, 50 */
/* 50 ms heartbeat. stock starts the next beep only between two of our pictures: a picture that would still be on when a beep ends waits and comes right after the next one has started (at most four short waits, then it comes anyway).
   OUTN in an alert: how long the last picture took, in 4 ms steps, times 16, plus the waits so far. after a picture of more than 40 ms one beat is left out */
void my_tick(void){ CFG[0xd1]=1; volatile u8*go=(volatile u8*)0x2000015c; if(!*(volatile u8*)0x20000172||!*go) return; *go=0; int m=*(volatile u8*)0x200002f5;
  if(m==1&&CFG[0xd1]==1) my_scan(0); else if(m==2&&ALERT-1u<4){ int o=OUTN, n=o&15, p=(o>>4)*4+4, r=soundleft(n); if(r<p&&n<4){ OUTN=o+1; BEAT=r<46?47-r:0; return; } if(p>43&&!n){ OUTN=o+1; return; }
    QUIETN=0; if(n) BEAT=10; int a=MS; show(); a=(u16)(MS-a); OUTN=(a>60?15:a/4)<<4; } }
int my_home(void){ DEMO=0; int d=CALL(0x8012280)(); if(d==1||CFG[0xd1]!=1){ if(ALERT){ nopack(); ALERT=OUTN=CLR=0; } } return d; }
__attribute__((naked)) void lcd_x(int x){ __asm__("movs r1,#0x15\n mov.w r2,#0x60000000\n strb r1,[r2]\n ldr r2,=0x60010000\n strb r0,[r2]\n movs r1,#0xaf\n strb r1,[r2]\n bx lr\n .ltorg"); }
__attribute__((naked)) void lcd_y(int y){ __asm__("movs r1,#0x75\n mov.w r2,#0x60000000\n strb r1,[r2]\n ldr r2,=0x60010000\n strb r0,[r2]\n movs r1,#0x3b\n strb r1,[r2]\n bx lr\n .ltorg"); }
__attribute__((naked)) void lcd_px(int c){ __asm__("push {r3}\n ldr r3,=0x20001f00\n ldrh.w r1,[r3,#0xc6]\n movw r2,#0xa55a\n cmp r1,r2\n beq 1f\n uxth r0,r0\n lsrs r1,r0,#8\n ldr r2,=0x60010000\n strb r1,[r2]\n strb r0,[r2]\n1: pop {r3}\n bx lr\n .ltorg"); }
__attribute__((naked)) void t_clr(void){ __asm__("ldr r0,=0x20001f00\n movs r1,#0\n strh.w r1,[r0,#0xc6]\n push {r4,lr}\n movs r0,#0\n b.w clr_resume\n .ltorg"); }

__attribute__((naked)) void t_menu(void){ __asm__("mov r0,r7\n bl my_menu\n b.w menu_end"); }
__attribute__((naked)) void t_vol(void){ __asm__("ldr r0,=0x2000034c\n ldrb r0,[r0]\n movs r1,#0\n bl my_vol\n b.w vol_end\n .ltorg"); }
__attribute__((naked)) void t_tvol(void){ __asm__("ldr r0,=0x20000350\n ldrb r0,[r0]\n movs r1,#1\n bl my_vol\n b.w tvol_end\n .ltorg"); }
__attribute__((naked)) void t_left(void){ __asm__("push {r0,r2}\n ldr r1,=0x20001f08\n ldrb r1,[r1]\n cbnz r1,2f\n adds r1,r0,#1\n bne 1f\n ldr r1,=0x200002f5\n ldrb r1,[r1]\n cmp r1,#1\n bne 1f\n ldr r1,=0x2000128c\n ldrb.w r1,[r1,#0xd1]\n cmp r1,#1\n bne 1f\n pop {r0,r2}\n bx lr\n"
 "2: pop {r0,r2}\n bx lr\n1: pop {r0,r2}\n push {r4,r5,r6,lr}\n mov r5,r0\n b.w left_resume\n .ltorg"); }

__attribute__((naked)) void stock_alert(int a){ __asm__("push {r4,r5,r6,lr}\n mov r4,r0\n b.w alert_resume"); }
__attribute__((naked)) void stock_frame(int a,int b,int c){ __asm__("b.w frame_entry"); }
__attribute__((naked)) void stock_flag(int a){ __asm__("b.w flag_entry"); }



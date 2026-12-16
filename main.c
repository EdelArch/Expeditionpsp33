/* ═══════════════════════════════════════════════════════════════════════════
   CLAIR OBSCUR : EXPEDITION 33  —  PIXEL DEMAKE для PSP
   Фанатский трибьют. 8-битный саундтрек NES-APU.
   ═══════════════════════════════════════════════════════════════════════════ */
#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspaudio.h>
#include <psppower.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

PSP_MODULE_INFO("ClairObscur33", 0, 1, 3);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(20 * 1024);

#define SW 480
#define SH 272
#define TW 512
#define RUNVER 6
#define NLOC 10

/* u8/u32 уже определены в psptypes.h */

static u32 fb[TW * TW]  __attribute__((aligned(64)));
static u32 dlist[65536] __attribute__((aligned(64)));

#define RGB(r,g,b) (0xFF000000u | ((b)<<16) | ((g)<<8) | (r))
static const u32
  K_INK=RGB(13,11,20),    K_VOID=RGB(8,7,13),
  K_CANV=RGB(242,228,201),K_PAPER=RGB(255,246,230),
  K_GOLD=RGB(217,164,65), K_GOLDH=RGB(255,217,138),
  K_CRIM=RGB(200,50,74),  K_CRIMH=RGB(255,90,110),
  K_TEAL=RGB(47,143,138), K_CHROM=RGB(87,214,208),
  K_VIOL=RGB(107,74,158), K_VIOLL=RGB(169,138,216),
  K_AMBER=RGB(255,157,61),K_EMBER=RGB(255,106,42),
  K_DIM=RGB(150,138,150), K_SHADE=RGB(36,28,46),
  K_GREEN=RGB(111,191,115),K_STEEL=RGB(154,166,184);

static inline void px(int x,int y,u32 c){
    if((unsigned)x<SW&&(unsigned)y<SH) fb[y*TW+x]=c;
}
static void rect(int x,int y,int w,int h,u32 c){
    int j;
    if(w<=0||h<=0) return;
    if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
    if(x+w>SW)w=SW-x; if(y+h>SH)h=SH-y;
    if(w<=0||h<=0) return;
    for(j=0;j<h;j++){
        u32*p=fb+(y+j)*TW+x;
        int i;
        for(i=0;i<w;i++)p[i]=c;
    }
}
static void frameR(int x,int y,int w,int h,u32 c){
    rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);
    rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);
}
static void blendRect(int x,int y,int w,int h,u32 c,int a){
    int j;
    if(a<=0) return; if(a>255)a=255;
    if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
    if(x+w>SW)w=SW-x; if(y+h>SH)h=SH-y;
    if(w<=0||h<=0) return;
    for(j=0;j<h;j++){
        u32*p=fb+(y+j)*TW+x;
        int i;
        for(i=0;i<w;i++){
            u32 d=p[i];
            p[i]=0xFF000000u
                |((((((c>>16)&255)*a+((d>>16)&255)*(255-a))/255)<<16))
                |((((((c>>8)&255)*a+((d>>8)&255)*(255-a))/255)<<8))
                |((((((c)&255)*a+((d)&255)*(255-a))/255)));
        }
    }
}
static void disc(int cx,int cy,int r,u32 c){
    int y;
    for(y=-r;y<=r;y++){
        int w=0;
        while(w*w+y*y<=r*r)w++;
        rect(cx-w,cy+y,w*2+1,1,c);
    }
}
static void ring(int cx,int cy,int r,u32 c){
    int a;
    for(a=0;a<64;a++){
        float t=a*0.0981748f;
        px(cx+(int)(r*sinf(t)),cy+(int)(r*cosf(t)),c);
    }
}

/* ── шрифт 5x7 ──────────────────────────────────────────────────────────── */
static const u8 FA[64][7]={
{0,0,0,0,0,0,0},{4,4,4,4,4,0,4},{10,10,0,0,0,0,0},{10,31,10,10,31,10,0},
{4,15,20,14,5,30,4},{17,18,4,8,19,3,0},{12,18,20,8,21,18,13},{4,4,0,0,0,0,0},
{2,4,8,8,8,4,2},{8,4,2,2,2,4,8},{0,10,4,31,4,10,0},{0,4,4,31,4,4,0},
{0,0,0,0,12,4,8},{0,0,0,31,0,0,0},{0,0,0,0,0,12,12},{1,1,2,4,8,16,16},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},
{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},{0,12,12,0,12,12,0},{0,12,12,0,12,4,8},
{2,4,8,16,8,4,2},{0,0,31,0,31,0,0},{8,4,2,1,2,4,8},{14,17,1,2,4,0,4},
{14,17,23,21,23,16,14},
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,8,8,8,8,8,14},{16,16,8,4,2,1,1},{14,2,2,2,2,2,14},{4,10,17,0,0,0,0},{0,0,0,0,0,0,31}};
static const u8 FC[38][7]={
{14,17,17,31,17,17,17},{31,16,16,30,17,17,30},{30,17,17,30,17,17,30},{31,16,16,16,16,16,16},
{6,10,10,10,10,31,17},{31,16,16,30,16,16,31},{21,21,21,14,21,21,21},{14,17,1,6,1,17,14},
{17,17,19,21,25,17,17},{14,0,17,19,21,25,17},{17,18,20,24,20,18,17},{15,9,9,9,9,9,25},
{17,27,21,21,17,17,17},{17,17,17,31,17,17,17},{14,17,17,17,17,17,14},{31,17,17,17,17,17,17},
{30,17,17,30,16,16,16},{14,17,16,16,16,17,14},{31,4,4,4,4,4,4},{17,17,17,15,1,1,14},
{4,14,21,21,21,14,4},{17,17,10,4,10,17,17},{18,18,18,18,18,31,1},{17,17,17,15,1,1,1},
{21,21,21,21,21,21,31},{21,21,21,21,21,31,1},{24,8,8,14,9,9,14},{17,17,17,29,21,21,29},
{16,16,16,30,17,17,30},{14,17,1,7,1,17,14},{18,21,21,29,21,21,18},{15,17,17,15,5,9,17},
{4,14,31,14,4,0,0},{4,4,14,14,31,31,0},{31,31,14,14,4,4,0},{8,12,14,15,14,12,8},
{2,6,14,30,14,6,2},{31,31,31,31,31,0,0}};

static const u8 *glyph(int cp){
    if(cp==0x25C6)return FC[32]; if(cp==0x25B2)return FC[33]; if(cp==0x25BC)return FC[34];
    if(cp==0x25B6)return FC[35]; if(cp==0x25C0)return FC[36]; if(cp==0x25A0)return FC[37];
    if(cp==0x266A)return FC[32];
    if(cp>='a'&&cp<='z')cp-=32;
    if(cp>=0x430&&cp<=0x44F)cp-=0x20;
    if(cp==0x451||cp==0x401)cp=0x415;
    if(cp>=0x410&&cp<=0x42F)return FC[cp-0x410];
    if(cp>=32&&cp<=95)return FA[cp-32];
    return FA[0];
}
static int nextcp(const unsigned char **p){
    const unsigned char *s=*p; int cp;
    if(*s<0x80){cp=*s;*p=s+1;}
    else if((*s&0xE0)==0xC0){cp=((*s&31)<<6)|(s[1]&63);*p=s+2;}
    else if((*s&0xF0)==0xE0){cp=((*s&15)<<12)|((s[1]&63)<<6)|(s[2]&63);*p=s+3;}
    else {*p=s+1;cp=' ';}
    return cp;
}
static int cpCount(const char *s){
    int n=0;const unsigned char*p=(const unsigned char*)s;
    while(*p){nextcp(&p);n++;}
    return n;
}
static void subCP(char *d,int dn,const char *s,int ncp){
    int i=0,o=0;const unsigned char*p=(const unsigned char*)s;
    while(*p&&i<ncp&&o<dn-1){
        int len=(*p<0x80)?1:((*p&0xE0)==0xC0)?2:((*p&0xF0)==0xE0)?3:1;
        int k;
        if(o+len>=dn-1)break;
        for(k=0;k<len;k++)d[o++]=p[k];
        p+=len;i++;
    }
    d[o]=0;
}
static int textW(const char *s){
    int n=0;const unsigned char*p=(const unsigned char*)s;
    while(*p){nextcp(&p);n+=6;}
    return n;
}
static void txt(const char *s,int x,int y,u32 c){
    const unsigned char *p=(const unsigned char*)s;
    while(*p){
        const u8*g=glyph(nextcp(&p));
        int j;
        for(j=0;j<7;j++){
            int i;
            for(i=0;i<5;i++){
                if(g[j]&(16>>i)){
                    px(x+i+1,y+j+1,K_VOID);
                    px(x+i,y+j,c);
                }
            }
        }
        x+=6;
    }
}
static void txtc(const char *s,int cx,int y,u32 c){txt(s,cx-textW(s)/2,y,c);}
static void txtr(const char *s,int rx,int y,u32 c){txt(s,rx-textW(s),y,c);}
static void txtS(const char *s,int x,int y,int sc,u32 c,u32 sh){
    const unsigned char *p=(const unsigned char*)s;
    while(*p){
        const u8*g=glyph(nextcp(&p));
        int j;
        for(j=0;j<7;j++){
            int i;
            for(i=0;i<5;i++){
                if(g[j]&(16>>i)){
                    if(sh)rect(x+i*sc+sc,y+j*sc+sc,sc,sc,sh);
                    rect(x+i*sc,y+j*sc,sc,sc,c);
                }
            }
        }
        x+=6*sc;
    }
}
static void txtSc(const char *s,int cx,int y,int sc,u32 c,u32 sh){
    txtS(s,cx-textW(s)*sc/2,y,sc,c,sh);
}
static int wrapLines(const char *s,int maxW,char out[4][96]){
    int n=0;char cur[96];const char*p=s;
    cur[0]=0;
    while(*p&&n<4){
        const char*q=p;
        char word[96],test[200];
        int len;
        while(*q&&*q!=' ')q++;
        len=q-p;if(len>90)len=90;
        memcpy(word,p,len);word[len]=0;
        if(cur[0])snprintf(test,sizeof test,"%s %s",cur,word);
        else snprintf(test,sizeof test,"%s",word);
        if(textW(test)>maxW&&cur[0]){
            snprintf(out[n],96,"%s",cur);n++;
            snprintf(cur,sizeof cur,"%s",word);
        }else snprintf(cur,sizeof cur,"%s",test);
        p=q;while(*p==' ')p++;
    }
    if(cur[0]&&n<4){snprintf(out[n],96,"%s",cur);n++;}
    return n;
}
static void win(int x,int y,int w,int h){
    int j;
    rect(x+2,y+2,w,h,RGB(5,4,9));
    for(j=0;j<h;j++){
        int t=j*255/(h>1?h-1:1);
        rect(x,y+j,w,1,RGB(20+(11-20)*t/255,16+(11-16)*t/255,31+(20-31)*t/255));
    }
    frameR(x,y,w,h,K_CANV);frameR(x+2,y+2,w-4,h-4,K_GOLD);
    rect(x+3,y+3,2,2,K_GOLDH);rect(x+w-5,y+3,2,2,K_GOLDH);
    rect(x+3,y+h-5,2,2,K_GOLDH);rect(x+w-5,y+h-5,2,2,K_GOLDH);
}
static void bar(int x,int y,int w,int h,int v,int mx,u32 c){
    int fw;
    rect(x-1,y-1,w+2,h+2,K_VOID);rect(x,y,w,h,RGB(28,22,38));
    if(mx<1)mx=1;if(v<0)v=0;if(v>mx)v=mx;
    fw=w*v/mx;rect(x,y,fw,h,c);if(fw>0)rect(x,y,fw,1,RGB(255,255,255));
}
static void cursorAt(int x,int y,u32 c){
    int i;
    for(i=0;i<5;i++){
        int w=i<3?(i+1)*2:(5-i)*2;
        rect(x,y+i,w,1,c);
    }
}

/* ── спрайты ────────────────────────────────────────────────────────────── */
static u32 palOf(char k){
    switch(k){
    case 'k':return K_INK;case 'c':return K_CANV;case 'g':return K_GOLD;
    case 'G':return K_GOLDH;case 'r':return K_CRIM;case 'R':return K_CRIMH;
    case 't':return K_TEAL;case 'T':return K_CHROM;case 'v':return K_VIOL;
    case 'V':return K_VIOLL;case 'a':return K_AMBER;case 'e':return K_EMBER;
    case 's':return RGB(232,185,143);case 'S':return RGB(150,96,64);
    case 'h':return RGB(58,42,46);case 'w':return K_PAPER;
    case 'b':return RGB(30,42,74);case 'B':return RGB(63,95,158);
    case 'l':return RGB(107,74,46);case 'm':return K_STEEL;
    case 'M':return RGB(214,222,232);case 'p':return RGB(224,112,143);
    case 'd':return K_SHADE;case 'n':return K_GREEN;
    case 'y':return RGB(240,214,140);case 'o':return RGB(120,104,128);
    }
    return 0;
}
typedef struct{const char*rows[34];int h,w;}Art;
static const Art A_GUS={{"....gggg....","...ghhhhg...","...hssssh...","...hsdssh...",
"...ssssss...","..bbbbbbbb..",".bBbbbbbbMm.",".bBbbggbbMm.",".bBbbbbbbMM.",
"..bbbbbbMMm.","..bbbbbb.m..","..bb..bb....","..bb..bb....","..ll..ll....",
"..ll..ll....",".hhh..hhh..."},16,12};
static const Art A_LUN={{"....TTTT....","...TTTTTT...","...TSSSST...","...TSdSdT...",
"...SSSSSS...","..vvvvvvvv..",".vVvvTTvvVv.",".vVvvvvvvVv.",".vVvvTTvvVv.",
"..vvvvvvvv..","..vvvvvv....","..vv..vv....","..vv..vv....","..tt..tt....",
"..tt..tt....",".ddd..ddd..."},16,12};
static const Art A_MAE={{"....GGGG....","...GGGGGG...","...GssssG...","...Gsdssd...",
"...ssssss...","..rrrrrrrr..",".rRrrggrrRr.",".rRrrrrrrRr.",".rRrrrrrrRrw",
"..rrrrrr..ww","..rrrrrr..w.","..rr..rr....","..rr..rr....","..hh..hh....",
"..hh..hh....",".ddd..ddd..."},16,12};
static const Art A_NEV={{"....wwww....","..wwwwwwww..",".wwwkwwkwww.",".wwwwwwwwww.",
"wwwwggggwwww","wwwkwwwwkwww",".wwwwwwwwww.",".wwkwwwwkww.","..wwwwwwww..",
"...wwwwww...","....kkkk....","...k....k..."},12,12};
static const Art A_GES={{"...llllll...","..lGGGGGGl..",".lGkGGGGkGl.",".lGGGkkGGGl.",
".lGGGGGGGGl.","..llllllll..","...lGGGGl...","..lGGGGGGl..",".lGGllllGGl.",
".lGl....lGl.","..l......l..","..ll....ll..","..ll....ll..",".lll....lll."},14,12};
static const Art A_CHR={{"....TTTT....","..TTTTTTTT..",".TTTwwwwTTT.",".TTwkwwkwTT.",
"TTTTwwwwTTTT","TTTwwggwwTTT",".TTTwwwwTTT.","..TTTTTTTT..",".TT.TTTT.TT.",
"TT..TTTT..TT","T...T..T...T","....T..T...."},12,12};
static const Art A_SIR={{"....gggg....","...gccccg...","..gckcckcg..","..gccccccg..",
"...gccccg...","..wwwwwwww..",".wwVwwwwVww.",".wwwwggwwww.",".wwwwwwwwww.",
"..wwwwwwww..","..wwwwwwww..","...wwwwww...","...wwwwww...","..wwwwwwww..",
"..ww....ww..",".gg......gg."},16,12};
static const Art A_PAI={{"......gggggg......",".....gccccccg.....","....gckcccckcg....",
"....gccccccccg....",".....gccccccg.....","....vvvvvvvvvv....","...vVvvvvvvvvVv...",
"..vVvvvggggvvvVv..","..vVvvvvvvvvvvVv..",".vVvvvvvggvvvvvVv.",".vVvvvvvvvvvvvvVv.",
".vVvvvvvvvvvvvvVv.","..vvvvvvvvvvvvvv..","..vvvvvvvvvvvvvv..","...vvvvvvvvvvvv...",
"...vvvvvvvvvvvv...","..vvvvvvvvvvvvvv..","..vvvvvvvvvvvvvv..",".vvvvvvvvvvvvvvvv.",
".vvvvvvvvvvvvvvvv.","vvvvvvvvvvvvvvvvvv","vvvvvvvvvvvvvvvvvv"},22,18};
static const Art A_TENT={{".....aa.....","....aaaa....","...aaaaaa...","..aaaaaaaa..",
".aaaa..aaaa.","aaaa....aaaa","aaa......aaa","lll......lll"},8,12};

static void drawArt(const Art*a,int x,int y,int sc,int flip,int tint){
    int j;
    for(j=0;j<a->h;j++){
        const char*r=a->rows[j];
        int i;
        if(!r)continue;
        for(i=0;r[i];i++){
            u32 c=palOf(r[i]);
            int dx;
            if(!c)continue;
            if(tint==1)c=((c&0x00FEFEFE)>>1)+((K_CRIM&0x00FEFEFE)>>1);
            if(tint==2)c=K_PAPER;
            dx=flip?(a->w-1-i):i;
            rect(x+dx*sc,y+j*sc,sc,sc,c);
        }
    }
}

/* ── ГСЧ и эффекты ─────────────────────────────────────────────────────── */
static u32 rs=0x2F6E2B1;
static u32 rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static int R(int n){return n>0?(int)(rnd()%(u32)n):0;}
typedef struct{int x,y,vx,vy,t,d,sz,g;u32 c;}Part;
static Part parts[220];static int np=0;
typedef struct{int x,y,t,d,v;u32 c;char s[16];}Float;
static Float floats[24];static int nf=0;
static int shakeT=0,shakeD=0,shakeM=0,flashT=0,flashD=0;static u32 flashC=K_PAPER;
static int tick=0;
static void shake(int m,int d){shakeM=m;shakeT=d;shakeD=d;}
static void flash(u32 c,int d){flashC=c;flashT=d;flashD=d;}
static void burst(int x,int y,u32 c,int n,int sp,int life,int grav){
    int i;
    for(i=0;i<n;i++){
        int a,v;
        if(np>=220)break;
        a=R(360);v=sp*(40+R(60))/100;
        parts[np++]=(Part){x,y,(int)(v*sinf(a*0.01745f)),
            (int)(v*cosf(a*0.01745f)),life,life,R(3)?1:2,grav,c};
    }
}
static void fnum(int x,int y,const char*s,u32 c,int big){
    Float f;
    if(nf>=24)nf=23;
    f.x=x;f.y=y;f.t=52;f.d=52;f.v=big?2:1;f.c=c;
    snprintf(f.s,sizeof f.s,"%s",s);floats[nf++]=f;
}
static void fxUpdate(void){
    int i;
    for(i=0;i<np;i++){
        Part*p=&parts[i];
        if(p->t<=0)continue;
        p->t--;p->x+=p->vx/4;p->y+=p->vy/4;p->vy+=p->g;
    }
    for(i=0;i<nf;i++)if(floats[i].t>0)floats[i].t--;
    if(shakeT>0)shakeT--;if(flashT>0)flashT--;
}
static void fxDraw(void){
    int i;
    for(i=0;i<np;i++){
        Part*p=&parts[i];
        if(p->t<=0)continue;
        rect(p->x,p->y,p->sz,p->sz,p->c);
    }
    for(i=0;i<nf;i++){
        Float*f=&floats[i];
        int yy;
        if(f->t<=0)continue;
        yy=f->y-(f->d-f->t)/2;
        if(f->v==2)txtSc(f->s,f->x,yy,2,f->c,K_VOID);
        else txtc(f->s,f->x,yy,f->c);
    }
}
static void fxReset(void){np=0;nf=0;shakeT=0;flashT=0;}

/* ══════════════════════════════════════════════════════════════════════════
   8-БИТНЫЙ САУНДТРЕК
   ══════════════════════════════════════════════════════════════════════════ */
enum{I_LEAD,I_SOFT,I_PLCK,I_ORG,I_CHRD,I_ARPM,I_ARPMJ,I_BASS};
typedef struct{u8 duty,decay,sust,rel,vibD,vibS,arp[3],arpN,arpS,gain;}Ins;
static const Ins INS[8]={
 {1, 3, 9,24, 5,5,{0,0,0},0,1,100},
 {0, 2, 8,18, 4,4,{0,0,0},0,1, 86},
 {0,14, 0,30, 0,0,{0,0,0},0,1, 92},
 {2, 1,11,14, 2,3,{0,0,0},0,1, 62},
 {2,10, 2,26, 0,0,{0,0,0},0,1, 72},
 {1, 2, 9,20, 0,0,{0,3,7},3,1, 54},
 {1, 2, 9,20, 0,0,{0,4,7},3,1, 54},
 {0, 1,12,20, 0,0,{0,0,0},0,1,100}
};
typedef struct{const char*c[4];u8 ins[4];}SPat;
static const SPat SPAT[]={
{{"a4 . . . c5 . . . e5 . . .","- - - - a3 . . - a3 . . -","a2 . . . . . . . . . . .","- - - - - - - - - - - -"},{I_LEAD,I_ARPM,I_BASS,0}},
{{"f5 . . . e5 . . . c5 . . .","- - - - f3 . . - f3 . . -","f2 . . . . . . . . . . .","- - - - - - - - - - - -"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"e5 . . . g5 . . . c5 . . .","- - - - c3 . . - c3 . . -","c3 . . . . . . . . . . .","- - - - - - - - - - - -"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"b4 . . . g#4 . . . e5 . . .","- - - - e3 . . - e3 . . -","e2 . . . . . . . . . . .","- - - - - - - - - - - -"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"a5 . . . g5 . . . e5 . . .","- - - - a3 . . - a3 . . -","a2 . . . . . . . . . . .","- - - - 3 - - - 3 - - -"},{I_LEAD,I_ARPM,I_BASS,0}},
{{"c5 . . . a4 . . . f5 . . .","- - - - f3 . . - f3 . . -","f2 . . . . . . . . . . .","- - - - 3 - - - 3 - - -"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"g5 . . . e5 . . . c5 . . .","- - - - c3 . . - c3 . . -","c3 . . . . . . . . . . .","- - - - 3 - - - 3 - - -"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"g#4 . . . b4 . . . e5 . . .","- - - - e3 . . - e3 . . -","e2 . . . . . . . . . . .","- - - - 3 - - - 3 - - 4"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"a4 e5 a5 e5 c5 e5 a5 e5 b4 e5 a5 e5 c5 e5 a5 e5","e5 . . . . . . . d5 . . . . . . .","a2 . . . a2 . . . e2 . . . e2 . . .","1 - - - 3 - - - 1 - - - 3 - - -"},{I_PLCK,I_SOFT,I_BASS,0}},
{{"f4 c5 f5 c5 a4 c5 f5 c5 g4 c5 f5 c5 a4 c5 f5 c5","c5 . . . . . . . a4 . . . . . . .","f2 . . . f2 . . . c3 . . . c3 . . .","1 - - - 3 - - - 1 - - - 3 - - -"},{I_PLCK,I_SOFT,I_BASS,0}},
{{"c4 g4 c5 g4 e4 g4 c5 g4 d4 g4 c5 g4 e4 g4 c5 g4","g4 . . . . . . . e5 . . . . . . .","c3 . . . c3 . . . g2 . . . g2 . . .","1 - - - 3 - - - 1 - - - 3 - - -"},{I_PLCK,I_SOFT,I_BASS,0}},
{{"e4 b4 e5 b4 g#4 b4 e5 b4 e4 b4 e5 b4 g#4 b4 e5 b4","b4 . . . . . . . g#4 . . . . . . .","e2 . . . e2 . . . b2 . . . b2 . . .","1 - - - 3 - - - 1 - - - 3 - 4 -"},{I_PLCK,I_SOFT,I_BASS,0}},
{{"e5 . . . . . . . c5 . . . . . . .","a3 . c4 . e4 . c4 . a3 . c4 . e4 . c4 .","a2 . . . . . . . . . . . . . . .","- - - - - - - - - - - - - - - -"},{I_SOFT,I_PLCK,I_BASS,0}},
{{"f5 . . . . . . . e5 . . . . . . .","f3 . a3 . c4 . a3 . f3 . a3 . c4 . a3 .","f2 . . . . . . . . . . . . . . .","- - - - - - - - - - - - - - - -"},{I_SOFT,I_PLCK,I_BASS,0}},
{{"g5 . . . . . . . e5 . . . . . . .","c3 . e3 . g3 . e3 . c3 . e3 . g3 . e3 .","c3 . . . . . . . . . . . . . . .","- - - - - - - - - - - - - - - -"},{I_SOFT,I_PLCK,I_BASS,0}},
{{"b4 . . . . . . . g#4 . . . . . . .","e3 . g#3 . b3 . g#3 . e3 . g#3 . b3 . g#3 .","e2 . . . . . . . . . . . . . . .","- - - - - - - - - - - - - - - -"},{I_SOFT,I_PLCK,I_BASS,0}},
{{"c5 . . . e5 . . . g5 . . .","- - - - c3 . . - c3 . . -","c3 . . . . . . . . . . .","- - - - 3 - - - 3 - - -"},{I_ORG,I_ARPMJ,I_BASS,0}},
{{"a4 . . . c5 . . . e5 . . .","- - - - a3 . . - a3 . . -","a2 . . . . . . . . . . .","- - - - 3 - - - 3 - - -"},{I_ORG,I_ARPM,I_BASS,0}},
{{"f5 . . . e5 . . . c5 . . .","- - - - f3 . . - f3 . . -","f2 . . . . . . . . . . .","- - - - 3 - - - 3 - - -"},{I_ORG,I_ARPMJ,I_BASS,0}},
{{"d5 . . . b4 . . . g4 . . .","- - - - g3 . . - g3 . . -","g2 . . . . . . . . . . .","- - - - 3 - - - 3 - - 4"},{I_ORG,I_ARPMJ,I_BASS,0}},
{{"A4 - a4 c5 A4 - e5 - A4 - a4 b4 c5 - e5 -","- - a3 - - - a3 - - - a3 - - - a3 -","a2 a2 - a2 a2 - a2 - a2 a2 - a2 a2 - a2 -","1 - 3 - 2 - 3 - 1 - 3 - 2 - 3 4"},{I_LEAD,I_ARPM,I_BASS,0}},
{{"F4 - f4 a4 F4 - c5 - F4 - f4 g4 a4 - c5 -","- - f3 - - - f3 - - - f3 - - - f3 -","f2 f2 - f2 f2 - f2 - f2 f2 - f2 f2 - f2 -","1 - 3 - 2 - 3 - 1 - 3 - 2 - 3 4"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"D4 - d4 f4 D4 - a4 - D4 - d4 e4 f4 - a4 -","- - d3 - - - d3 - - - d3 - - - d3 -","d2 d2 - d2 d2 - d2 - d2 d2 - d2 d2 - d2 -","1 - 3 - 2 - 3 - 1 - 3 - 2 - 3 4"},{I_LEAD,I_ARPM,I_BASS,0}},
{{"E4 - e4 g#4 E4 - b4 - E4 - e4 f4 g#4 - b4 -","- - e3 - - - e3 - - - e3 - - - e3 -","e2 e2 - e2 e2 - e2 - e2 e2 - e2 e2 - e2 -","1 - 3 - 2 - 3 - 1 1 2 2 1 - 3 4"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"a4 b4 c5 d5 e5 f5 e5 d5 c5 b4 a4 g#4 a4 - c5 -","a3 - - - a3 - - - a3 - - - a3 - - -","a2 a2 a2 a2 a3 a2 a2 a2 a2 a2 a2 a2 a3 a2 a2 a2","1 - 3 1 2 - 3 - 1 - 3 1 2 - 3 4"},{I_LEAD,I_ARPM,I_BASS,0}},
{{"g#4 a4 b4 c5 d5 e5 d5 c5 b4 a4 g#4 f#4 g#4 - b4 -","g#3 - - - g#3 - - - g#3 - - - g#3 - - -","g#2 g#2 g#2 g#2 g#3 g#2 g#2 g#2 g#2 g#2 g#2 g#2 g#3 g#2 g#2 g#2","1 - 3 1 2 - 3 - 1 - 3 1 2 - 3 4"},{I_LEAD,I_ARPM,I_BASS,0}},
{{"f4 g4 a4 b4 c5 d5 c5 b4 a4 g4 f4 e4 f4 - a4 -","f3 - - - f3 - - - f3 - - - f3 - - -","f2 f2 f2 f2 f3 f2 f2 f2 f2 f2 f2 f2 f3 f2 f2 f2","1 - 3 1 2 - 3 - 1 - 3 1 2 - 3 4"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"e4 f#4 g#4 a4 b4 c5 b4 a4 g#4 f#4 e4 d#4 e4 - g#4 -","e3 - - - e3 - - - e3 - - - e3 - - -","e2 e2 e2 e2 e3 e2 e2 e2 e2 e2 e2 e2 e3 e2 e2 e2","1 - 3 1 2 - 3 - 1 1 2 2 1 - 3 4"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"c5 - e5 - g5 - c6 - - - g5 - c6 - - -","c3 - - - e3 - - - g3 - - - c4 - - -","c3 - - - c3 - - - g2 - - - c3 - - -","1 - 3 - 2 - 3 - 1 1 2 2 1 - 4 -"},{I_LEAD,I_ARPMJ,I_BASS,0}},
{{"a4 . . . g4 . . . f4 . . .","- - - - a3 . . - a3 . . -","a2 . . . . . . . . . . .","- - - - - - - - - - - -"},{I_SOFT,I_ARPM,I_BASS,0}},
{{"e4 . . . d4 . . . c4 . . .","- - - - f3 . . - f3 . . -","f2 . . . . . . . . . . .","- - - - - - - - - - - -"},{I_SOFT,I_ARPMJ,I_BASS,0}},
{{"b3 . . . a3 . . . e3 . . .","- - - - e3 . . - e3 . . -","e2 . . . . . . . . . . .","- - - - - - - - - - - -"},{I_SOFT,I_ARPMJ,I_BASS,0}}
};
#define NPAT 32
enum{M_TITLE,M_MAP,M_TALK,M_CAMP,M_BATTLE,M_BOSS,M_WIN,M_LOSE,M_COUNT};
typedef struct{const char*name;u8 ord[10];u8 nord,rows,speed;int next;}Song;
static const Song SONGS[M_COUNT]={
 {"LUMIERE 8-BIT",       {0,1,2,3,4,5,6,7},8,12, 9,-1},
 {"L EXPEDITION",        {8,9,10,11},      4,16, 8,-1},
 {"UNE VIE",             {12,13,14,15},    4,16,12,-1},
 {"LE FEU DE CAMP",      {16,17,18,19},    4,12,10,-1},
 {"NEVRONS",             {20,21,22,23},    4,16, 5,-1},
 {"LA PEINTRE",          {24,25,26,27},    4,16, 4,-1},
 {"NOMBRE EFFACE",       {28},             1,16, 5,M_TITLE},
 {"GOMMAGE",             {29,30,31},       3,12,14,M_TITLE}
};
static u8 PN[4][NPAT][16],PV[4][NPAT][16];
static u32 noteInc[128];
static void musicCompile(void){
    int m,p,ch;
    static const int off[7]={9,11,0,2,4,5,7};
    for(m=0;m<128;m++){
        float f=440.0f*powf(2.0f,(m-69)/12.0f);
        noteInc[m]=(u32)(f*97391.0f);
    }
    for(p=0;p<NPAT;p++){
        for(ch=0;ch<4;ch++){
            const char*s=SPAT[p].c[ch];int i=0;
            while(*s&&i<16){
                const char*e;char t[8];int L,note=0,vel=11;
                while(*s==' ')s++;
                if(!*s)break;
                e=s;while(*e&&*e!=' ')e++;
                L=e-s;if(L>7)L=7;memcpy(t,s,L);t[L]=0;
                if(t[0]=='-')note=0;
                else if(t[0]=='.')note=255;
                else if(ch==3){
                    note=(t[0]>='1'&&t[0]<='4')?(t[0]-'0'):0;vel=15;
                }else{
                    int L0=t[0],k=1;
                    if(L0>='A'&&L0<='G'){L0+=32;vel=15;}
                    if(L0>='a'&&L0<='g'){
                        int sm=off[L0-'a'];int oc;
                        if(t[k]=='#'){sm++;k++;}
                        oc=t[k]-'0';if(oc<0||oc>8)oc=4;
                        note=12*(oc+1)+sm;
                        if(note<1)note=1;if(note>110)note=110;
                    }else note=0;
                }
                PN[ch][p][i]=(u8)note;PV[ch][p][i]=(u8)vel;i++;s=e;
            }
            {int j;for(j=i;j<16;j++){PN[ch][p][j]=255;PV[ch][p][j]=0;}}
        }
    }
}
typedef struct{int note,vel,ins,env,stage,arpI,arpT,vibP;u32 ph,inc;}Ch;
static Ch CH[4];
static int curSong=M_TITLE,ordPos=0,rowPos=0,rowTick=0;
static volatile int songReq=-1;
static volatile int musOn=1,sfxOn=1,audOn=1;
static volatile int musicLvl[4];
static u32 nLfsr=0x7FFF;static int nPer=8,nCnt=0,nVal=0,nSweep=0;
static u32 kPh=0;static int kEnv=0;
static volatile int sfxReq=0,audRun=1,audCh=-1;
static short audBuf[2][512*2] __attribute__((aligned(64)));

static void playMusic(int id){
    if(id<0||id>=M_COUNT)return;
    if(id!=curSong)songReq=id;
}
static void chTrigger(int c,int note,int vel,int ins){
    CH[c].note=note;CH[c].vel=vel;CH[c].ins=ins;
    CH[c].env=vel*16;CH[c].stage=2;CH[c].arpI=0;CH[c].arpT=0;CH[c].vibP=0;
    if(c==0||c==1)CH[c].ph=0;
}
static void musicRow(void){
    const Song*S=&SONGS[curSong];
    int pat=S->ord[ordPos];
    int c;
    for(c=0;c<4;c++){
        int n=PN[c][pat][rowPos],v=PV[c][pat][rowPos];
        if(n==255)continue;
        if(n==0){CH[c].stage=4;continue;}
        if(c==3){
            CH[3].env=v*16;CH[3].stage=2;
            if(n==1){nPer=46;nSweep=3;kEnv=250;kPh=0;}
            else if(n==2){nPer=13;nSweep=0;}
            else if(n==3){nPer=5;nSweep=0;}
            else{nPer=9;nSweep=0;}
            CH[3].note=n;
        }else chTrigger(c,n,v,SPAT[pat].ins[c]);
    }
    rowPos++;
    if(rowPos>=S->rows){
        rowPos=0;ordPos++;
        if(ordPos>=S->nord){
            if(S->next>=0){
                int cc;
                curSong=S->next;ordPos=0;rowTick=0;
                for(cc=0;cc<4;cc++)CH[cc].stage=4;
            }else ordPos=0;
        }
    }
}
static void musicTick(void){
    int c;
    const Song*S;
    if(songReq>=0){
        curSong=songReq;songReq=-1;ordPos=0;rowPos=0;rowTick=0;
        for(c=0;c<4;c++){CH[c].stage=4;CH[c].env=0;}
    }
    S=&SONGS[curSong];
    if(++rowTick>=S->speed){rowTick=0;musicRow();}
    for(c=0;c<4;c++){
        Ch*x=&CH[c];
        const Ins*I=&INS[x->ins<8?x->ins:0];
        if(c<3){
            int n;u32 base;
            if(I->arpN>1){if(++x->arpT>=I->arpS){x->arpT=0;x->arpI=(x->arpI+1)%I->arpN;}}
            n=x->note+(I->arpN>1?I->arp[x->arpI]:0);
            if(n<0)n=0;if(n>127)n=127;
            base=noteInc[n];
            if(I->vibD){
                int vb;
                x->vibP+=I->vibS;
                vb=(int)(I->vibD*sinf(x->vibP*0.0981748f));
                base=(u32)((int)base+((int)base*vb/1024));
            }
            x->inc=base;
        }
        if(x->stage==2){
            int fl;
            x->env-=(c==3?(x->note==1?26:x->note==2?20:x->note==3?70:16):I->decay);
            fl=(c==3?0:I->sust*16);
            if(x->env<=fl){x->env=fl;x->stage=fl>0?3:0;}
        }else if(x->stage==4){
            x->env-=(c==3?60:I->rel);
            if(x->env<=0){x->env=0;x->stage=0;}
        }
        musicLvl[c]=x->env/16;
    }
    if(nSweep&&nPer>16)nPer-=nSweep;
    if(kEnv>0)kEnv-=26;
}
static inline int pulseOut(Ch*x){
    int th[4]={1,2,4,6};
    int d=INS[x->ins<8?x->ins:0].duty;
    return ((x->ph>>28)<(u32)th[d]?1:-1);
}
static inline int triOut(Ch*x){
    int s=(x->ph>>27)&31;
    return (s<16?s*2:(31-s)*2)-15;
}
static int audioThread(SceSize a,void*p){
    u32 tacc=0;int idx=0;
    (void)a;(void)p;
    while(audRun){
        short*b=audBuf[idx];
        int i;
        for(i=0;i<512;i++){
            int ml=0,mr=0,sf=0;
            if(++tacc>=735){tacc=0;musicTick();}
            if(audOn&&musOn){
                int p1,p2,tr,ns,g1,g2;
                CH[0].ph+=CH[0].inc;CH[1].ph+=CH[1].inc;CH[2].ph+=CH[2].inc;
                p1=pulseOut(&CH[0])*CH[0].env*52/256;
                p2=pulseOut(&CH[1])*CH[1].env*52/256;
                tr=triOut(&CH[2])*CH[2].env*47/256;
                if(++nCnt>=nPer){
                    int bit;
                    nCnt=0;
                    bit=((nLfsr^(nLfsr>>(CH[3].note==3?6:1)))&1);
                    nLfsr=(nLfsr>>1)|(bit<<14);nVal=(nLfsr&1)?1:-1;
                }
                ns=nVal*CH[3].env*34/256;
                if(kEnv>0){
                    kPh+=noteInc[38];
                    ns+=(((kPh>>28)<8)?1:-1)*kEnv*30/256;
                }
                g1=INS[CH[0].ins<8?CH[0].ins:0].gain;
                g2=INS[CH[1].ins<8?CH[1].ins:0].gain;
                p1=p1*g1/100;p2=p2*g2/100;
                ml=p1*6/10+p2*4/10+tr+ns;
                mr=p1*4/10+p2*6/10+tr+ns;
                ml=ml*13/10;mr=mr*13/10;
            }
            if(audOn&&sfxOn&&sfxReq){
                static u32 st=0;static int cur=0;
                int dur=2600,f=660,f2=660,vol=1500,nz=0;
                if(sfxReq!=cur){cur=sfxReq;st=0;sfxReq=0;}
                st++;
                switch(cur){
                case 1:dur=1000;f=980;f2=980;vol=800;break;
                case 2:dur=2600;f=523;f2=1046;break;
                case 3:dur=2400;f=523;f2=294;break;
                case 4:dur=3000;f=170;f2=120;break;
                case 5:dur=3600;f=260;f2=70;vol=2200;nz=1;break;
                case 6:dur=4200;f=1568;f2=2093;vol=2100;break;
                case 7:dur=6000;f=1046;f2=3136;vol=2400;break;
                case 8:dur=2600;f=900;f2=300;vol=1000;nz=1;break;
                case 9:dur=7000;f=1400;f2=180;vol=2500;nz=1;break;
                case 10:dur=1800;f=1200;f2=400;vol=1700;nz=1;break;
                case 11:dur=4500;f=880;f2=2637;vol=2200;break;
                case 12:dur=13000;f=262;f2=2093;vol=2600;break;
                case 13:dur=6000;f=523;f2=1568;vol=1400;break;
                case 14:dur=9000;f=392;f2=1568;vol=1900;break;
                case 15:dur=12000;f=300;f2=40;vol=2400;nz=1;break;
                case 16:dur=14000;f=523;f2=2093;vol=2000;break;
                case 17:dur=1800;f=1318;f2=1760;vol=1000;break;
                case 18:dur=350;f=1500;f2=1500;vol=220;break;
                }
                if(st<(u32)dur){
                    int ff=f+(int)((long long)(f2-f)*st/dur);
                    int ph,e;
                    if(ff<20)ff=20;
                    ph=(st*ff/44100)&255;
                    e=(int)(255-(long long)st*255/dur);
                    sf=(ph<128?vol:-vol)*e/256;
                    if(nz)sf+=((int)(rnd()&511)-256)*e/256;
                }else{cur=0;sfxReq=0;}
            }
            {
                int duck=(sf!=0)?7:10;
                int L=(ml*duck/10+sf),Rr=(mr*duck/10+sf);
                if(L>30000)L=30000;if(L<-30000)L=-30000;
                if(Rr>30000)Rr=30000;if(Rr<-30000)Rr=-30000;
                b[i*2]=(short)L;b[i*2+1]=(short)Rr;
            }
        }
        sceKernelDcacheWritebackRange(b,512*2*sizeof(short));
        sceAudioOutputPannedBlocking(audCh,PSP_AUDIO_VOLUME_MAX,PSP_AUDIO_VOLUME_MAX,b);
        idx^=1;
    }
    return 0;
}
enum{S_UI=1,S_OK,S_BACK,S_DENY,S_HIT,S_PARRY,S_PERFECT,S_DODGE,S_BREAK,S_SHOT,
     S_WEAK,S_GRAD,S_HEAL,S_LVL,S_DEAD,S_WIN,S_AP,S_TYPE};
static void sfx(int i){if(audOn&&sfxOn)sfxReq=i;}

/* ── данные ────────────────────────────────────────────────────────────── */
typedef struct{int hp,mhp,ap,apmax,atk,def,spd,lvl,xp,alive,burn,shield,stance;}Hero;
typedef struct{int id,hp,mhp,atk,def,spd,brk,brkmax,stun,burn,slow,alive,deadT,flash,
                   sx,sy,wx,wy,elite,boss;}Foe;
typedef struct{int chroma,up[5],best,wins,runs,mute,mus,sfx,diff;}Meta;
static Meta meta;
typedef struct{int ver,active,cur,seed,chroma,on[8],tonic,charge,grenade,camps;
    unsigned done;Hero h[3];}Run;
static Run run;
static const char*HN[3]={"ГЮСТАВ","ЛЮН","МАЭЛЬ"};
static const char*HR[3]={"ИНЖЕНЕР","ЗАКЛИНАТЕЛЬ","ФЕХТОВАЛЬЩИЦА"};
static const Art*HA[3]={&A_GUS,&A_LUN,&A_MAE};
static const u32 HC[3]={K_CHROM,K_VIOLL,K_CRIMH};
static const int HB[3][5]={{128,15,9,9,0},{94,18,5,11,1},{110,17,7,13,0}};
static const int HG[3][5]={{14,3,2,1,0},{9,4,1,2,0},{12,3,1,2,0}};
typedef struct{const char*n;int ap,kind,mult,hits,aoe,extra;}Skill;
static const Skill SK[3][3]={
 {{"ПЕРЕГРУЗКА",3,0,220,1,0,30},{"ЗАЛП",2,1,70,3,0,10},{"БАСТИОН",2,2,0,0,1,0}},
 {{"ПЛАМЯ",2,3,165,1,0,0},{"ЛЕДЯНАЯ ПЕЧАТЬ",3,4,130,1,1,0},{"ИСЦЕЛЕНИЕ",3,5,0,0,0,0}},
 {{"ПРОНЗАЮЩИЙ ВЫПАД",2,6,180,1,0,0},{"КАСКАД РАПИРЫ",3,7,60,4,0,0},{"СТОЙКА ВИРТУОЗА",1,8,0,0,0,0}}};
static const char*GRADN[3]={"ШТОРМ МЕХАНИЗМА","СТИХИЙНЫЙ КАСКАД","ФИНАЛЬНЫЙ АККОРД"};
enum{E_NEV,E_GES,E_CHR,E_SIR,E_PAI,E_COUNT};
typedef struct{const char*n;const Art*a;int sc,hp,atk,def,spd,brk,boss,elite;}FDef;
static const FDef FD[E_COUNT]={
 {"НЕВРОН",&A_NEV,3,72,13,4,9,60,0,0},
 {"ЖЕСТРАЛЬ",&A_GES,3,96,15,8,7,80,0,0},
 {"ХРОМА-ЗВЕРЬ",&A_CHR,3,124,19,6,12,90,0,0},
 {"СИРЕНА",&A_SIR,3,210,23,10,11,120,0,1},
 {"ХУДОЖНИЦА",&A_PAI,3,760,27,12,10,220,1,1}};
static const char*PNM[8]={"ПРЕСС-ПАПЬЕ","ТОЧНЫЙ ВЫСТРЕЛ","ХРОМА-КЛИНОК","ВТОРОЕ ДЫХАНИЕ",
                         "СТОЙКОСТЬ","УСКОРЕНИЕ","КОНТРУДАР","ТОНКИЙ ЛЕД"};
static const char*PDS[8]={"+1 AP В НАЧАЛЕ БОЯ","+1 ВЫСТРЕЛ ЗА ХОД","+15% УРОНА",
                         "ПАРИРОВАНИЕ ЛЕЧИТ 8% HP","+20% МАКС. HP","+3 СКОРОСТИ",
                         "КОНТРАТАКА x1.6","+25% УРОНА ПО BREAK"};
static const int PCS[8]={1,2,2,2,1,1,2,1};
#define PIC(i) (run.on[i])
static const char*UN[5]={"ЖИЗНЬ","ЯРОСТЬ","ХРОМА","ХЛАДНОКРОВИЕ","ЛЮМИНА"};
static const char*UD[5]={"+15 HP ВСЕМ","+2 АТАКИ ВСЕМ","+1 СТАРТОВЫЙ AP",
                         "+ОКНО ПАРИРОВАНИЯ","+1 ОЧКО ЛЮМИНА"};
static const int UC[5]={20,45,80,130,200};
static const char*DIFN[3]={"ЛЮМИН","ЭКСПЕДИЦИЯ","ГОММАЖ"};

/* ── диалоги ───────────────────────────────────────────────────────────── */
enum{SP_GUS,SP_LUN,SP_MAE,SP_GES,SP_PAI,SP_NARR};
static const char*SPKN[6]={"ГЮСТАВ","ЛЮН","МАЭЛЬ","ЖЕСТРАЛЬ-СТРАЖ","ХУДОЖНИЦА",""};
static const Art*SPKA[6]={&A_GUS,&A_LUN,&A_MAE,&A_GES,&A_PAI,0};
static const u32 SPKC[6]={K_CHROM,K_VIOLL,K_CRIMH,K_GOLD,K_CRIM,K_CANV};
typedef struct{int who;const char*t;}Line;
typedef struct{const Line*l;int n;const char*title;}Script;
static const Line L0[]={
{SP_NARR,"Каждый год Художница пишет на монолите новое число."},
{SP_NARR,"Сегодня - тридцать три. Всем, кому тридцать три, осталось несколько часов."},
{SP_GUS,"Я не собираюсь исчезать в лепестках. Мы уходим сегодня."},
{SP_LUN,"Шестьдесят семь экспедиций ушли до нас. Ни одна не вернулась."},
{SP_MAE,"Значит, будем первой. Я беру рапиру."},
{SP_GUS,"Экспедиция тридцать три. Отплываем."},
{SP_NARR,"В БОЮ: X в золотой зоне - ПАРИРОВАНИЕ. O - УКЛОНЕНИЕ."},
{SP_NARR,"Красная шкала - уклониться нельзя. Парируй каждый удар."}};
static const Line L1[]={
{SP_LUN,"Вода здесь висит в воздухе. Краска не сохнет."},
{SP_MAE,"И она шевелится. Смотри - невроны."},
{SP_GUS,"Держите строй. Я перегружу руку."}};
static const Line L1B[]={
{SP_LUN,"Невроны - не звери. Это чьи-то мазки."},
{SP_GUS,"Тем хуже. Кто-то рисует их быстрее, чем мы стираем."}};
static const Line L3[]={
{SP_MAE,"Здесь лагерь. Старый. Экспедиция тридцать два."},
{SP_LUN,"Дневник. Последняя запись: Она не зло. Она скорбит."},
{SP_GUS,"Скорбь не оправдывает гоммаж."}};
static const Line L3B[]={
{SP_LUN,"Я заберу дневник. Кто-то должен дочитать."},
{SP_MAE,"И дочитаем вслух. У костра."}};
static const Line L4[]={
{SP_GES,"Стой, Экспедиция тридцать три. Я страж порога."},
{SP_GES,"Художница не принимает гостей. Но я принимаю плату."},
{SP_MAE,"Или мы можем пройти силой."},
{SP_GES,"Можете. Многие пробовали. Их краски теперь в лесу."}};
static const Line L5[]={
{SP_MAE,"Лес красный, потому что его перекрашивают каждый год."},
{SP_LUN,"Сирена. Она поет имена тех, кого стерли."},
{SP_GUS,"Не слушайте. Парируйте."}};
static const Line L5B[]={
{SP_MAE,"Она пела мое имя."},
{SP_GUS,"Значит, мы успели раньше."}};
static const Line L7[]={
{SP_LUN,"Берег стерли наполовину. Дальше - просто холст."},
{SP_GUS,"Держитесь ближе. Здесь нечего терять, кроме себя."}};
static const Line L8[]={
{SP_NARR,"Монолит уходит в небо. На нем - свежая краска."},
{SP_LUN,"Число тридцать три еще не высохло."},
{SP_MAE,"Она пишет прямо сейчас."},
{SP_GUS,"Тогда мы поднимемся и спросим зачем."},
{SP_PAI,"Вы пришли раньше срока. Как и все остальные."},
{SP_GUS,"Мы пришли отменить число."},
{SP_PAI,"Число - не приговор. Это память о тех, кого я не смогла удержать."}};
static const Line L9[]={
{SP_PAI,"Я рисую их, чтобы они не исчезли совсем."},
{SP_LUN,"Вы стираете живых, чтобы сохранить мертвых."},
{SP_PAI,"Да. И я не остановлюсь."},
{SP_MAE,"Тогда мы остановим вас."}};
static const Line L9B[]={
{SP_NARR,"Кисть падает. Число на монолите растекается."},
{SP_PAI,"Теперь их некому помнить."},
{SP_GUS,"Будем помнить мы. Без гоммажа."},
{SP_NARR,"Экспедиция тридцать три вернулась первой."}};
static const Line LC0[]={
{SP_GUS,"Костер горит. Значит, мы еще здесь."},
{SP_LUN,"Я записываю каждый мазок. Кто-то должен вести счет."},
{SP_MAE,"А я точу рапиру. Кто-то должен вести бой."}};
static const Line LC1[]={
{SP_MAE,"Страшно?"},{SP_GUS,"Каждый день."},{SP_LUN,"Но мы идем. Это и есть смелость."}};
static const Line LC2[]={
{SP_LUN,"Если мы сотрем ее - что станет с нами?"},
{SP_GUS,"Не знаю. Но мы будем."},{SP_MAE,"Этого достаточно."}};
static const Script SCRIPTS[]={
{L0,8,"ЛЮМЬЕР: ПОСЛЕДНЕЕ УТРО"},{L1,3,"ЛЕТЯЩИЕ ВОДЫ"},{L1B,2,"ПОСЛЕ БОЯ"},
{L3,3,"ДРЕВНЕЕ СВЕТИЛИЩЕ"},{L3B,2,"ДНЕВНИК 32-Й"},{L4,4,"СТРАЖ ПОРОГА"},
{L5,3,"КРАСНЫЕ ЛЕСА"},{L5B,2,"ИМЯ В ПЕСНЕ"},{L7,2,"СТЕРТЫЙ БЕРЕГ"},
{L8,7,"ПОДНОЖИЕ МОНОЛИТА"},{L9,4,"ХУДОЖНИЦА"},{L9B,4,"ЧИСЛО СТЕРТО"},
{LC0,3,"ЛАГЕРЬ"},{LC1,3,"ЛАГЕРЬ"},{LC2,3,"ЛАГЕРЬ"}};
enum{DN_MAP,DN_BATTLE,DN_BOSS,DN_CAMP,DN_EVENT,DN_CLEAR,DN_END};
static int dlgS=0,dlgI=0,dlgC=0,dlgNext=DN_MAP,dlgLoc=0,dlgReplay=0;

/* ── локации ───────────────────────────────────────────────────────────── */
enum{LT_STORY,LT_FIGHT,LT_CAMP,LT_EVENT,LT_ELITE,LT_BOSS};
typedef struct{const char*n;const char*reg;const char*desc;int x,y,type,req,pre,post;}Loc;
static const Loc LOC[NLOC]={
{"ЛЮМЬЕР","ЛЮМЬЕР","Город под монолитом. Здесь начинается путь.",44,150,LT_STORY,-1,0,-1},
{"ЛЕТЯЩИЕ ВОДЫ","ВОДЫ","Вода висит в воздухе. Невроны роятся.",104,104,LT_FIGHT,0,1,2},
{"ЛАГЕРЬ У ВОД","ВОДЫ","Костер, палатки, передышка и Pictos.",92,160,LT_CAMP,1,-1,-1},
{"СВЯТИЛИЩЕ","СВЕТИЛИЩЕ","Лагерь 32-й экспедиции и их дневник.",170,80,LT_FIGHT,1,3,4},
{"СТРАЖ ПОРОГА","СВЕТИЛИЩЕ","Жестраль требует плату за проход.",224,132,LT_EVENT,3,5,-1},
{"КРАСНЫЕ ЛЕСА","ЛЕСА","Сирена поет имена стертых. Элита.",288,74,LT_ELITE,4,6,7},
{"ЛАГЕРЬ У МОНОЛИТА","ЛЕСА","Последний костер перед монолитом.",276,160,LT_CAMP,5,-1,-1},
{"СТЕРТЫЙ БЕРЕГ","БЕРЕГ","Половина берега уже стерта с холста.",344,116,LT_FIGHT,5,8,-1},
{"ПОДНОЖИЕ","МОНОЛИТ","Свежая краска. Разговор с Художницей.",398,160,LT_STORY,7,9,-1},
{"ХУДОЖНИЦА","МОНОЛИТ","Она пишет число. Остановите ее.",430,66,LT_BOSS,8,10,11}};
static const char*LTN[6]={"СЮЖЕТ","БОЙ","ЛАГЕРЬ","ВСТРЕЧА","ЭЛИТА","БОСС"};
static const u32 LTC[6]={K_CANV,K_CRIMH,K_GREEN,K_VIOLL,K_AMBER,K_CRIM};
static int locOpen(int i){return LOC[i].req<0||((run.done>>LOC[i].req)&1u);}
static int locDone(int i){return (run.done>>i)&1u;}
static int locCount(void){int n=0,i;for(i=0;i<NLOC;i++)if(locDone(i))n++;return n;}
static const char*CHAPTER[6]={
 "ГЛАВА I: ОТПЛЫТИЕ","ГЛАВА II: ЛЕТЯЩИЕ ВОДЫ","ГЛАВА III: СЛЕДЫ 32-Й",
 "ГЛАВА IV: КРАСНЫЙ ЛЕС","ГЛАВА V: СТЕРТЫЙ БЕРЕГ","ГЛАВА VI: ХУДОЖНИЦА"};
static const char*OBJECTIVE[6]={
 "Покинуть Люмьер до гоммажа","Найти след прошлых экспедиций",
 "Пройти порог стража","Пережить песни Сирены",
 "Дойти до подножия монолита","Стереть число 33"};
static int chapter(void){
    if(locDone(8))return 5; if(locDone(7))return 4; if(locDone(5))return 4;
    if(locDone(4))return 3; if(locDone(3))return 2; if(locDone(1))return 1;
    return 0;
}

/* ── сохранение ────────────────────────────────────────────────────────── */
#define SDIR "ms0:/PSP/SAVEDATA/CO3300001"
static void ensureDir(void){sceIoMkdir("ms0:/PSP/SAVEDATA",0777);sceIoMkdir(SDIR,0777);}
static void saveMeta(void){
    SceUID f;
    ensureDir();meta.mute=audOn?0:1;meta.mus=musOn;meta.sfx=sfxOn;
    f=sceIoOpen(SDIR "/META.BIN",PSP_O_WRONLY|PSP_O_CREAT|PSP_O_TRUNC,0777);
    if(f>=0){sceIoWrite(f,&meta,sizeof meta);sceIoClose(f);}
}
static void loadMeta(void){
    SceUID f;
    Meta m;
    memset(&meta,0,sizeof meta);meta.diff=1;meta.mus=1;meta.sfx=1;
    f=sceIoOpen(SDIR "/META.BIN",PSP_O_RDONLY,0777);
    if(f>=0){
        if(sceIoRead(f,&m,sizeof m)==sizeof m)meta=m;
        sceIoClose(f);
    }
    audOn=meta.mute?0:1;musOn=meta.mus;sfxOn=meta.sfx;
}
static void saveRun(void){
    SceUID f;
    if(!run.active)return;
    ensureDir();run.seed=(int)rs;run.ver=RUNVER;
    f=sceIoOpen(SDIR "/RUN.BIN",PSP_O_WRONLY|PSP_O_CREAT|PSP_O_TRUNC,0777);
    if(f>=0){sceIoWrite(f,&run,sizeof run);sceIoClose(f);}
}
static int hasSave(void){
    SceUID f=sceIoOpen(SDIR "/RUN.BIN",PSP_O_RDONLY,0777);
    if(f<0)return 0;
    sceIoClose(f);
    return 1;
}
static int loadRun(void){
    SceUID f;
    Run r;
    int ok;
    f=sceIoOpen(SDIR "/RUN.BIN",PSP_O_RDONLY,0777);
    if(f<0)return 0;
    ok=sceIoRead(f,&r,sizeof r)==sizeof r;
    sceIoClose(f);
    if(!ok||r.ver!=RUNVER||!r.active||r.cur<0||r.cur>=NLOC)return 0;
    run=r;rs=(u32)run.seed;
    return 1;
}
static void delRun(void){sceIoRemove(SDIR "/RUN.BIN");}

/* ── герои ─────────────────────────────────────────────────────────────── */
static void heroStats(int i,int keep){
    Hero*h=&run.h[i];
    int g=h->lvl-1;
    const int*b=HB[i],*gr=HG[i];
    int oh=h->mhp;
    h->mhp=b[0]+gr[0]*g+meta.up[0]*15;
    h->atk=b[2]+gr[2]*g+meta.up[1]*2;
    h->def=b[3]+gr[3]*g;
    h->spd=b[4]+gr[4]*g+(PIC(5)?3:0);
    h->apmax=6;
    if(PIC(4))h->mhp=h->mhp*12/10;
    if(!keep)h->hp=h->mhp;
    else{
        if(h->mhp>oh)h->hp+=h->mhp-oh;
        if(h->hp>h->mhp)h->hp=h->mhp;
    }
}
static void recalcAll(int keep){int i;for(i=0;i<3;i++)heroStats(i,keep);}
static int xpNeed(int l){return 40+l*28;}
static int luminaMax(void){return 3+run.h[0].lvl/2+meta.up[4];}
static int luminaUsed(void){int s=0,i;for(i=0;i<8;i++)if(PIC(i))s+=PCS[i];return s;}

/* ── бой ───────────────────────────────────────────────────────────────── */
enum{B_INTRO,B_CMD,B_SKILL,B_ITEM,B_TARGET,B_AIM,B_ACT,B_ETEL,B_QTE,B_ERES,B_WIN,B_LOSE,B_MSG};
typedef struct{
    Foe f[4];int nf;int ord[8],on,oi,round;
    int ph,cur,sel,tgt,wait,actor,grad,shots;
    int qHits,qIdx,qPos,qSpd,qP0,qP1,qF0,qF1,qUnd,qRes,qAllParried,qTarget;
    int aKind,aMult,aSkill,aItem,aimX,aimY;
    int winXp,winChroma,winShown,winUps;
    char msg[110];char big[32];u32 bigC;int bigT;int ended;
}Battle;
static Battle B;
static int lastChroma=0;
static int heroAlive(void){int n=0,i;for(i=0;i<3;i++)if(run.h[i].alive)n++;return n;}
static int foeAlive(void){int n=0,i;for(i=0;i<B.nf;i++)if(B.f[i].alive)n++;return n;}
static void bigMsg(const char*s,u32 c){
    snprintf(B.big,sizeof B.big,"%s",s);B.bigC=c;B.bigT=52;
}
static void buildOrder(void){
    int ids[8],spd[8],n=0;
    int i,a,b;
    for(i=0;i<3;i++)if(run.h[i].alive){ids[n]=i;spd[n]=run.h[i].spd;n++;}
    for(i=0;i<B.nf;i++)if(B.f[i].alive){ids[n]=10+i;
        spd[n]=B.f[i].spd-(B.f[i].slow>0?4:0);n++;}
    for(a=0;a<n;a++)for(b=a+1;b<n;b++){
        if(spd[b]>spd[a]||(spd[b]==spd[a]&&R(2))){
            int t=ids[a];ids[a]=ids[b];ids[b]=t;
            t=spd[a];spd[a]=spd[b];spd[b]=t;
        }
    }
    B.on=n;for(i=0;i<n;i++)B.ord[i]=ids[i];B.oi=0;
}
static void startBattle(int kind,int count,int bossId){
    int dm[3]={82,100,124};
    int i;
    memset(&B,0,sizeof B);B.nf=0;
    if(bossId>=0){
        Foe*f=&B.f[B.nf++];const FDef*d=&FD[bossId];
        f->id=bossId;f->hp=f->mhp=d->hp;f->atk=d->atk;f->def=d->def;f->spd=d->spd;
        f->brkmax=d->brk;f->alive=1;f->boss=1;f->elite=1;f->sx=150;f->sy=178;
        f->wx=R(20)-10;f->wy=-R(24)-10;
    }else{
        int slotx[3]={140,74,206},sloty[3]={176,182,188};
        for(i=0;i<count&&B.nf<4;i++){
            int id;
            if(kind==0)id=R(2)?E_NEV:E_GES;
            else if(kind==1)id=R(2)?E_GES:E_CHR;
            else id=E_SIR;
            {
                const FDef*d=&FD[id];Foe*f=&B.f[B.nf];
                f->id=id;f->hp=f->mhp=d->hp*(100+run.cur*7)/100;
                f->atk=d->atk*(100+run.cur*5)/100;f->def=d->def;f->spd=d->spd;
                f->brkmax=d->brk;f->alive=1;f->elite=d->elite;
                f->sx=slotx[B.nf];f->sy=sloty[B.nf];
                f->wx=R(18)-9;f->wy=-R(20)-8;B.nf++;
            }
        }
    }
    for(i=0;i<B.nf;i++){
        B.f[i].hp=B.f[i].hp*dm[meta.diff]/100;
        B.f[i].mhp=B.f[i].hp;B.f[i].atk=B.f[i].atk*dm[meta.diff]/100;
    }
    for(i=0;i<3;i++){
        run.h[i].alive=run.h[i].hp>0;
        run.h[i].ap=3+meta.up[2]+(PIC(0)?1:0);
        if(run.h[i].ap>run.h[i].apmax)run.h[i].ap=run.h[i].apmax;
        run.h[i].burn=0;run.h[i].shield=0;run.h[i].stance=0;
    }
    B.grad=0;B.round=1;B.shots=1+(PIC(1)?1:0);
    buildOrder();B.ph=B_INTRO;B.wait=54;
    snprintf(B.msg,sizeof B.msg,"%s",
        bossId>=0?"ХУДОЖНИЦА ПОДНИМАЕТ КИСТЬ...":"НЕВРОНЫ ВЫСТУПАЮТ ИЗ КРАСКИ!");
    playMusic(bossId>=0?M_BOSS:M_BATTLE);fxReset();
}
static void addBreak(Foe*f,int v){
    if(!f->alive||f->stun>0)return;
    if(PIC(7))v=v*125/100;
    f->brk+=v;
    if(f->brk>=f->brkmax){
        f->brk=0;f->stun=2;sfx(S_BREAK);
        burst(f->sx,f->sy-24,K_GOLDH,26,7,40,1);shake(4,14);
        fnum(f->sx,f->sy-56,"BREAK!",K_GOLDH,1);
    }
}
static int dmgCalc(int atk,int mult,int def,int pierce){
    int d=atk*mult/100;
    if(PIC(2))d=d*115/100;
    if(!pierce)d-=def;
    if(d<1)d=1;
    return d*(92+R(17))/100;
}
static void hurtFoe(int fi,int dmg,int brk){
    Foe*f=&B.f[fi];char b[16];
    if(!f->alive)return;
    if(f->stun>0)dmg=dmg*15/10;
    f->hp-=dmg;f->flash=7;
    snprintf(b,sizeof b,"%d",dmg);
    fnum(f->sx+R(14)-7,f->sy-46,b,f->stun>0?K_GOLDH:K_PAPER,0);
    burst(f->sx,f->sy-24,K_CRIMH,10,5,26,1);
    addBreak(f,brk);
    B.grad+=3;if(B.grad>100)B.grad=100;
    if(f->hp<=0){
        f->hp=0;f->alive=0;f->deadT=0;sfx(S_DEAD);
        burst(f->sx,f->sy-24,K_CANV,26,7,44,1);
    }
}
static void hurtHero(int hi,int dmg){
    Hero*h=&run.h[hi];char b[16];
    if(!h->alive)return;
    if(h->shield>0)dmg=dmg/2;
    h->hp-=dmg;
    snprintf(b,sizeof b,"%d",dmg);
    fnum(370+hi*8,120+hi*30,b,K_CRIMH,0);
    burst(372,124+hi*30,K_CRIM,12,5,26,1);
    shake(3,10);flash(K_CRIM,5);
    if(h->hp<=0){h->hp=0;h->alive=0;sfx(S_DEAD);}
}
static void healHero(int hi,int v){
    Hero*h=&run.h[hi];char b[16];
    if(!h->alive)return;
    h->hp+=v;if(h->hp>h->mhp)h->hp=h->mhp;
    snprintf(b,sizeof b,"+%d",v);
    fnum(370+hi*8,118+hi*30,b,K_GREEN,0);
    burst(372,124+hi*30,K_GREEN,10,4,30,-1);
}
static void endCheck(void){
    int xp=0,ch=0,ups=0,i;
    if(B.ended)return;
    if(heroAlive()==0){
        B.ended=1;B.ph=B_LOSE;B.wait=80;
        snprintf(B.msg,sizeof B.msg,"ГОММАЖ... ЭКСПЕДИЦИЯ СТЕРТА.");return;
    }
    if(foeAlive()==0){
        B.ended=1;B.ph=B_WIN;B.wait=16;B.winShown=0;
        for(i=0;i<B.nf;i++){xp+=FD[B.f[i].id].hp/4;ch+=FD[B.f[i].id].hp/6;}
        if(B.f[0].boss){xp+=300;ch+=160;}
        if(dlgReplay){xp=xp*6/10;ch=ch*6/10;}
        B.winXp=xp;B.winChroma=ch;run.chroma+=ch;
        for(i=0;i<3;i++){
            Hero*h=&run.h[i];h->xp+=xp;
            while(h->lvl<20&&h->xp>=xpNeed(h->lvl)){
                h->xp-=xpNeed(h->lvl);h->lvl++;ups++;
            }
            heroStats(i,1);
            if(!h->alive&&h->hp<=0){h->hp=h->mhp/4;h->alive=1;}
            else if(h->alive){h->hp+=h->mhp/8;if(h->hp>h->mhp)h->hp=h->mhp;}
        }
        B.winUps=ups;
        if(ups){recalcAll(1);sfx(S_LVL);}else sfx(S_WIN);
    }
}
static void beginEnemyTurn(int fi){
    Foe*f=&B.f[fi];const FDef*d=&FD[f->id];
    int hits,und=0;
    int base[3]={92,74,58};
    int band[3]={150,100,68};
    int dur,bw;
    if(f->boss){
        int p=B.round%4;
        hits=p==1?4:p==3?heroAlive():2;und=(p==1);
        snprintf(B.msg,sizeof B.msg,"%s",p==1?"ГОММАЖ - НЕУКЛОНИМО! ПАРИРУЙ!":
            p==3?"СТИРАНИЕ - ПО ВСЕЙ ЭКСПЕДИЦИИ!":"МАЗОК КИСТИ");
    }else{
        hits=f->id==E_GES?3:f->id==E_SIR?3:f->id==E_CHR?2:(R(2)?2:1);
        und=(f->id==E_CHR&&R(3)==0);
        snprintf(B.msg,sizeof B.msg,"%s ГОТОВИТ АТАКУ (%d)",d->n,hits);
    }
    if(hits<1)hits=1;
    B.qHits=hits;B.qIdx=0;B.qUnd=und;B.qAllParried=1;B.actor=10+fi;
    dur=base[meta.diff]+meta.up[3]*8;
    bw=band[meta.diff]+meta.up[3]*10;
    B.qSpd=1000/dur;B.qP0=760-bw/2;B.qP1=760+bw/2;
    B.qF0=760-bw/5;B.qF1=760+bw/5;
    B.ph=B_ETEL;B.wait=46;
}
static void qteStart(void){
    int alive[3],n=0,i;
    B.qPos=0;B.qRes=-1;
    for(i=0;i<3;i++)if(run.h[i].alive)alive[n++]=i;
    if(!n){B.ph=B_ERES;B.wait=1;return;}
    if(B.qHits>1&&B.f[B.actor-10].boss&&B.round%4==3)B.qTarget=alive[B.qIdx%n];
    else B.qTarget=alive[R(n)];
    B.ph=B_QTE;
}
static void qteResolve(int res){
    Foe*f=&B.f[B.actor-10];Hero*h=&run.h[B.qTarget];
    int d;
    B.qRes=res;B.ph=B_ERES;B.wait=26;
    if(res==2){
        sfx(S_PERFECT);flash(K_GOLDH,7);shake(4,12);bigMsg("ИДЕАЛЬНО!",K_GOLDH);
        burst(372,124+B.qTarget*30,K_GOLDH,26,8,36,0);
        hurtFoe(B.actor-10,(int)(h->atk*(PIC(6)?16:10)/10*14/10),20);
        h->ap+=2;if(h->ap>h->apmax)h->ap=h->apmax;
        B.grad+=14;if(B.grad>100)B.grad=100;
        if(PIC(3))healHero(B.qTarget,h->mhp*8/100);
    }else if(res==1){
        sfx(S_PARRY);flash(K_CANV,5);shake(2,8);bigMsg("ПАРИРОВАНО",K_CANV);
        burst(372,124+B.qTarget*30,K_CANV,18,6,30,0);
        hurtFoe(B.actor-10,(int)(h->atk*(PIC(6)?16:10)/10),14);
        h->ap++;if(h->ap>h->apmax)h->ap=h->apmax;
        B.grad+=9;if(B.grad>100)B.grad=100;
        if(PIC(3))healHero(B.qTarget,h->mhp*8/100);
    }else if(res==3){
        sfx(S_DODGE);bigMsg("УКЛОНЕНИЕ",K_CHROM);
        burst(372,124+B.qTarget*30,K_CHROM,12,5,24,0);
        B.qAllParried=0;B.grad+=3;if(B.grad>100)B.grad=100;
    }else{
        sfx(S_HIT);
        d=dmgCalc(f->atk,100,h->def,0);
        if(f->boss&&B.round%4==1)d=d*13/10;
        hurtHero(B.qTarget,d);B.qAllParried=0;bigMsg("ПОПАДАНИЕ",K_CRIMH);
    }
}
static void advanceTurn(void);
static void afterEnemy(void){
    int c;
    B.qIdx++;
    if(B.qIdx<B.qHits&&heroAlive()>0&&B.f[B.actor-10].alive){qteStart();return;}
    if(B.qAllParried&&B.qHits>=2&&B.f[B.actor-10].alive){
        c=run.h[0].atk+run.h[1].atk+run.h[2].atk;
        bigMsg("КОНТРАТАКА!",K_GOLDH);sfx(S_PERFECT);flash(K_GOLDH,6);
        hurtFoe(B.actor-10,c,30);
        B.grad+=15;if(B.grad>100)B.grad=100;
        B.ph=B_MSG;B.wait=34;
        snprintf(B.msg,sizeof B.msg,"ВСЕ УДАРЫ ОТБИТЫ - ОБЩИЙ КОНТРУДАР!");return;
    }
    endCheck();
    if(!B.ended){B.ph=B_MSG;B.wait=8;}
}
static void advanceTurn(void){
    int guard=0;
    if(B.ended)return;
    while(guard++<40){
        int id,fi;
        if(B.oi>=B.on){
            int i;
            B.round++;
            for(i=0;i<3;i++){
                Hero*h=&run.h[i];
                if(h->alive&&h->burn>0){h->burn--;hurtHero(i,6+h->mhp/25);}
                if(h->shield>0)h->shield--;
                if(h->stance>0)h->stance--;
            }
            for(i=0;i<B.nf;i++){
                Foe*f=&B.f[i];
                if(f->alive&&f->burn>0){f->burn--;hurtFoe(i,10,0);}
                if(f->slow>0)f->slow--;
                if(f->stun>0)f->stun--;
            }
            endCheck();if(B.ended)return;
            buildOrder();B.shots=1+(PIC(1)?1:0);
        }
        id=B.ord[B.oi++];
        if(id<3){
            if(!run.h[id].alive)continue;
            B.actor=id;B.cur=0;B.ph=B_CMD;
            snprintf(B.msg,sizeof B.msg,"ХОД: %s",HN[id]);return;
        }
        fi=id-10;
        if(fi>=B.nf||!B.f[fi].alive)continue;
        if(B.f[fi].stun>0){
            B.actor=id;B.ph=B_MSG;B.wait=30;
            snprintf(B.msg,sizeof B.msg,"%s ОГЛУШЕН И ТЕРЯЕТ ХОД",FD[B.f[fi].id].n);return;
        }
        B.f[fi].wx=R(18)-9;B.f[fi].wy=-R(20)-8;
        beginEnemyTurn(fi);return;
    }
    B.ph=B_MSG;B.wait=10;
}
static void playerAct(int kind,int skill,int item,int target){
    Hero*h=&run.h[B.actor];
    B.aKind=kind;B.aSkill=skill;B.aItem=item;B.tgt=target;
    B.ph=B_ACT;B.wait=10;
    if(kind==0){B.aMult=100;snprintf(B.msg,sizeof B.msg,"%s АТАКУЕТ",HN[B.actor]);}
    else if(kind==1){
        const Skill*s=&SK[B.actor][skill];
        h->ap-=s->ap;B.aMult=s->mult;
        snprintf(B.msg,sizeof B.msg,"%s: %s",HN[B.actor],s->n);
    }
    else if(kind==2)snprintf(B.msg,sizeof B.msg,"%s ИСПОЛЬЗУЕТ ПРЕДМЕТ",HN[B.actor]);
    else if(kind==3){
        h->shield=2;h->ap++;if(h->ap>h->apmax)h->ap=h->apmax;
        snprintf(B.msg,sizeof B.msg,"%s В ЗАЩИТЕ (+1 AP)",HN[B.actor]);
    }else{
        B.grad=0;B.aMult=300;
        snprintf(B.msg,sizeof B.msg,"GRADIENT: %s",GRADN[B.actor]);
        bigMsg(GRADN[B.actor],K_GOLDH);sfx(S_GRAD);flash(K_GOLDH,10);shake(5,20);
    }
}
static void actStep(void){
    Hero*h=&run.h[B.actor];
    int atk=h->atk*(h->stance>0?15:10)/10;
    int t;
    if(B.aKind==3){B.ph=B_MSG;B.wait=16;endCheck();return;}
    if(B.aKind==2){
        if(B.aItem==0){run.tonic--;healHero(B.actor,60);sfx(S_HEAL);}
        else if(B.aItem==1){
            run.charge--;h->ap+=3;if(h->ap>h->apmax)h->ap=h->apmax;
            sfx(S_AP);fnum(372,120+B.actor*30,"+3 AP",K_CHROM,0);
        }else{
            int i;
            run.grenade--;sfx(S_HIT);
            for(i=0;i<B.nf;i++)if(B.f[i].alive)hurtFoe(i,42,14);
        }
        B.ph=B_MSG;B.wait=22;endCheck();return;
    }
    if(B.aKind==1){
        const Skill*s=&SK[B.actor][B.aSkill];
        int i,k;
        if(s->kind==2){
            for(i=0;i<3;i++)if(run.h[i].alive)run.h[i].shield=2;
            sfx(S_HEAL);bigMsg("БАСТИОН",K_CHROM);B.ph=B_MSG;B.wait=24;return;
        }
        if(s->kind==5){
            for(i=0;i<3;i++)if(run.h[i].alive)healHero(i,run.h[i].mhp*32/100);
            h->burn=0;sfx(S_HEAL);bigMsg("ИСЦЕЛЕНИЕ",K_GREEN);B.ph=B_MSG;B.wait=26;return;
        }
        if(s->kind==8){
            h->stance=4;sfx(S_AP);bigMsg("СТОЙКА ВИРТУОЗА",K_CRIMH);
            B.ph=B_MSG;B.wait=24;return;
        }
        if(s->kind==4){
            for(i=0;i<B.nf;i++)if(B.f[i].alive){
                hurtFoe(i,dmgCalc(atk,s->mult,B.f[i].def,0),12);B.f[i].slow=3;
            }
            sfx(S_HIT);B.ph=B_MSG;B.wait=26;endCheck();return;
        }
        if(s->kind==3){
            t=B.tgt;
            if(t<B.nf&&B.f[t].alive){
                hurtFoe(t,dmgCalc(atk,s->mult,B.f[t].def/2,0),14);B.f[t].burn=3;
            }
            sfx(S_HIT);B.ph=B_MSG;B.wait=24;endCheck();return;
        }
        if(s->kind==6){
            t=B.tgt;
            if(t<B.nf&&B.f[t].alive)hurtFoe(t,dmgCalc(atk,s->mult,0,1),18);
            sfx(S_HIT);B.ph=B_MSG;B.wait=24;endCheck();return;
        }
        if(s->kind==1){
            for(k=0;k<s->hits;k++){
                int cand[4],n=0,j;
                for(j=0;j<B.nf;j++)if(B.f[j].alive)cand[n++]=j;
                if(!n)break;
                t=cand[R(n)];
                hurtFoe(t,dmgCalc(atk,s->mult,B.f[t].def,0),s->extra);
            }
            sfx(S_SHOT);B.ph=B_MSG;B.wait=26;endCheck();return;
        }
        if(s->kind==7){
            t=B.tgt;
            for(k=0;k<s->hits;k++){
                if(t<B.nf&&B.f[t].alive)hurtFoe(t,dmgCalc(atk,s->mult,B.f[t].def,0),8);
            }
            sfx(S_HIT);B.ph=B_MSG;B.wait=28;endCheck();return;
        }
        t=B.tgt;
        if(t<B.nf&&B.f[t].alive)hurtFoe(t,dmgCalc(atk,s->mult,B.f[t].def,0),s->extra);
        sfx(S_HIT);B.ph=B_MSG;B.wait=24;endCheck();return;
    }
    if(B.aKind==4){
        int i;
        for(i=0;i<B.nf;i++)if(B.f[i].alive)
            hurtFoe(i,dmgCalc(atk,B.aMult,B.f[i].def/2,0),40);
        for(i=0;i<3;i++)if(run.h[i].alive)healHero(i,run.h[i].mhp/5);
        B.ph=B_MSG;B.wait=40;endCheck();return;
    }
    t=B.tgt;
    if(t<B.nf&&B.f[t].alive){
        hurtFoe(t,dmgCalc(atk,100,B.f[t].def,0),8);
        h->ap+=2;if(h->ap>h->apmax)h->ap=h->apmax;sfx(S_AP);
    }
    sfx(S_HIT);B.ph=B_MSG;B.wait=22;endCheck();
}
static void battleTick(void){
    int i;
    if(B.bigT>0)B.bigT--;
    for(i=0;i<B.nf;i++){
        if(B.f[i].flash>0)B.f[i].flash--;
        if(!B.f[i].alive&&B.f[i].deadT<24)B.f[i].deadT++;
    }
    if(B.wait>0){B.wait--;return;}
    switch(B.ph){
    case B_INTRO:case B_MSG:advanceTurn();break;
    case B_ACT:actStep();break;
    case B_ETEL:qteStart();break;
    case B_QTE:B.qPos+=B.qSpd;if(B.qPos>=1000)qteResolve(0);break;
    case B_ERES:endCheck();if(!B.ended)afterEnemy();break;
    case B_WIN:if(B.winShown<3){B.winShown++;B.wait=14;sfx(S_UI);}break;
    default:break;
    }
}

/* ── сцены ─────────────────────────────────────────────────────────────── */
enum{SC_TITLE,SC_MAP,SC_DLG,SC_BATTLE,SC_CAMP,SC_EVENT,SC_OVER,SC_END,SC_HELP,SC_SHOP};
static int scene=SC_TITLE,menu=0,page=0,ovl=0,evtSel=0,campTab=0,helpRet=SC_TITLE;
static char toast[96];static int toastT=0;static u32 toastC=K_CANV;
static void say(const char*s,u32 c){snprintf(toast,sizeof toast,"%s",s);toastT=150;toastC=c;}
static void openHelp(int p){helpRet=scene;page=p;scene=SC_HELP;sfx(S_OK);}
static void dlgBegin(int s,int next,int loc){
    dlgS=s;dlgI=0;dlgC=0;dlgNext=next;dlgLoc=loc;
    scene=SC_DLG;playMusic((s==9||s==10)?M_BOSS:M_TALK);
}
static void newRun(void){
    int i;
    memset(&run,0,sizeof run);
    run.ver=RUNVER;run.active=1;run.cur=0;run.chroma=0;
    run.tonic=3;run.charge=2;run.grenade=2;
    for(i=0;i<3;i++){run.h[i].lvl=1;run.h[i].alive=1;heroStats(i,0);}
    rs=(u32)(0x1A2B3C4D^(tick*2654435761u));if(!rs)rs=7;
    dlgReplay=0;meta.runs++;saveMeta();fxReset();
    dlgBegin(0,DN_CLEAR,0);
}
static void locClear(int i){
    int nx;
    run.done|=(1u<<i);
    if(i==9){
        run.active=0;meta.wins++;lastChroma=run.chroma+200;
        meta.chroma+=lastChroma;meta.best=NLOC;delRun();saveMeta();
        scene=SC_END;menu=0;playMusic(M_WIN);sfx(S_WIN);return;
    }
    nx=i+1;while(nx<NLOC&&!locOpen(nx))nx++;
    run.cur=nx<NLOC?nx:i;
    saveRun();scene=SC_MAP;playMusic(M_MAP);fxReset();
}
static void runLost(void){
    lastChroma=run.chroma+locCount()*12;
    meta.chroma+=lastChroma;
    if(locCount()>meta.best)meta.best=locCount();
    run.active=0;delRun();saveMeta();
    scene=SC_OVER;menu=0;playMusic(M_LOSE);
}
static void dlgFinish(void){
    int n=dlgNext,loc=dlgLoc;
    int i;
    switch(n){
    case DN_BATTLE:
        if(LOC[loc].type==LT_ELITE)startBattle(2,1,-1);
        else startBattle(loc>=5?1:0,loc<2?2:3,-1);
        scene=SC_BATTLE;break;
    case DN_BOSS:startBattle(0,1,E_PAI);scene=SC_BATTLE;break;
    case DN_CAMP:
        scene=SC_CAMP;menu=0;campTab=0;playMusic(M_CAMP);
        for(i=0;i<3;i++){
            if(!run.h[i].alive){run.h[i].alive=1;run.h[i].hp=run.h[i].mhp/2;}
            healHero(i,run.h[i].mhp/2);
        }
        say("ЛАГЕРЬ: ОТРЯД ВОССТАНОВЛЕН",K_GREEN);break;
    case DN_EVENT:scene=SC_EVENT;evtSel=0;playMusic(M_TALK);break;
    case DN_CLEAR:locClear(loc);break;
    case DN_END:locClear(9);break;
    default:scene=SC_MAP;playMusic(M_MAP);break;
    }
}
static void enterLoc(int i){
    int t;
    if(!locOpen(i)){sfx(S_DENY);say("ЗАКРЫТО: ПРОЙДИ ПРЕДЫДУЩУЮ ТОЧКУ",K_CRIMH);return;}
    run.cur=i;
    t=LOC[i].type;
    dlgReplay=(locDone(i)&&(t==LT_FIGHT||t==LT_ELITE));
    if(dlgReplay){
        if(t==LT_ELITE)startBattle(2,1,-1);else startBattle(i>=5?1:0,3,-1);
        scene=SC_BATTLE;return;
    }
    if(t==LT_CAMP){run.camps++;dlgBegin(12+(run.camps-1)%3,DN_CAMP,i);return;}
    if(LOC[i].pre>=0){
        int nx=t==LT_BOSS?DN_BOSS:t==LT_EVENT?DN_EVENT:
               (t==LT_FIGHT||t==LT_ELITE)?DN_BATTLE:DN_CLEAR;
        dlgBegin(LOC[i].pre,nx,i);return;
    }
    if(t==LT_FIGHT||t==LT_ELITE){startBattle(i>=5?1:0,3,-1);scene=SC_BATTLE;}
    else locClear(i);
}
static void mapMove(int dx,int dy){
    int best=-1,bs=1<<30;
    int i;
    for(i=0;i<NLOC;i++){
        int ax,ay,s;
        if(i==run.cur)continue;
        ax=LOC[i].x-LOC[run.cur].x;ay=LOC[i].y-LOC[run.cur].y;
        if(dx&&ax*dx<=0)continue;
        if(dy&&ay*dy<=0)continue;
        if(dx&&abs(ay)>abs(ax)*2+30)continue;
        if(dy&&abs(ax)>abs(ay)*2+30)continue;
        s=ax*ax+ay*ay;
        if(s<bs){bs=s;best=i;}
    }
    if(best>=0){run.cur=best;sfx(S_UI);}
}

/* ── отрисовка ─────────────────────────────────────────────────────────── */
static void eqBars(int x,int y,int w){
    const u32 cc[4]={K_CHROM,K_VIOLL,K_GOLD,K_CRIMH};
    int i;
    for(i=0;i<4;i++){
        int lv=musicLvl[i];int bh;
        if(!musOn||!audOn)lv=0;
        bh=2+lv*10/15;
        rect(x+i*(w/4),y+12-bh,w/4-2,bh,cc[i]);
        rect(x+i*(w/4),y+13,w/4-2,1,RGB(46,38,58));
    }
}
static void nowPlaying(int y){
    char b[80];snprintf(b,sizeof b,"♪ %s",SONGS[curSong].name);
    txtc(b,240,y,(musOn&&audOn)?K_GOLD:K_DIM);
}
static void worldBG(void){
    int y,i;
    for(y=0;y<SH;y++){
        int t=y*255/SH;
        rect(0,y,SW,1,RGB(14+22*t/255,12+18*t/255,26+34*t/255));
    }
    for(i=0;i<5;i++){
        int cx=60+i*95,cy=34+((i*37)%40);
        int k;
        for(k=0;k<3;k++)ring(cx,cy,16+k*7+(tick/10+i)%6,RGB(38+i*5,30+i*4,54+i*6));
    }
    disc(70,168,52,RGB(24,30,34));disc(150,120,58,RGB(22,28,36));
    disc(240,140,62,RGB(26,24,34));disc(330,110,54,RGB(30,22,32));
    disc(410,150,50,RGB(24,22,32));
    rect(0,176,SW,SH-176,RGB(12,11,20));rect(0,176,SW,1,K_TEAL);
    rect(424,20,30,150,RGB(22,18,30));frameR(424,20,30,150,RGB(52,42,66));
    txtS("33",428,60,2,K_CRIM,0);
    txt("ЛЮМЬЕР",22,182,RGB(70,62,84));txt("ВОДЫ",100,60,RGB(70,62,84));
    txt("СВЕТИЛИЩЕ",150,44,RGB(70,62,84));txt("ЛЕСА",268,40,RGB(70,62,84));
    txt("БЕРЕГ",330,86,RGB(70,62,84));
}
static void drawTitle(void){
    int y,k,x;
    int hs,n,idx,i;
    const char*it[5];int k2=0;
    char b[80];
    for(y=0;y<SH;y++)rect(0,y,SW,1,RGB(6+y/40,8+y/30,20+y/16));
    for(k=0;k<3;k++)for(x=0;x<SW;x+=4){
        int yy=150+k*14+(int)(20.0f*sinf(x*0.013f+tick*0.02f+k*1.5f));
        rect(x,yy,4,5,k==0?RGB(20,60,80):k==1?RGB(50,30,90):RGB(80,20,60));
    }
    rect(0,196,SW,SH-196,RGB(12,10,18));rect(0,196,SW,1,K_GOLD);
    txtSc("CLAIR OBSCUR",240,26,3,K_CANV,K_CRIM);
    txtSc("EXPEDITION 33",240,58,2,K_GOLDH,K_VOID);
    txtc("ПИКСЕЛЬНЫЙ ДЕМЕЙК ДЛЯ PSP - 8-BIT SOUNDTRACK",240,84,K_DIM);
    txtc("КАЖДЫЙ ГОД ОНА ПИШЕТ ЧИСЛО. КАЖДЫЙ ГОД ОНИ ИСЧЕЗАЮТ.",240,100,K_VIOLL);
    hs=hasSave();n=hs?5:4;
    if(hs)it[k2++]="ПРОДОЛЖИТЬ ЭКСПЕДИЦИЮ";
    it[k2++]="НОВАЯ ЭКСПЕДИЦИЯ";it[k2++]="ХРОМА (УЛУЧШЕНИЯ)";
    it[k2++]="КАК ИГРАТЬ";it[k2++]="СЛОЖНОСТЬ";
    win(20,124,246,n*17+20);
    for(i=0;i<n;i++){
        int yy=136+i*17;
        txt(it[i],42,yy,menu==i?K_GOLDH:K_CANV);
        if(menu==i)cursorAt(28,yy+1,K_GOLDH);
    }
    snprintf(b,sizeof b,"< %s >",DIFN[meta.diff]);
    txtr(b,258,136+(n-1)*17,meta.diff==0?K_GREEN:meta.diff==1?K_CHROM:K_CRIMH);
    win(276,124,184,86);txt("ХРОМА",288,134,K_DIM);
    snprintf(b,sizeof b,"◆ %d",meta.chroma);txt(b,288,148,K_GOLDH);
    snprintf(b,sizeof b,"ПРОГРЕСС: %d/10",meta.best);txt(b,288,164,K_CANV);
    snprintf(b,sizeof b,"ЭКСПЕДИЦИЙ: %d  ПОБЕД: %d",meta.runs,meta.wins);txt(b,288,178,K_DIM);
    eqBars(288,188,60);
    txt("8-BIT APU",356,192,K_DIM);
    nowPlaying(226);
    txtc("X ВЫБОР   SELECT СПРАВКА   NOTE ЗВУК",240,246,K_DIM);
    txtc("ПАРИРУЙ X В ЗОЛОТОЙ ЗОНЕ  -  УКЛОНЯЙСЯ O",240,258,K_GOLD);
}
static void drawMap(void){
    int i,s,ch,n;
    char b[96],lines[4][96];
    const Loc*L;
    const char*st;
    u32 sc;
    worldBG();
    for(i=0;i<NLOC;i++){
        int r=LOC[i].req;
        if(r<0)continue;
        {
            int x1=LOC[r].x,y1=LOC[r].y,x2=LOC[i].x,y2=LOC[i].y;
            for(s=0;s<=14;s++){
                int xx,yy;
                if(s%2)continue;
                xx=x1+(x2-x1)*s/14;yy=y1+(y2-y1)*s/14;
                rect(xx,yy,2,2,locOpen(i)?K_GOLD:RGB(48,40,60));
            }
        }
    }
    for(i=0;i<NLOC;i++){
        int open=locOpen(i),done=locDone(i),cur=i==run.cur;
        u32 c=done?K_GOLD:open?LTC[LOC[i].type]:RGB(58,50,70);
        int t=LOC[i].type;
        disc(LOC[i].x,LOC[i].y,cur?9:7,c);
        disc(LOC[i].x,LOC[i].y,cur?7:5,RGB(16,13,24));
        if(!open)txt("?",LOC[i].x-2,LOC[i].y-3,K_DIM);
        else if(t==LT_CAMP)drawArt(&A_TENT,LOC[i].x-6,LOC[i].y-4,1,0,0);
        else if(t==LT_BOSS)txt("!",LOC[i].x-2,LOC[i].y-3,K_CRIMH);
        else if(t==LT_EVENT)txt("?",LOC[i].x-2,LOC[i].y-3,K_VIOLL);
        else if(t==LT_STORY)txt("I",LOC[i].x-2,LOC[i].y-3,K_CANV);
        else rect(LOC[i].x-2,LOC[i].y-2,4,4,c);
        if(cur){
            ring(LOC[i].x,LOC[i].y,12+(tick/6)%4,K_GOLDH);
            drawArt(HA[0],LOC[i].x-6,LOC[i].y-24-(tick/12)%2,1,0,0);
        }
    }
    ch=chapter();
    win(6,4,300,26);txt(CHAPTER[ch],16,10,K_GOLDH);txt(OBJECTIVE[ch],16,20,K_DIM);
    win(312,4,162,26);
    snprintf(b,sizeof b,"◆ %d",run.chroma);txt(b,322,10,K_GOLDH);
    snprintf(b,sizeof b,"ЛЮМИНА %d/%d",luminaUsed(),luminaMax());txt(b,322,20,K_DIM);
    L=&LOC[run.cur];
    win(6,182,300,84);
    txt(L->n,16,190,locOpen(run.cur)?K_GOLDH:K_DIM);
    snprintf(b,sizeof b,"%s - %s",L->reg,LTN[L->type]);txt(b,16,204,LTC[L->type]);
    n=wrapLines(L->desc,276,lines);
    for(i=0;i<n&&i<2;i++)txt(lines[i],16,218+i*12,K_CANV);
    st=!locOpen(run.cur)?"ЗАКРЫТО":locDone(run.cur)?
        ((L->type==LT_FIGHT||L->type==LT_ELITE)?"ЗАЧИЩЕНО - МОЖНО ПОВТОРИТЬ":"ПРОЙДЕНО"):"ДОСТУПНО";
    sc=!locOpen(run.cur)?K_CRIMH:locDone(run.cur)?K_GOLD:K_GREEN;
    txt(st,16,246,sc);
    eqBars(250,240,44);
    win(312,182,162,84);
    for(i=0;i<3;i++){
        Hero*h=&run.h[i];int yy=190+i*24;
        txt(HN[i],322,yy,h->alive?HC[i]:K_DIM);
        bar(322,yy+9,90,5,h->hp,h->mhp,h->alive?(h->hp*3<h->mhp?K_CRIMH:K_GREEN):K_SHADE);
        snprintf(b,sizeof b,"%d/%d LV%d",h->hp,h->mhp,h->lvl);txt(b,322,yy+16,K_DIM);
    }
    txtc("КРЕСТОВИНА ВЫБОР   X ВОЙТИ   START МЕНЮ   SELECT СПРАВКА",240,172,K_DIM);
    if(toastT>0){
        int w=textW(toast)+20;win(240-w/2,150,w,18);txtc(toast,240,155,toastC);
    }
}
static void drawDlg(void){
    const Script*S;const Line*ln;
    const Art*a;
    int tx,ty,total,n,i;
    char shown[220],lines[4][96];
    char b[24];
    worldBG();blendRect(0,0,SW,SH,K_VOID,110);
    if(dlgS==0)txtSc("33",240,30,6,RGB(70,26,36),0);
    S=&SCRIPTS[dlgS];ln=&S->l[dlgI];
    win(10,166,460,98);
    txt(S->title,20,172,K_DIM);
    snprintf(b,sizeof b,"%d/%d",dlgI+1,S->n);txtr(b,460,172,K_DIM);
    a=SPKA[ln->who];
    if(a){
        int sc=46/a->h;if(sc<1)sc=1;
        rect(18,182,a->w*sc+6,a->h*sc+6,RGB(22,18,32));
        frameR(18,182,a->w*sc+6,a->h*sc+6,K_GOLD);
        drawArt(a,21,185,sc,0,0);
    }
    tx=a?76:24;ty=190;
    if(ln->who!=SP_NARR)txt(SPKN[ln->who],tx,ty-10,SPKC[ln->who]);
    total=cpCount(ln->t);
    if(dlgC<total){
        dlgC+=2;if(dlgC>total)dlgC=total;
        if((tick%4)==0)sfx(S_TYPE);
    }
    subCP(shown,sizeof shown,ln->t,dlgC);
    n=wrapLines(shown,a?380:424,lines);
    for(i=0;i<n;i++)txt(lines[i],tx,ty+6+i*13,ln->who==SP_NARR?K_CANV:K_PAPER);
    if(dlgC>=total&&(tick/14)%2)txt("▼",452,248,K_GOLDH);
    txtc("X ДАЛЕЕ   O ПРОПУСТИТЬ ДИАЛОГ",240,252,K_DIM);
}
static void drawBattle(void){
    int boss=B.nf&&B.f[0].boss;
    int i,k,a;
    char b[80];
    worldBG();
    if(boss){
        for(i=0;i<7;i++)blendRect(20+i*70,0,26,190,K_CRIM,26);
    }
    rect(0,188,SW,SH-188,RGB(14,11,20));
    rect(0,188,SW,1,boss?K_CRIM:K_GOLD);
    for(i=0;i<40;i++)rect((i*97)%SW,192+(i*53)%72,3,1,RGB(26,20,34));
    for(i=0;i<B.nf;i++){
        Foe*f=&B.f[i];const FDef*d=&FD[f->id];
        if(!f->alive&&f->deadT>=24)continue;
        {
            int sc=d->sc,x=f->sx-d->a->w*sc/2,y=f->sy-d->a->h*sc;
            int sx;
            if(!f->alive)y-=f->deadT;
            rect(f->sx-d->a->w*sc/3,f->sy,d->a->w*sc*2/3,3,RGB(6,5,10));
            drawArt(d->a,x,y,sc,0,f->flash>0?2:(!f->alive?1:0));
            if(f->alive){
                bar(f->sx-22,f->sy+5,44,4,f->hp,f->mhp,f->boss?K_CRIMH:K_CRIM);
                bar(f->sx-22,f->sy+11,44,3,f->brk,f->brkmax,K_GOLD);
                sx=f->sx-20;
                if(f->stun>0){txt("!",sx,f->sy+16,K_GOLDH);sx+=7;}
                if(f->burn>0){txt("F",sx,f->sy+16,K_EMBER);sx+=7;}
                if(f->slow>0)txt("S",sx,f->sy+16,K_CHROM);
                if(B.ph==B_AIM&&B.tgt==i){
                    disc(f->sx+f->wx,f->sy+f->wy,4+(tick/8)%2,K_GOLDH);
                    disc(f->sx+f->wx,f->sy+f->wy,2,K_CRIM);
                }
                if((B.ph==B_TARGET||B.ph==B_CMD)&&B.tgt==i){
                    int ay=y-12-(tick/10)%2;
                    rect(f->sx-5,ay,10,2,K_GOLDH);rect(f->sx-3,ay+2,6,2,K_GOLDH);
                    rect(f->sx-1,ay+4,2,2,K_GOLDH);
                }
            }
        }
    }
    for(i=0;i<3;i++){
        Hero*h=&run.h[i];int x=352,y=98+i*32;
        int act,sx;
        if(!h->alive){drawArt(HA[i],x,y+8,2,1,1);continue;}
        act=(B.actor==i&&(B.ph==B_CMD||B.ph==B_SKILL||B.ph==B_ITEM||B.ph==B_TARGET||B.ph==B_AIM));
        if(act)rect(x-4,y+2,2,32,K_GOLDH);
        drawArt(HA[i],x+(act?2:0),y,2,1,0);
        txt(HN[i],x+30,y,HC[i]);
        bar(x+30,y+9,74,5,h->hp,h->mhp,h->hp*3<h->mhp?K_CRIMH:K_GREEN);
        snprintf(b,sizeof b,"%d/%d",h->hp,h->mhp);txtr(b,x+104,y+16,K_DIM);
        for(a=0;a<h->apmax;a++)rect(x+30+a*8,y+18,6,4,a<h->ap?K_CHROM:RGB(34,28,44));
        sx=x+82;
        if(h->shield>0){txt("D",sx,y+18,K_CHROM);sx+=7;}
        if(h->stance>0){txt("V",sx,y+18,K_CRIMH);sx+=7;}
        if(h->burn>0)txt("F",sx,y+18,K_EMBER);
    }
    win(4,4,300,22);txt("ОЧЕРЕДЬ",12,11,K_DIM);
    for(k=0;k<8&&B.oi+k<B.on;k++){
        int id=B.ord[B.oi+k],x=62+k*29,cur=k==0;
        u32 bc=id<3?HC[id]:(B.f[id-10].boss?K_CRIMH:K_CRIM);
        rect(x,7,cur?22:18,cur?18:15,RGB(24,18,34));
        frameR(x,7,cur?22:18,cur?18:15,bc);
        drawArt(id<3?HA[id]:FD[B.f[id-10].id].a,x+2,8,1,0,0);
        if(cur&&(tick/12)%2)rect(x,26,cur?22:18,1,K_GOLDH);
    }
    win(308,4,166,22);
    txt("GRADIENT",316,11,B.grad>=100?K_GOLDH:K_DIM);
    bar(372,12,74,7,B.grad,100,B.grad>=100?K_GOLDH:K_VIOL);
    eqBars(450,8,22);
    win(4,190,470,18);txt(B.msg,12,195,K_CANV);
    if(B.ph==B_QTE||B.ph==B_ETEL||B.ph==B_ERES){
        int bx=52,bw=376,by=222;
        const char*r;
        u32 c;
        win(44,210,392,54);
        txtc(B.qUnd?"НЕУКЛОНИМО - ТОЛЬКО ПАРИРОВАНИЕ":"X ПАРИРОВАТЬ      O УКЛОНЕНИЕ",
             240,214,B.qUnd?K_CRIMH:K_DIM);
        rect(bx,by,bw,14,RGB(26,20,36));frameR(bx,by,bw,14,K_SHADE);
        rect(bx+bw*B.qP0/1000,by,bw*(B.qP1-B.qP0)/1000,14,B.qUnd?K_CRIM:K_GOLD);
        rect(bx+bw*B.qF0/1000,by,bw*(B.qF1-B.qF0)/1000,14,K_PAPER);
        if(B.ph==B_QTE){
            int cxp=bx+bw*B.qPos/1000;
            rect(cxp-1,by-4,3,22,K_CHROM);rect(cxp-3,by-6,7,2,K_CHROM);
        }
        snprintf(b,sizeof b,"УДАР %d/%d   ЦЕЛЬ: %s",B.qIdx+1,B.qHits,HN[B.qTarget]);
        txtc(b,240,242,K_CANV);
        if(B.ph==B_ERES){
            r=B.qRes==2?"ИДЕАЛЬНО":B.qRes==1?"ПАРИРОВАНО":B.qRes==3?"УКЛОНЕНИЕ":"ПОПАДАНИЕ";
            c=B.qRes==2?K_GOLDH:B.qRes==1?K_CANV:B.qRes==3?K_CHROM:K_CRIMH;
            txtc(r,240,252,c);
        }
    }else if(B.ph==B_CMD){
        int full=B.grad>=100,n=full?6:5;
        const char*rows[6]={"АТАКА","УМЕНИЯ","ВЫСТРЕЛ","ПРЕДМЕТ","ЗАЩИТА","GRADIENT"};
        Hero*h=&run.h[B.actor];
        win(4,210,150,58);
        for(i=0;i<n;i++){
            int y=215+i*9;
            u32 c=B.cur==i?K_GOLDH:(i==2?(B.shots>0?K_CHROM:K_DIM):i==5?K_GOLD:K_CANV);
            if(i==2)snprintf(b,sizeof b,"ВЫСТРЕЛ x%d",B.shots);
            else snprintf(b,sizeof b,"%s",rows[i]);
            txt(b,22,y,c);if(B.cur==i)cursorAt(10,y+1,K_GOLDH);
        }
        win(158,210,316,58);
        txt(HN[B.actor],168,216,HC[B.actor]);
        snprintf(b,sizeof b,"LV%d  ATK %d  DEF %d  SPD %d",h->lvl,h->atk,h->def,h->spd);
        txt(b,168,228,K_DIM);
        txt("AP",168,240,K_DIM);
        for(a=0;a<h->apmax;a++)rect(190+a*10,240,8,7,a<h->ap?K_CHROM:RGB(34,28,44));
        snprintf(b,sizeof b,"XP %d/%d",h->xp,xpNeed(h->lvl));txtr(b,466,216,K_DIM);
        txt("BREAK РАСТЕТ ОТ УДАРОВ И ВЫСТРЕЛОВ",168,252,K_DIM);
        txt("ПОЛНЫЙ BREAK = ОГЛУШЕНИЕ ВРАГА",168,260,K_DIM);
    }else if(B.ph==B_SKILL){
        win(4,210,300,58);
        for(i=0;i<3;i++){
            const Skill*s=&SK[B.actor][i];int y=216+i*17;
            int ok=run.h[B.actor].ap>=s->ap;
            txt(s->n,24,y,ok?(B.sel==i?K_GOLDH:K_CANV):K_DIM);
            snprintf(b,sizeof b,"%d AP",s->ap);txtr(b,296,y,ok?K_CHROM:K_DIM);
            if(B.sel==i)cursorAt(12,y+1,K_GOLDH);
        }
        win(308,210,166,58);
        txt("O НАЗАД",318,218,K_DIM);txt("X ВЫБРАТЬ",318,230,K_DIM);
        txt("AP КОПИТСЯ ОТ АТАК",318,244,K_DIM);txt("И ПАРИРОВАНИЙ",318,254,K_DIM);
    }else if(B.ph==B_ITEM){
        const char*n[3]={"ТОНИК (+60 HP)","ХРОМА-ЗАРЯД (+3 AP)","ГРАНАТА (42 ВСЕМ)"};
        int cnt[3]={run.tonic,run.charge,run.grenade};
        win(4,210,300,58);
        for(i=0;i<3;i++){
            int y=216+i*17;
            snprintf(b,sizeof b,"%s x%d",n[i],cnt[i]);
            txt(b,24,y,cnt[i]>0?(B.sel==i?K_GOLDH:K_CANV):K_DIM);
            if(B.sel==i)cursorAt(12,y+1,K_GOLDH);
        }
        win(308,210,166,58);txt("O НАЗАД",318,222,K_DIM);
    }else if(B.ph==B_TARGET){
        win(4,210,470,58);
        txtc("ВЫБЕРИ ЦЕЛЬ:  < > СМЕНА   X ПОДТВЕРДИТЬ   O НАЗАД",240,222,K_CANV);
        if(B.tgt<B.nf){
            const FDef*d=&FD[B.f[B.tgt].id];
            txtc(d->n,240,238,K_CRIMH);
            snprintf(b,sizeof b,"HP %d/%d   BREAK %d/%d",
                B.f[B.tgt].hp,B.f[B.tgt].mhp,B.f[B.tgt].brk,B.f[B.tgt].brkmax);
            txtc(b,240,250,K_DIM);
        }
    }else if(B.ph==B_AIM){
        win(4,210,470,58);
        txtc("FREE AIM: КРЕСТОВИНА ПРИЦЕЛ   X ВЫСТРЕЛ   O ОТМЕНА",240,218,K_CHROM);
        txtc("ЗОЛОТАЯ ТОЧКА = ТРОЙНОЙ BREAK И +1 AP",240,232,K_GOLDH);
        snprintf(b,sizeof b,"ВЫСТРЕЛОВ: %d",B.shots);txtc(b,240,248,K_CANV);
        ring(B.aimX,B.aimY,9,K_CHROM);
        rect(B.aimX-13,B.aimY,9,1,K_CHROM);rect(B.aimX+5,B.aimY,9,1,K_CHROM);
        rect(B.aimX,B.aimY-13,1,9,K_CHROM);rect(B.aimX,B.aimY+5,1,9,K_CHROM);
        px(B.aimX,B.aimY,K_CRIMH);
    }else if(B.ph==B_WIN){
        win(110,60,260,124);
        txtSc("ПОБЕДА",240,70,2,K_GOLDH,K_CRIM);
        if(B.winShown>0){
            snprintf(b,sizeof b,"ОПЫТ +%d",B.winXp);txt(b,132,102,K_VIOLL);
        }
        if(B.winShown>1){
            snprintf(b,sizeof b,"ХРОМА +%d",B.winChroma);txt(b,132,118,K_GOLDH);
        }
        if(B.winShown>2){
            txt(B.winUps?"УРОВЕНЬ ПОВЫШЕН!":"ОТРЯД ПЕРЕВОДИТ ДУХ",132,134,K_CHROM);
            if((tick/16)%2)txtc("X ДАЛЕЕ",240,162,K_CANV);
        }
    }else if(B.ph==B_LOSE){
        blendRect(0,0,SW,SH,K_CRIM,70);txtSc("ГОММАЖ",240,110,3,K_CANV,K_CRIM);
    }
    if(B.bigT>0){
        blendRect(0,96,SW,26,K_VOID,120);
        txtSc(B.big,240,100,2,B.bigC,K_VOID);
    }
    fxDraw();
}
static void drawCamp(void){
    int i;
    char b[64],c2[16];
    worldBG();blendRect(0,0,SW,SH,K_VOID,90);
    for(i=0;i<6;i++)drawArt(&A_TENT,30+i*80,150,2,0,0);
    rect(0,178,SW,SH-178,RGB(16,13,22));
    {
        int fl=(tick/6)%3;
        disc(240,176,8+fl,K_EMBER);disc(240,176,5+fl,K_AMBER);disc(240,174,3,K_GOLDH);
        for(i=0;i<3;i++)drawArt(HA[i],150+i*70,140,2,0,0);
    }
    win(6,6,468,26);txtc("ЛАГЕРЬ ЭКСПЕДИЦИИ 33",240,14,K_GOLDH);
    if(campTab==0){
        win(6,38,232,120);txt("ОТРЯД",18,46,K_CANV);
        for(i=0;i<3;i++){
            Hero*h=&run.h[i];int y=62+i*30;
            txt(HN[i],18,y,HC[i]);bar(78,y+1,90,5,h->hp,h->mhp,K_GREEN);
            snprintf(b,sizeof b,"%d/%d  LV%d",h->hp,h->mhp,h->lvl);txt(b,78,y+9,K_DIM);
            snprintf(b,sizeof b,"ATK %d DEF %d SPD %d",h->atk,h->def,h->spd);
            txtr(b,230,y,K_DIM);
        }
        win(244,38,230,120);txt("ПРИПАСЫ",256,46,K_CANV);
        snprintf(b,sizeof b,"ТОНИК x%d  ЗАРЯД x%d",run.tonic,run.charge);txt(b,256,62,K_DIM);
        snprintf(b,sizeof b,"ГРАНАТА x%d",run.grenade);txt(b,256,76,K_DIM);
        snprintf(b,sizeof b,"ХРОМА ◆ %d",run.chroma);txt(b,256,94,K_GOLDH);
        txt("ТОНИК - 25 ХРОМЫ",256,112,menu==0?K_GOLDH:K_CANV);
        txt("ЗАРЯД - 30 ХРОМЫ",256,126,menu==1?K_GOLDH:K_CANV);
        txt("ГРАНАТА - 35 ХРОМЫ",256,140,menu==2?K_GOLDH:K_CANV);
        cursorAt(246,113+menu*14,K_GOLDH);
        win(6,164,468,50);
        txt("PICTOS / LUMINA",18,172,K_VIOLL);
        snprintf(b,sizeof b,"ОЧКИ: %d/%d",luminaUsed(),luminaMax());txtr(b,462,172,K_GOLDH);
        txt("< > ВКЛАДКА PICTOS",18,188,K_DIM);
        txt("X КУПИТЬ   O ПОКИНУТЬ ЛАГЕРЬ",18,200,K_DIM);
    }else{
        win(6,38,468,176);
        txt("PICTOS - ПАССИВНЫЕ ПЕЧАТИ",18,46,K_VIOLL);
        snprintf(b,sizeof b,"ЛЮМИНА %d/%d",luminaUsed(),luminaMax());
        txtr(b,462,46,K_GOLDH);
        for(i=0;i<8;i++){
            int y=64+i*18,on=PIC(i);
            rect(16,y-2,452,16,menu==i?RGB(34,26,50):RGB(20,16,30));
            txt(on?"[X]":"[ ]",22,y,on?K_GOLDH:K_DIM);
            txt(PNM[i],52,y,on?K_GOLDH:K_CANV);
            txt(PDS[i],190,y,K_DIM);
            snprintf(c2,sizeof c2,"%d ОЧК",PCS[i]);txtr(c2,462,y,K_VIOLL);
            if(menu==i)cursorAt(8,y+1,K_GOLDH);
        }
        txtc("X ВКЛ/ВЫКЛ   < > ВКЛАДКА   O ПОКИНУТЬ ЛАГЕРЬ",240,222,K_DIM);
    }
    if(toastT>0){int w=textW(toast)+20;win(240-w/2,236,w,18);txtc(toast,240,241,toastC);}
}
static void drawEvent(void){
    int i;
    const char*o[3]={"ОТДАТЬ 40 ХРОМЫ - ПОЛНОЕ ИСЦЕЛЕНИЕ",
                     "ОТКАЗАТЬСЯ - БОЙ, НО +60 ХРОМЫ",
                     "ПОПРОСИТЬ ПЕЧАТЬ - СЛУЧАЙНЫЙ PICTOS"};
    worldBG();blendRect(0,0,SW,SH,K_VOID,90);
    drawArt(&A_GES,210,84,4,0,0);
    win(20,16,440,44);
    txtc("ЖЕСТРАЛЬ-СТРАЖ ПРЕГРАЖДАЕТ ПУТЬ",240,24,K_GOLDH);
    txtc("ВЫ ИДЕТЕ К ТОЙ, ЧТО ПИШЕТ. ЧТО ВЫ ОТДАДИТЕ?",240,42,K_CANV);
    win(50,168,380,82);
    for(i=0;i<3;i++){
        int y=180+i*20;
        txt(o[i],74,y,evtSel==i?K_GOLDH:K_CANV);
        if(evtSel==i)cursorAt(60,y+1,K_GOLDH);
    }
    txtc("X ВЫБРАТЬ",240,256,K_DIM);
}
static void drawShop(void){
    int i,p;
    char b[64];
    worldBG();blendRect(0,0,SW,SH,K_VOID,120);
    win(8,8,464,30);txtc("ХРОМА - ПОСТОЯННЫЕ УЛУЧШЕНИЯ",240,18,K_VIOLL);
    win(8,44,464,164);
    for(i=0;i<5;i++){
        int y=56+i*30,r=meta.up[i];
        if(menu==i)rect(14,y-4,452,26,RGB(34,26,50));
        txt(UN[i],28,y,menu==i?K_GOLDH:K_CANV);
        txt(UD[i],28,y+12,K_DIM);
        for(p=0;p<5;p++)rect(280+p*16,y+3,11,11,p<r?K_GOLD:RGB(40,32,52));
        if(r>=5)txtr("MAX",452,y,K_GREEN);
        else{
            snprintf(b,sizeof b,"%d ◆",UC[r]);
            txtr(b,452,y,meta.chroma>=UC[r]?K_GOLDH:K_DIM);
        }
        if(menu==i)cursorAt(16,y+2,K_GOLDH);
    }
    win(8,214,464,26);
    snprintf(b,sizeof b,"◆ ХРОМА: %d",meta.chroma);txtc(b,240,222,K_GOLDH);
    txtc("X УЛУЧШИТЬ   O НАЗАД",240,250,K_DIM);
}
static void drawHelp(void){
    int i,y;
    const char*l[9],*r[9],*t[9];
    rect(0,0,SW,SH,RGB(10,8,16));win(10,8,460,256);
    txtc(page==0?"УПРАВЛЕНИЕ":page==1?"РЕАКТИВНЫЙ БОЙ":"8-БИТНЫЙ САУНДТРЕК",240,18,K_GOLDH);
    if(page==0){
        l[0]="КРЕСТОВИНА";l[1]="X (КРЕСТ)";l[2]="O (КРУГ)";l[3]="ТРЕУГОЛЬНИК";l[4]="КВАДРАТ";
        l[5]="START";l[6]="SELECT";l[7]="L / R";l[8]="NOTE";
        r[0]="ВЫБОР ТОЧКИ / ПРИЦЕЛ / ЦЕЛЬ";r[1]="ВЫБОР  -  ПАРИРОВАНИЕ";
        r[2]="НАЗАД  -  УКЛОНЕНИЕ";r[3]="БЫСТРОЕ ПАРИРОВАНИЕ";r[4]="БЫСТРОЕ УКЛОНЕНИЕ";
        r[5]="ПАУЗА / ОТРЯД / ЖУРНАЛ";r[6]="СПРАВКА";r[7]="СМЕНА ЦЕЛИ";r[8]="ЗВУК ВКЛ/ВЫКЛ";
        for(i=0;i<9;i++){y=40+i*22;txt(l[i],26,y,K_CHROM);txt(r[i],146,y,K_CANV);}
    }else if(page==1){
        t[0]="КОГДА ВРАГ АТАКУЕТ - ПОЯВЛЯЕТСЯ ШКАЛА С БЕГУНКОМ.";
        t[1]="X В ЗОЛОТОЙ ЗОНЕ = ПАРИРОВАНИЕ: УРОН 0, КОНТРАТАКА, +AP.";
        t[2]="X В БЕЛОЙ СЕРДЦЕВИНЕ = ИДЕАЛЬНО: УДВОЕННЫЙ ОТВЕТ.";
        t[3]="O = УКЛОНЕНИЕ. КРАСНАЯ ШКАЛА - УКЛОНИТЬСЯ НЕЛЬЗЯ.";
        t[4]="МНОГОУДАРНЫЕ АТАКИ ТРЕБУЮТ ПАРИРОВАНИЯ КАЖДОГО УДАРА.";
        t[5]="ОТБИТЬ ВСЕ УДАРЫ = ОБЩАЯ КОНТРАТАКА ОТРЯДОМ.";
        t[6]="BREAK РАСТЕТ ОТ УДАРОВ И ВЫСТРЕЛОВ.";
        t[7]="ПОЛНЫЙ BREAK = ОГЛУШЕНИЕ И +50% УРОНА ПО ВРАГУ.";
        t[8]="GRADIENT КОПИТСЯ ОТ ПАРИРОВАНИЙ - СВЕРХУДАР.";
        for(i=0;i<9;i++)txt(t[i],22,40+i*22,i%2?K_DIM:K_CANV);
    }else{
        txt("NES APU: 2 PULSE + TRIANGLE + NOISE",26,40,K_CHROM);
        txt("ТЕМЫ ЭКСПЕДИЦИИ В 8-БИТНОЙ АРАНЖИРОВКЕ:",26,54,K_DIM);
        for(i=0;i<M_COUNT;i++){
            int on=(i==curSong);
            char b[32];
            y=74+i*17;
            txt(on?"▶":" ",26,y,on?K_GOLDH:K_DIM);
            txt(SONGS[i].name,44,y,on?K_GOLDH:K_CANV);
            snprintf(b,sizeof b,"%d/%d  %d BPM",4,4,900/SONGS[i].speed);
            txtr(b,452,y,K_DIM);
            if(on)eqBars(300,y-2,44);
        }
        txtc("МУЗЫКА И ЭФФЕКТЫ ОТКЛЮЧАЮТСЯ В ПАУЗЕ",240,222,K_DIM);
    }
    txtc("< > СТРАНИЦЫ   O ЗАКРЫТЬ",240,246,K_DIM);
    for(i=0;i<3;i++)rect(222+i*16,238,10,3,i==page?K_GOLDH:RGB(46,38,58));
}
static void drawOver(int w){
    int i;
    char b[80];
    const char*o[2]={"В МЕНЮ ХРОМЫ","НОВАЯ ЭКСПЕДИЦИЯ"};
    worldBG();
    if(!w)blendRect(0,0,SW,SH,K_CRIM,60);else blendRect(0,0,SW,SH,K_VOID,80);
    txtSc(w?"ЧИСЛО СТЕРТО":"ГОММАЖ",240,24,3,w?K_GOLDH:K_CANV,K_CRIM);
    txtc(w?"ХУДОЖНИЦА БОЛЬШЕ НЕ ПИШЕТ. ЭКСПЕДИЦИЯ 33 ВЕРНУЛАСЬ."
          :"ЛЕПЕСТКИ РАССЫПАЛИСЬ. НО ХРОМА ОСТАЛАСЬ.",240,62,K_CANV);
    win(110,84,260,86);
    snprintf(b,sizeof b,"ТОЧЕК ПРОЙДЕНО: %d / 10",w?NLOC:locCount());txt(b,126,94,K_DIM);
    snprintf(b,sizeof b,"УРОВЕНЬ ГЮСТАВА: %d",run.h[0].lvl);txt(b,126,110,K_DIM);
    snprintf(b,sizeof b,"PICTOS: %d",luminaUsed());txt(b,126,126,K_DIM);
    snprintf(b,sizeof b,"◆ ХРОМА +%d",lastChroma);txt(b,126,146,K_GOLDH);
    for(i=0;i<2;i++){
        int yy=186+i*18;
        txtc(o[i],240,yy,menu==i?K_GOLDH:K_CANV);
        if(menu==i)cursorAt(150,yy+1,K_GOLDH);
    }
    nowPlaying(222);
    txtc("X ВЫБОР",240,240,K_DIM);
    if(w){for(i=0;i<3;i++)drawArt(HA[i],180+i*44,196,2,0,0);}
}
static void drawPause(void){
    int i,y;
    char b[64];
    const char*r[8]={"ПРОДОЛЖИТЬ","ОТРЯД И PICTOS","ЖУРНАЛ","КАК ИГРАТЬ",
                     "МУЗЫКА","ЭФФЕКТЫ","СОХРАНИТЬ И ВЫЙТИ","ПРЕРВАТЬ ЭКСПЕДИЦИЮ"};
    blendRect(0,0,SW,SH,K_VOID,170);
    win(104,32,272,208);txtc("ПАУЗА",240,42,K_GOLDH);
    for(i=0;i<8;i++){
        y=64+i*17;
        if(i==4)snprintf(b,sizeof b,"МУЗЫКА: %s",musOn?"ВКЛ":"ВЫКЛ");
        else if(i==5)snprintf(b,sizeof b,"ЭФФЕКТЫ: %s",sfxOn?"ВКЛ":"ВЫКЛ");
        else snprintf(b,sizeof b,"%s",r[i]);
        txt(b,132,y,menu==i?K_GOLDH:i==7?K_CRIMH:K_CANV);
        if(menu==i)cursorAt(118,y+1,K_GOLDH);
    }
    snprintf(b,sizeof b,"♪ %s",SONGS[curSong].name);
    txtc(b,240,206,K_GOLD);
    eqBars(196,214,88);
    txtc("O / START - ВЕРНУТЬСЯ",240,230,K_DIM);
}
static void drawSquad(void){
    int i,n=0;
    char b[48];
    blendRect(0,0,SW,SH,K_VOID,180);
    win(20,20,440,232);txtc("ОТРЯД И PICTOS",240,30,K_GOLDH);
    for(i=0;i<3;i++){
        Hero*h=&run.h[i];int x=32+i*146;
        drawArt(HA[i],x,46,2,0,0);
        txt(HN[i],x+30,48,HC[i]);txt(HR[i],x+30,60,K_DIM);
        snprintf(b,sizeof b,"LV %d",h->lvl);txt(b,x+30,74,K_CANV);
        snprintf(b,sizeof b,"HP %d/%d",h->hp,h->mhp);txt(b,x,92,K_GREEN);
        snprintf(b,sizeof b,"ATK %d DEF %d",h->atk,h->def);txt(b,x,104,K_DIM);
        snprintf(b,sizeof b,"SPD %d AP %d",h->spd,h->apmax);txt(b,x,116,K_DIM);
        txt(GRADN[i],x,130,K_GOLD);
    }
    txt("АКТИВНЫЕ PICTOS:",32,152,K_VIOLL);
    for(i=0;i<8;i++){
        if(PIC(i)){
            txt(PNM[i],32+(n%2)*220,168+(n/2)*16,K_GOLDH);
            n++;
        }
    }
    if(!n)txt("НЕТ. НАСТРОЙ ИХ В ЛАГЕРЕ.",32,168,K_DIM);
    txtc("O ЗАКРЫТЬ",240,236,K_DIM);
}
static void drawJournal(void){
    int ch,i;
    char b[64];
    blendRect(0,0,SW,SH,K_VOID,190);
    win(16,14,448,244);
    txtc("ЖУРНАЛ ЭКСПЕДИЦИИ 33",240,24,K_GOLDH);
    ch=chapter();
    txt(CHAPTER[ch],28,42,K_CHROM);txt(OBJECTIVE[ch],28,54,K_DIM);
    snprintf(b,sizeof b,"ТОЧЕК: %d/10   ЛАГЕРЕЙ: %d",locCount(),run.camps);
    txt(b,28,70,K_CANV);
    for(i=0;i<NLOC;i++){
        int y=90+i*15,dn=locDone(i),op=locOpen(i);
        txt(dn?"[X]":op?"[ ]":"[?]",28,y,dn?K_GOLD:op?K_CANV:K_DIM);
        txt(LOC[i].n,64,y,dn?K_GOLDH:op?K_CANV:K_DIM);
        txt(LOC[i].reg,230,y,K_DIM);
        txt(LTN[LOC[i].type],330,y,LTC[LOC[i].type]);
        txt(dn?"ПРОЙДЕНО":op?"ДОСТУПНО":"ЗАКРЫТО",392,y,dn?K_GOLD:op?K_GREEN:K_CRIMH);
    }
    txtc("O ЗАКРЫТЬ",240,244,K_DIM);
}

/* ── ввод ──────────────────────────────────────────────────────────────── */
static SceCtrlData pad,oldpad;
static int pressed(int b){return (pad.Buttons&b)&&!(oldpad.Buttons&b);}
static int held(int b){return (pad.Buttons&b)!=0;}
static int repT=0,repD=0;
static int dirEdge(void){
    int d=0;
    if(held(PSP_CTRL_UP))d=1;
    else if(held(PSP_CTRL_DOWN))d=2;
    else if(held(PSP_CTRL_LEFT))d=3;
    else if(held(PSP_CTRL_RIGHT))d=4;
    if(!d){repT=0;repD=0;return 0;}
    if(d!=repD){repD=d;repT=13;return d;}
    if(--repT<=0){repT=5;return d;}
    return 0;
}
static void cycleTarget(int dir){
    int g=0;
    if(B.nf<=0)return;
    do{B.tgt=(B.tgt+dir+B.nf)%B.nf;}while(!B.f[B.tgt].alive&&g++<8);
    sfx(S_UI);
}
static void input(void){
    int d,ok,no,tri,sq,st,se;
    int hs,n,idx;
    oldpad=pad;sceCtrlReadBufferPositive(&pad,1);
    d=dirEdge();
    ok=pressed(PSP_CTRL_CROSS);no=pressed(PSP_CTRL_CIRCLE);
    tri=pressed(PSP_CTRL_TRIANGLE);sq=pressed(PSP_CTRL_SQUARE);
    st=pressed(PSP_CTRL_START);se=pressed(PSP_CTRL_SELECT);
    if(pressed(PSP_CTRL_NOTE)){audOn=!audOn;saveMeta();sfx(S_OK);}
    if(scene==SC_BATTLE&&B.ph==B_QTE&&!ovl){
        if(ok||tri){
            if(B.qPos>=B.qF0&&B.qPos<=B.qF1)qteResolve(2);
            else if(B.qPos>=B.qP0&&B.qPos<=B.qP1)qteResolve(1);
            else qteResolve(0);
            return;
        }
        if(no||sq){qteResolve(B.qUnd?0:3);return;}
        return;
    }
    if(scene==SC_HELP){
        if(d==3){page=(page+2)%3;sfx(S_UI);}
        if(d==4){page=(page+1)%3;sfx(S_UI);}
        if(no||ok||st||se){scene=helpRet;sfx(S_BACK);}
        return;
    }
    if(ovl==1){
        if(d==1){menu=(menu+7)%8;sfx(S_UI);}
        if(d==2){menu=(menu+1)%8;sfx(S_UI);}
        if(no||st){ovl=0;menu=0;sfx(S_BACK);}
        if(ok){
            sfx(S_OK);
            if(menu==0){ovl=0;menu=0;}
            else if(menu==1)ovl=2;
            else if(menu==2)ovl=3;
            else if(menu==3){int r=scene;ovl=0;helpRet=r;page=0;scene=SC_HELP;}
            else if(menu==4){musOn=!musOn;saveMeta();}
            else if(menu==5){sfxOn=!sfxOn;saveMeta();}
            else if(menu==6){
                saveRun();ovl=0;menu=0;scene=SC_TITLE;playMusic(M_TITLE);
                say("ЭКСПЕДИЦИЯ СОХРАНЕНА",K_GREEN);
            }else{ovl=0;runLost();}
        }
        return;
    }
    if(ovl==2||ovl==3){
        if(no||ok||st){ovl=1;sfx(S_BACK);}
        return;
    }
    hs=hasSave();n=hs?5:4;
    switch(scene){
    case SC_TITLE:
        if(d==1){menu=(menu+n-1)%n;sfx(S_UI);}
        if(d==2){menu=(menu+1)%n;sfx(S_UI);}
        if(se){openHelp(2);break;}
        if(hs&&menu==0&&ok){
            if(loadRun()){
                recalcAll(1);scene=SC_MAP;playMusic(M_MAP);sfx(S_OK);
                say("ЭКСПЕДИЦИЯ ВОССТАНОВЛЕНА",K_CHROM);
            }else sfx(S_DENY);
            break;
        }
        idx=hs?menu-1:menu;
        if(idx==3&&(d==3||d==4)){meta.diff=(meta.diff+(d==3?2:1))%3;saveMeta();sfx(S_UI);}
        if(ok){
            sfx(S_OK);
            if(idx==0){delRun();newRun();}
            else if(idx==1){scene=SC_SHOP;menu=0;playMusic(M_TITLE);}
            else if(idx==2)openHelp(2);
            else{meta.diff=(meta.diff+1)%3;saveMeta();}
        }
        break;
    case SC_DLG:{
        const Script*S=&SCRIPTS[dlgS];
        int total=cpCount(S->l[dlgI].t);
        if(ok){
            if(dlgC<total){dlgC=total;sfx(S_UI);}
            else{
                dlgI++;dlgC=0;sfx(S_OK);
                if(dlgI>=S->n)dlgFinish();
            }
        }else if(no){sfx(S_BACK);dlgFinish();}
        break;
    }
    case SC_MAP:
        if(st||no){ovl=1;menu=0;sfx(S_OK);break;}
        if(se){openHelp(2);break;}
        if(d==1)mapMove(0,-1);
        else if(d==2)mapMove(0,1);
        else if(d==3)mapMove(-1,0);
        else if(d==4)mapMove(1,0);
        if(ok){sfx(S_OK);enterLoc(run.cur);}
        break;
    case SC_BATTLE:
        if(st){ovl=1;menu=0;sfx(S_OK);break;}
        if(se){openHelp(1);break;}
        if(B.ph==B_CMD){
            int full=B.grad>=100,cnt=full?6:5;
            if(d==1){B.cur=(B.cur+cnt-1)%cnt;sfx(S_UI);}
            if(d==2){B.cur=(B.cur+1)%cnt;sfx(S_UI);}
            if(d==3||pressed(PSP_CTRL_LTRIGGER))cycleTarget(-1);
            if(d==4||pressed(PSP_CTRL_RTRIGGER))cycleTarget(1);
            if(ok){
                if(B.cur==0){sfx(S_OK);B.ph=B_TARGET;}
                else if(B.cur==1){sfx(S_OK);B.ph=B_SKILL;B.sel=0;}
                else if(B.cur==2){
                    if(B.shots>0){
                        sfx(S_OK);B.ph=B_AIM;
                        B.aimX=B.f[B.tgt].sx;B.aimY=B.f[B.tgt].sy-24;
                    }else sfx(S_DENY);
                }else if(B.cur==3){sfx(S_OK);B.ph=B_ITEM;B.sel=0;}
                else if(B.cur==4){sfx(S_OK);playerAct(3,0,0,B.tgt);}
                else{sfx(S_OK);playerAct(4,0,0,B.tgt);}
            }
        }else if(B.ph==B_SKILL){
            if(d==1){B.sel=(B.sel+2)%3;sfx(S_UI);}
            if(d==2){B.sel=(B.sel+1)%3;sfx(S_UI);}
            if(no){B.ph=B_CMD;sfx(S_BACK);}
            if(ok){
                const Skill*s=&SK[B.actor][B.sel];
                if(run.h[B.actor].ap<s->ap){
                    sfx(S_DENY);snprintf(B.msg,sizeof B.msg,"НЕ ХВАТАЕТ AP");
                }else{
                    sfx(S_OK);
                    if(s->aoe||s->kind==2||s->kind==5||s->kind==8||s->kind==4)
                        playerAct(1,B.sel,0,B.tgt);
                    else{B.aSkill=B.sel;B.ph=B_TARGET;}
                }
            }
        }else if(B.ph==B_ITEM){
            int cnt[3]={run.tonic,run.charge,run.grenade};
            if(d==1){B.sel=(B.sel+2)%3;sfx(S_UI);}
            if(d==2){B.sel=(B.sel+1)%3;sfx(S_UI);}
            if(no){B.ph=B_CMD;sfx(S_BACK);}
            if(ok){
                if(cnt[B.sel]<=0)sfx(S_DENY);
                else{sfx(S_OK);playerAct(2,0,B.sel,B.tgt);}
            }
        }else if(B.ph==B_TARGET){
            if(d==3||pressed(PSP_CTRL_LTRIGGER))cycleTarget(-1);
            if(d==4||pressed(PSP_CTRL_RTRIGGER))cycleTarget(1);
            if(no){B.ph=B_CMD;sfx(S_BACK);}
            if(ok){
                sfx(S_OK);
                if(B.cur==1)playerAct(1,B.aSkill,0,B.tgt);
                else playerAct(0,0,0,B.tgt);
            }
        }else if(B.ph==B_AIM){
            if(held(PSP_CTRL_LEFT))B.aimX-=3;
            if(held(PSP_CTRL_RIGHT))B.aimX+=3;
            if(held(PSP_CTRL_UP))B.aimY-=3;
            if(held(PSP_CTRL_DOWN))B.aimY+=3;
            if(B.aimX<20)B.aimX=20;
            if(B.aimX>300)B.aimX=300;
            if(B.aimY<40)B.aimY=40;
            if(B.aimY>190)B.aimY=190;
            if(no){B.ph=B_CMD;sfx(S_BACK);}
            if(ok){
                Foe*f=&B.f[B.tgt];
                int dx=B.aimX-(f->sx+f->wx),dy=B.aimY-(f->sy+f->wy);
                B.shots--;sfx(S_SHOT);burst(B.aimX,B.aimY,K_AMBER,10,6,20,1);
                if(dx*dx+dy*dy<=64){
                    sfx(S_WEAK);flash(K_GOLDH,5);shake(3,10);bigMsg("ТОЧКА!",K_GOLDH);
                    hurtFoe(B.tgt,dmgCalc(run.h[B.actor].atk,70,f->def,0),36);
                    run.h[B.actor].ap++;
                    if(run.h[B.actor].ap>run.h[B.actor].apmax)
                        run.h[B.actor].ap=run.h[B.actor].apmax;
                    B.grad+=6;if(B.grad>100)B.grad=100;
                }else{
                    hurtFoe(B.tgt,dmgCalc(run.h[B.actor].atk,40,f->def,0),12);
                }
                endCheck();
                if(!B.ended){
                    B.ph=B_CMD;
                    snprintf(B.msg,sizeof B.msg,"ВЫСТРЕЛ ЗАВЕРШЕН - ХОД ПРОДОЛЖАЕТСЯ");
                }
            }
        }else if(B.ph==B_WIN){
            if(ok&&B.winShown>=3){
                int loc=run.cur;
                sfx(S_OK);
                if(dlgReplay){
                    dlgReplay=0;scene=SC_MAP;playMusic(M_MAP);saveRun();
                    break;
                }
                if(B.nf&&B.f[0].boss)dlgBegin(11,DN_END,loc);
                else if(LOC[loc].post>=0)dlgBegin(LOC[loc].post,DN_CLEAR,loc);
                else locClear(loc);
            }
        }else if(B.ph==B_LOSE){
            if(B.wait<=0)runLost();
        }
        break;
    case SC_CAMP:
        if(se){openHelp(2);break;}
        if(d==3||d==4){campTab^=1;menu=0;sfx(S_UI);}
        if(campTab==0){
            if(d==1){menu=(menu+2)%3;sfx(S_UI);}
            if(d==2){menu=(menu+1)%3;sfx(S_UI);}
            if(ok){
                int cost[3]={25,30,35};
                int*cnt[3]={&run.tonic,&run.charge,&run.grenade};
                if(run.chroma>=cost[menu]&&*cnt[menu]<9){
                    run.chroma-=cost[menu];(*cnt[menu])++;
                    sfx(S_OK);say("КУПЛЕНО",K_GOLDH);
                }else sfx(S_DENY);
            }
        }else{
            if(d==1){menu=(menu+7)%8;sfx(S_UI);}
            if(d==2){menu=(menu+1)%8;sfx(S_UI);}
            if(ok){
                if(PIC(menu)){run.on[menu]=0;recalcAll(1);sfx(S_BACK);}
                else if(luminaUsed()+PCS[menu]<=luminaMax()){
                    run.on[menu]=1;recalcAll(1);sfx(S_OK);
                }else sfx(S_DENY);
            }
        }
        if(no){sfx(S_BACK);locClear(run.cur);}
        break;
    case SC_EVENT:
        if(d==1){evtSel=(evtSel+2)%3;sfx(S_UI);}
        if(d==2){evtSel=(evtSel+1)%3;sfx(S_UI);}
        if(ok){
            int i;
            sfx(S_OK);
            if(evtSel==0){
                if(run.chroma>=40){
                    run.chroma-=40;
                    for(i=0;i<3;i++){run.h[i].alive=1;run.h[i].hp=run.h[i].mhp;}
                    say("СТРАЖ ИСЦЕЛИЛ ОТРЯД",K_GREEN);locClear(run.cur);
                }else say("НЕ ХВАТАЕТ ХРОМЫ",K_CRIMH);
            }else if(evtSel==1){
                run.chroma+=60;dlgReplay=0;
                startBattle(2,1,-1);scene=SC_BATTLE;
            }else{
                int cand[8],cn=0,p;
                for(i=0;i<8;i++){
                    if(!PIC(i)&&luminaUsed()+PCS[i]<=luminaMax())cand[cn++]=i;
                }
                if(cn){
                    p=cand[R(cn)];run.on[p]=1;recalcAll(1);
                    say(PNM[p],K_GOLDH);sfx(S_LVL);
                }else{
                    run.chroma+=35;say("СТРАЖ ОТДАЛ ХРОМУ",K_GOLDH);
                }
                locClear(run.cur);
            }
        }
        break;
    case SC_SHOP:
        if(d==1){menu=(menu+4)%5;sfx(S_UI);}
        if(d==2){menu=(menu+1)%5;sfx(S_UI);}
        if(no){
            scene=run.active?SC_MAP:SC_TITLE;menu=0;
            playMusic(run.active?M_MAP:M_TITLE);sfx(S_BACK);
        }
        if(ok){
            int r=meta.up[menu];
            if(r<5&&meta.chroma>=UC[r]){
                meta.chroma-=UC[r];meta.up[menu]++;saveMeta();
                sfx(S_LVL);if(run.active)recalcAll(1);
            }else sfx(S_DENY);
        }
        break;
    case SC_OVER:
    case SC_END:
        if(d==1||d==2){menu^=1;sfx(S_UI);}
        if(ok){
            sfx(S_OK);
            if(menu==0){scene=SC_SHOP;menu=0;playMusic(M_TITLE);}
            else newRun();
        }
        break;
    }
}

/* ── GU ────────────────────────────────────────────────────────────────── */
struct V{unsigned short u,v;u32 c;float x,y,z;};
static void guInit(void){
    sceGuInit();sceGuStart(GU_DIRECT,dlist);
    sceGuDrawBuffer(GU_PSM_8888,(void*)0,TW);
    sceGuDispBuffer(SW,SH,(void*)(TW*SH*4),TW);
    sceGuDepthBuffer((void*)(TW*SH*8),TW);
    sceGuOffset(2048-SW/2,2048-SH/2);
    sceGuViewport(2048,2048,SW,SH);
    sceGuDepthRange(0xc350,0x2710);
    sceGuScissor(0,0,SW,SH);sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);sceGuDisable(GU_BLEND);sceGuDisable(GU_CULL_FACE);
    sceGuShadeModel(GU_SMOOTH);sceGuClearColor(0xFF000000);
    sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuDisplay(GU_TRUE);
}
static void guBlit(void){
    int ox=0,oy=0;
    struct V*v;
    if(shakeT>0&&shakeD>0){
        int m=shakeM*shakeT/shakeD;
        if(m>0){ox=R(m+1);oy=R(m+1);}
    }
    sceKernelDcacheWritebackRange(fb,TW*SH*4);
    sceGuStart(GU_DIRECT,dlist);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888,0,0,GU_FALSE);
    sceGuTexImage(0,TW,TW,TW,fb);
    sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST,GU_NEAREST);
    sceGuTexScale(1.0f,1.0f);sceGuTexOffset(0.0f,0.0f);
    sceGuAmbientColor(0xFFFFFFFF);
    v=(struct V*)sceGuGetMemory(2*sizeof(struct V));
    v[0].u=(unsigned short)ox;v[0].v=(unsigned short)oy;
    v[0].c=0xFFFFFFFF;v[0].x=0;v[0].y=0;v[0].z=0;
    v[1].u=(unsigned short)(SW+ox);v[1].v=(unsigned short)(SH+oy);
    v[1].c=0xFFFFFFFF;v[1].x=SW;v[1].y=SH;v[1].z=0;
    sceGuDrawArray(GU_SPRITES,
        GU_TEXTURE_16BIT|GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,2,0,v);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();
}

/* ── main ──────────────────────────────────────────────────────────────── */
static int exitCb(int a,int b,void*c){
    (void)a;(void)b;(void)c;
    audRun=0;sceKernelExitGame();return 0;
}
static int cbThread(SceSize a,void*p){
    int id;
    (void)a;(void)p;
    id=sceKernelCreateCallback("exit",exitCb,NULL);
    sceKernelRegisterExitCallback(id);sceKernelSleepThreadCB();return 0;
}
int main(int argc,char**argv){
    int th;
    (void)argc;(void)argv;
    th=sceKernelCreateThread("cb",cbThread,0x11,0xFA0,0,0);
    if(th>=0)sceKernelStartThread(th,0,0);
    scePowerSetClockFrequency(333,166,83);
    sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    musicCompile();
    loadMeta();guInit();
    audCh=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,512,PSP_AUDIO_FORMAT_STEREO);
    if(audCh>=0){
        SceUID at=sceKernelCreateThread("aud",audioThread,0x12,0x4000,0,NULL);
        if(at>=0)sceKernelStartThread(at,0,NULL);
    }
    curSong=M_TITLE;
    memset(&pad,0,sizeof pad);memset(&oldpad,0,sizeof oldpad);
    while(1){
        tick++;input();fxUpdate();
        if(toastT>0)toastT--;
        if(scene==SC_BATTLE)battleTick();
        rect(0,0,SW,SH,K_VOID);
        switch(scene){
        case SC_TITLE:drawTitle();break;
        case SC_MAP:drawMap();break;
        case SC_DLG:drawDlg();break;
        case SC_BATTLE:drawBattle();break;
        case SC_CAMP:drawCamp();break;
        case SC_EVENT:drawEvent();break;
        case SC_SHOP:drawShop();break;
        case SC_HELP:drawHelp();break;
        case SC_OVER:drawOver(0);break;
        case SC_END:drawOver(1);break;
        }
        if(scene!=SC_BATTLE)fxDraw();
        if(ovl==3)drawJournal();
        else if(ovl==2)drawSquad();
        else if(ovl==1)drawPause();
        if(flashT>0&&flashD>0)blendRect(0,0,SW,SH,flashC,flashT*140/flashD);
        frameR(0,0,SW,SH,RGB(38,30,48));
        guBlit();
    }
    return 0;
}
#pragma once
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

// Times in milliseconds. Use a single 170-pixel row of scratch space.
enum { FX_BREAK=1050, FX_NOISE=850, FX_CHAR=65, FX_HOLD=900,
       FX_FADE=950, FX_RETURN=440, FX_CHARS=31,
       FX_TITLE=FX_BREAK+FX_NOISE, FX_BLEND=FX_TITLE+FX_CHARS*FX_CHAR+FX_HOLD,
       FX_END=FX_BLEND+FX_FADE, FX_WIDTH=170, FX_HEIGHT=320 };
typedef struct { const uint8_t *base; int pitch; } View;
typedef struct { View from, to; uint32_t seed; int ms; bool back; } Effect;

static inline uint32_t scramble(uint32_t n)
{
    n ^= n >> 16; n *= 0x7feb352du;
    n ^= n >> 15; n *= 0x846ca68bu;
    return n ^ (n >> 16);
}
static inline uint16_t sample565(View v,int x,int y)
{
    const uint8_t *p=v.base+2*(v.pitch*y+x);
    return ((uint16_t)p[0]<<8)|p[1];
}
static inline uint16_t mix565(uint16_t a,uint16_t b,int t)
{
    unsigned u=256-t;
    unsigned rb=((a&0xf81f)*u+(b&0xf81f)*t)>>8;
    unsigned g=((a&0x07e0)*u+(b&0x07e0)*t)>>8;
    return (rb&0xf81f)|(g&0x07e0);
}
static const uint16_t neon[]={0x07ff,0xfb3c,0xb7e2,0x829f,0x0777,0xfba2};
static const uint8_t fx_font[27][5] = {
    {0,0,0,0,0},                         // SPACE
    {0x7E,0x11,0x11,0x11,0x7E},          // A
    {0x7F,0x49,0x49,0x49,0x36},          // B
    {0x3E,0x41,0x41,0x41,0x22},          // C
    {0x7F,0x41,0x41,0x22,0x1C},          // D
    {0x7F,0x49,0x49,0x49,0x41},          // E
    {0x7F,0x09,0x09,0x09,0x01},          // F
    {0x3E,0x41,0x49,0x49,0x7A},          // G
    {0x7F,0x08,0x08,0x08,0x7F},          // H
    {0x00,0x41,0x7F,0x41,0x00},          // I
    {0x20,0x40,0x41,0x3F,0x01},          // J
    {0x7F,0x08,0x14,0x22,0x41},          // K
    {0x7F,0x40,0x40,0x40,0x40},          // L
    {0x7F,0x02,0x0C,0x02,0x7F},          // M
    {0x7F,0x04,0x08,0x10,0x7F},          // N
    {0x3E,0x41,0x41,0x41,0x3E},          // O
    {0x7F,0x09,0x09,0x09,0x06},          // P
    {0x3E,0x41,0x51,0x21,0x5E},          // Q
    {0x7F,0x09,0x19,0x29,0x46},          // R
    {0x46,0x49,0x49,0x49,0x31},          // S
    {0x01,0x01,0x7F,0x01,0x01},          // T
    {0x3F,0x40,0x40,0x40,0x3F},          // U
    {0x1F,0x20,0x40,0x20,0x1F},          // V
    {0x3F,0x40,0x38,0x40,0x3F},          // W
    {0x63,0x14,0x08,0x14,0x63},          // X
    {0x07,0x08,0x70,0x08,0x07},          // Y
    {0x61,0x51,0x49,0x45,0x43},          // Z
};

static void text_row(uint16_t *row,int y,int ms)
{
    const int mid=85;
    for(int x=0;x<170;x++)
        row[x]=(x%17==0 || y%16==0)?0x08e5:((y&1)?0x0843:0x0864);
    // Registration marks and progress rail.
    int n=ms/FX_CHAR+1;
    int progress=n<FX_CHARS?n:FX_CHARS;
    for(int x=8;x<162;x++) {
        if(y==44 || y==275) row[x]=0x0390;
        if((y==45 || y==274) && (x<31 || x>138)) row[x]=0x07ff;
        if(y>=286 && y<291 && x%5!=0)
            row[x]=(x-8)*FX_CHARS<154*progress?0x07db:0x12a9;
        if(y>=29 && y<36 && ((x+y/2)%7)<4 && x<54) row[x]=0xf91c;
        if(y>=29 && y<36 && x>124 && (x%6)<3) row[x]=0x07ff;
    }
    static const char *const lines[]={"YOU HAVE","ENTERED","THE","SECRET","GALLERY"};
    static const int top[]={69,103,139,174,217}, sizes[]={3,3,2,4,4};
    static const uint16_t colors[]={0xdfff,0xdfff,0x7dfb,0x07ff,0xfffd};
    for(int i=0;i<5;i++){
        int s=sizes[i], len=(int)strlen(lines[i]);
        int start=mid-(6*len-1)*s/2, dy=y-top[i];
        if(dy>=0 && dy<7*s+2){
            for(int j=0;j<len;j++){
                int x=start+j*6*s;
                if(j==n && dy<7*s) {
                    for(int k=0;k<5*s;k++) row[x+k]=0xfb5e;
                }
                if(j>=n || lines[i][j]==' ') continue;
                const uint8_t *glyph=fx_font[lines[i][j]-'A'+1];
                for(int k=0;k<5*s;k++) {
                    if(dy>=2 && (glyph[k/s] & (1u<<((dy-2)/s)))) row[x+k+2]=0x9014;
                    if(dy<7*s && (glyph[k/s] & (1u<<(dy/s)))) row[x+k]=colors[i];
                }
            }
        }
        n-=len;
    }
}

// Horizontal sync loss, vertical slits, diagonal cuts and displaced RGB channels.
static void fracture(uint16_t *row,const Effect *f,int y,uint32_t key)
{
    int power=f->back? (FX_RETURN-f->ms)*100/FX_RETURN : 12+f->ms*88/FX_BREAK;
    uint32_t band=scramble(key+y/9), scan=scramble(key+1000+y);
    int dx=((int)(band%151)-75)*power/100;
    if((scan&7)==0) dx+=(int)(scan%51)-25;
    int dy=((int)((band>>8)%63)-31)*power/100;
    int split=2+power/8;
    for(int x=0;x<170;x++){
        uint32_t slit=scramble(key+2000+x/13);
        int d1=(x+y+(int)(key%91))%91, d2=(x+320-y+(int)(key%127))%127;
        int sx=(x+dx+340+(d1<13?power/3:0))%170;
        int sy=(y+dy+320+((slit&3)==0?(int)(slit%109):0)+(d2<8?42:0))%320;
        View v=f->back && (int)(band%100)>=power?f->to:f->from;
        uint16_t c=(sample565(v,(sx+split)%170,sy)&0xf800) |
                   (sample565(v,sx,sy)&0x07e0) |
                   (sample565(v,(sx+170-split)%170,sy)&0x001f);
        if((band&3)==0 || (slit&7)==0) c=mix565(c,neon[(band^slit)%6],65+power);
        if(d1<2 || d2<2 || ((scan&15)==0 && x<(int)(scan%170)) ||
           (x%13==0 && (slit&3)==0)) c=neon[(scan>>5)%6];
        row[x]=(y%3==0)?mix565(c,0,65):c;
    }
}

// Synthetic glyphs and noise only. No photo samples in this stage.
static void static_row(uint16_t *row,int y,uint32_t key)
{
    uint32_t line=scramble(key+y), band=scramble(key+y/14);
    for(int x=0;x<170;x++) {
        int u=x+(int)(band%37);
        uint32_t cell=scramble(band+u/10);
        uint32_t grain=scramble(line+x);
        uint16_t c=(grain&15)==0?0x222b:0x0843;
        if(u%10<8 && y%14<12 && (cell&3) &&
           ((cell>>((u%10)/2+4*((y%14)/2)))&1))
            c=mix565(0,neon[(cell>>10)%6],95+(cell%145));
        if((line&31)==0 || ((band&7)==0 && y%14<5 && u%67<46))
            c=neon[(band>>10)%6];
        if((grain&63)==0) c=0xdfff;
        row[x]=c;
    }
}

static void effect_row(uint8_t *out,const Effect *f,int y)
{
    uint16_t row[FX_WIDTH];
    uint32_t key=scramble(f->seed+f->ms/85);
    if(f->back || f->ms<FX_BREAK) fracture(row,f,y,key);
    else if(f->ms<FX_TITLE) static_row(row,y,key);
    else {
        text_row(row,y,f->ms-FX_TITLE);
        if(f->ms>=FX_BLEND){
            int t=(f->ms-FX_BLEND)*256/FX_FADE;
            if(t>256) t=256;
            t=t*t*(768-2*t)/65536;
            for(int x=0;x<170;x++) row[x]=mix565(row[x],sample565(f->to,x,y),t);
        }
    }
    for(int x=0;x<170;x++) {out[2*x]=row[x]>>8; out[2*x+1]=row[x]&255;}
}

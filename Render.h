#ifndef SELECTFLAPPY_RENDER_H
#define SELECTFLAPPY_RENDER_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "Game.h"

/* Original 144x256 pixel-art renderer. Pure C11: writes RGBA bytes into a
   caller-provided framebuffer, no UIKit or graphics dependencies. */

#define FL_RGB(r,g,b) (((uint32_t)(r)<<16)|((uint32_t)(g)<<8)|(uint32_t)(b))

static inline void flPut(uint8_t *out,int x,int y,uint32_t rgb,double alpha) {
 if(!out||x<0||x>=FL_W||y<0||y>=FL_H)return;
 if(alpha<=0.0)return;
 uint8_t *p=out+((size_t)y*FL_W+(size_t)x)*4;
 uint32_t sr=(rgb>>16)&255u,sg=(rgb>>8)&255u,sb=rgb&255u;
 if(alpha>=1.0){p[0]=(uint8_t)sr;p[1]=(uint8_t)sg;p[2]=(uint8_t)sb;p[3]=255u;return;}
 if(alpha>1.0)alpha=1.0;
 p[0]=(uint8_t)(sr*alpha+p[0]*(1.0-alpha)+0.5);
 p[1]=(uint8_t)(sg*alpha+p[1]*(1.0-alpha)+0.5);
 p[2]=(uint8_t)(sb*alpha+p[2]*(1.0-alpha)+0.5);
 p[3]=255u;
}
static inline void flRect(uint8_t *out,int x,int y,int w,int h,uint32_t rgb,double alpha) {
 if(!out||w<=0||h<=0||alpha<=0.0)return;
 int x0=x<0?0:x,y0=y<0?0:y,x1=x+w>FL_W?FL_W:x+w,y1=y+h>FL_H?FL_H:y+h;
 if(x0>=x1||y0>=y1)return;
 if(alpha>=1.0){
  uint8_t r=(uint8_t)((rgb>>16)&255u),g=(uint8_t)((rgb>>8)&255u),b=(uint8_t)(rgb&255u);
  for(int yy=y0;yy<y1;yy++){
   uint8_t *row=out+((size_t)yy*FL_W)*4;
   for(int xx=x0;xx<x1;xx++){uint8_t *p=row+(size_t)xx*4;p[0]=r;p[1]=g;p[2]=b;p[3]=255u;}
  }
  return;
 }
 if(alpha>1.0)alpha=1.0;
 for(int yy=y0;yy<y1;yy++)for(int xx=x0;xx<x1;xx++)flPut(out,xx,yy,rgb,alpha);
}

/* 5x7 original pixel font: A-Z, 0-9, : / ! . - ? and space. */
static inline const char *flGlyph(char ch) {
 switch(ch) {
  case 'A': return "01110" "10001" "10001" "11111" "10001" "10001" "10001";
  case 'B': return "11110" "10001" "10001" "11110" "10001" "10001" "11110";
  case 'C': return "01110" "10001" "10000" "10000" "10000" "10001" "01110";
  case 'D': return "11110" "10001" "10001" "10001" "10001" "10001" "11110";
  case 'E': return "11111" "10000" "10000" "11110" "10000" "10000" "11111";
  case 'F': return "11111" "10000" "10000" "11110" "10000" "10000" "10000";
  case 'G': return "01110" "10001" "10000" "10111" "10001" "10001" "01111";
  case 'H': return "10001" "10001" "10001" "11111" "10001" "10001" "10001";
  case 'I': return "11111" "00100" "00100" "00100" "00100" "00100" "11111";
  case 'J': return "00111" "00010" "00010" "00010" "00010" "10010" "01100";
  case 'K': return "10001" "10010" "10100" "11000" "10100" "10010" "10001";
  case 'L': return "10000" "10000" "10000" "10000" "10000" "10000" "11111";
  case 'M': return "10001" "11011" "10101" "10101" "10001" "10001" "10001";
  case 'N': return "10001" "11001" "10101" "10011" "10001" "10001" "10001";
  case 'O': return "01110" "10001" "10001" "10001" "10001" "10001" "01110";
  case 'P': return "11110" "10001" "10001" "11110" "10000" "10000" "10000";
  case 'Q': return "01110" "10001" "10001" "10001" "10101" "10010" "01101";
  case 'R': return "11110" "10001" "10001" "11110" "10100" "10010" "10001";
  case 'S': return "01111" "10000" "10000" "01110" "00001" "00001" "11110";
  case 'T': return "11111" "00100" "00100" "00100" "00100" "00100" "00100";
  case 'U': return "10001" "10001" "10001" "10001" "10001" "10001" "01110";
  case 'V': return "10001" "10001" "10001" "10001" "10001" "01010" "00100";
  case 'W': return "10001" "10001" "10001" "10101" "10101" "11011" "10001";
  case 'X': return "10001" "10001" "01010" "00100" "01010" "10001" "10001";
  case 'Y': return "10001" "10001" "01010" "00100" "00100" "00100" "00100";
  case 'Z': return "11111" "00001" "00010" "00100" "01000" "10000" "11111";
  case '0': return "01110" "10001" "10011" "10101" "11001" "10001" "01110";
  case '1': return "00100" "01100" "00100" "00100" "00100" "00100" "01110";
  case '2': return "01110" "10001" "00001" "00010" "00100" "01000" "11111";
  case '3': return "11110" "00001" "00001" "01110" "00001" "00001" "11110";
  case '4': return "00010" "00110" "01010" "10010" "11111" "00010" "00010";
  case '5': return "11111" "10000" "11110" "00001" "00001" "10001" "01110";
  case '6': return "00110" "01000" "10000" "11110" "10001" "10001" "01110";
  case '7': return "11111" "00001" "00010" "00100" "01000" "01000" "01000";
  case '8': return "01110" "10001" "10001" "01110" "10001" "10001" "01110";
  case '9': return "01110" "10001" "10001" "01111" "00001" "00010" "01100";
  case ':': return "00000" "00100" "00100" "00000" "00100" "00100" "00000";
  case '/': return "00001" "00001" "00010" "00100" "01000" "10000" "10000";
  case '!': return "00100" "00100" "00100" "00100" "00100" "00000" "00100";
  case '.': return "00000" "00000" "00000" "00000" "00000" "00110" "00110";
  case '-': return "00000" "00000" "00000" "11111" "00000" "00000" "00000";
  case '?': return "01110" "10001" "00001" "00010" "00100" "00000" "00100";
  default: return NULL;
 }
}
static inline int flTextWidth(const char *s,int scale) {
 int n=s?(int)strlen(s):0;return n>0?n*6*scale-scale:0;
}
static inline void flTextRun(uint8_t *out,const char *s,int x,int y,int scale,uint32_t rgb,double alpha) {
 if(!s)return;
 int cursor=x;
 for(const char *p=s;*p;p++,cursor+=6*scale){
  char ch=*p;if(ch==' ')continue;
  const char *bits=flGlyph(ch);if(!bits)bits=flGlyph('?');if(!bits)continue;
  for(int row=0;row<7;row++)for(int col=0;col<5;col++)
   if(bits[row*5+col]=='1')flRect(out,cursor+col*scale,y+row*scale,scale,scale,rgb,alpha);
 }
}
/* align: 0 left, 1 center, 2 right. shadowOffset 0 disables the shadow. */
static inline void flText(uint8_t *out,const char *s,int x,int y,int scale,int align,uint32_t rgb,uint32_t shadowRGB,int shadowOffset,double alpha) {
 int total=flTextWidth(s,scale);
 int sx=align==1?x-total/2:(align==2?x-total:x);
 if(shadowOffset>0)flTextRun(out,s,sx+shadowOffset,y+shadowOffset,scale,shadowRGB,alpha);
 flTextRun(out,s,sx,y,scale,rgb,alpha);
}

static inline uint32_t flPipeColor(double t) {
 if(t<.05)return FL_RGB(0x24,0x4a,0x10);
 if(t<.18)return FL_RGB(0x3d,0x75,0x1d);
 if(t<.32)return FL_RGB(0x5a,0xa6,0x2d);
 if(t<.45)return FL_RGB(0x8c,0xd9,0x4a);
 if(t<.56)return FL_RGB(0xb5,0xf0,0x6a);
 if(t<.68)return FL_RGB(0x8c,0xd9,0x4a);
 if(t<.84)return FL_RGB(0x5a,0xa6,0x2d);
 if(t<.94)return FL_RGB(0x3d,0x75,0x1d);
 return FL_RGB(0x24,0x4a,0x10);
}
static inline void flPipeStrip(uint8_t *out,int x,int y,int w,int h) {
 if(w<=0||h<=0)return;
 for(int i=0;i<w;i++)flRect(out,x+i,y,1,h,flPipeColor(w>1?(double)i/(double)(w-1):.5),1.0);
 flRect(out,x,y,w,1,FL_RGB(0x24,0x4a,0x10),1.0);
 flRect(out,x,y+h-1,w,1,FL_RGB(0x24,0x4a,0x10),1.0);
}
static inline void flDrawPipe(uint8_t *out,const FLPipe *p) {
 int x=(int)round(p->x);
 int top=(int)round(p->top),bot=(int)round(p->bot);
 flPipeStrip(out,x,0,FL_PIPE_W,top-FL_CAP_H);
 flPipeStrip(out,x-FL_CAP_OVER,top-FL_CAP_H,FL_PIPE_W+FL_CAP_OVER*2,FL_CAP_H);
 flPipeStrip(out,x-FL_CAP_OVER,bot,FL_PIPE_W+FL_CAP_OVER*2,FL_CAP_H);
 flPipeStrip(out,x,bot+FL_CAP_H,FL_PIPE_W,FL_FLOOR_Y-(bot+FL_CAP_H));
}

static inline void flDrawCloud(uint8_t *out,const FLCloud *c) {
 int x=(int)round(c->x),y=(int)round(c->y),u=(int)c->u;if(u<1)u=1;
 uint32_t white=FL_RGB(0xff,0xff,0xff),shade=FL_RGB(0xd9,0xf1,0xf3);
 flRect(out,x+6*u,y,6*u,2*u,white,1);
 flRect(out,x+3*u,y+2*u,12*u,2*u,white,1);
 flRect(out,x+u,y+4*u,16*u,3*u,white,1);
 flRect(out,x,y+7*u,18*u,2*u,white,1);
 flRect(out,x+u,y+8*u,16*u,u,shade,1);
 flRect(out,x+10*u,y+7*u,8*u,u,shade,1);
}
static inline void flDrawDome(uint8_t *out,int cx,int base,int halfW,int height,uint32_t color) {
 for(int dy=0;dy<height;dy++){
  double t=(double)dy/(double)height;
  int hw=(int)round(halfW*sqrt(flMax(0.0,1.0-t*t)));
  flRect(out,cx-hw,base-dy-1,hw*2,1,color,1);
 }
}
static inline void flDrawBush(uint8_t *out,int x,int variant) {
 int h=9+(variant%2)*2;
 flRect(out,x+2,FL_FLOOR_Y-h+2,26,h-2,FL_RGB(0x5a,0xa7,0x34),1);
 flRect(out,x,FL_FLOOR_Y-h+5,30,h-5,FL_RGB(0x5a,0xa7,0x34),1);
 flRect(out,x+4,FL_FLOOR_Y-h,22,3,FL_RGB(0x6f,0xc2,0x47),1);
 flRect(out,x+1,FL_FLOOR_Y-h+3,28,3,FL_RGB(0x6f,0xc2,0x47),1);
 flRect(out,x,FL_FLOOR_Y-h+6,30,2,FL_RGB(0x6f,0xc2,0x47),1);
 flRect(out,x+5,FL_FLOOR_Y-h,5,2,FL_RGB(0x8a,0xd9,0x5c),1);
 flRect(out,x+2,FL_FLOOR_Y-h+3,4,2,FL_RGB(0x8a,0xd9,0x5c),1);
 flRect(out,x+18,FL_FLOOR_Y-h+1,4,1,FL_RGB(0x8a,0xd9,0x5c),1);
}
static inline void flDrawBackground(const FLGame *g,uint8_t *out) {
 flRect(out,0,0,FL_W,FL_H,FL_RGB(0x4e,0xc0,0xca),1);
 for(int i=0;i<5;i++)flDrawCloud(out,&g->clouds[i]);
 flDrawDome(out,22,FL_FLOOR_Y,34,40,FL_RGB(0x9e,0xe4,0xcb));
 flDrawDome(out,108,FL_FLOOR_Y,40,48,FL_RGB(0x9e,0xe4,0xcb));
 static const int heights[9]={22,30,18,34,26,40,24,32,20};
 double cam=g->camera;
 int shift=(int)fmod(floor(cam*0.18),162.0);if(shift<0)shift+=162;
 for(int pass=0;pass<2;pass++)for(int i=0;i<9;i++){
  int bx=i*18-shift+pass*162;
  if(bx>FL_W+4||bx+15<-4)continue;
  int bh=heights[i],by=FL_FLOOR_Y-bh;
  flRect(out,bx,by,15,bh,FL_RGB(0x8b,0xd6,0xbb),1);
  flRect(out,bx,by,15,2,FL_RGB(0xa9,0xea,0xd4),1);
  for(int wy=by+5;wy<FL_FLOOR_Y-3;wy+=6)
   for(int wx=bx+3;wx<bx+13;wx+=5)flRect(out,wx,wy,2,3,FL_RGB(0x76,0xc7,0xac),1);
 }
 double off=fmod(cam*0.42,32.0);if(off<0)off+=32.0;
 for(int i=-1;i<6;i++)flDrawBush(out,(int)round(i*32.0-off),i+7);
}
static inline void flDrawGround(const FLGame *g,uint8_t *out) {
 int y=FL_FLOOR_Y;
 flRect(out,0,y,FL_W,FL_GROUND_H,FL_RGB(0xde,0xd8,0x95),1);
 flRect(out,0,y,FL_W,1,FL_RGB(0x8b,0xe3,0x5a),1);
 flRect(out,0,y+1,FL_W,2,FL_RGB(0x72,0xcf,0x45),1);
 flRect(out,0,y+3,FL_W,1,FL_RGB(0x4f,0x9c,0x2e),1);
 int cam=(int)floor(g->camera);
 int tuftOff=((cam%12)+12)%12;
 for(int x=-12;x<FL_W+12;x+=12){
  flRect(out,x-tuftOff+3,y+1,2,1,FL_RGB(0x8b,0xe3,0x5a),1);
  flRect(out,x-tuftOff+8,y+2,2,1,FL_RGB(0x8b,0xe3,0x5a),1);
 }
 int off=((cam%16)+16)%16;
 for(int x=-16;x<FL_W+32;x+=16){
  int sx=x-off;
  for(int r=0;r<26;r++)flRect(out,sx-(r*8)/26,y+6+r,3,1,FL_RGB(0xd1,0xc9,0x7d),1);
 }
}

/* Three-frame 20x15 original bird sprite, nearest-neighbour rotated. */
static const char *const flBirdFrames[3][15]={
 {"....................","........OOOO........",".....OOOYYYYOOO.....","..OOOYHHHHYOWWWO....",".OYYYOOOOHOWWWBOO...","ODYYOGGGGOOWWBBOOOOO","ODYOFFFFGGOWWWOOKLLK","ODYGGFFGGGOOOOOKKLKK","ODYGGGGGGGOCCYOKKKKK","ODYOGGGGGOEEEYOKRRRR",".OYYOOOOOEEEEDOKRROO","..OOOYEEEEEEDDDOOO..",".....OOOYYDDOOO.....","........OOOO........","...................."},
 {"....................","........OOOO........",".....OOOYYYYOOO.....","..OOOYHHHHYOWWWO....",".OYYYHHHHHOWWWBOO...","ODYYYHHHHHOWWBBOOOOO","ODYYOOOOOOOWWWOOKLLK","ODYOFFFFGGOOOOOKKLKK","ODYGFFFFGGOCCYOKKKKK","ODYGGGGGGGOEEYOKRRRR",".OYYOGGGGOEEEDOKRROO","..OOOOOOOEEEDDDOOO..",".....OOOYYDDOOO.....","........OOOO........","...................."},
 {"....................","........OOOO........",".....OOOYYYYOOO.....","..OOOYHHHHYOWWWO....",".OYYYHHHHHOWWWBOO...","ODYYYHHHHHOWWBBOOOOO","ODYHHHHHHYOWWWOOKLLK","ODYOOOOOYYOOOOKKLKK","ODYOFFFFGOECCYOKKKKK","ODYGGFFGGGOEEYOKRRRR",".OYYGGGGGGOEEDOKRROO","..OOOOOOOOEEDDDOOO..",".....OOOYYDDOOO.....","........OOOO........","...................."}
};
static inline uint32_t flBirdColor(char ch) {
 switch(ch){
  case 'O': return FL_RGB(0x5a,0x34,0x0a);
  case 'Y': return FL_RGB(0xff,0xd6,0x3a);
  case 'H': return FL_RGB(0xff,0xf0,0x8a);
  case 'D': return FL_RGB(0xe3,0x9b,0x17);
  case 'E': return FL_RGB(0xff,0xf7,0xd6);
  case 'W': return FL_RGB(0xff,0xff,0xff);
  case 'B': return FL_RGB(0x1b,0x1b,0x1b);
  case 'K': return FL_RGB(0xff,0x8c,0x1a);
  case 'R': return FL_RGB(0xd6,0x5a,0x0a);
  case 'L': return FL_RGB(0xff,0xc4,0x64);
  case 'G': return FL_RGB(0xff,0xe0,0x66);
  case 'F': return FL_RGB(0xff,0xf7,0xbe);
  case 'C': return FL_RGB(0xff,0x96,0x6e);
  default: return 0xffffffffu;
 }
}
static inline void flDrawBird(uint8_t *out,const FLGame *g,int frame) {
 if(frame<0||frame>2)frame=0;
 double bx=g->bird.x,by=g->bird.y,rot=g->bird.rot;
 double cs=cos(rot),sn=sin(rot);
 int cx=(int)floor(bx),cy=(int)floor(by);
 for(int py=cy-17;py<=cy+17;py++)for(int px=cx-17;px<=cx+17;px++){
  if(px<0||px>=FL_W||py<0||py>=FL_H)continue;
  double dx=((double)px+0.5)-bx,dy=((double)py+0.5)-by;
  double ox=dx*cs+dy*sn,oy=-dx*sn+dy*cs;
  int sx=(int)floor(ox+10.0),sy=(int)floor(oy+7.0);
  if(sx<0||sx>=20||sy<0||sy>=15)continue;
  char ch=flBirdFrames[frame][sy][sx];if(ch=='.')continue;
  uint32_t col=flBirdColor(ch);if(col==0xffffffffu&&ch!='W')continue;
  flPut(out,px,py,col,1.0);
 }
}

static inline void flDrawParticles(uint8_t *out,const FLGame *g) {
 for(int i=0;i<g->particleCount;i++){
  const FLParticle *p=&g->particles[i];
  double a=flClamp(p->life/(p->max>0?p->max:1.0),0.0,1.0);
  if(a<=0.0)continue;
  if(p->isText)flText(out,"+1",(int)round(p->x),(int)round(p->y),1,1,p->color,p->shadow,1,a);
  else {int s=p->size>0?p->size:2;flRect(out,(int)round(p->x),(int)round(p->y),s,s,p->color,a);}
 }
}

static inline void flDrawHud(uint8_t *out,const FLGame *g) {
 char buf[32];
 uint32_t white=FL_RGB(0xff,0xff,0xff),shadow=FL_RGB(0x1c,0x3f,0x4a);
 snprintf(buf,sizeof buf,"%d",g->score);
 flText(out,buf,72,14,3,1,white,shadow,2,1.0);
 snprintf(buf,sizeof buf,"BEST %d",g->best);
 int tw=flTextWidth(buf,1);
 flRect(out,4,4,tw+5,11,FL_RGB(0,0,0),0.22);
 flText(out,buf,6,6,1,0,white,shadow,1,1.0);
}
static inline void flDrawReady(uint8_t *out,const FLGame *g) {
 char buf[40];
 uint32_t white=FL_RGB(0xff,0xff,0xff),shadow=FL_RGB(0x1c,0x3f,0x4a);
 flText(out,"FLAPPY",72,36,2,1,white,shadow,2,1.0);
 flText(out,"BIRD",72,58,2,1,FL_RGB(0xff,0xe0,0x66),shadow,1,1.0);
 flRect(out,18,164,108,16,FL_RGB(0x10,0x30,0x3c),0.38);
 int pulse=sin(g->time*5.0)>-0.3;
 flText(out,"TAP OR SPACE",72,168,1,1,pulse?white:FL_RGB(0xff,0xe0,0x66),shadow,1,1.0);
 flText(out,"TO FLAP",72,186,1,1,white,shadow,1,1.0);
 snprintf(buf,sizeof buf,"BEST: %d",g->best);
 flText(out,buf,72,207,1,1,FL_RGB(0x12,0x44,0x52),FL_RGB(0xbf,0xf0,0xee),1,1.0);
}

enum { FL_MEDAL_NONE=0, FL_MEDAL_BRONZE, FL_MEDAL_SILVER, FL_MEDAL_GOLD, FL_MEDAL_PLATINUM };
static inline int flMedalForScore(int score) {
 if(score>=40)return FL_MEDAL_PLATINUM;
 if(score>=25)return FL_MEDAL_GOLD;
 if(score>=10)return FL_MEDAL_SILVER;
 if(score>=3)return FL_MEDAL_BRONZE;
 return FL_MEDAL_NONE;
}
static inline void flPixelCircle(uint8_t *out,int cx,int cy,int r,uint32_t color) {
 for(int dy=-r;dy<=r;dy++){
  int rr=r*r-dy*dy;if(rr<0)continue;
  int w=(int)floor(sqrt((double)rr));
  flRect(out,cx-w,cy+dy,w*2+1,1,color,1);
 }
}
static inline void flPanel(uint8_t *out,int x,int y,int w,int h,uint32_t fill,uint32_t outline) {
 flRect(out,x+3,y+3,w,h,FL_RGB(0,0,0),0.28);
 flRect(out,x,y,w,h,outline,1);
 flRect(out,x+2,y+2,w-4,h-4,fill,1);
}
static inline void flDrawOver(uint8_t *out,const FLGame *g) {
 char buf[40];
 uint32_t white=FL_RGB(0xff,0xff,0xff);
 flRect(out,0,0,FL_W,FL_H,FL_RGB(0x0a,0x1e,0x28),0.38);
 flPanel(out,12,64,120,138,FL_RGB(0xf7,0xf0,0xd2),FL_RGB(0x6b,0x4a,0x14));
 flRect(out,14,66,116,1,FL_RGB(0xff,0xfb,0xe8),1);
 flPanel(out,16,54,112,18,FL_RGB(0xf2,0xa2,0x1c),FL_RGB(0x7a,0x4a,0x14));
 flText(out,"GAME OVER",72,56,2,1,FL_RGB(0xff,0xfb,0xe8),FL_RGB(0x8a,0x4a,0x05),1,1.0);
 flText(out,"SCORE",22,82,1,0,FL_RGB(0x8a,0x5a,0x20),0,0,1.0);
 snprintf(buf,sizeof buf,"%d",g->score);
 flText(out,buf,122,78,2,2,FL_RGB(0x3a,0x27,0x12),0,0,1.0);
 flText(out,"BEST",22,100,1,0,FL_RGB(0x8a,0x5a,0x20),0,0,1.0);
 snprintf(buf,sizeof buf,"%d",g->best);
 flText(out,buf,122,96,2,2,FL_RGB(0x3a,0x27,0x12),0,0,1.0);
 int medal=flMedalForScore(g->score);
 if(medal){
  uint32_t dark=0,mid=0,light=0;const char *name="";
  switch(medal){
   case FL_MEDAL_PLATINUM: dark=FL_RGB(0x55,0x7c,0x96);mid=FL_RGB(0x9d,0xc2,0xda);light=FL_RGB(0xee,0xf7,0xff);name="PLATINUM";break;
   case FL_MEDAL_GOLD: dark=FL_RGB(0xa8,0x74,0x0d);mid=FL_RGB(0xff,0xd2,0x3f);light=FL_RGB(0xff,0xf3,0xa8);name="GOLD";break;
   case FL_MEDAL_SILVER: dark=FL_RGB(0x78,0x83,0x8d);mid=FL_RGB(0xc4,0xce,0xd6);light=FL_RGB(0xf4,0xf7,0xfa);name="SILVER";break;
   default: dark=FL_RGB(0x7f,0x43,0x19);mid=FL_RGB(0xc9,0x7b,0x43);light=FL_RGB(0xff,0xd0,0xa6);name="BRONZE";break;
  }
  flPixelCircle(out,72,128,9,dark);
  flPixelCircle(out,72,128,7,mid);
  flPixelCircle(out,70,126,3,light);
  flRect(out,68,124,2,2,white,1.0);
  flText(out,name,72,141,1,1,FL_RGB(0x6b,0x4a,0x14),0,0,1.0);
 } else {
  flText(out,"SCORE 3 TO GET",72,121,1,1,FL_RGB(0x8a,0x5a,0x20),0,0,1.0);
  flText(out,"A MEDAL",72,131,1,1,FL_RGB(0x8a,0x5a,0x20),0,0,1.0);
 }
 if(g->newBest)flText(out,"NEW BEST!",72,154,1,1,FL_RGB(0xd4,0x3b,0x2a),FL_RGB(0x7a,0x1a,0x10),1,1.0);
 flText(out,"TAP OR SPACE",72,170,1,1,FL_RGB(0x6d,0x4a,0x1a),0,0,1.0);
 flText(out,"TO PLAY AGAIN",72,180,1,1,FL_RGB(0x6d,0x4a,0x1a),0,0,1.0);
}

static inline void flRender(const FLGame *g,uint8_t *out) {
 if(!g||!out)return;
 flDrawBackground(g,out);
 for(int i=0;i<g->pipeCount;i++)flDrawPipe(out,&g->pipes[i]);
 flDrawGround(g,out);
 int frame=(g->phase==FL_PHASE_DYING||g->phase==FL_PHASE_OVER)?1:((int)floor(g->time*11.0)%3);
 if(frame<0)frame=0;
 flDrawBird(out,g,frame);
 flDrawParticles(out,g);
 if(g->phase==FL_PHASE_PLAYING||g->phase==FL_PHASE_DYING)flDrawHud(out,g);
 if(g->phase==FL_PHASE_READY)flDrawReady(out,g);
 else if(g->phase==FL_PHASE_OVER&&g->overShown)flDrawOver(out,g);
 if(g->phase==FL_PHASE_DYING&&g->stateTime<0.07)flRect(out,0,0,FL_W,FL_H,FL_RGB(0xff,0xff,0xff),0.55);
}
#endif

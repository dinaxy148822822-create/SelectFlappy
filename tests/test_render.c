#include "../Render.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

enum { PIXELS = FL_W*FL_H*4, GUARD = 64 };

static void checkPixel(const uint8_t *out,int x,int y,uint32_t rgb){
 const uint8_t *p=out+((size_t)y*FL_W+(size_t)x)*4;
 if(!(p[0]==((rgb>>16)&255u)&&p[1]==((rgb>>8)&255u)&&p[2]==(rgb&255u)&&p[3]==255u)){
  fprintf(stderr,"pixel (%d,%d) is %02x%02x%02x%02x, expected %06x\n",x,y,p[0],p[1],p[2],p[3],(unsigned)rgb);
 }
 assert(p[0]==((rgb>>16)&255u)&&p[1]==((rgb>>8)&255u)&&p[2]==(rgb&255u)&&p[3]==255u);
}
static int countColor(const uint8_t *out,int x0,int y0,int x1,int y1,uint32_t rgb){
 int n=0;
 for(int y=y0;y<y1;y++){
  for(int x=x0;x<x1;x++){
   const uint8_t *p=out+((size_t)y*FL_W+(size_t)x)*4;
   if(p[0]==((rgb>>16)&255u)&&p[1]==((rgb>>8)&255u)&&p[2]==(rgb&255u))n++;
  }
 }
 return n;
}
static int countColorRaw(const uint8_t *canvas,int pixels,uint32_t rgb){
 int n=0;
 for(int i=0;i<pixels;i++){
  const uint8_t *p=canvas+i*4;
  if(p[0]==((rgb>>16)&255u)&&p[1]==((rgb>>8)&255u)&&p[2]==(rgb&255u))n++;
 }
 return n;
}
static void checkFrame(const uint8_t *buf){
 const uint8_t *guard=buf+PIXELS;
 for(int i=0;i<GUARD;i++)assert(guard[i]==0xA5);
 for(int i=3;i<PIXELS;i+=4)assert(buf[i]==255);
}
static uint32_t nextRng(uint32_t *state){
 uint32_t x=*state;x^=x<<13;x^=x>>17;x^=x<<5;*state=x;return x;
}
static void checkGlyphs(void){
 const char *required="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/!.-?";
 for(const char *p=required;*p;p++){
  const char *bits=flGlyph(*p);assert(bits&&strlen(bits)==35);
  for(int i=0;i<35;i++)assert(bits[i]=='0'||bits[i]=='1');
 }
 assert(flGlyph(' ')==NULL&&flGlyph('a')==NULL&&flGlyph('@')==NULL&&flGlyph('\0')==NULL);
 for(char a='A';a<='Z';a++)assert(flGlyph(a)!=flGlyph(a=='Z'?'A':(char)(a+1)));
 assert(flTextWidth("ABC",2)==34);
 assert(flTextWidth("A",1)==5);
 assert(flTextWidth("",2)==0);
 assert(flTextWidth(NULL,1)==0);
}
static void checkMedals(void){
 assert(flMedalForScore(-5)==FL_MEDAL_NONE);
 assert(flMedalForScore(0)==FL_MEDAL_NONE);
 assert(flMedalForScore(2)==FL_MEDAL_NONE);
 assert(flMedalForScore(3)==FL_MEDAL_BRONZE);
 assert(flMedalForScore(9)==FL_MEDAL_BRONZE);
 assert(flMedalForScore(10)==FL_MEDAL_SILVER);
 assert(flMedalForScore(24)==FL_MEDAL_SILVER);
 assert(flMedalForScore(25)==FL_MEDAL_GOLD);
 assert(flMedalForScore(39)==FL_MEDAL_GOLD);
 assert(flMedalForScore(40)==FL_MEDAL_PLATINUM);
 assert(flMedalForScore(1000)==FL_MEDAL_PLATINUM);
}
static void checkTextDrawing(void){
 static uint8_t canvas[FL_W*FL_H*4];
 memset(canvas,0,sizeof canvas);
 flText(canvas,"A",10,10,1,0,FL_RGB(0xff,0,0),0,0,1.0);
 assert(countColorRaw(canvas,FL_W*FL_H,FL_RGB(0xff,0,0))==18);
 checkPixel(canvas,11,10,FL_RGB(0xff,0,0));
 {const uint8_t *p=canvas+(10*FL_W+10)*4;assert(p[0]==0&&p[1]==0&&p[2]==0&&p[3]==0);}
 memset(canvas,0,sizeof canvas);
 flText(canvas,"A",72,100,2,1,FL_RGB(0,255,0),0,0,1.0);
 /* Scale 2, centered: total width 10, so the glyph starts at x=67. */
 assert(countColorRaw(canvas,FL_W*FL_H,FL_RGB(0,255,0))==18*4);
 checkPixel(canvas,69,100,FL_RGB(0,255,0));
 checkPixel(canvas,70,100,FL_RGB(0,255,0));
 {const uint8_t *p=canvas+(100*FL_W+68)*4;assert(p[0]==0&&p[1]==0&&p[2]==0&&p[3]==0);}
 assert(countColor(canvas,0,0,FL_W,FL_H,FL_RGB(255,255,255))==0);
 memset(canvas,0,sizeof canvas);
 flText(canvas,"A",10,10,1,0,FL_RGB(0xff,0,0),FL_RGB(0,0,255),1,1.0);
 assert(countColorRaw(canvas,FL_W*FL_H,FL_RGB(0xff,0,0))==18);
 int blue=countColorRaw(canvas,FL_W*FL_H,FL_RGB(0,0,255));
 assert(blue>0&&blue<=18);
 memset(canvas,0,sizeof canvas);
 flText(canvas,"A",10,10,1,2,FL_RGB(0xff,0,0),0,0,0.5);
 /* Right-aligned text at semi-transparency blends over transparent black. */
 assert(countColorRaw(canvas,FL_W*FL_H,FL_RGB(128,0,0))==18);
 /* Missing and NULL strings are safe no-ops. */
 flText(canvas,NULL,0,0,1,0,FL_RGB(0xff,0,0),0,0,1.0);
 flText(canvas,"",0,0,1,0,FL_RGB(0xff,0,0),0,0,1.0);
 assert(countColorRaw(canvas,FL_W*FL_H,FL_RGB(0xff,0,0))==0);
}
static void checkReadyFrame(uint8_t *buf,uint8_t *other){
 FLGame g;flGameNew(&g,42);
 memset(buf,0xCC,PIXELS);memset(buf+PIXELS,0xA5,GUARD);
 flRender(&g,buf);checkFrame(buf);
 /* Sky above the clouds and the striped ground at the bottom. */
 checkPixel(buf,0,0,FL_RGB(0x4e,0xc0,0xca));
 checkPixel(buf,FL_W-1,0,FL_RGB(0x4e,0xc0,0xca));
 checkPixel(buf,0,FL_FLOOR_Y,FL_RGB(0x8b,0xe3,0x5a));
 checkPixel(buf,FL_W-1,FL_FLOOR_Y,FL_RGB(0x8b,0xe3,0x5a));
 checkPixel(buf,0,FL_FLOOR_Y+1,FL_RGB(0x72,0xcf,0x45));
 checkPixel(buf,0,FL_FLOOR_Y+3,FL_RGB(0x4f,0x9c,0x2e));
 checkPixel(buf,0,FL_FLOOR_Y+6,FL_RGB(0xd1,0xc9,0x7d));
 checkPixel(buf,FL_W-1,FL_H-1,FL_RGB(0xde,0xd8,0x95));
 /* Bird sprite: original yellow body pixels around the bird position. */
 assert(countColor(buf,20,90,70,135,FL_RGB(0xff,0xd6,0x3a))>10);
 /* READY title "FLAPPY" in white, 83 lit glyph pixels at 2x scale. */
 assert(countColor(buf,0,36,FL_W,50,FL_RGB(255,255,255))==83*4);
 /* Same state renders byte-identically. */
 memset(other,0x11,PIXELS);memset(other+PIXELS,0xA5,GUARD);
 flRender(&g,other);checkFrame(other);
 assert(memcmp(buf,other,PIXELS)==0);
 /* The READY screen changes over time because the clouds drift and bob. */
 FLGame later=g;for(int i=0;i<30;i++)flUpdate(&later,1.0/60.0);
 flRender(&later,other);assert(memcmp(buf,other,PIXELS)!=0);
 /* Invalid arguments are ignored. */
 uint8_t *before=malloc(PIXELS);assert(before);memcpy(before,buf,PIXELS);
 flRender(NULL,buf);assert(memcmp(buf,before,PIXELS)==0);
 memset(buf,0xCC,PIXELS);memset(buf+PIXELS,0xA5,GUARD);
 flRender(&g,NULL);
 for(int i=0;i<PIXELS;i++)assert(buf[i]==0xCC);
 for(int i=0;i<GUARD;i++)assert(buf[PIXELS+i]==0xA5);
 free(before);
}
static void checkPipeAndHud(uint8_t *buf,uint8_t *other){
 FLGame g;flGameNew(&g,7);flPrimaryAction(&g);
 g.events=0;g.particleCount=0;g.pipeCount=1;
 g.pipes[0]=(FLPipe){20.0,60.0,66.0,126.0,0};
 g.bird.rot=0.0;g.bird.vy=0.0;g.bird.y=112.0;
 /* Keep the camera still so only pipes and HUD can differ. */
 flRender(&g,buf);checkFrame(buf);
 /* Top pipe body left edge: first gradient column and dark outline row. */
 checkPixel(buf,20,20,FL_RGB(0x24,0x4a,0x10));
 checkPixel(buf,20,0,FL_RGB(0x24,0x4a,0x10));
 checkPixel(buf,45,20,FL_RGB(0x24,0x4a,0x10));
 checkPixel(buf,19,20,FL_RGB(0x4e,0xc0,0xca));
 checkPixel(buf,46,20,FL_RGB(0x4e,0xc0,0xca));
 /* Top cap overhangs the body by 4 px on both sides. */
 checkPixel(buf,16,50,FL_RGB(0x24,0x4a,0x10));
 checkPixel(buf,49,50,FL_RGB(0x24,0x4a,0x10));
 checkPixel(buf,15,50,FL_RGB(0x4e,0xc0,0xca));
 checkPixel(buf,50,50,FL_RGB(0x4e,0xc0,0xca));
 /* The gap between the caps stays open sky. */
 checkPixel(buf,32,80,FL_RGB(0x4e,0xc0,0xca));
 /* Bottom cap and body. */
 checkPixel(buf,16,130,FL_RGB(0x24,0x4a,0x10));
 checkPixel(buf,20,130,FL_RGB(0x3d,0x75,0x1d));
 checkPixel(buf,20,150,FL_RGB(0x24,0x4a,0x10));
 /* Score and best are painted only in the top 40 rows. */
 FLGame a=g,b=g;a.score=0;a.best=0;b.score=12;b.best=7;
 memset(other,0x00,PIXELS);flRender(&a,other);
 uint8_t *second=malloc(PIXELS+GUARD);assert(second);memset(second,0x00,PIXELS);memset(second+PIXELS,0xA5,GUARD);
 flRender(&b,second);checkFrame(second);
 int hudDiff=0;for(int y=0;y<40;y++)for(int x=0;x<FL_W;x++)if(memcmp(other+((size_t)y*FL_W+x)*4,second+((size_t)y*FL_W+x)*4,4))hudDiff++;
 assert(hudDiff>40);
 assert(memcmp(other+40*FL_W*4,second+40*FL_W*4,(FL_H-40)*FL_W*4)==0);
 free(second);
}
static void checkOverPanel(uint8_t *buf){
 static const struct { int score; uint32_t mid; } cases[]={
  {50,FL_RGB(0x9d,0xc2,0xda)},
  {25,FL_RGB(0xff,0xd2,0x3f)},
  {10,FL_RGB(0xc4,0xce,0xd6)},
  {3,FL_RGB(0xc9,0x7b,0x43)},
  {2,FL_RGB(0xf7,0xf0,0xd2)},
 };
 for(size_t i=0;i<sizeof cases/sizeof cases[0];i++){
  FLGame g;flGameNew(&g,55);
  g.phase=FL_PHASE_OVER;g.overShown=1;g.stateTime=1.0;
  g.score=cases[i].score;g.best=50;g.pipeCount=0;g.particleCount=0;
  g.bird.y=FL_FLOOR_Y-4.0;g.bird.vy=0.0;g.bird.rot=FL_HALF_PI;
  g.newBest=(cases[i].score==50);
  flRender(&g,buf);checkFrame(buf);
  /* Cream panel interior; the medal disc (or its absence) at (78,128). */
  checkPixel(buf,20,195,FL_RGB(0xf7,0xf0,0xd2));
  checkPixel(buf,20,75,FL_RGB(0xf7,0xf0,0xd2));
  checkPixel(buf,78,128,cases[i].mid);
  /* Title banner is orange with a dark outline. */
  checkPixel(buf,16,60,FL_RGB(0x7a,0x4a,0x14));
  checkPixel(buf,18,60,FL_RGB(0xf2,0xa2,0x1c));
 }
 /* Without overShown the field stays clean: no panel at (20,195). */
 FLGame g;flGameNew(&g,55);g.phase=FL_PHASE_OVER;g.overShown=0;g.score=50;g.pipeCount=0;g.bird.y=220;g.bird.rot=FL_HALF_PI;
 flRender(&g,buf);checkFrame(buf);
 uint8_t *p=buf+((size_t)195*FL_W+20)*4;
 assert(p[0]!=0xf7||p[1]!=0xf0||p[2]!=0xd2);
}
static void checkDyingFlash(uint8_t *buf){
 FLGame g;flGameNew(&g,3);
 g.phase=FL_PHASE_DYING;g.stateTime=0.0;g.pipeCount=0;g.particleCount=0;g.bird.y=112.0;g.bird.rot=0.0;
 flRender(&g,buf);checkFrame(buf);
 checkPixel(buf,0,0,FL_RGB(0xaf,0xe3,0xe7));
 g.stateTime=0.07;g.time=0.5;
 flRender(&g,buf);checkFrame(buf);
 checkPixel(buf,0,0,FL_RGB(0x4e,0xc0,0xca));
}
static void checkStress(uint8_t *buf){
 FLGame g;flGameNew(&g,7);
 uint32_t rng=987654321u;
 int rendered=0;
 for(int i=0;i<2000;i++){
  uint32_t r=nextRng(&rng);
  if(g.phase==FL_PHASE_READY||(g.phase==FL_PHASE_OVER&&g.stateTime>0.5))flPrimaryAction(&g);
  else if(g.phase==FL_PHASE_PLAYING&&(r%45)==0)flPrimaryAction(&g);
  flUpdate(&g,1.0/120.0);g.events=0;
  if((i%5)==0){
   memset(buf,0xCC,PIXELS);memset(buf+PIXELS,0xA5,GUARD);
   flRender(&g,buf);checkFrame(buf);rendered++;
   assert(flGameValid(&g));
  }
 }
 assert(rendered>=400);
 /* A large camera offset must wrap the parallax cleanly on every phase. */
 g.camera=1.0e6;g.phase=FL_PHASE_PLAYING;g.pipeCount=0;g.particleCount=0;g.overShown=0;
 memset(buf,0xCC,PIXELS);memset(buf+PIXELS,0xA5,GUARD);
 flRender(&g,buf);checkFrame(buf);
 (void)countColorRaw;
}
int main(void){
 checkGlyphs();checkMedals();checkTextDrawing();
 uint8_t *buf=malloc(PIXELS+GUARD);uint8_t *other=malloc(PIXELS+GUARD);
 assert(buf&&other);
 checkReadyFrame(buf,other);
 checkPipeAndHud(buf,other);
 checkOverPanel(buf);
 checkDyingFlash(buf);
 checkStress(buf);
 free(buf);free(other);
 puts("PASS: 144x256 RGBA renderer, original glyphs, background, pipes, bird, HUD, medals, flash, guards and stress frames.");
 return 0;
}

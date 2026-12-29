#ifndef SELECTFLAPPY_GAME_H
#define SELECTFLAPPY_GAME_H
#include <stdint.h>
#include <string.h>
#include <math.h>
// Independent, asset-free one-button flying game logic. Original rules and
// constants; no gauges, textures, sounds or code from any commercial game.
#define FL_GAME_MAGIC 0x464C4150u /* "FLAP" */
#define FL_W 144
#define FL_H 256
#define FL_GROUND_H 32
#define FL_FLOOR_Y (FL_H - FL_GROUND_H)
#define FL_HALF_PI 1.57079632679489661923
#define FL_MAX_PIPES 8
#define FL_MAX_PARTICLES 32
enum { FL_PHASE_READY=0, FL_PHASE_PLAYING=1, FL_PHASE_DYING=2, FL_PHASE_OVER=3 };
enum { FL_EV_FLAP=1u<<0, FL_EV_SCORE=1u<<1, FL_EV_HIT=1u<<2, FL_EV_DIE=1u<<3 };
enum { FL_GRAVITY_NUM=165, FL_GRAVITY_DEN=1000 };
#define FL_GRAVITY 0.165
#define FL_FLAP_VY -3.0
#define FL_MAX_FALL 4.8
#define FL_PIPE_W 26
#define FL_CAP_H 12
#define FL_CAP_OVER 4
#define FL_PIPE_EVERY 108
#define FL_BASE_SPEED 1.05
#define FL_MAX_SPEED 1.55
#define FL_BIRD_X 40
typedef struct { double x,y,vy,rot; } FLBird;
typedef struct { double x,top,gap,bot; int scored; } FLPipe;
typedef struct { double x,y,vx,vy,life,max; int size,isText; uint32_t color,shadow; } FLParticle;
typedef struct { double x,y,u,v; } FLCloud;
typedef struct {
 uint32_t magic,rng;
 int phase,score,best;
 double time,stateTime,camera;
 int overShown,newBest;
 unsigned events;
 FLBird bird;
 FLPipe pipes[FL_MAX_PIPES];
 int pipeCount;
 FLParticle particles[FL_MAX_PARTICLES];
 int particleCount;
 FLCloud clouds[5];
} FLGame;

static inline uint32_t flRnd(FLGame *g) {
 uint32_t x=g->rng?g->rng:1u;
 x^=x<<13; x^=x>>17; x^=x<<5;
 g->rng=x;
 return x;
}
static inline double flRand01(FLGame *g) { return (double)(flRnd(g)>>8)/16777216.0; }
static inline double flMin(double a,double b) { return a<b?a:b; }
static inline double flMax(double a,double b) { return a>b?a:b; }
static inline double flClamp(double v,double lo,double hi) { return v<lo?lo:(v>hi?hi:v); }
static inline double flCurrentSpeed(const FLGame *g) { return flMin(FL_MAX_SPEED,FL_BASE_SPEED+g->score*0.014); }
static inline double flCurrentGap(const FLGame *g) { return flMax(56.0,66.0-g->score*0.35); }

static inline int flGameValid(const FLGame *g) {
 if(!g||g->magic!=FL_GAME_MAGIC)return 0;
 if(g->phase<FL_PHASE_READY||g->phase>FL_PHASE_OVER)return 0;
 if(g->pipeCount<0||g->pipeCount>FL_MAX_PIPES)return 0;
 if(g->particleCount<0||g->particleCount>FL_MAX_PARTICLES)return 0;
 if(g->score<0||g->best<0)return 0;
 if(!isfinite(g->time)||!isfinite(g->stateTime)||!isfinite(g->camera))return 0;
 if(!isfinite(g->bird.x)||!isfinite(g->bird.y)||!isfinite(g->bird.vy)||!isfinite(g->bird.rot))return 0;
 for(int i=0;i<g->pipeCount;i++){
  const FLPipe *p=&g->pipes[i];
  if(!isfinite(p->x)||!isfinite(p->top)||!isfinite(p->gap)||!isfinite(p->bot))return 0;
  if(p->gap<50.0||p->gap>70.0)return 0;
  if(p->top<0.0||p->bot>FL_FLOOR_Y||fabs((p->top+p->gap)-p->bot)>1e-6)return 0;
 }
 for(int i=0;i<g->particleCount;i++){
  const FLParticle *p=&g->particles[i];
  if(!isfinite(p->x)||!isfinite(p->y)||!isfinite(p->life)||!isfinite(p->max))return 0;
 }
 return 1;
}
static inline void flReset(FLGame *g) {
 g->phase=FL_PHASE_READY; g->score=0;
 g->time=0.0; g->stateTime=0.0; g->camera=0.0;
 g->overShown=0; g->newBest=0; g->events=0;
 g->bird.x=FL_BIRD_X; g->bird.y=112.0; g->bird.vy=0.0; g->bird.rot=0.0;
 g->pipeCount=0; g->particleCount=0;
}
static inline void flGameNew(FLGame *g,uint32_t seed) {
 memset(g,0,sizeof *g);
 g->magic=FL_GAME_MAGIC; g->rng=seed?seed:1u;
 g->clouds[0]=(FLCloud){8,26,1,0.10};
 g->clouds[1]=(FLCloud){82,20,1,0.13};
 g->clouds[2]=(FLCloud){112,52,1,0.08};
 g->clouds[3]=(FLCloud){44,82,1,0.11};
 g->clouds[4]=(FLCloud){126,96,1,0.09};
 flReset(g);
}
static inline FLPipe flMakePipe(FLGame *g,double x) {
 FLPipe p; memset(&p,0,sizeof p);
 p.x=x; p.gap=flCurrentGap(g);
 double minTop=22.0, maxTop=FL_FLOOR_Y-p.gap-22.0;
 p.top=round(minTop+flRand01(g)*(maxTop-minTop));
 p.bot=p.top+p.gap; p.scored=0;
 return p;
}
static inline void flAddParticle(FLGame *g,FLParticle p) {
 if(g->particleCount>=FL_MAX_PARTICLES)return;
 g->particles[g->particleCount++]=p;
}
static inline void flSpawnFeathers(FLGame *g) {
 static const uint32_t colors[2]={0xffffffffu,0xffffe066u};
 for(int i=0;i<3;i++){
  FLParticle p; memset(&p,0,sizeof p);
  p.x=g->bird.x-8.0; p.y=g->bird.y+3.0+flRand01(g)*5.0;
  p.vx=-0.7-flRand01(g)*0.7; p.vy=0.1+flRand01(g)*0.4;
  p.life=0.35+flRand01(g)*0.25; p.max=0.6;
  p.size=flRand01(g)<0.5?1:2; p.color=colors[i==0?0:1];
  flAddParticle(g,p);
 }
}
static inline void flSpawnScorePop(FLGame *g) {
 FLParticle p; memset(&p,0,sizeof p);
 p.isText=1;
 p.x=g->bird.x+8.0; p.y=g->bird.y-14.0;
 p.vx=0.1; p.vy=-0.55; p.life=0.7; p.max=0.7;
 p.color=0xffffffffu; p.shadow=0xff1c3f4au;
 flAddParticle(g,p);
}
static inline void flFlap(FLGame *g) {
 if(g->phase!=FL_PHASE_PLAYING)return;
 g->bird.vy=FL_FLAP_VY;
 g->events|=FL_EV_FLAP;
 flSpawnFeathers(g);
}
static inline void flStartGame(FLGame *g) {
 g->phase=FL_PHASE_PLAYING; g->stateTime=0.0; g->overShown=0;
 g->score=0; g->newBest=0; g->pipeCount=0; g->particleCount=0;
 g->bird.y=112.0; g->bird.vy=0.0; g->bird.rot=0.0;
 g->pipes[g->pipeCount++]=flMakePipe(g,FL_W+16.0);
 g->pipes[g->pipeCount++]=flMakePipe(g,FL_W+16.0+FL_PIPE_EVERY);
 flFlap(g);
}
static inline void flPrimaryAction(FLGame *g) {
 if(g->phase==FL_PHASE_READY){flStartGame(g);return;}
 if(g->phase==FL_PHASE_PLAYING){flFlap(g);return;}
 if(g->phase==FL_PHASE_OVER){if(g->stateTime>0.45)flReset(g);return;}
}
static inline void flDie(FLGame *g,int onGround) {
 if(g->phase!=FL_PHASE_PLAYING)return;
 g->phase=FL_PHASE_DYING; g->stateTime=0.0;
 g->events|=FL_EV_HIT|FL_EV_DIE;
 g->bird.vy=onGround?0.0:-1.4;
 static const uint32_t colors[3]={0xffffd63au,0xffff8c1au,0xffffffffu};
 for(int i=0;i<9;i++){
  FLParticle p; memset(&p,0,sizeof p);
  p.x=g->bird.x+(flRand01(g)*8.0-4.0); p.y=g->bird.y+(flRand01(g)*8.0-4.0);
  p.vx=flRand01(g)*1.6-0.8; p.vy=-flRand01(g)*1.3-0.2;
  p.life=0.45+flRand01(g)*0.3; p.max=0.75;
  p.size=flRand01(g)<0.5?1:2; p.color=colors[i%3];
  flAddParticle(g,p);
 }
 if(g->score>g->best){g->best=g->score;g->newBest=1;}
}
static inline int flBirdHits(const FLBird *b,double rx0,double ry0,double rx1,double ry1) {
 double bx0=b->x-5.0,bx1=b->x+5.0,by0=b->y-4.0,by1=b->y+4.0;
 return bx1>rx0&&bx0<rx1&&by1>ry0&&by0<ry1;
}
static inline int flCollides(const FLBird *b,const FLPipe *p) {
 double x0=p->x,x1=p->x+FL_PIPE_W;
 double cx0=x0-FL_CAP_OVER,cx1=x1+FL_CAP_OVER;
 if(flBirdHits(b,x0,0.0,x1,p->top-FL_CAP_H))return 1;
 if(flBirdHits(b,cx0,p->top-FL_CAP_H,cx1,p->top))return 1;
 if(flBirdHits(b,cx0,p->bot,cx1,p->bot+FL_CAP_H))return 1;
 if(flBirdHits(b,x0,p->bot+FL_CAP_H,x1,FL_FLOOR_Y))return 1;
 return 0;
}
static inline void flUpdate(FLGame *g,double dt) {
 if(!g||g->magic!=FL_GAME_MAGIC)return;
 if(!isfinite(dt)||dt<=0.0)return;
 if(dt>0.25)dt=0.25;
 const double step=dt*60.0;
 g->time+=dt; g->stateTime+=dt;
 for(int i=0;i<5;i++){
  g->clouds[i].x-=g->clouds[i].v*step;
  if(g->clouds[i].x<-40.0){g->clouds[i].x=FL_W+12.0;g->clouds[i].y=18.0+flRand01(g)*86.0;}
 }
 if(g->phase==FL_PHASE_READY){
  g->bird.y=112.0+round(sin(g->time*4.0)*4.0);
  g->bird.rot=0.0;
 } else if(g->phase==FL_PHASE_PLAYING){
  const double speed=flCurrentSpeed(g);
  g->camera+=speed*step;
  g->bird.vy=flMin(FL_MAX_FALL,g->bird.vy+FL_GRAVITY*step);
  g->bird.y+=g->bird.vy*step;
  if(g->bird.y<10.0){g->bird.y=10.0;g->bird.vy=flMax(g->bird.vy,0.0);}
  double targetRot=g->bird.vy<0.0?-0.38:flMin(1.35,g->bird.vy*0.24);
  g->bird.rot+=(targetRot-g->bird.rot)*flMin(1.0,dt*14.0);
  for(int i=0;i<g->pipeCount;i++)g->pipes[i].x-=speed*step;
  if(g->pipeCount==0||g->pipes[g->pipeCount-1].x<=FL_W+16.0-FL_PIPE_EVERY){
   if(g->pipeCount<FL_MAX_PIPES){
    double nx=g->pipeCount?g->pipes[g->pipeCount-1].x+FL_PIPE_EVERY:FL_W+16.0;
    g->pipes[g->pipeCount++]=flMakePipe(g,nx);
   }
  }
  for(int i=0;i<g->pipeCount;i++){
   FLPipe *p=&g->pipes[i];
   if(!p->scored&&p->x+FL_PIPE_W<g->bird.x-4.0){
    p->scored=1; g->score++; g->events|=FL_EV_SCORE; flSpawnScorePop(g);
   }
  }
  int keep=0;for(int i=0;i<g->pipeCount;i++)if(g->pipes[i].x+FL_PIPE_W>-12.0)g->pipes[keep++]=g->pipes[i];
  g->pipeCount=keep;
  if(g->bird.y+4.0>=FL_FLOOR_Y){
   g->bird.y=FL_FLOOR_Y-4.0; flDie(g,1);
  } else {
   for(int i=0;i<g->pipeCount;i++)if(flCollides(&g->bird,&g->pipes[i])){flDie(g,0);break;}
  }
 } else if(g->phase==FL_PHASE_DYING){
  int canFall=g->bird.y+4.0<FL_FLOOR_Y;
  if(canFall){
   g->bird.vy=flMin(FL_MAX_FALL+1.2,g->bird.vy+FL_GRAVITY*1.2*step);
   g->bird.y+=g->bird.vy*step;
   g->bird.rot=flMin(FL_HALF_PI,g->bird.rot+dt*5.5);
   if(g->bird.y+4.0>=FL_FLOOR_Y){
    g->bird.y=FL_FLOOR_Y-4.0; g->bird.rot=FL_HALF_PI; g->bird.vy=0.0;
    g->phase=FL_PHASE_OVER; g->stateTime=0.0;
   }
  } else {
   g->bird.y=FL_FLOOR_Y-4.0; g->bird.rot=FL_HALF_PI; g->bird.vy=0.0;
   g->phase=FL_PHASE_OVER; g->stateTime=0.0;
  }
 } else if(g->phase==FL_PHASE_OVER){
  if(!g->overShown&&g->stateTime>0.35)g->overShown=1;
 }
 for(int i=0;i<g->particleCount;i++){
  FLParticle *p=&g->particles[i];
  p->x+=p->vx*step; p->y+=p->vy*step;
  if(!p->isText)p->vy+=0.045*step;
  p->life-=dt;
 }
 int keep=0;for(int i=0;i<g->particleCount;i++)if(g->particles[i].life>0.0)g->particles[keep++]=g->particles[i];
 g->particleCount=keep;
}
#endif

#include "../Game.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void advance(FLGame *g,double seconds,double step){
 int n=(int)(seconds/step+0.5);if(n<1)n=1;
 for(int i=0;i<n;i++)flUpdate(g,step);
}
static void checkClouds(const FLGame *g){
 assert(g->clouds[0].x==8&&g->clouds[0].y==26&&g->clouds[0].v==0.10);
 assert(g->clouds[1].x==82&&g->clouds[1].y==20&&g->clouds[1].v==0.13);
 assert(g->clouds[2].x==112&&g->clouds[2].y==52&&g->clouds[2].v==0.08);
 assert(g->clouds[3].x==44&&g->clouds[3].y==82&&g->clouds[3].v==0.11);
 assert(g->clouds[4].x==126&&g->clouds[4].y==96&&g->clouds[4].v==0.09);
}
static void checkNewGame(void){
 FLGame g;flGameNew(&g,42);
 assert(flGameValid(&g));assert(g.magic==FL_GAME_MAGIC);
 assert(g.phase==FL_PHASE_READY&&g.score==0&&g.best==0);
 assert(g.bird.x==FL_BIRD_X&&g.bird.y==112.0&&g.bird.vy==0.0&&g.bird.rot==0.0);
 assert(g.pipeCount==0&&g.particleCount==0&&g.events==0);
 assert(g.camera==0.0&&g.time==0.0&&g.stateTime==0.0&&!g.overShown&&!g.newBest);
 checkClouds(&g);
 FLGame z;flGameNew(&z,0);assert(z.rng==1u&&flGameValid(&z));
}
static void checkReadyBob(void){
 FLGame g;flGameNew(&g,7);
 for(int i=0;i<96;i++){
  flUpdate(&g,1.0/60.0);
  assert(g.phase==FL_PHASE_READY&&g.pipeCount==0);
  assert(g.bird.y>=108.0-1e-9&&g.bird.y<=116.0+1e-9);
  assert(g.bird.rot==0.0);
  assert(g.events==0);
 }
 assert(flGameValid(&g));
 /* Invalid time steps must be ignored without changing state. */
 FLGame before=g;
 flUpdate(&g,0.0);flUpdate(&g,-1.0);flUpdate(&g,NAN);flUpdate(&g,INFINITY);
 assert(memcmp(&before,&g,sizeof g)==0);
}
static void checkStartAndPhysics(void){
 FLGame g;flGameNew(&g,123);
 flPrimaryAction(&g);
 assert(g.phase==FL_PHASE_PLAYING);
 assert(g.events==FL_EV_FLAP);
 assert(g.bird.x==FL_BIRD_X&&g.bird.y==112.0);
 assert(fabs(g.bird.vy-FL_FLAP_VY)<1e-9);
 assert(g.pipeCount==2);
 assert(fabs(g.pipes[0].x-(FL_W+16.0))<1e-9);
 assert(fabs(g.pipes[1].x-(FL_W+16.0+FL_PIPE_EVERY))<1e-9);
 for(int i=0;i<2;i++){
  FLPipe *p=&g.pipes[i];
  assert(fabs(p->gap-66.0)<1e-9);
  assert(p->top==round(p->top));
  assert(p->top>=22.0&&p->top<=FL_FLOOR_Y-66.0-22.0);
  assert(fabs(p->bot-(p->top+66.0))<1e-9);
  assert(p->scored==0);
 }
 assert(g.particleCount==3);
 assert(flGameValid(&g));
 /* Flap again only while playing. */
 g.events=0;g.bird.vy=1.0;flPrimaryAction(&g);assert(g.bird.vy==FL_FLAP_VY&&(g.events&FL_EV_FLAP));
 assert(g.particleCount==6);
 g.events=0;flFlap(&g);assert(g.events==FL_EV_FLAP);
 assert(g.particleCount==9);
 /* Gravity, rotation and camera over 0.5 seconds at 120 Hz steps. */
 g.events=0;double x0=g.pipes[0].x;
 advance(&g,0.5,1.0/120.0);
 assert(g.phase==FL_PHASE_PLAYING);
 assert(fabs(g.bird.vy-1.95)<1e-6);
 assert(fabs(g.bird.y-97.4875)<1e-6);
 assert(fabs(g.pipes[0].x-(x0-31.5))<1e-6);
 assert(fabs(g.camera-31.5)<1e-6);
 assert(g.bird.rot>0.0&&g.bird.rot<1.35);
 assert(fabs(g.pipes[1].x-(FL_W+16.0+FL_PIPE_EVERY-31.5))<1e-6);
 /* Ceiling clamp: a strong flap at the top cannot leave the screen. */
 g.bird.y=10.5;g.bird.vy=-3.0;flUpdate(&g,1.0/120.0);
 assert(g.bird.y>=10.0&&g.bird.vy==0.0);
 /* Oversized frames are clamped to 0.25 s. */
 FLGame big;flGameNew(&big,5);flUpdate(&big,5.0);assert(fabs(big.time-0.25)<1e-9);
}
static void checkFallAndGameOver(void){
 FLGame g;flGameNew(&g,9);
 flPrimaryAction(&g);g.events=0;
 /* No flaps: the bird falls onto the ground and dies. */
 double minY=g.bird.y;int steps=0;
 while(g.phase==FL_PHASE_PLAYING&&steps<2000){flUpdate(&g,1.0/120.0);steps++;if(g.bird.y<minY)minY=g.bird.y;assert(flGameValid(&g));}
 assert(steps<2000);
 assert(minY<112.0);
 assert(g.phase==FL_PHASE_DYING);
 assert(g.events&FL_EV_HIT);assert(g.events&FL_EV_DIE);
 assert(g.overShown==0);
 /* DYING falls, rotates and lands at zero velocity. */
 int guard=0;
 while(g.phase==FL_PHASE_DYING&&guard++<400){flUpdate(&g,1.0/120.0);assert(flGameValid(&g));}
 assert(g.phase==FL_PHASE_OVER);
 assert(fabs(g.bird.y-(FL_FLOOR_Y-4.0))<1e-9);
 assert(fabs(g.bird.rot-FL_HALF_PI)<1e-9);
 assert(g.bird.vy==0.0);
 /* Game-over panel appears after 0.35 s. */
 assert(g.overShown==0);
 advance(&g,0.30,1.0/120.0);assert(g.overShown==0);
 advance(&g,0.10,1.0/120.0);assert(g.overShown==1);
 /* Tap ignore window, then reset to READY after 0.45 s. */
 g.stateTime=0.40;g.events=0;flPrimaryAction(&g);
 assert(g.phase==FL_PHASE_OVER);assert(g.events==0);
 g.stateTime=0.50;flPrimaryAction(&g);
 assert(g.phase==FL_PHASE_READY);assert(g.score==0);assert(g.pipeCount==0);assert(g.particleCount==0);
 assert(g.bird.x==FL_BIRD_X&&g.bird.y==112.0&&g.bird.vy==0.0&&g.bird.rot==0.0);
 assert(g.overShown==0&&g.newBest==0);assert(flGameValid(&g));
 /* READY tap starts a new run again. */
 g.time=3.0;g.events=0;flPrimaryAction(&g);assert(g.phase==FL_PHASE_PLAYING&&g.pipeCount==2);
}
static void checkCollisionAndScore(void){
 /* Pipe body collision kills in mid-air even without a floor touch. */
 FLGame g;flGameNew(&g,11);flPrimaryAction(&g);g.events=0;g.particleCount=0;
 g.pipeCount=1;g.pipes[0]=(FLPipe){38.0,120.0,66.0,186.0,0};
 flUpdate(&g,1.0/120.0);
 assert(g.phase==FL_PHASE_DYING);
 assert(g.events&FL_EV_HIT);assert(g.events&FL_EV_DIE);
 assert(g.bird.vy==-1.4);
 assert(g.bird.y<FL_FLOOR_Y-4.0);
 assert(g.particleCount==9);
 for(int i=0;i<g.particleCount;i++){assert(!g.particles[i].isText);assert(g.particles[i].size==1||g.particles[i].size==2);}
 /* Scoring when a pipe moves past the bird with no collision. */
 FLGame s;flGameNew(&s,12);flPrimaryAction(&s);s.events=0;s.particleCount=0;
 s.pipeCount=1;s.pipes[0]=(FLPipe){4.0,22.0,66.0,88.0,0};
 flUpdate(&s,1.0/120.0);
 assert(s.phase==FL_PHASE_PLAYING);
 assert(s.score==1);assert(s.pipes[0].scored==1);
 assert(s.events==FL_EV_SCORE);
 assert(s.particleCount==1);assert(s.particles[0].isText);
 assert(s.particles[0].color==0xffffffffu&&s.particles[0].shadow==0xff1c3f4au);
 assert(fabs(s.particles[0].max-0.7)<1e-9);
 assert(fabs(s.particles[0].life-(0.7-1.0/120.0))<1e-9);
 /* A pipe already scored must not count twice. */
 s.events=0;s.pipes[0].x=-5.0;flUpdate(&s,1.0/120.0);
 assert(s.score==1&&s.events==0);
 /* Caps overhang the pipe body by 4 px: grazing the cap kills even though
    the narrower body is clear of the bird. */
 FLGame c;flGameNew(&c,13);flPrimaryAction(&c);c.events=0;c.particleCount=0;
 c.pipeCount=1;c.pipes[0]=(FLPipe){47.525,30.0,66.0,96.0,1};
 c.bird.y=94.0;c.bird.vy=0.0;c.bird.rot=0.0;
 flUpdate(&c,1.0/120.0);
 assert(c.phase==FL_PHASE_DYING);
 assert(c.events&FL_EV_HIT);
 /* Half a pixel higher the same cap passes the bird cleanly. */
 FLGame m;flGameNew(&m,13);flPrimaryAction(&m);m.events=0;m.particleCount=0;
 m.pipeCount=1;m.pipes[0]=(FLPipe){47.525,30.0,66.0,96.0,1};
 m.bird.y=91.5;m.bird.vy=0.0;m.bird.rot=0.0;
 flUpdate(&m,1.0/120.0);
 assert(m.phase==FL_PHASE_PLAYING&&m.events==0);
 /* Bottom pipe collision below the gap. */
 FLGame b;flGameNew(&b,14);flPrimaryAction(&b);b.events=0;b.particleCount=0;
 b.pipeCount=1;b.pipes[0]=(FLPipe){38.0,22.0,66.0,88.0,1};b.bird.y=150.0;b.bird.vy=0.0;
 flUpdate(&b,1.0/120.0);assert(b.phase==FL_PHASE_DYING);
 /* Top pipe body collision above the gap. */
 FLGame t;flGameNew(&t,16);flPrimaryAction(&t);t.events=0;t.particleCount=0;
 t.pipeCount=1;t.pipes[0]=(FLPipe){38.0,120.0,66.0,186.0,1};t.bird.y=50.0;t.bird.vy=0.0;
 flUpdate(&t,1.0/120.0);assert(t.phase==FL_PHASE_DYING);
 /* Ground death while flying upward at the ground. */
 FLGame d;flGameNew(&d,15);flPrimaryAction(&d);d.events=0;d.particleCount=0;d.pipeCount=0;
 d.bird.y=FL_FLOOR_Y-4.0;d.bird.vy=0.0;
 flUpdate(&d,1.0/120.0);assert(d.phase==FL_PHASE_DYING);
 assert(fabs(d.bird.y-(FL_FLOOR_Y-4.0))<1e-9);assert(d.bird.vy==0.0);
 assert(d.events&FL_EV_DIE);
}
static void checkScoringRulesAndBest(void){
 FLGame g;flGameNew(&g,21);flPrimaryAction(&g);
 g.score=5;g.best=3;g.particleCount=0;
 g.pipeCount=1;g.pipes[0]=(FLPipe){4.0,22.0,66.0,88.0,0};
 g.events=0;
 /* A ground death in the same step as a point still records the new best. */
 g.bird.y=FL_FLOOR_Y-4.0;g.bird.vy=0.0;
 flUpdate(&g,1.0/120.0);
 assert(g.score==6);
 assert(g.phase==FL_PHASE_DYING);
 assert(g.best==6&&g.newBest==1);
 assert(g.events&FL_EV_SCORE);assert(g.events&FL_EV_DIE);
 assert(flGameValid(&g));
 /* Land, wait out the reset guard and start over: best survives. */
 advance(&g,0.1,1.0/120.0);
 assert(g.phase==FL_PHASE_OVER&&g.best==6);
 advance(&g,0.5,1.0/120.0);
 flPrimaryAction(&g);
 assert(g.phase==FL_PHASE_READY);assert(g.score==0);
 assert(g.best==6);
 flPrimaryAction(&g);assert(g.phase==FL_PHASE_PLAYING&&g.score==0&&g.best==6);
 /* No new best when the run scores fewer points. */
 FLGame n;flGameNew(&n,22);flPrimaryAction(&n);n.best=10;n.score=4;n.pipeCount=0;n.events=0;
 n.bird.y=FL_FLOOR_Y-4.0;n.bird.vy=0.0;flUpdate(&n,1.0/120.0);
 assert(n.phase==FL_PHASE_DYING);assert(n.best==10&&n.newBest==0);
}
static void checkDifficulty(void){
 FLGame probe;memset(&probe,0,sizeof probe);
 probe.score=0;assert(fabs(flCurrentSpeed(&probe)-1.05)<1e-9);
 assert(fabs(flCurrentGap(&probe)-66.0)<1e-9);
 probe.score=10;assert(fabs(flCurrentSpeed(&probe)-1.19)<1e-9);
 assert(fabs(flCurrentGap(&probe)-62.5)<1e-9);
 probe.score=28;assert(fabs(flCurrentGap(&probe)-56.2)<1e-9);
 probe.score=29;assert(fabs(flCurrentGap(&probe)-56.0)<1e-9);
 probe.score=30;assert(fabs(flCurrentSpeed(&probe)-1.47)<1e-9);
 probe.score=100;assert(fabs(flCurrentSpeed(&probe)-1.55)<1e-9);
 assert(fabs(flCurrentGap(&probe)-56.0)<1e-9);
}
static void checkPipeLifecycle(void){
 FLGame g;flGameNew(&g,31);flPrimaryAction(&g);g.events=0;
 g.pipeCount=2;
 g.pipes[0]=(FLPipe){-30.0,22.0,66.0,88.0,1};
 g.pipes[1]=(FLPipe){52.5,22.0,66.0,88.0,0};
 g.bird.y=112.0;g.bird.vy=0.0;
 flUpdate(&g,1.0/120.0);
 /* The last pipe reached 52 px, so a third pipe spawns 108 px after it. */
 assert(g.pipeCount==3);
 assert(fabs(g.pipes[1].x-(52.5-0.525))<1e-9);
 assert(fabs(g.pipes[2].x-(g.pipes[1].x+FL_PIPE_EVERY))<1e-9);
 assert(g.pipes[2].top==round(g.pipes[2].top));
 assert(g.pipes[2].top>=22.0&&g.pipes[2].top<=FL_FLOOR_Y-66.0-22.0);
 assert(g.phase==FL_PHASE_PLAYING);
 /* No extra pipe while the newest pipe is still right of the threshold. */
 int before=g.pipeCount;
 flUpdate(&g,1.0/120.0);
 assert(g.pipeCount==before);
 /* Pipes off the left edge are removed; already scored pipes stay silent. */
 FLGame r;flGameNew(&r,32);flPrimaryAction(&r);r.events=0;
 r.pipeCount=2;
 r.pipes[0]=(FLPipe){-100.0,22.0,66.0,88.0,1};
 r.pipes[1]=(FLPipe){100.0,22.0,66.0,88.0,1};
 r.bird.y=112.0;r.bird.vy=0.0;
 flUpdate(&r,1.0/120.0);
 assert(r.pipeCount==1);
 assert(fabs(r.pipes[0].x-(100.0-0.525))<1e-9);
 assert(r.score==0&&r.events==0);
 /* Array cap: a full pipe list never overflows or spawns an extra row. */
 FLGame f;flGameNew(&f,33);flPrimaryAction(&f);f.events=0;
 f.pipeCount=FL_MAX_PIPES;
 for(int i=0;i<FL_MAX_PIPES;i++)f.pipes[i]=(FLPipe){200.0+i,22.0,66.0,88.0,1};
 f.pipes[FL_MAX_PIPES-1].x=52.5;
 f.bird.y=112.0;f.bird.vy=0.0;
 flUpdate(&f,1.0/120.0);
 assert(f.pipeCount==FL_MAX_PIPES);assert(flGameValid(&f));
}
static void checkSeedsAndDeterminism(void){
 FLGame a,b;flGameNew(&a,777);flGameNew(&b,777);
 flPrimaryAction(&a);flPrimaryAction(&b);
 assert(memcmp(&a,&b,sizeof a)==0);
 int distinct=0;
 for(uint32_t seed=1;seed<=30;seed++){
  FLGame g;flGameNew(&g,seed);flPrimaryAction(&g);
  assert(g.pipeCount==2);
  for(int i=0;i<2;i++){
   FLPipe *p=&g.pipes[i];
   assert(p->top>=22.0&&p->top<=FL_FLOOR_Y-p->gap-22.0);
   assert(p->top==round(p->top));
  }
  for(uint32_t other=seed+1;other<=seed+10;other++){
   FLGame h;flGameNew(&h,other);flPrimaryAction(&h);
   if(h.pipes[1].top!=g.pipes[1].top)distinct++;
  }
 }
 assert(distinct>0);
 /* Validation never consumes the RNG stream. */
 FLGame g;flGameNew(&g,99);assert(flGameValid(&g));uint32_t r1=flRnd(&g),r2=flRnd(&g);
 FLGame h;flGameNew(&h,99);assert(flRnd(&h)==r1&&flRnd(&h)==r2);
}
static void checkValidation(void){
 FLGame g;flGameNew(&g,1);flPrimaryAction(&g);
 assert(flGameValid(&g));
 FLGame t=g;t.magic=0;assert(!flGameValid(&t));assert(!flGameValid(NULL));
 t=g;t.phase=9;assert(!flGameValid(&t));
 t=g;t.phase=-1;assert(!flGameValid(&t));
 t=g;t.pipeCount=FL_MAX_PIPES+1;assert(!flGameValid(&t));
 t=g;t.pipeCount=-1;assert(!flGameValid(&t));
 t=g;t.particleCount=FL_MAX_PARTICLES+1;assert(!flGameValid(&t));
 t=g;t.particleCount=-1;assert(!flGameValid(&t));
 t=g;t.score=-1;assert(!flGameValid(&t));
 t=g;t.best=-1;assert(!flGameValid(&t));
 t=g;t.bird.x=NAN;assert(!flGameValid(&t));
 t=g;t.bird.y=INFINITY;assert(!flGameValid(&t));
 t=g;t.bird.vy=NAN;assert(!flGameValid(&t));
 t=g;t.bird.rot=INFINITY;assert(!flGameValid(&t));
 t=g;t.time=NAN;assert(!flGameValid(&t));
 t=g;t.stateTime=INFINITY;assert(!flGameValid(&t));
 t=g;t.camera=INFINITY;assert(!flGameValid(&t));
 t=g;t.pipes[0].gap=40.0;assert(!flGameValid(&t));
 t=g;t.pipes[0].gap=80.0;assert(!flGameValid(&t));
 t=g;t.pipes[0].top=NAN;assert(!flGameValid(&t));
 t=g;t.pipes[0].bot=t.pipes[0].top+10.0;assert(!flGameValid(&t));
 t=g;t.pipes[0].bot=FL_FLOOR_Y+5.0;assert(!flGameValid(&t));
 t=g;t.pipes[0].top=-1.0;assert(!flGameValid(&t));
 t=g;t.particles[0].life=NAN;assert(!flGameValid(&t));
 t=g;t.particles[0].x=INFINITY;assert(!flGameValid(&t));
 /* Raw byte save/restore with events cleared. */
 FLGame save=g;save.events=0;
 assert(save.events==0&&flGameValid(&save));
 FLGame loaded;memset(&loaded,0,sizeof loaded);memcpy(&loaded,&save,sizeof loaded);
 assert(memcmp(&save,&loaded,sizeof save)==0);assert(flGameValid(&loaded));
}
static void checkParticles(void){
 FLGame g;flGameNew(&g,41);flPrimaryAction(&g);assert(g.particleCount==3);
 /* Feathers have random lifetimes, move left and down, accelerate and expire. */
 for(int i=0;i<3;i++){
  assert(g.particles[i].vx<0.0&&g.particles[i].vx>=-1.4);
  assert(g.particles[i].vy>=0.1&&g.particles[i].vy<=0.5);
  assert(g.particles[i].life>=0.35&&g.particles[i].life<=0.6);
  assert(g.particles[i].size==1||g.particles[i].size==2);
  assert(!g.particles[i].isText);
 }
 double x0=g.particles[0].x,y0=g.particles[0].y,vy0=g.particles[0].vy;
 flUpdate(&g,1.0/120.0);
 assert(g.particles[0].x<x0);assert(g.particles[0].y>y0);
 assert(g.particles[0].vy>vy0);assert(fabs((g.particles[0].vy-vy0)-0.045*0.5)<1e-9);
 assert(g.particleCount==3);
 advance(&g,0.7,1.0/120.0);
 assert(g.particleCount==0);
 /* Text particles ignore gravity and expire after their lifetime. */
 FLGame t;flGameNew(&t,42);flPrimaryAction(&t);t.particleCount=0;t.events=0;
 t.pipeCount=1;t.pipes[0]=(FLPipe){4.0,22.0,66.0,88.0,0};
 flUpdate(&t,1.0/120.0);assert(t.particleCount==1&&t.particles[0].isText);
 double tvx=t.particles[0].vx,tvy=t.particles[0].vy;
 flUpdate(&t,1.0/120.0);
 assert(fabs((t.particles[0].vx-tvx))<1e-12);
 assert(fabs((t.particles[0].vy-tvy))<1e-12);
 assert(t.particles[0].life<0.7);
 advance(&t,0.75,1.0/120.0);assert(t.particleCount==0);
 /* Feather cap: the particle array never overflows. */
 FLGame cap;flGameNew(&cap,43);flPrimaryAction(&cap);
 cap.particleCount=FL_MAX_PARTICLES;
 cap.bird.vy=1.0;flPrimaryAction(&cap);
 assert(cap.particleCount==FL_MAX_PARTICLES&&flGameValid(&cap));
}
static void checkRandomGames(void){
 /* Unpredictable tapping exercises every state and invariant. */
 uint32_t rng=123456789u;
 unsigned long steps=0,deaths=0,flaps=0,scores=0,deathsGround=0;
 for(int game=0;game<60;game++){
  FLGame g;flGameNew(&g,rng);
  for(int i=0;i<900;i++){
   rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
   int action=(rng%70)==0;
   if(g.phase==FL_PHASE_PLAYING&&action){flPrimaryAction(&g);flaps++;}
   else if(g.phase==FL_PHASE_READY||(g.phase==FL_PHASE_OVER&&g.stateTime>0.5))flPrimaryAction(&g);
   flUpdate(&g,1.0/120.0);
   steps++;
   if(g.events&FL_EV_HIT){deaths++;if(g.bird.vy==0.0)deathsGround++;}
   if(g.events&FL_EV_SCORE)scores++;
   g.events=0;
   assert(flGameValid(&g));
   assert(g.score>=0&&g.best>=0);
   if(g.phase!=FL_PHASE_PLAYING)assert(g.best>=g.score);
   assert(g.bird.x==FL_BIRD_X);
   if(g.phase==FL_PHASE_PLAYING)assert(g.bird.y>=10.0-1e-9&&g.bird.y<=FL_FLOOR_Y-4.0+1e-9);
   if(g.phase==FL_PHASE_DYING||g.phase==FL_PHASE_OVER)assert(g.bird.y<=FL_FLOOR_Y-4.0+1e-9);
   assert(g.pipeCount>=0&&g.pipeCount<=FL_MAX_PIPES);
   assert(g.particleCount>=0&&g.particleCount<=FL_MAX_PARTICLES);
   for(int p=0;p<g.pipeCount;p++){
    assert(g.pipes[p].gap>=56.0-1e-9&&g.pipes[p].gap<=66.0+1e-9);
    assert(fabs((g.pipes[p].top+g.pipes[p].gap)-g.pipes[p].bot)<1e-9);
    assert(g.pipes[p].top>=22.0&&g.pipes[p].bot<=FL_FLOOR_Y-22.0);
    assert(g.pipes[p].x>=-FL_W);
   }
   if(g.phase==FL_PHASE_OVER)assert(g.bird.vy==0.0&&fabs(g.bird.rot-FL_HALF_PI)<1e-9);
  }
 }
 assert(steps>50000);assert(flaps>100);assert(deaths>10);assert(scores>0);assert(deathsGround>0);
 /* A simple deterministic pilot aims for the middle of the next gap. */
 FLGame g;flGameNew(&g,2024);
 int pilotScores=0,pilotCrashes=0,starts=0;
 for(int i=0;i<12000;i++){
  if(g.phase==FL_PHASE_READY||(g.phase==FL_PHASE_OVER&&g.stateTime>0.5)){flPrimaryAction(&g);starts++;}
  else if(g.phase==FL_PHASE_PLAYING){
   double target=112.0;
   for(int p=0;p<g.pipeCount;p++){
    if(g.pipes[p].x+FL_PIPE_W>=g.bird.x-5.0){target=(g.pipes[p].top+g.pipes[p].bot)*0.5;break;}
   }
   if(g.bird.y>target)flPrimaryAction(&g);
  }
  flUpdate(&g,1.0/120.0);
  if(g.events&FL_EV_SCORE)pilotScores++;
  if((g.events&FL_EV_HIT)&&g.bird.vy!=0.0)pilotCrashes++;
  g.events=0;
  assert(flGameValid(&g));assert(g.bird.x==FL_BIRD_X);
 }
 assert(pilotScores>=20);assert(pilotCrashes>=5);assert(starts>=10);
 assert(g.best>=3&&g.best<=g.score+g.best);
}
int main(void){
 checkNewGame();checkReadyBob();checkStartAndPhysics();checkFallAndGameOver();
 checkCollisionAndScore();checkScoringRulesAndBest();checkDifficulty();checkPipeLifecycle();
 checkSeedsAndDeterminism();checkValidation();checkParticles();checkRandomGames();
 puts("PASS: Flappy physics, pipes, collisions, scoring, best score, particles, validation and random games.");return 0;
}

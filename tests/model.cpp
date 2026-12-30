#include "../shared/model.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
void testAutoMotion(){
 Settings cfg;
 Gate gate;
 PlatterGate motor;
 uint32_t now=0;
 auto sample=[&](int r,int g,int b,int clear=1200){
  Reading read{};
  read.raw[0]=r;read.raw[1]=g;read.raw[2]=b;read.clear=clear;
  classify(read,cfg);
  gate.feed(read.band);
  now+=50;
  return motor.update(now,true,AUTO,true,gate.active,read.band);
 };
 auto green=[&]{return sample(233,255,203);};
 auto white=[&]{return sample(228,234,255,3476);};
 assert(!white()&&!green()&&green());
 assert(white()&&white()&&white()&&gate.active==-1);
 now+=3850; assert(white()); // exactly 4000 ms from the first white
 assert(!white()&&!white());
 assert(!green()&&green());
 for(int i=0;i<7;i++){
  assert(motor.update(now,true,AUTO,true,-1,-1));
  now+=3999;
  assert(motor.update(now,true,AUTO,true,-1,i));
  now+=50;
 }
 assert(motor.update(now,true,AUTO,true,-1,-1));
 assert(motor.update(now+4000,true,AUTO,true,-1,-1));
 assert(!motor.update(now+4001,true,AUTO,true,-1,-1));
 assert(!motor.update(now+4002,true,AUTO,true,-1,1));
 assert(motor.update(now+4052,true,AUTO,true,1,1));
 assert(motor.update(UINT32_MAX-999,true,AUTO,true,-1,-1));
 assert(motor.update(3000,true,AUTO,true,-1,-1));
 assert(!motor.update(3001,true,AUTO,true,-1,-1));
 for(int k=0;k<3;k++){
  assert(motor.update(0,true,AUTO,true,1,1));
  assert(motor.update(10,true,AUTO,true,-1,-1));
  assert(!motor.update(20,k!=0,k==1?STOP:AUTO,k!=2,-1,-1));
  assert(!motor.update(30,true,AUTO,true,-1,-1));
 }
 assert(motor.update(40,true,MANUAL,true,-1,-1));
 assert(!motor.update(50,true,AUTO,true,-1,-1));
 assert(!motor.update(60,false,MANUAL,true,-1,-1));
 gate={};
 assert(!sample(225,255,225));
 assert(!sample(224,255,224)&&sample(224,255,224));
 puts("PASS: 4s gap, seven colors, restart, timer wrap, manual and safety stops");
}
void testNoteHold(){
 NoteHold n;
 n.update(0,true,-1,-1,0);assert(n.note==-1);
 n.update(50,true,0,2,49);assert(n.note==0&&n.depth==49);
 n.update(100,true,-1,-1,8);
 n.update(1600,true,-1,-1,0);assert(n.note==0&&n.depth==49);
 n.update(1601,true,-1,-1,0);assert(n.note==-1);
 n.update(1700,true,2,4,30);
 n.update(1800,true,-1,-1,2);
 n.update(3000,true,5,3,64);
 n.update(3100,true,-1,-1,1);
 n.update(4600,true,-1,-1,1);assert(n.note==5&&n.depth==64);
 n.update(4600,false,-1,-1,0);
 n.update(4601,true,-1,-1,0);assert(n.note==-1);
 n.update(UINT32_MAX-600,true,4,1,80);
 n.update(UINT32_MAX-499,true,-1,-1,0);
 n.update(1000,true,-1,-1,0);assert(n.note==4);
 n.update(1001,true,-1,-1,0);assert(n.note==-1);
 puts("PASS: 1.5s sustain, intensity, note change, STOP, wrap");
}
int main(){
 testNoteHold();
 testAutoMotion();
 assert(measuredTenths(4.8f,100)==80 && measuredTenths(-19.8f,100)==330 && measuredTenths(0,0)==0); Settings s; assert(valid(s));
 int cases[][3]={{230,15,18},{245,114,9},{240,238,20},{5,202,18},{4,176,170},{7,17,250},{131,6,239},{210,205,217},{0,0,0}};
 for(int i=0;i<9;i++){
  Reading v; v.clear=900;for(int j=0;j<3;j++)v.raw[j]=cases[i][j];
  classify(v,s);assert(v.band==(i<7?i:-1));
  v.clear=1;classify(v,s);assert(v.band==-1);
  v.clear=20480;classify(v,s);assert(v.band==-1);
 }
 Reading a,b;a.clear=b.clear=900;
 a.raw[0]=b.raw[0]=200;a.raw[1]=a.raw[2]=45;b.raw[1]=b.raw[2]=120;
 classify(a,s);classify(b,s);assert(a.band==b.band&&a.depth>b.depth);
 Gate g;g.feed(3);assert(g.active==-1);g.feed(3);assert(g.active==3);
 g.feed(-1);g.feed(-1);assert(g.active==3);g.feed(-1);assert(g.active==-1);
 assert(fresh(549,0)&&!fresh(550,0)&&fresh(1,0xfffffff0));
 s.notes[6]=7;assert(!valid(s));s=Settings{};s.white[1]=0;assert(!valid(s));
 Settings old;old.version=0x52470301;old.sat=24;old.octave=255;
 assert(migrate(old)&&valid(old)&&old.sat==12&&old.octave==0);
 old.version=0x52470301;old.sat=17;assert(migrate(old)&&old.sat==17);
 old.octave=2;assert(!valid(old));
 // Measured normalized sticker and white-stock samples, plus a near-threshold transition.
 int samples[][3]={{238,255,202},{254,255,210},{255,229,202},{255,253,254},{246,255,245},{230,255,230}};
 for(int i=0;i<6;i++){
  Reading r;r.clear=1190;for(int j=0;j<3;j++)r.raw[j]=samples[i][j];
  Settings cfg;cfg.sat=24;classify(r,cfg);
  assert(r.band==-1);
  if(i<3)assert(r.depth>=17&&r.depth<=21&&r.hue>=0);
  cfg.sat=12;classify(r,cfg);
  assert((r.band>=0)==(i<3));
  if(!i)assert(r.band==3);

  r.clear=20480;classify(r,cfg);assert(r.band==-1);
 }
 puts("PASS: migration, sticker, white stock, single threshold");
 puts("PASS: seven bands, neutral/dark/saturation, depth, debounce, timeout/wrap, invalid settings");
}

#include "../shared/model.h"
#include <cassert>
#include <cstdio>
int main(){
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
  classify(r,cfg,true);assert((r.band>=0)==(i<3||i==5));
  r.clear=20480;classify(r,cfg,true);assert(r.band==-1);
 }
 puts("PASS: migration, sticker, white stock, release margin");
 puts("PASS: seven bands, neutral/dark/saturation, depth, debounce, timeout/wrap, invalid settings");
}

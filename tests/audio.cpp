#include "../audio/src/chime.h"
#include "../shared/model.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <algorithm>
struct Stats{double rms,peak;};
Stats run(uint32_t pitch,int depth,int volume,int style=0){
 chime::Engine engine;
 engine.begin();
 double squares=0,peak=0;
 int32_t buf[256];
 constexpr int blocks=689;
 for(int b=0;b<blocks;b++){
  engine.render(chime::command(pitch,depth,volume),buf,style);
  for(int i=0;i<256;i+=2){
   assert(buf[i]==buf[i+1]);
   double x=buf[i]/2147483648.0;
   squares+=x*x;
   peak=std::max(peak,fabs(x));
  }
 }
 assert(std::abs(engine.inc*(44100.0/4294967296.0)-pitch*.01)<.001);
 assert(peak<.69);
 for(int k=0;k<130;k++)engine.render(0,buf);
 for(auto x:buf)assert(!x);
 return {sqrt(squares/(blocks*128)),peak};
}
void effectsTest(){
 chime::Engine flat,changed;
 flat.begin();changed.begin();
 int32_t a[256],b[256];
 auto word=chime::command(44000,78,60);
 Effects boost;boost.mid=6;
 for(int i=0;i<150;i++){
  flat.render(word,a);changed.render(word,b);
  for(int j=0;j<256;j++)assert(a[j]==b[j]);
 }
 changed.configure(boost);
 double base=0,louder=0;
 for(int i=0;i<80;i++){
  flat.render(word,a);changed.render(word,b);
  for(int j=0;j<256;j++){base+=fabs(double(a[j]));louder+=fabs(double(b[j]));}
 }
 assert(louder>base*1.2);
 Effects dry;dry.delay=dry.reverb=0;
 changed.configure(dry);
 for(int i=0;i<200;i++)changed.render(word,b);
 assert(changed.wet<.001f&&changed.tail<.001f);
 changed.lines=nullptr;
 for(int i=0;i<180;i++)changed.render(0,b);
 for(auto v:b)assert(v==0);
 puts("PASS: flat EQ, mid gain, delay/reverb, no-memory dry fallback");
}
int main(){
 {
  chime::Engine e;e.begin();int32_t buf[256];
  for(int i=0;i<100;i++)e.render(chime::command(29366,75,20),buf);
  for(int i=0;i<500;i++){
   e.render(chime::command(29366,75,20),buf,0,true);
   assert(std::any_of(buf,buf+256,[](int32_t x){return x!=0;}));
  }
  assert(e.gapMix>.99f);
  e.render(chime::command(44000,75,20),buf);
  assert(e.blend>.9f&&e.current==44000);
  for(int i=0;i<24;i++)e.render(chime::command(44000,75,20),buf);
  assert(e.blend==0&&e.gapMix<.06f);
  puts("PASS: white pulse and color crossfade");
 }
 effectsTest();
 Tuning t;
 assert(t.style==0&&t.pitch(0,false)==29366&&!t.custom()&&!t.select(7));
 assert(t.valid()&&!t.set(7,44000)&&!t.set(0,6499)&&!t.set(1,200001));
 assert(t.set(3,35123)&&t.pitch(3,false)==35123&&t.pitch(3,true)==70246&&t.pitch(2,false)==36999&&t.custom());
 for(uint32_t pitch:{6500u,35123u,200000u,400000u})assert(run(pitch,100,100).rms>0);
 for(unsigned style=0;style<7;style++){
  assert(t.select(style)&&t.valid()&&!t.custom());
  for(unsigned i=0;i<7;i++){
   Stats s=run(t.pitch(i,false),100,100,style);
   assert(s.peak<.69&&s.rms>.02);
   if(i)assert(t.pitch(i,false)>t.pitch(i-1,false));
  }
 }
 puts("PASS: 49 preset pitches, gain and stop");
 t.select(2);
 for(int o=0;o<=1;o++)for(int n=0;n<7;n++){
  uint32_t hz=t.pitch(n,o);
  auto mute=run(hz,100,0),low=run(hz,20,30),light=run(hz,20,100),full=run(hz,100,100);
  assert(!mute.peak&&low.rms<light.rms&&light.rms<full.rms);
  printf("%d %d %.5f %.5f %.5f\n",o,n,light.rms,full.rms,full.peak);
 }
}

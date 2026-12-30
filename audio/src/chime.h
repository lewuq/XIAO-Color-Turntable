#pragma once
#include <stdint.h>
#include <math.h>
#include "../../shared/model.h"
#ifdef ARDUINO_ARCH_ESP32
#include <esp_heap_caps.h>
#endif

namespace chime {
constexpr int rate=44100;
// One atomic word carries 19 bits of pitch, 6 of dynamics and 7 of volume.
inline uint32_t command(uint32_t hz100,unsigned depth,unsigned volume){
 return (volume<<25)|((depth*48/100)<<19)|hz100;
}
struct Timbre{
 float second,third,sustain,decay,attack,space;
};
constexpr Timbre patches[7]={
 //           Partial mix    Hold   Envelope   Attack  Echo send
 /* Air */    {.13f,.032f, .60f, .999972f, .0028f, .24f},
 /* Pop */    {.25f,.085f, .59f, .999944f, .0070f, .08f},
 /* Classic */{.21f,.110f, .42f, .999952f, .0055f, .12f},
 /* Hip-hop */{.12f,.060f, .29f, .999850f, .0085f, .01f},
 /* Western */{.32f,.130f, .54f, .999912f, .0060f, .06f},
 /* R&B */    {.09f,.025f, .78f, .999966f, .0021f, .11f},
 /* Box */    {.33f,.140f, .13f, .999902f, .0080f, .18f}
};
inline float limit(float x){
 constexpr float knee=.51f,room=.18f;
 float over=fabsf(x)-knee;
 return over<=0 ? x : copysignf(knee+room*over/(room+over),x);
}
struct Engine {
 // Delay lines live outside the DMA buffers. Allocate once, before playback.
 struct Delays { float echo[7907],air[12011]; };
 #ifdef ARDUINO_ARCH_ESP32
 Delays* lines=nullptr;
 #else
 Delays local{};
 Delays* lines=&local;
 #endif
 bool external=false;
 float table[2049]{};
 float bass=0,body=0,wet=1,tail=1;
 float gains[3]={},targets[3]={};
 Effects applied;
 void configure(const Effects& fx){
  if(fx!=applied&&fx.valid()){
   applied=fx;
   const int db[]={fx.low,fx.mid,fx.high};
   for(int i=0;i<3;i++)targets[i]=powf(10.f,db[i]/20.f)-1.f;
  }
 }
 unsigned u=0,v=0,p=0,inc=0,age=0,current=0,patch=0;
 float gain=0,env=0,master=0,fade=0;
 unsigned oldP=0,oldInc=0,beat=0;
 float blend=0,oldLevel=0,gapMix=0,oldFirst=0,oldSecond=0,oldThird=0;
 void begin(){
  #ifdef ARDUINO_ARCH_ESP32
  lines=static_cast<Delays*>(heap_caps_calloc(1,sizeof(Delays),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  external=lines!=nullptr;
  if(!lines)lines=static_cast<Delays*>(heap_caps_calloc(1,sizeof(Delays),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  #endif
  for(int i=0;i<=2048;i++)table[i]=sinf(i*6.283185307f/2048);
 }
 float sine(uint32_t phase)const{
  unsigned i=phase>>21;
  return table[i]+(table[i+1]-table[i])*((phase&0x1fffff)*(1.f/2097152));
 }
 void render(uint32_t word,int32_t *buf,unsigned style=0,bool gap=false){
  const unsigned pitch=word&0x7ffff;
  if(style>=7)style=0;
  const float level=pitch?(52+((word>>19)&63))*.01f:0;
  const float target=(word>>25)*.01f;
  const unsigned nextInc=uint32_t(pitch*(4294967296.0/(100*rate)));
  // Crossfade adjacent colors over 65 ms. STOP retains the short release.
  if(current&&pitch&&pitch!=current&&blend<=0){
   const auto &prev=patches[patch];
   oldP=p;oldInc=inc;oldFirst=1-prev.second-prev.third;oldSecond=prev.second;oldThird=prev.third*env;
   oldLevel=gain*fade*fade*(3-2*fade)*(prev.sustain+(1-prev.sustain)*env);
   blend=1;inc=nextInc;current=pitch;patch=style;age=0;env=1;p=0;fade=1;
  }
  for(int i=0;i<128;i++){
   // Bring the old waveform to zero over 4 ms before changing pitch or
   // retriggering. A smooth attack also suppresses clicks during rapid edits.
   bool change=!pitch||((pitch!=current||patch!=style||age>=rate*2)&&blend<=0);
   if(change&&fade<=0){
    inc=nextInc;current=pitch;patch=style;age=0;env=1;p=0;
    change=false;
   }
   const auto &t=patches[patch];
   if(change)fade=fmaxf(0.f,fade-1.f/176);
   else if(current)fade=fminf(1.f,fade+t.attack);
   gain+=(level-gain)*.0018f;
   master+=(target-master)*.002f;
   p+=inc;
   env*=t.decay;
   const float gate=fade*fade*(3-2*fade);
   float x=((1-t.second-t.third)*sine(p)+t.second*sine(p*2u)
             +t.third*env*sine(p*3u))*(t.sustain+(1-t.sustain)*env)*gate*gain;
   if(blend>0){
    oldP+=oldInc;
    float old=oldLevel*(oldFirst*sine(oldP)
                        +oldSecond*sine(2u*oldP)+oldThird*sine(3u*oldP));
    float w=blend*blend*(3-2*blend);
    x+=w*(old-x);
    blend=fmaxf(0.f,blend-(pitch?1.f/2867:1.f/176));
   }
   // Two soft pulses per 96 BPM beat during white gaps, same pitch.
   gapMix+=.001f*((gap?1.f:0.f)-gapMix);
   if(gap||gapMix>.0001f){
    beat+=155826u;
    x*=1.f+gapMix*(-.32f+.21f*sine(beat*2u+0x40000000u)+.10f*sine(beat+0x40000000u));
   }else beat=0;
   // Complementary first-order bands near 250 Hz and 3.2 kHz.
   // Zero gain gives an exact bypass. Smooth live edits to avoid clicks.
   bass+=.03499f*(x-bass);
   body+=.36613f*(x-body);
   for(int j=0;j<3;j++)gains[j]+=.002f*(targets[j]-gains[j]);
   x+=bass*gains[0]+(body-bass)*gains[1]+(x-body)*gains[2];
   float e=0,a=0;
   if(lines){
    wet+=.002f*(applied.delay*.01f-wet);
    tail+=.002f*(applied.reverb*.01f-tail);
    e=lines->echo[u];a=lines->air[v];
    lines->echo[u]=x*t.space+.22f*tail*a;
    lines->air[v]=x*t.space+.20f*tail*e;
    if(++u==7907)u=0;
    if(++v==12011)v=0;
   }
   float sample=limit((x+.72f*wet*e+.50f*wet*a)*master*.77f);
   int32_t val=int32_t(sample*32767)*65536;
   buf[2*i]=buf[2*i+1]=val;
   if(current)age++;
  }
 }
};
}

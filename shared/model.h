#pragma once
#include <stdint.h>
#include <math.h>
enum Command:uint8_t{NONE,STOP,AUTO,MANUAL,VOL,LAMP,SPEED,SAT,FLOOR,WHITE,RESETWHITE,MAP,INVERT,SAVE,OCTAVE,HZ0,HZ1,HZ2,HZ3,HZ4,HZ5,HZ6,STANDARD,LISTEN,STYLE,EQLOW,EQMID,EQHIGH,ECHOLEVEL,ROOMLEVEL,FXRESET};
struct Effects {
 int8_t low=0,mid=0,high=0;
 uint8_t delay=100,reverb=100;
 bool valid()const{
  return low>=-6&&low<=6&&mid>=-6&&mid<=6&&high>=-6&&high<=6&&delay<=100&&reverb<=100;
 }
 bool operator!=(const Effects& b)const{
  return low!=b.low||mid!=b.mid||high!=b.high||delay!=b.delay||reverb!=b.reverb;
 }
};
inline bool validCommand(uint8_t op,int32_t value){
 switch(op){
 case STOP:case AUTO:case MANUAL:case WHITE:case RESETWHITE:case SAVE:case STANDARD:case FXRESET:return value==0;
 case VOL:case LAMP:case ECHOLEVEL:case ROOMLEVEL:return value>=0&&value<=100;
 case EQLOW:case EQMID:case EQHIGH:return value>=-6&&value<=6;
 case SPEED:return value>=1&&value<=33;
 case SAT:return value>=5&&value<=95;
 case FLOOR:return value>=1&&value<=15000;
 case MAP:return value>=0&&value<=66&&value%10<7;
 case INVERT:case OCTAVE:return value==0||value==1;
 case LISTEN:case STYLE:return value>=0&&value<=6;
 default:return op>=HZ0&&op<=HZ6&&value>=6500&&value<=200000;
 }
}

// Keep the platter moving through gaps independently of the audio gate.
struct PlatterGate {
 static constexpr uint32_t blankMs=4000;
 uint32_t since=0;
 bool blank=false,armed=false;
 bool update(uint32_t now,bool allowed,uint8_t mode,bool sensor,int confirmed,int sample){
  if(!allowed || mode!=AUTO || !sensor){
   blank=armed=false;
   return allowed && mode==MANUAL;
  }
  if(sample>=0 && sample<7){
   blank=false;
   if(confirmed==sample)armed=true;
  }else if(armed){
   if(!blank){since=now;blank=true;}
   if(uint32_t(now-since)>blankMs)armed=false;
  }
  return armed;
 }
};
// Preserve the last audible note and its intensity, not the raw white sample.
struct NoteHold {
 static constexpr uint32_t holdMs=1500;
 uint32_t since=0;
 bool holding=false;
 int note=-1;
 unsigned depth=0;
 void update(uint32_t now,bool enabled,int confirmedNote,int sample,unsigned level){
  if(!enabled){note=-1;depth=0;holding=false;return;}
  if(sample>=0 && confirmedNote>=0){
   note=confirmedNote;depth=level;holding=false;
  }else if(note>=0){
   if(!holding){since=now;holding=true;}
   if(uint32_t(now-since)>holdMs){note=-1;depth=0;holding=false;}
  }
 }
};
// Store pitches as hundredths of a Hz. Indices follow Do..Si, not RGB bands.
// Air, Pop, Classical, Hip-hop, Western, R&B and Music box.
constexpr uint32_t scales[7][7]={
 {29366,32963,36999,44000,49388,58733,65925},
 {19600,22000,24694,29366,32963,39200,44000},
 {26163,29366,32963,34923,39200,44000,49388},
 {22000,26163,29366,31113,32963,39200,44000},
 {32963,36999,41530,44000,49388,55437,58733},
 {17461,20765,26163,31113,34923,39200,46616},
 {52325,58733,65925,78399,88000,104650,117466}
};
struct Tuning{
 uint32_t hz100[7]{};
 uint32_t style=0;
 Tuning(){select(0);}
 bool select(unsigned id){
  if(id>=7)return false;
  style=id;
  for(int i=0;i<7;i++)hz100[i]=scales[id][i];
  return true;
 }
 bool custom()const{
  if(style>=7)return true;
  for(int i=0;i<7;i++)if(hz100[i]!=scales[style][i])return true;
  return false;
 }
 uint32_t pitch(unsigned note,bool octave) const{
  return note<7 ? hz100[note]*(octave?2u:1u) : 0u;
 }
 bool set(unsigned note,int value){
  if(note>=7||value<6500||value>200000)return false;
  hz100[note]=value;
  return true;
 }
 bool valid() const{
  if(style>=7)return false;
  for(auto v:hz100)if(v<6500||v>200000)return false;
  return true;
 }
};
struct Settings{
 uint32_t version=0x52470303;
 uint8_t volume=32, lamp=65,rpm=8, sat=12;
 uint16_t floor=55,white[3]={100,100,100};
 uint8_t notes[7]={0,1,2,3,4,5,6};
 uint8_t octave=0; // Former padding byte. Keep the wire and NVS layout.
};
static_assert(sizeof(Settings)==24, "settings ABI");
inline bool migrate(Settings& s){
 if(s.version==0x52470302){s.version=Settings{}.version;return true;}
 if(s.version!=0x52470301)return false;
 s.version=Settings{}.version;
 s.octave=0;
 if(s.sat==24)s.sat=Settings{}.sat;
 return true;
}
struct Reading{
 uint16_t raw[3]={},clear=0;
 uint8_t rgb[3]={},depth=0;
 int16_t hue=-1;
 int8_t band=-1;
};
// Use the configured minimum in both directions. The frame gate below
// rejects isolated glitches without treating pale paper as a new color.
inline void classify(Reading& r,const Settings& c){
 float a[3]; int hi=0,lo=255;
 for(int i=0;i<3;i++){
  a[i]=r.raw[i]*100.f/c.white[i];
 }
 float top=fmaxf(1,fmaxf(a[0],fmaxf(a[1],a[2])));
 for(int i=0;i<3;i++){
  int x=r.rgb[i]=lroundf(255*a[i]/top);
  if(x>hi)hi=x;
  if(x<lo)lo=x;
 }
 r.band=-1;r.hue=-1;r.depth=0;
 int d=hi-lo;
 if(!d)return;
 // Retain the measured hue and saturation even for rejected samples.
 r.depth=uint8_t(100*d/hi);
 int R=r.rgb[0],G=r.rgb[1],B=r.rgb[2];
 float h=60.f*(R==hi?(G-B)/float(d):G==hi?2+(B-R)/float(d):4+(R-G)/float(d));
 if(h<0)h+=360;
 r.hue=int(h);
 if(r.clear<c.floor||r.clear>=20300||r.depth<c.sat)return;
 r.band=h<16||h>=335?0:h<43?1:h<75?2:h<165?3:h<205?4:h<260?5:6;
}
struct Gate{
 int8_t active=-1,candidate=-1;int hits=0;
 void feed(int x){
  if(candidate!=x){candidate=x;hits=0;}
  if(hits<3)hits++;
  if(hits>=(x<0?3:2))active=x;
 }
};
inline bool fresh(uint32_t now,uint32_t last){return uint32_t(now-last)<550;}
inline bool valid(const Settings &s){
 if(s.version!=Settings{}.version||s.octave>1||s.volume>100||s.lamp>100||s.rpm<1||s.rpm>33||s.sat<5||s.sat>95||s.floor<1||s.floor>15000)return false;
 for(auto v:s.white)if(!v)return false;
 for(auto v:s.notes)if(v>6)return false;
 return true;
}
inline int16_t measuredTenths(float degrees,uint32_t ms){
 if(!ms)return 0;
 return int16_t(lroundf(fabsf(degrees)*10000.f/(6.f*ms)));
}

#pragma once
#include <stdint.h>
#include <math.h>
struct Settings{
 uint32_t version=0x52470301;
 uint8_t volume=32, lamp=65,rpm=8, sat=24;
 uint16_t floor=55,white[3]={100,100,100};
 uint8_t notes[7]={0,1,2,3,4,5,6};
};
struct Reading{
 uint16_t raw[3]={},clear=0;
 uint8_t rgb[3]={},depth=0;
 int16_t hue=-1;
 int8_t band=-1;
};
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
 if(r.clear<c.floor||r.clear>=20300||!d||100*d<c.sat*hi)return;
 int R=r.rgb[0],G=r.rgb[1],B=r.rgb[2];
 float h=60.f*(R==hi?(G-B)/float(d):G==hi?2+(B-R)/float(d):4+(R-G)/float(d));
 if(h<0)h+=360;
 r.hue=int(h);
 r.band=h<16||h>=335?0:h<43?1:h<75?2:h<165?3:h<205?4:h<260?5:6;
 r.depth=uint8_t(100*d/hi);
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
 if(s.version!=Settings{}.version||s.volume>100||s.lamp>100||s.rpm<1||s.rpm>33||s.sat<5||s.sat>95||s.floor<1||s.floor>15000)return false;
 for(auto v:s.white)if(!v)return false;
 for(auto v:s.notes)if(v>6)return false;
 return true;
}
inline int16_t measuredTenths(float degrees,uint32_t ms){
 if(!ms)return 0;
 return int16_t(lroundf(fabsf(degrees)*10000.f/(6.f*ms)));
}

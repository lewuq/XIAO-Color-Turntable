#pragma once

bool pulseOK=false,fault=false;
#include "monitor.h"
void motorOff(){
 drv::enable(false);
 if(pulseOK)ledcWrite(D2,0);
 st.running=false;
}
void hwInit(){
 drv::begin();pinMode(D15,INPUT_PULLUP);pinMode(D19,INPUT_PULLUP);
 digitalWrite(D3,HIGH);
 st.driver=drv::configure();
 pulseOK=ledcAttach(D2,400,12);
 motorOff();
 st.driver&=pulseOK;
 event(st.driver?"TMC2209 ready":"TMC or STEP PWM fault");
}
void hardware(){
 stepMonitor();
 static uint32_t last=0,guardTime=0,angleTime=0,moving=0;
 static int hz=0;
 static float old=0;
 uint32_t now=millis();
 if(!digitalRead(D15)||!digitalRead(D19)){forceStop=true;emergency=true;}
 if(now-guardTime>=250&&st.driver&&!updating){
  guardTime=now;uint32_t f;
  if(!drv::readReg(0x6f,f)||(f&0x3f)){
   motorOff();event("TMC UART or driver fault; reboot after inspection");fault=true;
  }
 }
 if(now-angleTime>=100&&!updating){
  float a;bool ok=drv::readAngle(a);
  if(st.magnet&&ok){
   float delta=remainderf(a-old,360.f);
   st.measured=measuredTenths(delta,now-angleTime);
   if(fabsf(delta)>.15f)moving=now;
  }else{st.measured=0;moving=now;}
  if(ok)old=a;
  angleTime=now;st.magnet=ok;
 }
 if(st.running&&now-moving>1300){fault=true;event("AS5600 no motion; inspect and reboot");}
 if(fault)st.driver=false;
 auto &m=rx.state;
 const bool allowed=linked&&!emergency&&!forceStop&&!stopLatched&&!rx.busy&&!updating&&st.driver;
 static PlatterGate platter;
 const bool run=platter.update(now,allowed,m.mode,m.sensor,m.band,m.color.band);
 if(!run){
  if(st.running){
   motorOff();
   event(!linked?"Motor off: link timeout":!allowed?"Motor off: inhibit or fault":
         m.mode!=AUTO?"Motor off: stop command":!m.sensor?"Motor off: sensor lost":
         platter.blank?"Motor off: blank >4s":"Motor off: awaiting color");
  }
  hz=0;moving=now;quiet=true;return;
 }
 quiet=false;
 int target=(m.cfg.rpm*3200+30)/60;
 if(!hz||((now-last)>=12&&hz!=target)){
  last=now;hz=hz?constrain(target,hz-25,hz+25):53;
  if(!ledcChangeFrequency(D2,hz,12)||!ledcWrite(D2,2048)){
   motorOff();fault=true;event("STEP PWM failure");return;
  }
  if(!st.running){drv::enable(true);st.running=true;event("Motor on");}
 }
}

#pragma once
#include <stdint.h>

// Count commanded STEP pulses, including speed changes during a paper gap.
// Never start on white. Losing permission clears all remaining travel.
struct PaperRest {
 static constexpr uint32_t turn=3200u*1000;
 uint32_t at=0,left=0;
 bool advance(uint32_t now,unsigned hz,bool enabled,bool colored,bool paper){
  uint32_t dt=now-at;
  at=now;
  if(!enabled){left=0;return false;}
  if(colored){left=turn;return true;}
  if(!paper||!hz||!left||dt>=(left+hz-1)/hz){left=0;return false;}
  left-=dt*hz;
  return true;
 }
};

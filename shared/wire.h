#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <type_traits>
#include "model.h"

// Both targets use the same ESP32-S3 ABI. A version/size mismatch fails closed.
struct Request { uint32_t id=0; uint8_t op=0; int32_t val=0; };
struct State {
 Settings cfg;
 Reading color;
 uint8_t mode=AUTO;
 int8_t band=-1;
 uint8_t sensor=0,speaker=0,irq=0,driver=0,running=0,magnet=0,reverseLED=0,saved=0;
 int16_t measured=0;
 uint32_t ack=0;
};
struct Health {
 uint32_t free=0,low=0,largest=0,psram=0,frame=0,ioErrors=0,pcmErrors=0,bad=0,drops=0;
 uint8_t external=0;
};
enum class UpdateOp:uint8_t { Idle, Write, Commit, Cancel, Ack, Failed };
struct Update {
 uint32_t id=0,offset=0;
 UpdateOp op=UpdateOp::Idle;
};
struct Packet {
 uint32_t magic=0x52573301,boot=0,seq=0,echo=0,stamp=0,reply=0;
 char source=0;
 uint8_t busy=0;
 Request request;
 State state;
 Tuning tuning;
 Effects fx;
 Health health;
 Update update;
 uint32_t logId=0;
 char log[72]{};
};
static_assert(std::is_trivially_copyable<Packet>::value,"UART requires a fixed layout");
static_assert(sizeof(Packet)<300,"Keep a heartbeat below 30 ms on the wire");
namespace bus {
constexpr size_t chunk=768, tag=32, maxBody=sizeof(Packet)+chunk, maxRaw=maxBody+tag+2;
// COBS separates binary payloads with zero. Noise or a reset cannot permanently
// shift frame alignment. CRC rejects damaged traffic before HMAC verification.
constexpr size_t maxWire=maxRaw+maxRaw/254+3;
constexpr uint32_t period=50;
inline uint16_t crc(const uint8_t *p,size_t n){
 uint16_t c=0xffff;
 while(n--){
  c^=uint16_t(*p++)<<8;
  for(int i=0;i<8;++i)c=(c&0x8000)?(c<<1)^0x1021:c<<1;
 }
 return c;
}
inline size_t encode(uint8_t* raw,size_t n,uint8_t* out){
 if(!n||n>maxRaw-2)return 0;
 uint16_t c=crc(raw,n);
 raw[n++]=uint8_t(c);raw[n++]=uint8_t(c>>8);
 size_t pos=1,code=0;
 for(size_t i=0;i<n;i++){
  if(!raw[i]){out[code]=uint8_t(pos-code);code=pos++;}
  else{
   out[pos++]=raw[i];
   if(pos-code==255){out[code]=255;code=pos++;}
  }
 }
 out[code]=uint8_t(pos-code);out[pos++]=0;return pos;
}
struct Decoder {
 uint8_t bytes[maxWire]{};
 size_t used=0;
 bool overflow=false;
 uint32_t errors=0;
 size_t feed(uint8_t b){
  if(b){
   if(used<sizeof(bytes))bytes[used++]=b;
   else overflow=true;
   return 0;
  }
  if(!used)return 0;
  const auto n=used;used=0;
  if(overflow){overflow=false;errors++;return 0;}
  size_t i=0,j=0;
  while(i<n){
   uint8_t code=bytes[i++];
   if(i+code-1>n){errors++;return 0;}
   for(int k=1;k<code;k++)bytes[j++]=bytes[i++];
   if(code!=255&&i<n)bytes[j++]=0;
  }
  if(j<3||j>maxRaw||crc(bytes,j-2)!=(bytes[j-2]|(uint16_t(bytes[j-1])<<8))){
   errors++;return 0;
  }
  return j-2;
 }
};
inline bool sane(const Packet &p,char local,size_t extra){
 const State &s=p.state;
 if(p.source!=(local=='S'?'A':'S')||!p.boot||p.magic!=Packet{}.magic||
    !valid(s.cfg)||!p.tuning.valid()||!p.fx.valid()||s.mode<STOP||s.mode>MANUAL||
    s.band< -1||s.band>6||s.color.band< -1||s.color.band>6||p.log[sizeof p.log-1])return false;
 if(extra>chunk||(p.update.op==UpdateOp::Write)!=(extra>0))return false;
 if(local=='S')return (p.update.op==UpdateOp::Idle||p.update.op==UpdateOp::Ack||p.update.op==UpdateOp::Failed)&&!p.request.id;
 return (p.update.op==UpdateOp::Idle||p.update.op==UpdateOp::Write||
         p.update.op==UpdateOp::Commit||p.update.op==UpdateOp::Cancel)&&
        (!p.request.id||validCommand(p.request.op,p.request.val));
}
struct Session {
 uint32_t local=0,peer=0,seq=0,last=0,reply=0,rtt=0;
 bool proven=false;
 bool accept(const Packet& p,uint32_t now){
  if(peer!=p.boot){
   peer=p.boot;proven=false;
  }else if(int32_t(p.seq-seq)<=0)return false;
  seq=p.seq;
  if(p.echo==local&&fresh(now,p.reply)){
   proven=true;last=now;reply=p.reply;rtt=now-reply;
  }else proven=false;
  return true;
 }
 bool online(uint32_t now) const {return proven&&fresh(now,last)&&fresh(now,reply);}
};
// A lost acknowledgement must never cause a second write or a second commit.
struct Progress {
 uint32_t last=0,written=0;
 bool active=false,complete=false,ok=false;
 template<class Writer>
 bool apply(const Update& u,const uint8_t* data,size_t n,Writer& writer){
  if(!u.id)return false;
  if(last==u.id)return ok;
  last=u.id;ok=false;
  if(complete)return false;
  if(u.op==UpdateOp::Cancel){writer.cancel();active=false;return ok=true;}
  if(u.op==UpdateOp::Write&&u.offset==0){
   writer.cancel();active=true;written=0;
  }
  if(active&&u.offset==written){
   if(u.op==UpdateOp::Write&&n&&n<=chunk&&writer.feed(data,n)){
    written+=n;return ok=true;
   }
   if(u.op==UpdateOp::Commit&&!n&&writer.finish()){
    complete=true;active=false;return ok=true;
   }
  }
  writer.cancel();active=false;
  return false;
 }
};
}

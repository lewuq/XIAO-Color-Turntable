#pragma once
#include <mbedtls/md.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <atomic>
#include "private.h"
#include "wire.h"

constexpr char role=IS_AUDIO?'A':'S';
#if IS_AUDIO
static_assert(D18==12&&D19==11);
constexpr int peerRX=D19,peerTX=D18; // TP16 RX, TP15 TX
#else
static_assert(D6==43&&D7==44);
constexpr int peerRX=D7,peerTX=D6;   // CN1 pin 1 RX, pin 2 TX
#endif
Tuning tuning;
Effects effects;
Packet tx{},rx{};
State st;
Settings &cfg=st.cfg;
bool linked=false,forceStop=false,peerChanged=false;
#if !IS_AUDIO
bool stopLatched=false;
#endif
QueueHandle_t queueCmd=nullptr;
std::atomic<bool> updating(false),quiet(false),emergency(false);
SemaphoreHandle_t guard;
String history,status;
uint32_t rtt=0,linkDrops=0,sendErrors=0;
int32_t offsetMs=0;
bus::Session session;
bus::Decoder decoder;
bool uartOK=false;
uint32_t authErrors=0;

void event(const char *msg){
 String t=String(millis()/1000)+"s "+msg;
 Serial.println(t);
 xSemaphoreTake(guard,portMAX_DELAY);
 history+=t+"\n";
 while(history.length()>3600)history.remove(0,history.indexOf('\n')+1);
 #if IS_AUDIO
 ++tx.logId;
 snprintf(tx.log,sizeof tx.log,"%s",msg);
 #endif
 xSemaphoreGive(guard);
}
void startBus(){
 do{session.local=esp_random();}while(!session.local);
 tx.boot=session.local;tx.source=role;
 Serial2.setRxBufferSize(4096);
 Serial2.setTxBufferSize(2048);
 Serial2.begin(115200,SERIAL_8N1,peerRX,peerTX);
 uartOK=bool(Serial2);
 if(uartOK)Serial2.write(uint8_t(0));
 event(uartOK?"UART2 ready at 115200 8N1":"UART init failed: outputs disabled");
}
bool signPacket(const uint8_t *body,size_t bytes,uint8_t* out){
 return !mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),(const unsigned char*)LINK_KEY,strlen(LINK_KEY),body,bytes,out);
}
bool equalTag(const uint8_t *a,const uint8_t *b){
 volatile uint8_t e=0; for(size_t i=0;i<bus::tag;i++)e|=a[i]^b[i];return !e;
}
#include "ota.h"
#include "relay.h"

void parsePacket(const uint8_t* data,size_t size){
 if(size<sizeof(Packet)+bus::tag||size>bus::maxBody+bus::tag){decoder.errors++;return;}
 const size_t body=size-bus::tag;
 uint8_t tag[bus::tag];
 if(!signPacket(data,body,tag)||!equalTag(tag,data+body)){authErrors++;return;}
 Packet p;memcpy(&p,data,sizeof p);
 if(!bus::sane(p,role,body-sizeof p)){decoder.errors++;return;}
 const uint32_t now=millis();
 const bool change=session.peer!=p.boot;
 if(!session.accept(p,now))return;
 if(change){
  peerChanged=true;st.ack=0;tx.request={};
  resetRelay();
 }
 #if !IS_AUDIO
 if(p.logId&&(change||p.logId!=rx.logId)){
  char msg[96];snprintf(msg,sizeof msg,"[audio] %s",p.log);event(msg);
 }
 #endif
 rx=p;
 if(session.online(now)){
  rtt=session.rtt;offsetMs=int32_t(p.stamp-(now-rtt/2));
  onRelayFrame(data+sizeof p,body-sizeof p);
 }
}
void receive(){
 peerChanged=false;
 if(uartOK){
  // A bounded drain leaves time for the driver, command and sensor watchdogs.
  for(int i=0;i<2048&&Serial2.available();++i){
   int b=Serial2.read();if(b<0)break;
   size_t n=decoder.feed(uint8_t(b));
   if(n)parsePacket(decoder.bytes,n);
  }
 }
 bool ok=session.online(millis());
 if(linked!=ok){
  if(!ok)++linkDrops;
  event(ok?"UART peer online":"UART timeout: outputs off");
 }
 linked=ok;
}
void readHealth(){
 constexpr uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
 auto &h=tx.health;
 h.free=heap_caps_get_free_size(caps);h.low=heap_caps_get_minimum_free_size(caps);
 h.largest=heap_caps_get_largest_free_block(caps);h.psram=heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
 h.bad=decoder.errors+authErrors;h.drops=linkDrops;
}
void sendFrame(){
 static uint32_t sent=0,metrics=0;
 static uint8_t raw[bus::maxRaw],wire[bus::maxWire];
 const uint32_t now=millis();
 if(!uartOK||uint32_t(now-sent)<bus::period)return;
 if(now-metrics>=1000){readHealth();metrics=now;}
 // Never build up a queue of stale motor states behind a flash transfer.
 if(Serial2.availableForWrite()<int(bus::maxWire))return;
 sent=now;
 tx.seq++;tx.stamp=now;tx.reply=rx.stamp;tx.echo=rx.boot;tx.state=st;tx.busy=updating;
 #if IS_AUDIO
 tx.tuning=tuning;tx.fx=effects;
 #endif
 const size_t extra=relayPayload(raw+sizeof(Packet));
 memcpy(raw,&tx,sizeof tx);
 size_t bytes=sizeof tx+extra;
 if(!signPacket(raw,bytes,raw+bytes)){++sendErrors;return;}
 size_t n=bus::encode(raw,bytes+bus::tag,wire);
 if(!n||Serial2.write(wire,n)!=n)++sendErrors;
}

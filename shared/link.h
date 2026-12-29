#pragma once
#include <WiFiUdp.h>
#include <mbedtls/md.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <atomic>
#include "private.h"
#include "model.h"
constexpr char role=IS_AUDIO?'A':'S';
constexpr uint16_t port=34725;
enum Command:uint8_t{NONE,STOP,AUTO,MANUAL,VOL,LAMP,SPEED,SAT,FLOOR,WHITE,RESETWHITE,MAP,INVERT,SAVE};
struct Request{uint32_t id; uint8_t op; int val;};
struct State{
 Settings cfg;
 Reading color;
 uint8_t mode=AUTO;
 int8_t band=-1;
 bool sensor=false,speaker=false,irq=false,driver=false,running=false,magnet=false,reverseLED=false,saved=false;
 int16_t measured=0;
 uint32_t ack=0;
};
struct Packet{
 uint32_t magic=0x73503205,boot=0,seq=0,echo=0,stamp=0,reply=0;
 char source=role;
 bool busy=false;
 Request request{};
 State state{};
 uint8_t mac[32];
};
Packet tx{},rx{};
uint32_t heard=0,bootId=0;
bool linked=false,forceStop=false;
State st;
Settings &cfg=st.cfg;
QueueHandle_t queueCmd;
std::atomic<bool> updating(false),quiet(false),emergency(false);
SemaphoreHandle_t guard;
String history,status;
void event(const char *msg){
 String t=String(millis()/1000)+"s "+msg;
 Serial.println(t);
 xSemaphoreTake(guard,portMAX_DELAY);
 history+=t+"\n";
 while(history.length()>2800)history.remove(0,history.indexOf('\n')+1);
 xSemaphoreGive(guard);
}
WiFiUDP udp;
uint32_t rtt=0;
int32_t offsetMs=0;
bool signPacket(const Packet &p,uint8_t* out){
 return !mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),(const unsigned char*)LINK_KEY,strlen(LINK_KEY),(const unsigned char*)&p,offsetof(Packet,mac),out);
}
bool equalTag(const uint8_t *a,const uint8_t *b){
 volatile uint8_t e=0; for(int i=0;i<32;i++)e|=a[i]^b[i];return !e;
}
IPAddress partner;
void receive(){
 for(int i=0;i<5;i++){
  int n=udp.parsePacket();if(!n)break;
  Packet p;uint8_t tag[32];
  if(n!=sizeof p){udp.clear();continue;}
  if(udp.read((uint8_t*)&p,sizeof p)!=sizeof p||p.source==role||p.magic!=tx.magic||!signPacket(p,tag)||!equalTag(tag,p.mac))continue;
  if(p.boot==rx.boot&&int32_t(p.seq-rx.seq)<=0)continue;
  if(IS_AUDIO)partner=udp.remoteIP();
  if(p.boot!=rx.boot){linked=false;heard=0;tx.request={};st.ack=0;}
  rx=p;
  if(p.echo==bootId&&fresh(millis(),p.reply)){
   heard=millis();rtt=heard-p.reply;offsetMs=int32_t(p.stamp-(heard-rtt/2));
  }
 }
 bool ok=heard&&fresh(millis(),heard)&&fresh(millis(),rx.reply);
 static bool prev=false;
 if(ok!=prev){event(ok?"Peer online":"Link timeout: outputs off");prev=ok;}
 linked=ok;
}
void sendFrame(){
 static uint32_t sent=0;
 if(millis()-sent<50)return;
 sent=millis();
 if(IS_AUDIO?!rx.boot:WiFi.status()!=WL_CONNECTED)return;
 tx.boot=bootId;tx.seq++;tx.stamp=sent;tx.reply=rx.stamp;tx.echo=rx.boot;tx.state=st;tx.busy=updating;
 if(signPacket(tx,tx.mac)&&udp.beginPacket(partner,port)){udp.write((uint8_t*)&tx,sizeof tx);udp.endPacket();}
}

#pragma once
#include "link.h"
#if IS_AUDIO
#include "../audio/src/sound.h"
#else
#include <esp_wifi.h>
#include "../STEP/src/motion.h"
#include "portal.h"
#endif
void setup(){
 Serial.begin(115200);
 guard=xSemaphoreCreateMutex();
 if(!guard)abort();
 event(IS_AUDIO?"Ringwood-A 1.3.0":"Ringwood-S 1.3.0");
 hwInit();
 startBus();
 #if !IS_AUDIO
 queueCmd=xQueueCreate(12,sizeof(Request));
 relayQueue=xQueueCreate(1,sizeof(Block));replyQueue=xQueueCreate(1,sizeof(Update));
 if(!queueCmd){motorOff();abort();}
 if(!relayQueue||!replyQueue)event("Audio OTA queue allocation failed");
 WiFi.persistent(false);WiFi.mode(WIFI_AP);WiFi.setSleep(false);
 if(esp_wifi_set_bandwidth(WIFI_IF_AP,WIFI_BW_HT20)!=ESP_OK)event("AP bandwidth unchanged");
 IPAddress ip(192,168,41,1);
 bool ap=WiFi.softAPConfig(ip,ip,IPAddress(255,255,255,0))&&WiFi.softAP("Ring-Audio",AP_KEY,6,0,5);
 event(ap?"STEP hosts Ring-Audio 192.168.41.1":"AP failed");
 startPortal();
 #endif
}
void loop(){
 #if IS_AUDIO
 const bool had=linked;
 #endif
 receive();
 serviceRelay();
 #if IS_AUDIO
 if((peerChanged||(had&&!linked))&&st.mode==MANUAL)apply({0,STOP,0});
 if(linked&&rx.request.id&&rx.request.id!=st.ack&&
    (rx.request.op==STOP||(!updating&&!rx.busy))){
  apply(rx.request);st.ack=rx.request.id;
 }
 #else
 static uint32_t id=0;
 if(tx.request.id&&linked&&rx.state.ack==tx.request.id){
  if(tx.request.op==STOP&&rx.state.mode==STOP)forceStop=false;
  if((tx.request.op==AUTO||tx.request.op==MANUAL)&&rx.state.mode==tx.request.op)stopLatched=false;
  tx.request={};
 }
 // An audio-only reset must not undo an acknowledged stop on the manager.
 if(peerChanged&&stopLatched)forceStop=true;
 if(emergency.exchange(false)){
  stopLatched=true;forceStop=true;xQueueReset(queueCmd);
  if(tx.request.op!=STOP)tx.request={};
 }
 if(!linked||updating||peerChanged){
  xQueueReset(queueCmd);
  if(tx.request.op!=STOP)tx.request={};
 }
 if(!tx.request.id){
  if(forceStop)tx.request.op=STOP;
  else if(linked&&!updating)xQueueReceive(queueCmd,&tx.request,0);
  if(tx.request.op!=NONE){
   if(++id==0)++id;
   tx.request.id=id;
  }
 }
 #endif
 hardware();sendFrame();
 #if !IS_AUDIO
 static uint32_t last=0;
 if(millis()-last>=130){last=millis();publish();}
 #endif
 delay(2);
}

#pragma once
#include "link.h"
#include <esp_wifi.h>
#if IS_AUDIO
#include "../audio/src/sound.h"
#else
#include "../STEP/src/motion.h"
#endif
#include "portal.h"
void setup(){
 Serial.begin(115200);
 guard=xSemaphoreCreateMutex();queueCmd=xQueueCreate(12,sizeof(Request));
 event(IS_AUDIO?"Ringwood-A 1.2.7":"Ringwood-S 1.2.7");
 hwInit();
 WiFi.persistent(false);WiFi.mode(IS_AUDIO?WIFI_AP:WIFI_AP_STA);WiFi.setSleep(false);
 // Keep both APs on the same narrow channel. The station can still find
 // older audio firmware on another channel during a rolling upgrade.
 constexpr int radioChannel=6;
 if(esp_wifi_set_bandwidth(WIFI_IF_AP,WIFI_BW_HT20)!=ESP_OK)event("AP bandwidth unchanged");
 IPAddress ip(192,168,IS_AUDIO?41:42,1);
 WiFi.softAPConfig(ip,ip,IPAddress(255,255,255,0));
 bool ap=WiFi.softAP(IS_AUDIO?"Ring-Audio":"Ring-Step",AP_KEY,radioChannel,0,5);
 event(ap?(IS_AUDIO?"Ring-Audio 192.168.41.1":"Ring-Step 192.168.42.1"):"AP failed");
 #if !IS_AUDIO
 if(esp_wifi_set_bandwidth(WIFI_IF_STA,WIFI_BW_HT20)!=ESP_OK)event("STA bandwidth unchanged");
 partner=IPAddress(192,168,41,1);
 WiFi.setAutoReconnect(true);WiFi.begin("Ring-Audio",AP_KEY,radioChannel);
 #endif
 bootId=esp_random()|1;
 if(!udp.begin(port))event("UDP failed");
 startPortal();
}
void loop(){
 bool had=linked;
 receive();
 #if IS_AUDIO
 if(had&&!linked&&st.mode==MANUAL)apply({0,STOP,0});
 #endif
 Request req{};
 #if IS_AUDIO
 if(linked&&rx.request.id&&rx.request.id!=st.ack){apply(rx.request);st.ack=rx.request.id;}
 while(xQueueReceive(queueCmd,&req,0)==pdTRUE)apply(req);
 if(emergency.exchange(false)){apply({0,STOP,0});}
 #else
 static uint32_t retry=0,id=0;
 if(WiFi.status()!=WL_CONNECTED&&millis()-retry>9000){retry=millis();WiFi.reconnect();}
 if(tx.request.id&&linked&&rx.state.ack==tx.request.id){
  if(tx.request.op==STOP)forceStop=false;
  tx.request={};
 }
 if(emergency.exchange(false)){
  forceStop=true;xQueueReset(queueCmd);tx.request={++id,STOP,0};
 }
 if(!linked){xQueueReset(queueCmd);if(tx.request.op!=STOP)tx.request={};}
 if(forceStop&&!tx.request.id)tx.request={++id,STOP,0};
 if(linked&&!tx.request.id&&xQueueReceive(queueCmd,&req,0)==pdTRUE){
  req.id=++id;tx.request=req;
 }
 #endif
 hardware();sendFrame();
 static uint32_t last=0;
 if(millis()-last>=130){last=millis();publish();}
 delay(2);
}

#pragma once
#include "page.h"
std::atomic<bool> webOnline(false);
WebServer web(80);
void publish(){
 webOnline=linked;
 auto &a=IS_AUDIO?st:rx.state;
 auto &m=IS_AUDIO?rx.state:st;
 auto &c=a.cfg;auto&r=a.color;
 static int last=-3;
 if(a.band!=last){
  last=a.band;char msg[128];
  const char* reason=!a.sensor?"no sensor":r.clear<c.floor?"dark":r.clear>=20300?"overexposed":r.band<0?"low saturation":"color";
  snprintf(msg,sizeof msg,"Band %d RGB %u %u %u C %u H %d S %u%% min %u%% %s",last,r.rgb[0],r.rgb[1],r.rgb[2],r.clear,r.hue,r.depth,c.sat,reason);event(msg);
 }
 const auto &tune=IS_AUDIO?tuning:rx.tuning;
 const auto &freq=tune.hz100;
 char data[1152];
 snprintf(data,sizeof data,
 R"({"role":"%c","online":%d,"ms":%lu,"rtt":%lu,"offset":%ld,"mode":%d,"band":%d,"rgb":[%u,%u,%u],"raw":[%u,%u,%u],"c":%u,"h":%d,"depth":%d,"irq":%d,"sensor":%d,"audio":%d,"motor":%d,"driver":%d,"mag":%d,"actual":%d,"volume":%u,"led":%u,"speed":%u,"sat":%u,"octave":%u,"style":%lu,"custom":%d,"hz100":[%lu,%lu,%lu,%lu,%lu,%lu,%lu],"tunable":%d,"floor":%u,"invert":%d,"saved":%d,"map":[%d,%d,%d,%d,%d,%d,%d],"busy":%d,"pending":%d})",
 role,linked,millis(),rtt,offsetMs,a.mode,a.band,r.rgb[0],r.rgb[1],r.rgb[2],r.raw[0],r.raw[1],r.raw[2],r.clear,r.hue,r.depth,a.irq,a.sensor,a.speaker,m.running,m.driver,m.magnet,m.measured,c.volume,c.lamp,c.rpm,c.sat,c.octave,tune.style,int(tune.custom()),freq[0],freq[1],freq[2],freq[3],freq[4],freq[5],freq[6],int(c.version==Settings{}.version),c.floor,a.reverseLED,a.saved,c.notes[0],c.notes[1],c.notes[2],c.notes[3],c.notes[4],c.notes[5],c.notes[6],int(updating||rx.busy),int(tx.request.id!=0));
 xSemaphoreTake(guard,portMAX_DELAY);status=data;xSemaphoreGive(guard);
}
bool authorized(bool write=false){
 return web.authenticate("seeed",WEB_KEY)&&(!write||web.header("X-Ring")=="1");
}
void respond(int code,const String& msg){web.send(code,"text/plain; charset=utf-8",msg);}
void command(){
 if(!authorized(true))return respond(403,"Forbidden");
 String op=web.arg("k"),s=web.arg("v");
 if(s.length()>6||!s.length())return respond(400,"Missing value");
 for(char ch:s)if(!isDigit(ch))return respond(400,"Invalid number");
 struct Spec{const char* name;uint8_t id;int lo,hi;};
 const Spec specs[]={{"stop",STOP,0,0},{"auto",AUTO,0,0},{"manual",MANUAL,0,0},{"volume",VOL,0,100},{"led",LAMP,0,100},{"speed",SPEED,1,33},{"sat",SAT,5,95},{"floor",FLOOR,1,15000},{"white",WHITE,0,0},{"reset",RESETWHITE,0,0},{"map",MAP,0,66},{"invert",INVERT,0,1},{"save",SAVE,0,0},{"octave",OCTAVE,0,1},
  {"hz0",HZ0,6500,200000},{"hz1",HZ1,6500,200000},{"hz2",HZ2,6500,200000},
  {"hz3",HZ3,6500,200000},{"hz4",HZ4,6500,200000},{"hz5",HZ5,6500,200000},
  {"hz6",HZ6,6500,200000},{"standard",STANDARD,0,0},{"listen",LISTEN,0,6},{"style",STYLE,0,6}};
 for(auto &sp:specs)if(op==sp.name){
  int v=s.toInt();if(v<sp.lo||v>sp.hi||(sp.id==MAP&&v%10>6))break;
  if(sp.id==STOP){emergency=true;return respond(200,"STOP");}
  if(updating||(!IS_AUDIO&&!webOnline))return respond(409,"请等待双板连接");
  Request r{0,sp.id,v};
  if(xQueueSend(queueCmd,&r,0)!=pdPASS)return respond(503,"队列已满");
  return respond(202,"已排队");
 }
 respond(400,"Invalid control");
}
// File = 4-byte RW1+role, little-endian length, HMAC-SHA256(header[0:8]+app), app.
struct Transfer{
 esp_ota_handle_t handle=0;const esp_partition_t *target=nullptr;
 mbedtls_md_context_t ctx{};
 uint8_t hdr[40]{};uint32_t used=0,len=0,received=0;
 bool active=false,done=false;
 void cancel(){
  if(handle)esp_ota_abort(handle);
  mbedtls_md_free(&ctx);*this=Transfer{};updating=false;
 }
 bool feed(uint8_t *data,size_t size){
  if(used<40){
   size_t k=min(size,size_t(40-used));memcpy(hdr+used,data,k);
   used+=k;size-=k;data+=k;
   if(used<40)return true;
   memcpy(&len,hdr+4,4);
   target=esp_ota_get_next_update_partition(nullptr);
   if(memcmp(hdr,"RW1",3)||hdr[3]!=role||!target||len<1024||len>target->size)return false;
   if(mbedtls_md_setup(&ctx,mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),1)||
      mbedtls_md_hmac_starts(&ctx,(const unsigned char*)OTA_KEY,strlen(OTA_KEY))||
      mbedtls_md_hmac_update(&ctx,hdr,8))return false;
   if(esp_ota_begin(target,OTA_WITH_SEQUENTIAL_WRITES,&handle)!=ESP_OK)return false;
  }
  if(!size)return true;
  if(size>len-received||mbedtls_md_hmac_update(&ctx,data,size)||esp_ota_write(handle,data,size)!=ESP_OK)return false;
  received+=size;return true;
 }
 bool finish(){
  uint8_t tag[32];
  if(!handle||received!=len||mbedtls_md_hmac_finish(&ctx,tag)||!equalTag(tag,hdr+8))return false;
  auto result=esp_ota_end(handle);handle=0;
  return result==ESP_OK&&esp_ota_set_boot_partition(target)==ESP_OK;
 }
} transfer;
void upload(){
 auto &u=web.upload();auto&t=transfer;
 if(u.status==UPLOAD_FILE_START){
  if(!authorized(true)||u.name!="firmware"||t.done)return;
  t.cancel();updating=true;emergency=true;event("OTA: pause");
  delay(650);if(!quiet){t.cancel();return;}
  t.active=true;
 }else if(t.active){
  if(u.status==UPLOAD_FILE_WRITE){if(!t.feed(u.buf,u.currentSize))t.cancel();}
  else if(u.status==UPLOAD_FILE_END){
   if(t.finish()){t.done=true;t.active=false;event("OTA verified");}else t.cancel();
  }else if(u.status==UPLOAD_FILE_ABORTED)t.cancel();
 }
}
void portalTask(void*){
 const char* keys[]={"X-Ring"};web.collectHeaders(keys,1);
 web.on("/",HTTP_GET,[]{
  if(!authorized())return web.requestAuthentication();
  web.sendHeader("Cache-Control","no-store");web.send_P(200,"text/html; charset=utf-8",PAGE);
 });
 for(auto path:{"/state","/log"})web.on(path,HTTP_GET,[]{
  if(!authorized())return web.requestAuthentication();
  bool log=web.uri()=="/log";
  xSemaphoreTake(guard,portMAX_DELAY);String s=log?history:status;xSemaphoreGive(guard);
  web.sendHeader("Cache-Control","no-store");web.send(200,log?"text/plain; charset=utf-8":"application/json",s);
 });
 web.on("/control",HTTP_POST,command);
 web.on("/ota",HTTP_POST,[]{
  if(!authorized(true))return respond(403,"Forbidden");
  if(!transfer.done){transfer.cancel();event("OTA rejected");return respond(400,"升级失败，请检查板型、密钥与文件");}
  respond(200,"升级成功，即将重启");delay(900);ESP.restart();
 },upload);
 web.begin();
 for(;;){
  web.handleClient();
  if(transfer.done){delay(900);ESP.restart();}
  if(transfer.active)transfer.cancel();
  delay(3);
 }
}
void startPortal(){
 if(xTaskCreatePinnedToCore(portalTask,"portal",12288,nullptr,2,nullptr,0)!=pdPASS)event("Portal failed");
}

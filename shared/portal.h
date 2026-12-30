#pragma once
#include "page.h"
std::atomic<bool> webOnline(false),webStopped(false),webBusy(false);
WebServer web(80);
void publish(){
 auto &a=rx.state;auto &m=st;auto &c=a.cfg;auto&r=a.color;
 bool pending=tx.request.id||uxQueueMessagesWaiting(queueCmd)||emergency||forceStop;
 webOnline=linked;
 webStopped=quiet&&!pending&&!m.running&&linked&&a.mode==STOP;
 webBusy=linked&&rx.busy;
 static int last=-3;
 if(linked&&a.band!=last){
  last=a.band;char msg[128];
  const char* reason=!a.sensor?"no sensor":r.clear<c.floor?"dark":r.clear>=20300?"overexposed":r.band<0?"low saturation":"color";
  snprintf(msg,sizeof msg,"Band %d RGB %u %u %u C %u H %d S %u%% min %u%% %s",last,r.rgb[0],r.rgb[1],r.rgb[2],r.clear,r.hue,r.depth,c.sat,reason);event(msg);
 }
 const auto &tune=rx.tuning;
 const auto &freq=tune.hz100;
 const auto &f=rx.fx;
 const auto &h=rx.health;
 static char data[1600];
 int n=snprintf(data,sizeof data,
 R"({"role":"S","online":%d,"ms":%lu,"rtt":%lu,"offset":%ld,"mode":%d,"band":%d,"rgb":[%u,%u,%u],"raw":[%u,%u,%u],"c":%u,"h":%d,"depth":%d,"irq":%d,"sensor":%d,"audio":%d,"motor":%d,"driver":%d,"mag":%d,"actual":%d,"volume":%u,"led":%u,"speed":%u,"sat":%u,"octave":%u,"style":%lu,"custom":%d,"hz100":[%lu,%lu,%lu,%lu,%lu,%lu,%lu],"tunable":%d,"floor":%u,"invert":%d,"saved":%d,"map":[%d,%d,%d,%d,%d,%d,%d],"busy":%d,"pending":%d,)"
 R"("low":%d,"mid":%d,"high":%d,"echo":%u,"room":%u,"bad":%lu,"drops":%lu,"remoteBad":%lu,"remoteDrops":%lu,"frame":%lu,"ioErrors":%lu,"pcmErrors":%lu,"heap":%lu,"minHeap":%lu,"largest":%lu,"psram":%lu,"external":%u,"stepHeap":%lu})",
 linked,millis(),rtt,offsetMs,a.mode,a.band,r.rgb[0],r.rgb[1],r.rgb[2],r.raw[0],r.raw[1],r.raw[2],r.clear,r.hue,r.depth,a.irq,a.sensor,a.speaker,m.running,m.driver,m.magnet,m.measured,c.volume,c.lamp,c.rpm,c.sat,c.octave,tune.style,int(tune.custom()),freq[0],freq[1],freq[2],freq[3],freq[4],freq[5],freq[6],int(c.version==Settings{}.version),c.floor,a.reverseLED,a.saved,c.notes[0],c.notes[1],c.notes[2],c.notes[3],c.notes[4],c.notes[5],c.notes[6],int(updating||(linked&&rx.busy)),int(pending),
 f.low,f.mid,f.high,f.delay,f.reverb,decoder.errors+authErrors,linkDrops,h.bad,h.drops,h.frame,h.ioErrors,h.pcmErrors,h.free,h.low,h.largest,h.psram,h.external,tx.health.free);
 if(n<0||size_t(n)>=sizeof data)return;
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
 size_t start=s[0]=='-'?1:0;
 if(s.length()==start)return respond(400,"Invalid number");
 for(size_t i=start;i<s.length();++i)if(!isDigit(s[i]))return respond(400,"Invalid number");
 struct Spec{const char* name;uint8_t id;};
 static const Spec specs[]={
  {"stop",STOP},{"auto",AUTO},{"manual",MANUAL},{"volume",VOL},{"led",LAMP},{"speed",SPEED},
  {"sat",SAT},{"floor",FLOOR},{"white",WHITE},{"reset",RESETWHITE},{"map",MAP},{"invert",INVERT},
  {"save",SAVE},{"octave",OCTAVE},{"hz0",HZ0},{"hz1",HZ1},{"hz2",HZ2},{"hz3",HZ3},{"hz4",HZ4},
  {"hz5",HZ5},{"hz6",HZ6},{"standard",STANDARD},{"listen",LISTEN},{"style",STYLE},
  {"low",EQLOW},{"mid",EQMID},{"high",EQHIGH},{"echo",ECHOLEVEL},{"room",ROOMLEVEL},{"fxreset",FXRESET}
 };
 for(auto &sp:specs)if(op==sp.name){
  int v=s.toInt();if(!validCommand(sp.id,v))break;
  if(sp.id==STOP){emergency=true;return respond(200,"STOP");}
  if(updating||webBusy||!webOnline)return respond(409,"请检查 UART 连接及升级状态");
  Request r{0,sp.id,v};
  if(xQueueSend(queueCmd,&r,0)!=pdPASS)return respond(503,"队列已满");
  return respond(202,"已排队");
 }
 respond(400,"Invalid control");
}

// Firmware never accumulates in RAM. On an audio upload the authenticated
// image is verified on AUDIO, including its role, before selecting the partition.
struct UploadJob {
 bool audio=false,active=false,done=false;
 uint32_t offset=0;
 void cancel(){
  if(active&&audio&&webOnline)relayBlock(UpdateOp::Cancel,offset);
  if(!audio)transfer.cancel();
  *this={};updating=false;
 }
 void write(const uint8_t *data,size_t size){
  while(size){
   const size_t n=min(size,bus::chunk);
   bool ok=audio?relayBlock(UpdateOp::Write,offset,data,n):transfer.feed(data,n);
   if(!ok){cancel();return;}
   offset+=n;data+=n;size-=n;
  }
 }
} job;
void upload(){
 auto &u=web.upload();
 if(u.status==UPLOAD_FILE_START){
  if(!authorized(true)||job.done||job.active||webBusy)return;
  if(u.name!="firmware"&&u.name!="audio")return;
  job.audio=u.name=="audio";
  if((webOnline&&!webStopped)||(job.audio&&!webOnline))return;
  updating=true;emergency=true;
  // Wait for the hardware loop to drop enable, then for a peer STOP report.
  delay(180);
  for(int i=0;i<60&&(!quiet||(webOnline&&!webStopped));++i)delay(20);
  if(!quiet||(webOnline&&!webStopped)||(job.audio&&!webOnline)){job.cancel();return;}
  job.active=true;
  event(job.audio?"OTA audio via UART":"OTA STEP");
 }else if(job.active){
  if(u.status==UPLOAD_FILE_WRITE)job.write(u.buf,u.currentSize);
  else if(u.status==UPLOAD_FILE_END){
   bool ok=job.audio?relayBlock(UpdateOp::Commit,job.offset):transfer.finish();
   if(ok){job.done=true;job.active=false;event("OTA verified");}else job.cancel();
  }else if(u.status==UPLOAD_FILE_ABORTED)job.cancel();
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
  if(!job.done){job.cancel();event("OTA rejected");return respond(400,"升级失败，请确认已停止、板型和密钥匹配，音频板 UART 在线");}
  respond(200,job.audio?"音频板已校验，正在重启。请等待 UART 恢复。":"电机板已校验，正在重启。请重新连接 Ring-Audio。");
 },upload);
 web.begin();
 for(;;){
  web.handleClient();
  if(job.done){
   if(!job.audio){delay(900);ESP.restart();}
   else{delay(1800);job={};updating=false;}
  }else if(job.active)job.cancel();
  delay(3);
 }
}
void startPortal(){
 if(xTaskCreatePinnedToCore(portalTask,"portal",12288,nullptr,2,nullptr,0)!=pdPASS)event("Portal failed");
}

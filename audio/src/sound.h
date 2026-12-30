#pragma once
#include "board_pins.h"
#include "es8388.h"
#include "chime.h"
#include <driver/i2s_std.h>
static_assert(D16==10 && D17==13 && D4==5 && D5==6);
Preferences prefs;
bool dirty=false;
uint32_t changed=0;
struct Profile{Settings config;uint8_t inverted;};
void loadProfile(){
 if(!prefs.begin("ringmusic",false)){event("NVS unavailable");return;}
 // Hold on a one-time firmware migration even when a color is under the arm.
 if(prefs.getUInt("revision",0)!=130){
  if(prefs.getBytesLength("profile"))st.mode=STOP;
  prefs.putUInt("revision",130);
 }
 if(prefs.getBool("otaHold",false)){st.mode=STOP;prefs.remove("otaHold");}
 Effects fx;
 if(prefs.getBytesLength("effects")==sizeof fx&&prefs.getBytes("effects",&fx,sizeof fx)==sizeof fx&&fx.valid())effects=fx;
 Tuning saved;
 if(prefs.getBytesLength("frequency")==sizeof saved&&
    prefs.getBytes("frequency",&saved,sizeof saved)==sizeof saved&&saved.valid())tuning=saved;
 // Upgrade a custom v1.1 scale without overwriting it. The former factory
 // C-major table is replaced by Air only once during the version transition.
 if(prefs.getBytesLength("frequency")==sizeof saved.hz100){
  saved.select(2);
  if(prefs.getBytes("frequency",saved.hz100,sizeof saved.hz100)==sizeof saved.hz100&&
     saved.valid()&&saved.custom())tuning=saved;
 }
 Profile data{};
 if(prefs.getBytesLength("profile")==sizeof data&&prefs.getBytes("profile",&data,sizeof data)==sizeof data){
 bool migrated=migrate(data.config);
 if(!valid(data.config)){event("Invalid profile");return;}
 cfg=data.config;st.reverseLED=data.inverted;st.saved=true;event("NVS profile restored");
 if(migrated){
  // Do not restart at the old maximum while converting the gain profile.
  st.mode=STOP;dirty=true;st.saved=false;changed=millis();
  event("Profile 1.2: check volume before Auto");
 }
 }
}
void storeProfile(){
 Profile data{cfg,uint8_t(st.reverseLED)};
 st.saved=prefs.putBytes("profile",&data,sizeof data)==sizeof data&&
          prefs.putBytes("frequency",&tuning,sizeof tuning)==sizeof tuning&&
          prefs.putBytes("effects",&effects,sizeof effects)==sizeof effects;
 dirty=!st.saved;changed=millis();event(dirty?"NVS write failed":"Profile saved");
}
Es8388 codec;
i2s_chan_handle_t i2sOut;
std::atomic<unsigned> pcmBlocks{0},pcmErrors{0},peak{0};
struct Voice{uint32_t word,style;Effects fx;bool gap;};
chime::Engine engine;
QueueHandle_t tones=nullptr;
void synth(void*){
 int32_t buf[256];Voice voice{};
 for(;;){
  if(xQueueReceive(tones,&voice,0)==pdPASS)engine.configure(voice.fx);
  engine.render(voice.word,buf,voice.style,voice.gap);
  size_t sent=0;
  if(i2s_channel_write(i2sOut,buf,sizeof buf,&sent,80)!=ESP_OK||sent!=sizeof buf){++pcmErrors;delay(5);}
  else {++pcmBlocks;unsigned hi=0;for(int i=0;i<256;i+=2)hi=max(hi,unsigned(abs(buf[i]/65536)));if(hi>peak.load())peak=hi;}
 }
}
bool speakerInit(){
 pinMode(D15,OUTPUT);digitalWrite(D15,LOW);
 // Let a slow codec rail settle before the I2C bus is handed to the reader.
 for(int attempt=0;!codec.prepare();++attempt){
  if(attempt>=2)return false;
  delay(80);
 }
 i2s_chan_config_t cc=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO,I2S_ROLE_MASTER);
 cc.dma_frame_num=128;cc.dma_desc_num=10;cc.auto_clear_after_cb=true;
 if(i2s_new_channel(&cc,&i2sOut,nullptr)!=ESP_OK)return false;
 i2s_std_config_t out={
 .clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(chime::rate),
 .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_STEREO),
 .gpio_cfg={.mclk=(gpio_num_t)D2,.bclk=(gpio_num_t)D1,.ws=(gpio_num_t)D3,.dout=(gpio_num_t)D6,.din=I2S_GPIO_UNUSED}};
 if(i2s_channel_init_std_mode(i2sOut,&out)||i2s_channel_enable(i2sOut)||!codec.start(OutputRoute::Speaker)||!codec.setMuted(false))return false;
 codec.reportPlaybackRegisters(OutputRoute::Speaker);
 engine.begin();
 tx.health.external=engine.external?1:engine.lines?2:0;
 event(engine.external?"DSP delay lines in PSRAM":engine.lines?"DSP internal RAM fallback":"DSP dry mode: no delay memory");
 tones=xQueueCreate(1,sizeof(Voice));
 if(!tones||xTaskCreatePinnedToCore(synth,"chimes",4096,nullptr,4,nullptr,1)!=pdPASS)return false;
 digitalWrite(D15,HIGH);return true;
}
Gate gate;
bool pwm=false;
void illuminate(){
 uint32_t duty=(updating?0:cfg.lamp)*255/100;
 if(pwm)ledcWrite(D17,st.reverseLED?255-duty:duty);
}
bool regWrite(uint8_t addr,int value=-1){
 Wire.beginTransmission(0x29);Wire.write(addr);
 if(value>=0)Wire.write(uint8_t(value));
 return Wire.endTransmission()==0;
}
bool regRead(uint8_t addr,uint8_t*data,int n){
 Wire.beginTransmission(0x29);Wire.write(addr);
 if(Wire.endTransmission(false)||Wire.requestFrom(uint8_t(0x29),size_t(n),true)!=n)return false;
 for(int i=0;i<n;i++)data[i]=Wire.read();
 return true;
}
bool probe(){
 uint8_t id=0;
 if(!regRead(0x92,&id,1)||(id!=0x44&&id!=0x4d))return false;
 if(!regWrite(0x80,1))return false;
 delay(4);
 return regWrite(0x81,236)&&regWrite(0x8f,1)&&regWrite(0x8c,0)&&regWrite(0xe6)&&regWrite(0x80,0x13);
}
// After codec setup only this task uses Wire. The main loop owns calibration,
// the gate, st and the UART protocol. Never wait for a sample or build a backlog.
struct ColorFrame {
 uint32_t at,seq,errors;
 uint16_t channel[4];
 bool irq,valid;
};
QueueHandle_t latestColor=nullptr;
TaskHandle_t colorReader=nullptr;
uint32_t frameSeq=0,frameAt=0,ioErrors=0;
void ARDUINO_ISR_ATTR onColor(){
 BaseType_t wake=pdFALSE;
 vTaskNotifyGiveFromISR(colorReader,&wake);
 if(wake==pdTRUE)portYIELD_FROM_ISR();
}
void colorTask(void*){
 colorReader=xTaskGetCurrentTaskHandle();
 attachInterrupt(D16,onColor,FALLING);
 bool online=false;
 ColorFrame f{};
 uint32_t lastGood=0,lastIRQ=0;
 for(;;){
  if(updating){online=false;delay(50);continue;}
  if(!online){
   online=probe();
   if(!online){
    f.valid=false;f.at=millis();++f.errors;
    xQueueOverwrite(latestColor,&f);
    delay(1200);continue;
   }
   lastGood=millis();lastIRQ=0;
   ulTaskNotifyTake(pdTRUE,0);
  }
  // Integration is about 48 ms. Accept a conversion IRQ or poll at 52 ms.
  delay(39);
  if(ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(13)))lastIRQ=millis();
  if(updating)continue;
  uint8_t statusReg=0;
  bool ok=regRead(0x93,&statusReg,1)&&(statusReg&1)
    &&regRead(0xb4,(uint8_t*)f.channel,8)&&regWrite(0xe6);
  f.at=millis();
  if(!ok){
   ++f.errors;
   if(f.at-lastGood<230)continue;
   online=false;
  }else{lastGood=f.at;++f.seq;}
  f.valid=ok;f.irq=lastIRQ&&f.at-lastIRQ<350;
  xQueueOverwrite(latestColor,&f);
 }
}
void detect(){
 ColorFrame f;
 bool got=latestColor&&xQueueReceive(latestColor,&f,0)==pdTRUE;
 if(got)ioErrors=f.errors;
 if(got&&f.valid&&millis()-f.at<230){
  if(!st.sensor)event("TCS34725 online");
  frameAt=f.at;frameSeq=f.seq;st.sensor=true;st.irq=f.irq;
  auto &r=st.color;r.clear=f.channel[0];
  for(int i=0;i<3;i++)r.raw[i]=f.channel[i+1];
  classify(r,cfg);gate.feed(r.band);st.band=gate.active;
 }else if(got||millis()-frameAt>=230){
  if(st.sensor)event("Sensor lost or stale");
  gate={};st.band=-1;st.color={};st.irq=false;st.sensor=false;
 }
}
int previewNote=-1;
uint32_t previewAt=0;
bool usbLimit=false;
void apply(Request r){
 if(!validCommand(r.op,r.val))return;
 switch(r.op){
 case EQLOW:effects.low=r.val;break;
 case EQMID:effects.mid=r.val;break;
 case EQHIGH:effects.high=r.val;break;
 case ECHOLEVEL:effects.delay=r.val;break;
 case ROOMLEVEL:effects.reverb=r.val;break;
 case FXRESET:effects={};break;
 case LISTEN:
  if(st.mode==STOP&&r.val>=0&&r.val<7&&st.speaker&&!updating&&(!linked||(!rx.busy&&!rx.state.running))){
   previewNote=r.val;previewAt=millis();
  }
  return;
 case HZ0:case HZ1:case HZ2:case HZ3:case HZ4:case HZ5:case HZ6:
  if(!tuning.set(r.op-HZ0,r.val))return;
  break;
 case STANDARD:tuning.select(2);cfg.octave=0;break;
 case STYLE:
  if(!tuning.select(r.val))return;
  cfg.octave=0;previewNote=-1;event("Sound preset applied");break;
 case STOP:case MANUAL:case AUTO:
  previewNote=-1;
  if(r.op==STOP)usbLimit=false;
  st.mode=r.op;event(r.op==STOP?"Stopped":r.op==AUTO?"Auto":"Manual");return;
 case VOL:usbLimit=false;cfg.volume=r.val;break;
 case LAMP:cfg.lamp=r.val;illuminate();break;
 case INVERT:st.reverseLED=r.val;illuminate();break;
 case SPEED:cfg.rpm=r.val;break;
 case OCTAVE:cfg.octave=r.val;break;
 case SAT:cfg.sat=r.val;break;
 case FLOOR:cfg.floor=r.val;break;
 case MAP:cfg.notes[r.val/10]=r.val%10;break;
 case WHITE:{
 auto &r=st.color;
 if(!st.sensor||r.clear<cfg.floor||r.clear>=20300||!r.raw[0]||!r.raw[1]||!r.raw[2]){event("White calibration rejected");return;}
 for(int i=0;i<3;i++)cfg.white[i]=r.raw[i];event("White balanced");break;}
 case RESETWHITE:for(auto &v:cfg.white)v=100;break;
 case SAVE:storeProfile();return;
 default:return;
 }
 dirty=true;st.saved=false;changed=millis();
}
void hwInit(){
 loadProfile();st.speaker=speakerInit();Wire.setTimeOut(18);
 event(st.speaker?"ES8388 speaker ready":"Speaker initialization failed");
 pinMode(D16,INPUT_PULLUP);
 pwm=ledcAttach(D17,25000,8);illuminate();if(!pwm)event("LED PWM failed");
 latestColor=xQueueCreate(1,sizeof(ColorFrame));
 if(!latestColor||xTaskCreatePinnedToCore(colorTask,"color",4096,nullptr,3,nullptr,0)!=pdPASS)
  event("Color task failed");
 else event("Color reader core 0 / synth core 1");
}
void hardware(){
 static bool prev=false;
 if(prev!=updating){prev=updating.load();illuminate();if(prev){if(dirty)storeProfile();prefs.putBool("otaHold",true);}else prefs.remove("otaHold");}
 if(!updating)detect();
 else {gate={};st.band=-1;st.sensor=false;st.irq=false;}
 // Avoid a flash write in the middle of a note attack.
 if(dirty&&millis()-changed>1800&&!updating&&previewNote<0)storeProfile();
 static NoteHold sustain;
 const bool enabled=linked&&!rx.busy&&!updating&&st.mode!=STOP&&st.sensor&&rx.state.running;
 const int confirmed=st.band>=0 && st.band==st.color.band ? cfg.notes[st.band] : -1;
 sustain.update(millis(),enabled,confirmed,st.color.band,st.color.depth);
 unsigned volume=usbLimit?min(30,int(cfg.volume)):cfg.volume;
 int playing=sustain.note;
 unsigned depth=sustain.depth;
 // USB-only diagnostic. No saved settings or motor commands are changed.
 static uint32_t until=0,start=0,logAt=0;
 static bool test=false;
 static char line[16];static size_t length=0;
 while(Serial.available()){
  int ch=Serial.read();
  if(ch=='\n'){
   line[length]=0;length=0;
   if(!strcmp(line,"WHITE")&&!updating&&st.sensor&&linked&&st.mode==STOP&&!rx.state.running)apply({0,WHITE,0});
   if(!strcmp(line,"VOL20")&&!updating)apply({0,VOL,20});
   if(!strcmp(line,"LIMIT30")){usbLimit=true;Serial.println("USB monitor: 30% cap until Stop or volume change");}
   if(!strncmp(line,"PLAY",4)&&line[4]>='0'&&line[4]<='6'&&!line[5])apply({0,LISTEN,line[4]-'0'});
   if(!strcmp(line,"STATUS")||!strcmp(line,"SPEAKER")||!strcmp(line,"COLOR")){
    until=millis()+20000;
    xSemaphoreTake(guard,portMAX_DELAY);String copy=history;xSemaphoreGive(guard);
    Serial.println(copy);
    Serial.printf("Profile white=%u,%u,%u sat=%u floor=%u volume=%u octave=%u speed=%u mode=%u\n",
      cfg.white[0],cfg.white[1],cfg.white[2],cfg.sat,cfg.floor,cfg.volume,cfg.octave,cfg.rpm,st.mode);
    test=!strcmp(line,"SPEAKER")&&st.speaker&&!linked&&st.mode!=STOP&&!updating;
    start=millis();peak=0;
    Serial.printf("ES8388=%d D15=%d speakerTest=%d\n",st.speaker,digitalRead(D15),test);
   }
  }else if(ch!='\r'&&length<15)line[length++]=ch;
 }
 auto elapsed=millis()-start;
 if(linked||updating||st.mode==STOP||elapsed>=4200)test=false;
 if(millis()-previewAt>=850||st.mode!=STOP||updating||(linked&&(rx.busy||rx.state.running)))previewNote=-1;
 if(previewNote>=0){playing=previewNote;depth=75;volume=min(volume,30u);}
 if(test){playing=elapsed/600;depth=75;volume=20;}
 uint32_t pitch=playing<0?0:tuning.pitch(playing,cfg.octave);
 const Voice voice{pitch?chime::command(pitch,depth,volume):0,tuning.style,effects,sustain.holding&&st.color.band<0&&playing>=0};
 static Voice previous{};
 if(tones&&(voice.word!=previous.word||voice.style!=previous.style||voice.gap!=previous.gap||voice.fx!=previous.fx)){
  xQueueOverwrite(tones,&voice);previous=voice;
 }
 if(until&&int32_t(until-millis())>0&&millis()-logAt>=400){
  logAt=millis();auto &r=st.color;
  Serial.printf("%lu TCS=%d irq=%d C=%u raw=%u,%u,%u RGB=%u,%u,%u H=%d S=%d band=%d LED=%u link=%d note=%d blocks=%u err=%u peak=%u frame=%lu age=%lu ioerr=%lu mode=%u vol=%u oct=%u minSat=%u effective=%u hz100=%lu style=%lu drops=%lu txerr=%lu uartbad=%lu free=%lu minfree=%lu psram=%lu gap=%d\n",logAt,st.sensor,st.irq,r.clear,r.raw[0],r.raw[1],r.raw[2],r.rgb[0],r.rgb[1],r.rgb[2],r.hue,r.depth,st.band,cfg.lamp,linked,playing,pcmBlocks.load(),pcmErrors.load(),peak.exchange(0),frameSeq,logAt-frameAt,ioErrors,st.mode,cfg.volume,cfg.octave,cfg.sat,volume,pitch,tuning.style,linkDrops,sendErrors,decoder.errors+authErrors,tx.health.free,tx.health.low,tx.health.psram,int(voice.gap));
 }
 tx.health.frame=frameSeq;tx.health.ioErrors=ioErrors;tx.health.pcmErrors=pcmErrors.load();
 quiet=playing<0;
}

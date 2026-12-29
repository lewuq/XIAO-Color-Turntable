#pragma once
#include "board_pins.h"
#include "es8388.h"
#include <driver/i2s_std.h>
static_assert(D16==10 && D17==13 && D4==5 && D5==6);
Preferences prefs;
bool dirty=false;
uint32_t changed=0;
struct Profile{Settings config;uint8_t inverted;};
void loadProfile(){
 if(!prefs.begin("ringmusic",false)){event("NVS unavailable");return;}
 if(prefs.getBool("otaHold",false)){st.mode=STOP;prefs.remove("otaHold");}
 Profile data{};
 if(prefs.getBytesLength("profile")==sizeof data&&prefs.getBytes("profile",&data,sizeof data)==sizeof data&&valid(data.config)){
 cfg=data.config;st.reverseLED=data.inverted;st.saved=true;event("NVS profile restored");
 }
}
void storeProfile(){
 Profile data{cfg,uint8_t(st.reverseLED)};
 st.saved=prefs.putBytes("profile",&data,sizeof data)==sizeof data;
 dirty=!st.saved;changed=millis();event(dirty?"NVS write failed":"Profile saved");
}
Es8388 codec;
i2s_chan_handle_t bus;
std::atomic<unsigned> pcmBlocks{0},pcmErrors{0},peak{0};
std::atomic<int> voice{0};
constexpr int rate=44100;
void synth(void*){
 // Detuned sine pair, octave shimmer and two feedback delays in RAM.
 const float notes[]={261.6256,293.6648,329.6276,349.2282,391.9954,440.,493.8833};
 static float echo[7907],air[12011],table[2048];
 for(int i=0;i<2048;i++)table[i]=sinf(i*6.2831853f/2048);
 int32_t buf[256];unsigned u=0,v=0,p=0,q=0,inc=0;int old=-1,age=0;
 float gain=0,env=0,master=0;
 for(;;){
  int word=voice.load(),note=(word&15)-1;
  float level=((word>>4)&127)*.01f;
  if(note>=0&&(old!=note||age>=rate*2)){
   inc=uint32_t(notes[note]*(4294967296.0/rate));age=0;env=1;
  }
  old=note;
  for(int i=0;i<128;i++){
   gain+=(level-gain)*.003f;
   master+=(((word>>11)*.01f)-master)*.005f;
   p+=inc;q+=inc+inc/400;
   env*=.999977f;
   float x=(.52f*table[p>>21]+.28f*table[q>>21]+.16f*env*table[(p>>20)&2047])*env*gain;
   float wet=echo[u]*.32f+air[v]*.23f;
   echo[u]=note<0?0:x+.32f*air[v];air[v]=note<0?0:x+.34f*echo[u];
   u=(u+1)%7907;v=(v+1)%12011;
   float sample=(x+wet)*master*.46f;
   int32_t val=int32_t(fmaxf(-1,fminf(1,sample))*30000)*65536;
   buf[2*i]=buf[2*i+1]=val;
   if(age<rate*3)age++;
  }
  size_t sent=0;
  if(i2s_channel_write(bus,buf,sizeof buf,&sent,80)!=ESP_OK||sent!=sizeof buf){++pcmErrors;delay(5);}
  else {++pcmBlocks;unsigned hi=0;for(int i=0;i<256;i+=2)hi=max(hi,unsigned(abs(buf[i]/65536)));if(hi>peak.load())peak=hi;}
 }
}
bool speakerInit(){
 pinMode(D15,OUTPUT);digitalWrite(D15,LOW);
 if(!codec.prepare())return false;
 i2s_chan_config_t cc=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO,I2S_ROLE_MASTER);
 cc.dma_frame_num=128;cc.dma_desc_num=6;cc.auto_clear_after_cb=true;
 if(i2s_new_channel(&cc,&bus,nullptr)!=ESP_OK)return false;
 i2s_std_config_t out={
 .clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(rate),
 .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_STEREO),
 .gpio_cfg={.mclk=(gpio_num_t)D2,.bclk=(gpio_num_t)D1,.ws=(gpio_num_t)D3,.dout=(gpio_num_t)D6,.din=I2S_GPIO_UNUSED}};
 if(i2s_channel_init_std_mode(bus,&out)||i2s_channel_enable(bus)||!codec.start(OutputRoute::Speaker)||!codec.setMuted(false))return false;
 if(xTaskCreatePinnedToCore(synth,"chimes",4096,nullptr,4,nullptr,1)!=pdPASS)return false;
 digitalWrite(D15,HIGH);return true;
}
volatile bool edge=false;
void ARDUINO_ISR_ATTR onColor(){edge=true;}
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
void detect(){
 static uint32_t last=0,retry=0,lastIRQ=0;
 auto t=millis();
 if(!st.sensor){
  gate={};st.band=-1;st.color={};st.irq=false;
  if(t-retry<1600)return;
  retry=t;st.sensor=probe();last=millis();
  if(st.sensor)event("TCS34725 online");
  return;
 }
 if(edge){edge=false;lastIRQ=t;}
 st.irq=lastIRQ&&t-lastIRQ<350;
 if(t-last<38||(!lastIRQ&&t-last<65))return;
 if(digitalRead(D16)&&t-last<65&&t-lastIRQ>7)return;
 uint8_t statusReg=0;uint16_t x[4];
 if(!regRead(0x93,&statusReg,1)||!(statusReg&1)||!regRead(0xb4,(uint8_t*)x,8)||!regWrite(0xe6)){
  if(t-last>230){st.sensor=false;st.band=-1;event("Sensor lost");}
  return;
 }
 last=t;auto &r=st.color;r.clear=x[0];
 for(int i=0;i<3;i++)r.raw[i]=x[i+1];
 classify(r,cfg);gate.feed(r.band);st.band=gate.active;
}
void apply(Request r){
 switch(r.op){
 case STOP:case MANUAL:case AUTO:st.mode=r.op;event(r.op==STOP?"Stopped":r.op==AUTO?"Auto":"Manual");return;
 case VOL:cfg.volume=r.val;break;
 case LAMP:cfg.lamp=r.val;illuminate();break;
 case INVERT:st.reverseLED=r.val;illuminate();break;
 case SPEED:cfg.rpm=r.val;break;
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
 pinMode(D16,INPUT_PULLUP);attachInterrupt(D16,onColor,FALLING);
 pwm=ledcAttach(D17,2000,8);illuminate();if(!pwm)event("LED PWM failed");
 st.sensor=probe();event(st.sensor?"TCS34725 ready":"TCS34725 missing, retrying");
}
void hardware(){
 static bool prev=false;
 if(prev!=updating){prev=updating.load();illuminate();if(prev){if(dirty)storeProfile();prefs.putBool("otaHold",true);}else prefs.remove("otaHold");}
 if(!updating)detect();
 if(dirty&&millis()-changed>1800&&!updating)storeProfile();
 bool play=linked&&!rx.busy&&!updating&&st.mode!=STOP&&st.sensor&&st.band>=0&&rx.state.running;
 voice=play?((cfg.volume<<11)|((20+st.color.depth*8/10)<<4)|(1+cfg.notes[st.band])):0;
 // USB-only diagnostic. No saved settings or motor commands are changed.
 static uint32_t until=0,start=0,logAt=0;
 static bool test=false;
 static char line[16];static size_t length=0;
 while(Serial.available()){
  int ch=Serial.read();
  if(ch=='\n'){
   line[length]=0;length=0;
   if(!strcmp(line,"STATUS")||!strcmp(line,"SPEAKER")||!strcmp(line,"COLOR")){
    until=millis()+20000;
    Serial.println(history);
    Serial.print("I2C:");
    for(int a=8;a<120;a++){Wire.beginTransmission(a);if(!Wire.endTransmission())Serial.printf(" %02x",a);}
    Serial.println();
    test=!strcmp(line,"SPEAKER")&&st.speaker&&!linked&&st.mode!=STOP&&!updating;
    start=millis();peak=0;
    Serial.printf("ES8388=%d D15=%d speakerTest=%d\n",st.speaker,digitalRead(D15),test);
   }
  }else if(ch!='\r'&&length<15)line[length++]=ch;
 }
 auto elapsed=millis()-start;
 if(linked||updating||st.mode==STOP||elapsed>=4200)test=false;
 if(test)voice=(20<<11)|(75<<4)|(1+elapsed/600);
 if(until&&int32_t(until-millis())>0&&millis()-logAt>=400){
  logAt=millis();auto &r=st.color;
  Serial.printf("%lu TCS=%d irq=%d C=%u raw=%u,%u,%u RGB=%u,%u,%u H=%d S=%d band=%d LED=%u link=%d note=%d blocks=%u err=%u peak=%u\n",logAt,st.sensor,st.irq,r.clear,r.raw[0],r.raw[1],r.raw[2],r.rgb[0],r.rgb[1],r.rgb[2],r.hue,r.depth,st.band,cfg.lamp,linked,(voice.load()&15)-1,pcmBlocks.load(),pcmErrors.load(),peak.exchange(0));
 }
 quiet=!play&&!test;
}

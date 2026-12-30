#pragma once
// Only the main loop touches UART. The STEP web task waits for the audio
// board to acknowledge each bounded block before reading the next one.
#if IS_AUDIO
bus::Progress flashProgress;
uint32_t lastBlock=0;
void resetRelay(){
 if(flashProgress.complete)return;
 if(flashProgress.active)transfer.cancel();
 flashProgress={};tx.update={};updating=false;
}
void onRelayFrame(const uint8_t* data,size_t n){
 const Update& u=rx.update;
 if(!u.id||u.op==UpdateOp::Idle)return;
 bool ok=false;
 if(rx.busy&&!rx.state.running&&st.mode==STOP&&quiet){
  ok=flashProgress.apply(u,data,n,transfer);
  lastBlock=millis();
  updating=flashProgress.active||flashProgress.complete;
  if(!ok)event("Audio OTA rejected");
  else if(flashProgress.complete)event("Audio OTA verified");
  else if(u.op==UpdateOp::Write&&!u.offset)event("Audio OTA started");
 }
 tx.update={u.id,u.offset,ok?UpdateOp::Ack:UpdateOp::Failed};
}
void serviceRelay(){
 if(flashProgress.complete){
  static const uint32_t finished=millis();
  if(millis()-finished>=1400)ESP.restart();
 }else if(flashProgress.active&&(!linked||!rx.busy||millis()-lastBlock>10000)){
  resetRelay();event("Audio OTA aborted");
 }
}
size_t relayPayload(uint8_t*){return 0;}
#else
struct Block {Update meta;uint16_t size=0;uint8_t data[bus::chunk];};
QueueHandle_t relayQueue=nullptr,replyQueue=nullptr;
Block inFlight{};
uint32_t lastSent=0;
bool relayBlock(UpdateOp op,uint32_t offset,const uint8_t *data=nullptr,size_t n=0){
 static uint32_t id=0;
 if(!relayQueue||!replyQueue||n>bus::chunk)return false;
 Block b{};
 if(++id==0)++id;
 b.meta={id,offset,op};b.size=n;
 if(n)memcpy(b.data,data,n);
 xQueueReset(replyQueue);
 if(xQueueSend(relayQueue,&b,0)!=pdPASS)return false;
 Update result{};
 return xQueueReceive(replyQueue,&result,pdMS_TO_TICKS(4500))==pdPASS&&
        result.id==id&&result.op==UpdateOp::Ack;
}
void resetRelay(){
 if(inFlight.meta.id){
  Update failed{inFlight.meta.id,0,UpdateOp::Failed};
  xQueueOverwrite(replyQueue,&failed);
 }
 inFlight.meta={};tx.update={};
}
void onRelayFrame(const uint8_t*,size_t){
 if(inFlight.meta.id&&rx.update.id==inFlight.meta.id&&rx.update.offset==inFlight.meta.offset){
  xQueueOverwrite(replyQueue,&rx.update);
  inFlight.meta={};
 }
}
void serviceRelay(){
 if(!updating||!linked){
  resetRelay();
  if(relayQueue&&uxQueueMessagesWaiting(relayQueue))xQueueReset(relayQueue);
  return;
 }
 if(!inFlight.meta.id&&relayQueue&&xQueueReceive(relayQueue,&inFlight,0)==pdPASS)
  lastSent=millis()-300;
}
size_t relayPayload(uint8_t* out){
 tx.update={};
 if(!inFlight.meta.id||!updating||!linked||millis()-lastSent<300)return 0;
 lastSent=millis();tx.update=inFlight.meta;
 memcpy(out,inFlight.data,inFlight.size);
 return inFlight.size;
}
#endif

// Bounded USB diagnostics. Commands use the same stop/ack path as the web UI.
void stepMonitor(){
 static char line[20];static size_t pos=0;
 static uint32_t start=0,last=0; static bool active=false;
 while(Serial.available()){
  int c=Serial.read();
  if(c=='\n'){
   line[pos]=0;pos=0;
   if(!strcmp(line,"STATUS")){
    start=millis();active=true;
    xSemaphoreTake(guard,portMAX_DELAY);String copy=history;xSemaphoreGive(guard);
    Serial.println(copy);
    uint32_t io=0,reg=0;
    bool ok=drv::readReg(6,io)&&drv::readReg(0x6f,reg);
    Serial.printf("STEP uart=%d IOIN=%08lx DRV_STATUS=%08lx pwm=%d buttons=%d,%d\n",ok,io,reg,pulseOK,digitalRead(D15),digitalRead(D19));
   }else if(!strcmp(line,"STOP"))emergency=true;
   else if(!strcmp(line,"AUTO")&&linked&&!updating&&!forceStop){
    Request r{0,AUTO,0};xQueueSend(queueCmd,&r,0);
   }
  }else if(c!='\r'&&pos<sizeof(line)-1)line[pos++]=c;
 }
 if(active&&millis()-start>=20000)active=false;
 if(active&&millis()-last>=400){
  last=millis();
  Serial.printf("%lu wifi=%d link=%d rtt=%lu mode=%u band=%d driver=%d running=%d target=%d magnet=%d field=%d angleRaw=%d rpm10=%d ack=%lu\n",last,WiFi.status(),linked,rtt,rx.state.mode,rx.state.band,st.driver,st.running,rx.state.cfg.rpm,st.magnet,int(drv::field),int(drv::rawCode),st.measured,rx.state.ack);
 }
}

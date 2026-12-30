// Hardware-free UART transport and OTA transaction checks.
// Pass release/audio.ota to exercise framing with an actual packaged image.
#include "../shared/wire.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include <random>
using namespace bus;

void testFrames(){
 assert(crc(reinterpret_cast<const uint8_t*>("123456789"),9)==0x29b1);
 uint8_t raw[maxRaw]{},encoded[maxWire]{};
 std::mt19937 r(3435);
 Decoder decoder;
 for(size_t n=1;n<=maxBody+tag;++n){
  for(size_t i=0;i<n;i++)raw[i]=n%3==0?0:n%3==1?255:uint8_t(r());
  size_t len=encode(raw,n,encoded);
  assert(len<=maxWire&&encoded[len-1]==0);
  for(size_t i=0;i<len-1;i++)assert(encoded[i]&&!decoder.feed(encoded[i]));
  assert(decoder.feed(0)==n&&!memcmp(raw,decoder.bytes,n));
 }
 // Simulate boot banner, a truncated frame, flipped bit and a receive overrun.
 auto len=encode(raw,sizeof(Packet)+tag,encoded);
 for(char b:"ESP-ROM")assert(!decoder.feed(b));
 for(size_t i=0;i<len/2;i++)assert(!decoder.feed(encoded[i]));
 assert(!decoder.feed(0));
 for(size_t i=0;i<len;i++)assert(!decoder.feed(i==7?encoded[i]^1:encoded[i]));
 for(size_t i=0;i<3*maxWire;i++)assert(!decoder.feed(1));
 assert(!decoder.feed(0));
 assert(decoder.errors>=3);
 for(size_t i=0;i<len-1;i++)assert(!decoder.feed(encoded[i]));
 assert(decoder.feed(0)==sizeof(Packet)+tag);
}
void testPair(){
 Session motor{},audio{};
 motor.local=31;audio.local=47;
 Packet a,m;a.boot=47;m.boot=31;a.source='A';m.source='S';
 assert(sane(a,'S',0)&&sane(m,'A',0)&&!sane(m,'S',0));
 m.request={2,MAP,77};assert(!sane(m,'A',0));m.request={};
 a.state.cfg.rpm=0;assert(!sane(a,'S',0));a.state.cfg.rpm=10;
 m.seq=1;m.stamp=10;
 assert(audio.accept(m,15)&&!audio.online(15));
 a.echo=m.boot;a.reply=m.stamp;a.seq=1;a.stamp=25;
 assert(motor.accept(a,40)&&motor.online(40));
 assert(!motor.accept(a,50)); // a duplicate must not refresh the watchdog
 m.seq++;m.reply=a.stamp;m.echo=a.boot;
 assert(audio.accept(m,70)&&audio.online(70));
 assert(motor.online(559)&&!motor.online(560));
 a.seq++;
 assert(motor.accept(a,620)&&!motor.online(620)); // only one wire alive
 a.reply=630;++a.seq;
 assert(motor.accept(a,675)&&motor.online(675));
 a.boot++;a.echo=0;a.seq=1;
 assert(motor.accept(a,680)&&!motor.online(680));
 a.echo=31;a.seq=0x7fffffff;a.reply=0xfffffff0;
 assert(motor.accept(a,12)&&motor.online(12));
 a.seq=0xfffffffe;assert(motor.accept(a,13));
 a.seq=1;assert(motor.accept(a,14));
 assert(validCommand(EQLOW,-6)&&!validCommand(EQHIGH,-7));
 assert(!validCommand(ECHOLEVEL,101)&&!validCommand(VOL,-1)&&!validCommand(255,1));
}
struct MockFlash{
 std::vector<uint8_t> data;
 unsigned commits=0;
 void cancel(){data.clear();}
 bool feed(const uint8_t *p,size_t n){data.insert(data.end(),p,p+n);return true;}
 bool finish(){++commits;return !data.empty();}
};
void testRelay(const std::vector<uint8_t>& image){
 Progress progress;
 MockFlash flash;
 uint32_t id=0;
 uint8_t raw[maxRaw]{},encoded[maxWire]{};
 Decoder parser;
 for(size_t offset=0;offset<image.size();){
  size_t n=std::min(chunk,image.size()-offset);
  Packet pkt;pkt.source='S';pkt.boot=1;pkt.busy=1;
  pkt.update={++id,uint32_t(offset),UpdateOp::Write};
  memcpy(raw,&pkt,sizeof pkt);memcpy(raw+sizeof pkt,image.data()+offset,n);
  // HMAC is tested separately by package_ota.py. Check frame boundaries here.
  size_t size=encode(raw,sizeof pkt+n+tag,encoded),received=0;
  for(size_t j=0;j<size;j++)received=parser.feed(encoded[j]);
  assert(received==sizeof pkt+n+tag);
  Packet delivered;memcpy(&delivered,parser.bytes,sizeof delivered);
  assert(sane(delivered,'A',n));
  for(int retry=0;retry<2;retry++)
   assert(progress.apply(delivered.update,parser.bytes+sizeof pkt,n,flash));
  offset+=n;
 }
 Update finish{++id,uint32_t(image.size()),UpdateOp::Commit};
 assert(progress.apply(finish,nullptr,0,flash));
 assert(progress.apply(finish,nullptr,0,flash));
 assert(flash.commits==1&&flash.data==image);
 progress={};flash={};
 assert(progress.apply({1,0,UpdateOp::Write},image.data(),13,flash));
 assert(!progress.apply({2,14,UpdateOp::Write},image.data(),13,flash));
 assert(!progress.active&&flash.data.empty());
 assert(progress.apply({3,0,UpdateOp::Write},image.data(),13,flash));
 assert(progress.apply({4,13,UpdateOp::Cancel},nullptr,0,flash));
 assert(!progress.apply({5,13,UpdateOp::Commit},nullptr,0,flash));
 assert(!flash.commits);
}
int main(int argc,char**argv){
 testFrames();testPair();
 std::vector<uint8_t> bytes(10003,42);
 if(argc>1){
  std::ifstream file(argv[1],std::ios::binary);
  bytes.assign(std::istreambuf_iterator<char>(file),{});
  assert(bytes.size()>40&&!memcmp(bytes.data(),"RW1A",4));
 }
 testRelay(bytes);
 printf("PASS: %zu-byte heartbeat body, CRC/framing, outage, reboot, validation, %zu-byte OTA relay with duplicates and abort\n",sizeof(Packet),bytes.size());
}

#include "../firmware/src/post_ring.h"
#include "../firmware/src/wire_protocol.h"
#include "../firmware/src/sd_protocol.h"
#include <cstring>
#include <cassert>
#include <thread>
#include <iostream>
struct Event { uint32_t sequence; uint64_t payload; };
int main(){
  assert(upCrc32("123456789",9)==0xcbf43926u);
  assert(sdLogName("POST0001.TXT")&&!sdLogName("POST0000.TXT")&&!sdLogName("../evil.txt"));
  assert(sdTokenHex("0123abcd",8)&&!sdTokenHex("0123ABCD",8));
  uint64_t n=0;assert(sdUint("18446744073709551615",n)&&n==UINT64_MAX);
  assert(!sdUint("18446744073709551616",n)&&!sdUint("-1",n));
  uint8_t bytes[]={0,0x12,0xff};char hex[7];assert(sdHex(hex,sizeof(hex),bytes,3)==6&&!strcmp(hex,"0012ff"));
  char reply[64]="#UPSD 1234abcd INFO 100 20 -";assert(sdFinish(reply,sizeof(reply),strlen(reply))>0&&strstr(reply," crc="));
  char line[192];
  assert(upFormat(line,sizeof(line),"SMC",0xe089,0,1200,12,0,0x0123456789abcdefull)>0);
  assert(strstr(line,"boot=0123456789abcdef crc="));
  char tiny[12];assert(upFormat(tiny,sizeof(tiny),"SMC",0xe089,0,1,1,0,1)<0);
  PostRing<Event, 8> q;
  for(uint32_t i=1;i<=8;i++) assert(q.push({i,i*5ull}));
  assert(!q.push({9,45})); assert(q.dropped()==1);
  AckWindow w; Event e{};
  for(int i=0;i<3;i++){assert(q.peek(w.sent(),e));w.markSent();}
  auto peek=[&](uint32_t i,Event& x){return q.peek(i,x);};
  auto pop=[&](Event& x){return q.pop(x);};
  assert(!w.acknowledge<Event>(99,peek,pop)); assert(w.sent()==3);
  assert(w.acknowledge<Event>(2,peek,pop)); assert(w.sent()==1);
  assert(q.peek(0,e)&&e.sequence==3);
  w.reset(); assert(!w.acknowledge<Event>(3,peek,pop)); assert(q.peek(0,e)&&e.sequence==3);
  while(q.pop(e)){} assert(q.empty());
  for(uint32_t i=10;i<10000;i++){assert(q.push({i,i*5ull}));assert(q.pop(e)&&e.sequence==i&&e.payload==i*5ull);}
  PostRing<Event,4096> concurrent;
  std::thread producer([&]{for(uint32_t i=1;i<=100000;i++){while(!concurrent.push({i,i*5ull}))std::this_thread::yield();}});
  for(uint32_t i=1;i<=100000;i++){while(!concurrent.pop(e))std::this_thread::yield();assert(e.sequence==i&&e.payload==i*5ull);}
  producer.join();assert(concurrent.empty());std::cout<<"queue overflow, ACK, wrap and concurrent SPSC: OK\n";
}

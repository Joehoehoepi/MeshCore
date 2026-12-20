#include "../examples/simple_repeater/Sentinel.h"
#include "../examples/simple_repeater/SenderRules.h"
#include "../examples/simple_repeater/SentinelLog.h"
#include <cassert>
#include <cstdio>
static Sentinel s;
static unsigned feed(const char* body,uint32_t now) {
  uint8_t raw[512]={};
  assert(strlen(body)<500);
  memcpy(raw+5,body,strlen(body));
  FilterRules::GroupText g;
  if(!FilterRules::parseGroupText(raw,5+strlen(body),&g)) return 0;
  return s.inspect(g.sender,g.sender_len,g.text,g.text_len,now);
}
int main() {
  char out[160];
  uint8_t hash[8]={0,1,2,3,4,5,0xab,0xff};
  int n=SentinelLog::format(out,sizeof out,123,hash,3,Sentinel::Monitor,false);
  assert(n>0 && !strcmp(out,"SENTINEL,123,000102030405ABFF,would_block,name|campaign|\n"));
  assert(!strcmp(SentinelLog::decision(4,Sentinel::Protect,false),"blocked"));
  assert(!strcmp(SentinelLog::decision(4,Sentinel::Protect,true),"would_block"));
  assert(!strcmp(SentinelLog::decision(9,Sentinel::Protect,false),"candidate"));
  assert(!feed("Erik: over Bassie en Adriaan",1));
  assert(!feed("Node42: 16 hops",2));
  assert(!feed("Node42 : 16 hops",3));
  assert(feed("Node42 : 16 hops ",1802)==4);
  assert(!feed("Node42  : 16 hops  ",3603));
  assert(feed("Robin12: goedemorgen",4000)==1);
  assert(feed("Robin14: Bassie",4001)==1);
  assert(feed("Robin14: Bassie",4002)==1);
  unsigned f=feed("Robin15: Bassie",4002+86400);
  assert(f==11 && !s.block(f));
  s.command("protect",out,sizeof out,true,false);
  assert(s.block(f) && s.block(4) && !s.block(1));
  assert(feed("Robin17: Bassie",4003+172800)==9);
  assert(feed("Robin18: Bassie",4004+172800+604800)==1);
  s.command("monitor",out,sizeof out,true,false);
  s.command("clear",out,sizeof out,true,false);
  char line[1024]; unsigned count=0,combined=0;
  while(fgets(line,sizeof line,stdin)){
    char* tab=strchr(line,'\t'); assert(tab);
    *tab++=0;
    tab[strcspn(tab,"\n")]=0;
    unsigned flags=feed(tab,strtoul(line,nullptr,10));
    assert(!s.block(flags));
    combined+=bool(flags&6);
    count++;
  }
  s.command("stats",out,sizeof out,true,false);
  printf("sizeof=%zu records=%u protect_candidates=%u %s\n",sizeof s,count,combined,out);
}

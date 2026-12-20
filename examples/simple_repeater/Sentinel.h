#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// One instance for Public. All times are local receipt seconds.
class Sentinel {
#if defined(ESP32_PLATFORM)
  static const unsigned slots = 256;
#else
  static const unsigned slots = 128;
#endif
  struct Echo {
    uint64_t key;
    uint32_t when;
    uint16_t namePad, textPad;
  } cache[slots] = {};
  struct Profile {
    uint32_t when, number;
    bool valid;
  } recent[5] = {};
  unsigned cursor = 0;
  uint32_t hits = 0, strong = 0, echoes = 0, returning = 0;
  static char lower(char c) { return c >= 'A' && c <= 'Z' ? c+32 : c; }
  static bool equal(const char* p, size_t n, const char* word) {
    if (strlen(word)!=n) return false;
    for (size_t i=0;i<n;++i) if(lower(p[i])!=word[i]) return false;
    return true;
  }
  static bool context(const char* p, size_t n) {
    static const char* const words[]={"japie","baas","groenestad","adriaan","bassie","pikkeboeven","boeven","baron"};
    size_t start=0;
    for(size_t i=0;i<=n;++i) {
      if(i<n && lower(p[i])>='a' && lower(p[i])<='z') continue;
      if(i>start) for(auto w:words) if(equal(p+start,i-start,w)) return true;
      start=i+1;
    }
    return false;
  }
  static uint64_t mix(uint64_t h,const char* p,size_t n) {
    for(size_t i=0;i<n;++i) h=(h^uint8_t(p[i]))*1099511628211ULL;
    return h;
  }
public:
  enum Mode { Disabled, Monitor, Protect };
  Mode mode = Monitor;
  enum Signal { Candidate=1, Campaign=2, EchoCopy=4, Returning=8 };
  unsigned inspect(const char* a,size_t an,const char* b,size_t bn,uint32_t now) {
    if(mode==Disabled || !a || !b || an>255 || bn>255) return 0;
    size_t x=an,y=bn;
    while(x && a[x-1]==' ') --x;
    while(y && b[y-1]==' ') --y;
    if(!x || !y) return 0;
    unsigned flags=0;
    const uint64_t key=mix(mix(14695981039346656037ULL,a,x), "\0",1);
    const uint64_t id=mix(key,b,y);
    unsigned ap=an-x,bp=bn-y;
    for(const auto& e:cache) {
      if(e.key==id && now>e.when && now-e.when<=1800 && ap>e.namePad &&
         bp>e.textPad && ap-e.namePad==bp-e.textPad) {
        ++echoes;
        flags|=EchoCopy;
        break;
      }
    }
    cache[cursor]={id,now,uint16_t(ap),uint16_t(bp)};
    cursor=(cursor+1)%slots;
    size_t stem=x;
    while(stem && a[stem-1]>='0' && a[stem-1]<='9') --stem;
    if(stem==x || x-stem>6) return flags;
    static const char* const names[]={"debaron","vluggejapie","clownbassie","adriaan","robin"};
    for(unsigned i=0;i<5;++i) if(equal(a,stem,names[i])) {
      ++hits;
      flags|=Candidate;
      uint32_t num=0;
      for(size_t j=stem;j<x;++j) num=10*num+(a[j]-'0');
      if(!context(b,y)) break;
      Profile& p=recent[i];
      if(p.valid && now>=p.when && p.number!=num) {
        if(now-p.when<=604800) { flags|=Returning; ++returning; }
        if(now-p.when<=86400) { flags|=Campaign; ++strong; }
      }
      p={now,num,true};
      break;
    }
    return flags;
  }
  bool block(unsigned f) const { return mode==Protect && (f & (Campaign|EchoCopy)); }
  void command(const char* arg,char* out,size_t cap,bool enabled,bool dry) {
    if(!strcmp(arg,"off")) mode=Disabled;
    else if(!strcmp(arg,"monitor")) mode=Monitor;
    else if(!strcmp(arg,"protect")) mode=Protect;
    else if(!strcmp(arg,"clear")) {
      memset(cache,0,sizeof cache);
      memset(recent,0,sizeof recent);
      cursor=hits=strong=echoes=returning=0;
    } else if(strcmp(arg,"stats")) {
      snprintf(out,cap,"> filter sentinel [stats|monitor|protect|off|clear]");
      return;
    }
    snprintf(out,cap,"> Sentinel %s filter=%s dry=%u names=%lu campaign=%lu echo=%lu repeat7d=%lu",
      mode==Monitor?"monitor":mode==Protect?"protect":"off",enabled?"on":"off",unsigned(dry),
      (unsigned long)hits,(unsigned long)strong,(unsigned long)echoes,(unsigned long)returning);
  }
};

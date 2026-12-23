#include "MemoryService.h"
#include <string.h>
#include <stdio.h>

namespace { constexpr uint8_t kEntriesPerChunk=33; }
bool MemoryService::begin() {
  ready_ = preferences_.begin("atsmini_mem", false, "settings");
  if (!ready_) return false;
  memset(&store_,0,sizeof(store_)); store_.magic=kMagic;
  for(uint8_t chunk=0;chunk<3;++chunk) {
    const uint8_t first=chunk*kEntriesPerChunk;
    const uint8_t count=(chunk==2)?(kSlotCount-first):kEntriesPerChunk;
    char key[8]; snprintf(key,sizeof(key),"s%u",static_cast<unsigned>(chunk));
    const size_t expected=count*sizeof(Entry);
    if(preferences_.getBytesLength(key)==expected)
      preferences_.getBytes(key,&store_.entries[first],expected);
  }
  for(uint8_t i=0;i<kSlotCount;++i) store_.entries[i].name[sizeof(store_.entries[i].name)-1]=0;
  Serial.printf("[MEMORY] %s; slots=%u\n",ready_?"ready":"unavailable",kSlotCount);
  return true;
}
bool MemoryService::persist() {
  if(!ready_) return false;
  for(uint8_t chunk=0;chunk<3;++chunk) {
    const uint8_t first=chunk*kEntriesPerChunk;
    const uint8_t count=(chunk==2)?(kSlotCount-first):kEntriesPerChunk;
    char key[8]; snprintf(key,sizeof(key),"s%u",static_cast<unsigned>(chunk));
    const size_t bytes=count*sizeof(Entry);
    if(preferences_.putBytes(key,&store_.entries[first],bytes)!=bytes) return false;
  }
  return true;
}
const MemoryService::Entry& MemoryService::entry(uint8_t slot) const {
  static const Entry empty{}; return slot<kSlotCount?store_.entries[slot]:empty;
}
bool MemoryService::save(uint8_t slot,const RadioSnapshot& radio,uint8_t bandIndex,const char* name) {
  if(!ready_||slot>=kSlotCount||!radio.frequencyKHz) return false;
  Entry next{}; next.frequencyKHz=radio.frequencyKHz;
  next.modulation=static_cast<uint8_t>(radio.modulation); next.bandIndex=bandIndex;
  if(name&&name[0]) strncpy(next.name,name,sizeof(next.name)-1);
  else strncpy(next.name,radio.stationName[0]?radio.stationName:radio.bandName,sizeof(next.name)-1);
  store_.entries[slot]=next; return persist();
}
bool MemoryService::rename(uint8_t slot,const char* name) {
  if(!ready_||slot>=kSlotCount||!store_.entries[slot].frequencyKHz||!name) return false;
  char clean[16] = {};
  size_t n=0;
  while(name[n] && n<sizeof(clean)-1) {
    const unsigned char ch=static_cast<unsigned char>(name[n]);
    clean[n]=(ch>=32 && ch<=126)?static_cast<char>(ch):'_';
    ++n;
  }
  if(!n) return false;
  memcpy(store_.entries[slot].name,clean,sizeof(clean));
  return persist();
}
bool MemoryService::erase(uint8_t slot) {
  if(!ready_||slot>=kSlotCount) return false;
  memset(&store_.entries[slot],0,sizeof(Entry)); return persist();
}
bool MemoryService::recall(uint8_t slot,RadioCore& radio) const {
  if(!ready_||slot>=kSlotCount) return false;
  const Entry& e=store_.entries[slot];
  if(!e.frequencyKHz||e.bandIndex>=radio.bandCount()) return false;
  if(!radio.selectBand(e.bandIndex)) return false;
  const RadioModulation mode=static_cast<RadioModulation>(e.modulation);
  if(radio.snapshot().modulation!=mode&&!radio.setModulation(mode)) return false;
  return radio.tune(e.frequencyKHz);
}
uint8_t MemoryService::count() const {
  uint8_t n=0; for(const auto& e:store_.entries) if(e.frequencyKHz) ++n; return n;
}

uint32_t MemoryService::revision() const {
  uint32_t h=2166136261UL;
  auto mix=[&](uint8_t b){h^=b;h*=16777619UL;};
  for(const auto& e:store_.entries){
    for(uint8_t j=0;j<4;++j)mix(static_cast<uint8_t>(e.frequencyKHz>>(j*8)));
    mix(e.modulation);mix(e.bandIndex);
    for(const char c:e.name)mix(static_cast<uint8_t>(c));
  }
  return h;
}
MemoryService::ReplaceResult MemoryService::replaceAll(const Entry* entries,size_t count,uint32_t expectedRevision){
  if(!ready_||!entries||count!=kSlotCount)return ReplaceResult::Invalid;
  if(revision()!=expectedRevision)return ReplaceResult::Conflict;
  auto equal=[](const Entry& a,const Entry& b){
    return a.frequencyKHz==b.frequencyKHz&&a.modulation==b.modulation&&a.bandIndex==b.bandIndex&&!strncmp(a.name,b.name,sizeof(a.name));
  };
  // Validate all candidates prior to any NVS writes. Unchanged legacy slots
  // are preserved exactly, even if they precede the current validation rules.
  for(uint8_t i=0;i<kSlotCount;++i){
    const auto& e=entries[i];if(equal(e,store_.entries[i]))continue;
    if(!e.frequencyKHz){if(e.name[0]||e.modulation||e.bandIndex)return ReplaceResult::Invalid;continue;}
    if(e.modulation>3||e.bandIndex>=BandManager::count()||!BandManager::contains(e.bandIndex,e.frequencyKHz)||
       !memchr(e.name,0,sizeof(e.name)))return ReplaceResult::Invalid;
    const auto m=static_cast<RadioModulation>(e.modulation);const auto& band=BandManager::at(e.bandIndex);
    if((band.type==RadioBandType::FM)!=(m==RadioModulation::FM)||
       (m==RadioModulation::FM&&e.frequencyKHz%10)||
       ((m==RadioModulation::LSB||m==RadioModulation::USB)&&(e.frequencyKHz<1800||e.frequencyKHz>30000)))return ReplaceResult::Invalid;
    for(const char* c=e.name;*c;++c)if(static_cast<unsigned char>(*c)<32||static_cast<unsigned char>(*c)>126)return ReplaceResult::Invalid;
  }
  // Existing store remains the rollback copy until the commit succeeds.
  // NVS writes remain in the established three-chunk format. A storage
  // failure rolls the modified chunks back (best effort, not power-loss atomic).
  bool touched[3]={};
  for(uint8_t chunk=0;chunk<3;++chunk){
    const uint8_t first=chunk*kEntriesPerChunk,n=kEntriesPerChunk;
    bool changed=false;for(uint8_t j=0;j<n;++j)if(!equal(entries[first+j],store_.entries[first+j])){changed=true;break;}
    if(!changed)continue;
    char key[8];snprintf(key,sizeof(key),"s%u",static_cast<unsigned>(chunk));
    const size_t bytes=n*sizeof(Entry);touched[chunk]=true;
    if(preferences_.putBytes(key,entries+first,bytes)!=bytes){
      bool restored=true;
      for(uint8_t k=0;k<3;++k)if(touched[k]){
        char undo[8];snprintf(undo,sizeof(undo),"s%u",static_cast<unsigned>(k));
        restored=preferences_.putBytes(undo,&store_.entries[k*kEntriesPerChunk],bytes)==bytes&&restored;
      }
      return restored?ReplaceResult::WriteFailed:ReplaceResult::RollbackFailed;
    }
  }
  for(uint8_t i=0;i<kSlotCount;++i)if(!equal(entries[i],store_.entries[i]))store_.entries[i]=entries[i];
  return ReplaceResult::Ok;
}

// Galaxy OS JS8: bounded, SHA-256-pinned LittleFS dictionary I/O.
#include "Js8DictionaryStorage.h"
#if defined(ARDUINO_ARCH_ESP32)
#include <LittleFS.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <esp_partition.h>
#include <mbedtls/sha256.h>
#include <mbedtls/version.h>
#include <algorithm>
#include <cstring>
#include "../../storage/StorageDiscovery.h"

namespace {
constexpr char url[]="https://raw.githubusercontent.com/firetvstick2k2-afk/Galaxy-OS/e018588e3529f01b21a5c37520c01b66d04e7d93/assets/js8/js8.jsc";
constexpr char tmp[]="/js8.jsc.download";
constexpr uint8_t expected[]={
  0x99,0xf3,0xb5,0x84,0xf1,0x0b,0x74,0xb1,0x82,0x11,0xcd,0x68,0xb5,0xcc,0x10,0xbd,
  0x19,0x99,0xf6,0xf2,0x70,0x99,0x74,0x7e,0xd8,0x57,0xde,0x81,0x7e,0x80,0x6b,0xb8
};
bool continuing(Js8DictionaryStorage::Progress p,void* c){return !p||p(c);}
int beginHash(mbedtls_sha256_context* c){
#if MBEDTLS_VERSION_MAJOR>=3
  return mbedtls_sha256_starts(c,0);
#else
  return mbedtls_sha256_starts_ret(c,0);
#endif
}
int updateHash(mbedtls_sha256_context* c,const uint8_t* b,size_t n){
#if MBEDTLS_VERSION_MAJOR>=3
  return mbedtls_sha256_update(c,b,n);
#else
  return mbedtls_sha256_update_ret(c,b,n);
#endif
}
int finishHash(mbedtls_sha256_context* c,uint8_t* b){
#if MBEDTLS_VERSION_MAJOR>=3
  return mbedtls_sha256_finish(c,b);
#else
  return mbedtls_sha256_finish_ret(c,b);
#endif
}
}
bool Js8DictionaryStorage::verify(File& f,Progress progress,void* context){
  if(!f||f.size()!=kFileBytes||!f.seek(0,SeekSet))return false;
  mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);
  bool good=beginHash(&hash)==0;
  uint8_t chunk[1024],digest[32]{};
  size_t total=0;
  while(good&&total<kFileBytes){
    if(!continuing(progress,context)){good=false;break;}
    const size_t n=std::min(sizeof(chunk),kFileBytes-total);
    if(f.read(chunk,n)!=n||updateHash(&hash,chunk,n)!=0){good=false;break;}
    total+=n;
  }
  good=good&&finishHash(&hash,digest)==0&&std::memcmp(digest,expected,32)==0;
  mbedtls_sha256_free(&hash);
  return good&&f.seek(0,SeekSet);
}
Js8DictionaryStorage::State Js8DictionaryStorage::prepare(bool allowDownload,Progress progress,void* context){
  close();
  if(!StorageDiscovery::ready()){
    // An empty properly declared DBFM/stock LittleFS may have no existing
    // anchor. Mount only the named runtime DATA partition, never raw flash.
    const esp_partition_t* part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_ANY,"littlefs");
    if(!part||(part->address!=0x00A00000UL&&part->address!=0x00610000UL)||
       !LittleFS.begin(false,"/littlefs",10,part->label)){
      state_=State::Unavailable;return state_;
    }
    ownedMount_=true;
  }
  if(!LittleFS.exists(kPath)){
    state_=State::Missing;
    if(allowDownload&&WiFi.status()==WL_CONNECTED)state_=download(progress,context);
    if(state_!=State::Ready)return state_;
  }
  file_=LittleFS.open(kPath,"r");
  if(!verify(file_,progress,context)){
    file_.close();state_=continuing(progress,context)?State::Invalid:State::Cancelled;return state_;
  }
  source_={this,readAt,inflate,kFileBytes};
  if(!Js8JscDictionary::validate(source_)){close();state_=State::Invalid;return state_;}
  scratch_.cachedBlock=Js8JscDictionary::kBlocks;scratch_.plainBytes=0;
  state_=State::Ready;return state_;
}
void Js8DictionaryStorage::close(){
  if(file_)file_.close();source_={};scratch_.cachedBlock=Js8JscDictionary::kBlocks;
  scratch_.plainBytes=0;state_=State::Missing;
  if(ownedMount_){LittleFS.end();ownedMount_=false;}
}
Js8DataParser::Dictionary Js8DictionaryStorage::dictionary(){
  return state_==State::Ready?Js8DataParser::Dictionary{this,lookup}:Js8DataParser::Dictionary{};
}
bool Js8DictionaryStorage::readAt(void* ctx,uint32_t offset,uint8_t* dst,size_t n){
  auto& s=*static_cast<Js8DictionaryStorage*>(ctx);
  return s.file_&&offset<=kFileBytes&&n<=kFileBytes-offset&&s.file_.seek(offset,SeekSet)&&s.file_.read(dst,n)==n;
}
bool Js8DictionaryStorage::inflate(void* ctx,const uint8_t* packed,size_t n,uint8_t* plain,size_t cap,size_t& written){
  auto& s=*static_cast<Js8DictionaryStorage*>(ctx);
  tinfl_init(&s.inflater_);
  size_t in=n,out=cap;
  const auto status=tinfl_decompress(&s.inflater_,packed,&in,plain,plain,&out,
    TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
  written=out;return status==TINFL_STATUS_DONE&&in==n;
}
bool Js8DictionaryStorage::lookup(void* ctx,uint32_t index,char* word,size_t capacity){
  auto& s=*static_cast<Js8DictionaryStorage*>(ctx);
  return s.state_==State::Ready&&Js8JscDictionary::lookup(s.source_,s.scratch_,index,word,capacity);
}
Js8DictionaryStorage::State Js8DictionaryStorage::download(Progress progress,void* context){
  if(!continuing(progress,context))return State::Cancelled;
  if(LittleFS.exists(kPath)||LittleFS.exists(tmp))return State::Failed; // no automatic overwrite/delete
  const size_t capacity=LittleFS.totalBytes(),used=LittleFS.usedBytes();
  if(!StorageBudget::canWrite(capacity,used,kFileBytes))return State::LowSpace;
  WiFiClientSecure client;
  // Object integrity is independently pinned by SHA-256; no credentials sent.
  client.setInsecure();
  HTTPClient http;
  http.setConnectTimeout(8000);http.setTimeout(8000);
  if(!http.begin(client,url))return State::Failed;
  const int code=http.GET();
  const int len=http.getSize();
  if(code!=HTTP_CODE_OK||(len>=0&&static_cast<size_t>(len)!=kFileBytes)){
    http.end();return State::Failed;
  }
  File output=LittleFS.open(tmp,"w");
  if(!output){http.end();return State::Failed;}
  auto* stream=http.getStreamPtr();
  uint8_t chunk[1024];
  size_t total=0;
  uint32_t last=millis(),start=last;
  bool good=stream!=nullptr;
  while(good&&total<kFileBytes){
    if(!continuing(progress,context)||WiFi.status()!=WL_CONNECTED||millis()-last>12000u||millis()-start>180000u){good=false;break;}
    const int available=stream->available();
    if(available>0){
      const size_t want=std::min(std::min(sizeof(chunk),kFileBytes-total),static_cast<size_t>(available));
      const int got=stream->read(chunk,want);
      if(got<=0||output.write(chunk,static_cast<size_t>(got))!=static_cast<size_t>(got)){good=false;break;}
      total+=static_cast<size_t>(got);last=millis();
    }else if(!http.connected()){good=false;break;}
    else vTaskDelay(pdMS_TO_TICKS(10));
  }
  output.flush();output.close();http.end();
  if(good&&total==kFileBytes){
    File candidate=LittleFS.open(tmp,"r");
    good=verify(candidate,progress,context);candidate.close();
    const size_t nowUsed=LittleFS.usedBytes(),nowCapacity=LittleFS.totalBytes();
    good=good&&StorageBudget::reserveIntact(nowCapacity,nowUsed)&&
      !LittleFS.exists(kPath)&&continuing(progress,context);
    if(good&&LittleFS.rename(tmp,kPath))return State::Ready;
  }
  // Remove only the temp file this exact successful open created; never user data.
  LittleFS.remove(tmp);
  return continuing(progress,context)?State::Failed:State::Cancelled;
}
#endif

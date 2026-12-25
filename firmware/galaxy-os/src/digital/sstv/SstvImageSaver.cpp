#include "SstvImageSaver.h"
#include "../../storage/FileManager.h"
#include "../../storage/StorageBudget.h"
#include <LittleFS.h>
#include <time.h>
#include <cstdio>

namespace {
constexpr char folder[]="/sstv";
bool enough(size_t additional){
  return StorageBudget::canWrite(LittleFS.totalBytes(),LittleFS.usedBytes(),additional);
}
}
void SstvImageSaver::stop(State result){
  if(file_)file_.close();
  // Only a temporary file opened by this transaction can be removed.
  if(ownsTemp_){if(!LittleFS.remove(tmp_))result=State::Failed;ownsTemp_=false;}
  state_=result;
}
void SstvImageSaver::cancel(){
  stop(State::Idle);path_[0]=tmp_[0]=0;written_=0;checked_=0;
}
bool SstvImageSaver::newPath(){
  const time_t utc=time(nullptr);
  const bool validUtc=utc>=1700000000;
  const unsigned long stamp=validUtc?static_cast<unsigned long>(utc):static_cast<unsigned long>(millis());
  const char* mode=mode_==SstvMode::Mode::Robot36?"R36":"M1";
  for(unsigned n=0;n<100;++n){
    const int size=snprintf(path_,sizeof(path_),"%s/%s_%s%lu_%02u.bmp",folder,mode,validUtc?"":"u",stamp,n);
    if(size<0||static_cast<size_t>(size)>=sizeof(path_))return false;
    const int tempSize=snprintf(tmp_,sizeof(tmp_),"%s.tmp",path_);
    if(tempSize<0||static_cast<size_t>(tempSize)>=sizeof(tmp_))return false;
    if(!LittleFS.exists(path_)&&!LittleFS.exists(tmp_))return true;
  }
  return false;
}
void SstvImageSaver::begin(SstvService& service){
  cancel();
  const auto s=service.status();
  if(!service.exportReady()||s.state!=SstvImageState::Complete||
     !SstvMode::valid(s.mode)||s.rows!=SstvMode::height(s.mode)){state_=State::NoImage;return;}
  mode_=s.mode;generation_=s.generation;
  // Existing validated mount only. FileManager::begin checks readiness and
  // does not format or mount a different partition.
  if(!FileManager::ready()&&!FileManager::begin()){state_=State::Unavailable;return;}
  if(!enough(SstvBmp::fileBytes(mode_))){state_=State::LowSpace;return;}
  if(!LittleFS.exists(folder)&&!LittleFS.mkdir(folder)){state_=State::Failed;return;}
  File dir=LittleFS.open(folder,"r");
  const bool directory=dir&&dir.isDirectory();if(dir)dir.close();
  if(!directory){state_=State::Failed;return;}
  if(!enough(SstvBmp::fileBytes(mode_))){state_=State::LowSpace;return;}
  if(!newPath()){state_=State::Failed;return;}
  file_=LittleFS.open(tmp_,"w");
  if(!file_){state_=State::Failed;return;}
  ownsTemp_=true;writeCrc_=readCrc_=0xffffffffu;
  uint8_t bytes[SstvBmp::kHeaderBytes]{};
  if(!SstvBmp::header(mode_,bytes,sizeof(bytes))||file_.write(bytes,sizeof(bytes))!=sizeof(bytes)){stop(State::Failed);return;}
  writeCrc_=SstvBmp::crc32Update(writeCrc_,bytes,sizeof(bytes));
  state_=State::Writing;
}
bool SstvImageSaver::startVerify(){
  file_.flush();file_.close();
  if(!StorageBudget::reserveIntact(LittleFS.totalBytes(),LittleFS.usedBytes())){stop(State::LowSpace);return false;}
  file_=LittleFS.open(tmp_,"r");
  if(!file_||file_.isDirectory()||file_.size()!=SstvBmp::fileBytes(mode_)){stop(State::Failed);return false;}
  state_=State::Verifying;return true;
}
void SstvImageSaver::tick(SstvService& service){
  if(!busy())return;
  if(!service.exportReady()){stop(State::Failed);return;}
  if(state_==State::Writing){
    // One row per loop, bounded stack. ADC task is stopped; no image lock
    // stays held while flash is written. Endian encoding is done in place.
    uint16_t pixels[SstvMode::width];
    const uint16_t source=SstvBmp::sourceRow(mode_,written_);
    if(source==UINT16_MAX||!service.copyRow(source,generation_,mode_,pixels,SstvMode::width)){stop(State::Failed);return;}
    uint8_t* bytes=reinterpret_cast<uint8_t*>(pixels);
    SstvBmp::encodeRow(pixels,bytes);
    if(file_.write(bytes,SstvBmp::kRowBytes)!=SstvBmp::kRowBytes){stop(State::Failed);return;}
    writeCrc_=SstvBmp::crc32Update(writeCrc_,bytes,SstvBmp::kRowBytes);
    if(++written_==SstvMode::height(mode_))startVerify();
    return;
  }
  // Read every byte back, not just the length. Use the same bounded chunk.
  uint8_t bytes[SstvBmp::kRowBytes];
  const size_t total=SstvBmp::fileBytes(mode_);
  const size_t remaining=total-checked_;
  const size_t n=remaining<sizeof(bytes)?remaining:sizeof(bytes);
  if(!n||file_.read(bytes,n)!=n){stop(State::Failed);return;}
  readCrc_=SstvBmp::crc32Update(readCrc_,bytes,n);checked_+=n;
  if(checked_!=total)return;
  file_.close();
  if(readCrc_!=writeCrc_||LittleFS.exists(path_)){stop(State::Failed);return;}
  // Keep the write margin through the final directory-metadata rename.
  if(!enough(0)){stop(State::LowSpace);return;}
  if(!LittleFS.rename(tmp_,path_)){stop(State::Failed);return;}
  ownsTemp_=false;state_=State::Saved;
}
unsigned SstvImageSaver::percent()const{
  if(state_==State::Saved)return 100;
  const unsigned height=SstvMode::height(mode_);
  if(state_==State::Writing)return height?50u*written_/height:0;
  if(state_==State::Verifying)return 50u+static_cast<unsigned>(50u*checked_/SstvBmp::fileBytes(mode_));
  return 0;
}

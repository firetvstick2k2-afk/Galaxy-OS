#pragma once
#include "EiBiService.h"
#include "../system/MemoryManager.h"
#include "../radio/RadioCore.h"
#include <string.h>
namespace EiBiOnAir {
constexpr uint8_t kPage=71;
struct BandFilter{const char* label;uint16_t min,max;};
static constexpr BandFilter bands[]={{"ALLE",150,65535},{"LW/MW",150,3000},{"90-60M",3000,5100},{"49-31M",5100,10000},{"25-19M",10000,16000},{"16-13M",16000,22000},{"12-10M",22000,30000}};
constexpr uint8_t kBandCount=sizeof(bands)/sizeof(bands[0]),kLanguageCapacity=64,kActions=6;
enum class Click:uint8_t{None,Tune,Exit};
struct View {
  EiBiV2::Entry rows[3]{};
  uint32_t count=0,selected=0;
  uint16_t minute=0;
  uint8_t rowCount=0,selectedRow=0,band=0,action=0;
  char language[4]={};
  bool available=false,clockReady=false,scanning=false,error=false,actions=false,tuneFailed=false,downloading=false,tooLarge=false;
};
class Service{
  File file_;
  uint16_t* offsets_=nullptr;
  char (*languages_)[4]=nullptr;
  uint32_t fileCount_=0,scanAt_=0,matches_=0,selection_=0,renderedSelection_=UINT32_MAX,renderedCount_=UINT32_MAX;
  uint8_t languageCount_=0,languageIndex_=0,day_=255;
  uint16_t minute_=UINT16_MAX;
  bool active_=false,attempted_=false,done_=false;
  View view_{};
  void closeData(){
    if(file_)file_.close();
    if(offsets_){MemoryManager::deallocate(offsets_);offsets_=nullptr;MemoryManager::logStage("EiBi OnAir released");}
    languages_=nullptr;fileCount_=scanAt_=matches_=selection_=0;languageCount_=languageIndex_=0;
    day_=255;minute_=UINT16_MAX;done_=false;renderedSelection_=renderedCount_=UINT32_MAX;
    view_.rowCount=0;view_.count=view_.selected=0;view_.language[0]=0;
  }
  bool readAt(uint32_t row,EiBiV2::Entry& out){
    return file_&&row<fileCount_&&file_.seek(row*sizeof(out),SeekSet)&&file_.read(reinterpret_cast<uint8_t*>(&out),sizeof(out))==sizeof(out);
  }
  void fault(bool tooLarge=false){closeData();attempted_=true;view_.error=true;view_.tooLarge=tooLarge;view_.scanning=false;}
  bool load(EiBiService& service){
    attempted_=true;
    file_=service.openOnAirFile();
    if(!file_||!file_.size()||file_.size()%sizeof(EiBiV2::Entry)){fault();return false;}
    fileCount_=file_.size()/sizeof(EiBiV2::Entry);
    if(fileCount_>UINT16_MAX){fault(true);return false;}
    const size_t indexBytes=fileCount_*sizeof(uint16_t);
    // Single on-demand PSRAM region: compact indices, then the bounded language set.
    offsets_=static_cast<uint16_t*>(MemoryManager::allocate(indexBytes+kLanguageCapacity*4,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT,"EiBiOnAir"));
    if(!offsets_){fault();return false;}
    languages_=reinterpret_cast<char (*)[4]>(reinterpret_cast<uint8_t*>(offsets_)+indexBytes);
    memset(languages_,0,kLanguageCapacity*4);
    view_.error=false;view_.tooLarge=false;MemoryManager::logStage("EiBi OnAir entered");return true;
  }
  void resetScan(){
    scanAt_=matches_=selection_=0;done_=false;renderedSelection_=renderedCount_=UINT32_MAX;
    view_.count=view_.selected=0;view_.rowCount=0;view_.tuneFailed=false;
  }
  void collectLanguage(const char* code){
    if(!code[0]||!languages_)return;
    for(uint8_t i=0;i<languageCount_;++i)if(strncasecmp(languages_[i],code,4)==0)return;
    if(languageCount_<kLanguageCapacity){memcpy(languages_[languageCount_],code,4);languages_[languageCount_][3]=0;++languageCount_;}
  }
  bool matches(const EiBiV2::Entry& e)const{
    const auto& b=bands[view_.band];
    return e.frequencyKHz>=b.min&&e.frequencyKHz<=b.max&&
      (!view_.language[0]||strncasecmp(view_.language,e.lang,4)==0)&&EiBiV2::onAir(e,day_,minute_);
  }
  void refreshRows(){
    view_.count=matches_;view_.selected=selection_;
    if(renderedSelection_==selection_&&renderedCount_==matches_)return;
    view_.rowCount=0;
    if(matches_){
      const uint32_t first=selection_>0?selection_-1:0;
      view_.selectedRow=static_cast<uint8_t>(selection_-first);
      for(uint8_t i=0;i<3&&first+i<matches_;++i){
        if(!readAt(offsets_[first+i],view_.rows[i])){fault();return;}
        ++view_.rowCount;
      }
    }
    renderedSelection_=selection_;renderedCount_=matches_;
  }
public:
  void open(){close();active_=true;}
  void close(){closeData();active_=attempted_=false;view_={};}
  bool active()const{return active_;}
  const View& view()const{return view_;}
  void tick(EiBiService& service,bool clockReady,const struct tm& utc){
    if(!active_)return;
    view_.available=service.onAirAvailable();view_.downloading=service.downloading();
    view_.clockReady=clockReady&&utc.tm_wday>=0&&utc.tm_wday<7&&utc.tm_hour>=0&&utc.tm_hour<24&&utc.tm_min>=0&&utc.tm_min<60;
    if(view_.clockReady)view_.minute=static_cast<uint16_t>(utc.tm_hour*60+utc.tm_min);
    if(!view_.available||!view_.clockReady){
      if(file_||offsets_)closeData();
      attempted_=false;view_.error=false;view_.scanning=false;return;
    }
    if(!file_&&!attempted_&&!load(service))return;
    if(!file_||!offsets_)return;
    const uint8_t day=static_cast<uint8_t>((utc.tm_wday+6)%7);
    const uint16_t minute=static_cast<uint16_t>(utc.tm_hour*60+utc.tm_min);
    view_.minute=minute;
    if(day!=day_||minute!=minute_){day_=day;minute_=minute;resetScan();}
    // Sequential file reads in small bounded batches; drawing never reads storage.
    if(!done_){
      EiBiV2::Entry e{};
      if(scanAt_<fileCount_&&!file_.seek(scanAt_*sizeof(e),SeekSet)){fault();return;}
      for(uint8_t budget=12;budget&&scanAt_<fileCount_;--budget,++scanAt_){
        if(file_.read(reinterpret_cast<uint8_t*>(&e),sizeof(e))!=sizeof(e)){fault();return;}
        e.name[31]=0;e.itu[3]=0;e.lang[3]=0;
        collectLanguage(e.lang);
        if(matches(e))offsets_[matches_++]=static_cast<uint16_t>(scanAt_);
      }
      done_=scanAt_>=fileCount_;
    }
    view_.scanning=!done_;
    if(matches_&&selection_>=matches_)selection_=matches_-1;
    refreshRows();
  }
  void rotate(int16_t delta){
    if(!active_||!delta)return;
    if(view_.actions){
      const int next=(static_cast<int>(view_.action)+(delta>0?1:-1)+kActions)%kActions;
      view_.action=static_cast<uint8_t>(next);
    }else if(matches_){
      int32_t n=static_cast<int32_t>(selection_)+(delta>0?1:-1);
      if(done_){if(n<0)n=matches_-1;else if(static_cast<uint32_t>(n)>=matches_)n=0;}
      else n=constrain(n,0,static_cast<int32_t>(matches_-1));
      selection_=static_cast<uint32_t>(n);view_.tuneFailed=false;
    }
  }
  Click click(){
    if(!active_)return Click::None;
    if(!view_.actions){view_.actions=true;view_.action=0;return Click::None;}
    switch(view_.action){
      case 0:
        if(view_.rowCount&&renderedSelection_==selection_&&view_.selectedRow<view_.rowCount)return Click::Tune;
        view_.tuneFailed=true;view_.actions=false;break;
      case 1:view_.band=(view_.band+1)%kBandCount;resetScan();view_.actions=false;break;
      case 2:
        if(languages_&&languageCount_){languageIndex_=(languageIndex_+1)%(languageCount_+1);if(languageIndex_)memcpy(view_.language,languages_[languageIndex_-1],4);else view_.language[0]=0;resetScan();}
        view_.actions=false;break;
      case 3:
        if(view_.error){closeData();attempted_=false;view_.error=false;}
        else resetScan();
        view_.actions=false;break;
      case 4:view_.actions=false;break;
      case 5:return Click::Exit;
    }
    return Click::None;
  }
  const EiBiV2::Entry* selected()const{return view_.rowCount&&renderedSelection_==selection_&&view_.selectedRow<view_.rowCount?&view_.rows[view_.selectedRow]:nullptr;}
  void tuneFailed(){view_.tuneFailed=true;view_.actions=false;}
};
inline bool tune(RadioCore& radio,uint16_t khz){
  if(!radio.isReady())return false;
  const auto old=radio.snapshot();
  const uint8_t oldBand=radio.currentBandIndex(),oldBw=radio.bandwidthChoice(),oldStep=radio.stepChoice();
  int best=-1;uint32_t width=UINT32_MAX;
  // Broadcast schedules tune in AM, preferring the narrowest existing AM band.
  if(old.modulation==RadioModulation::AM&&BandManager::contains(oldBand,khz))best=oldBand;
  else for(uint8_t i=0;i<BandManager::count();++i){
    const auto& b=BandManager::at(i);
    if(b.modulation!=RadioModulation::AM||!BandManager::contains(i,khz))continue;
    const uint32_t w=b.maximumKHz-b.minimumKHz;if(w<width){best=i;width=w;}
  }
  if(best<0)return false;
  const bool selected=best==oldBand||radio.selectBand(static_cast<uint8_t>(best));
  if(selected&&radio.setModulation(RadioModulation::AM)&&radio.tune(khz))return true;
  // Explicit failed tune: best-effort public-API restore, no direct tuner access.
  if(radio.selectBand(oldBand)){radio.setModulation(old.modulation);radio.tune(old.frequencyKHz);radio.setBandwidthChoice(oldBw);radio.setStepChoice(oldStep);if(old.modulation==RadioModulation::LSB||old.modulation==RadioModulation::USB)radio.setBfoOffsetHz(old.bfoOffsetHz);}
  return false;
}
}

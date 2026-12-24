#pragma once
#include "Js8Session.h"
#include "../../cw/CwMenuUi.h"
namespace Js8Ui {
inline const char* dictionaryText(Js8DictionaryStorage::State state){
  using S=Js8DictionaryStorage::State;
  switch(state){case S::Ready:return "JSC READY";case S::LowSpace:return "JSC: RECOVERY SPACE";case S::Invalid:return "JSC INVALID";
  case S::Unavailable:return "LITTLEFS UNAVAILABLE";case S::Failed:return "JSC DOWNLOAD FAILED";case S::Cancelled:return "JSC CANCELLED";default:return "JSC MISSING";}
}
template<class Canvas> void draw(Canvas& c,const Js8Session::View& v){
  using namespace Js8Session;
  c.fillScreen(0);
  if(v.stage!=Stage::Active&&!v.previewBusy){
    c.drawRect(8,8,304,154,0x001F);c.setTextDatum(MC_DATUM);c.setFont(&lgfx::fonts::Font2);c.setTextColor(0x07FF);
    char heading[24];snprintf(heading,sizeof(heading),"JS8 %s RX",Js8Mode::label(v.mode));c.drawString(heading,160,35);
    const char* msg=v.stage==Stage::Error?v.error:v.stage==Stage::Preparing?"VERIFY / DOWNLOAD JSC":v.stage==Stage::Suspending?"WLAN STOPPING":v.stage==Stage::Closing||v.stage==Stage::Restoring?"STOP / RESTORE RECEIVER":"WAIT / TUNE RECEIVER";
    c.setTextColor(0xFFFF);c.drawString(msg,160,79);
    c.setTextColor(0x07FF);c.drawString("HOLD: EXIT",160,144);return;
  }
  if(v.presets){
    char values[Js8Presets::count][15]{};
    const char* labels[Js8Presets::count+1]{},*numbers[Js8Presets::count+1]{};
    for(size_t i=0;i<Js8Presets::count;++i){labels[i]=Js8Presets::entries[i].label;snprintf(values[i],sizeof(values[i]),"%lu kHz",static_cast<unsigned long>(Js8Presets::entries[i].kHz));numbers[i]=values[i];}
    labels[Js8Presets::count]="BACK";
    CwMenuUi::draw(c,"JS8 FREQUENCIES",labels,numbers,Js8Presets::count+1,v.preset,"TURN: FREQUENCY","CLICK: APPLY",
      v.previewBusy?"TUNING...":v.previewPending?"PREVIEW IN 2 SEC":v.previewed?"LIVE PREVIEW":"USB RX");
    return;
  }
  if(v.modeMenu){
    const char* labels[]={"NORMAL","SLOW","FAST","TURBO","ULTRA (EXP)","AUTO","BACK"};
    const char* values[]={"15 s","30 s","10 s","6 s","4 s","30 s",nullptr};
    CwMenuUi::draw(c,"JS8 MODE",labels,values,7,v.modeChoice,"TURN: MODE","CLICK: APPLY","RX ONLY");return;
  }
  if(v.actions){
    const char* labels[kActions]={"FREQUENCIES","SPEAKER","VOLUME","SYNCHRONISATION","MODE","CLEAR LOG","BACK","EXIT JS8"};
    char vol[8];snprintf(vol,sizeof(vol),"%u",unsigned(v.volume));
    const char* values[kActions]={nullptr,v.speaker?"ON":"OFF",vol,v.offline?"OFFLINE":"AUTO",Js8Mode::label(v.mode),nullptr,nullptr,nullptr};
    CwMenuUi::draw(c,"JS8 ACTIONS",labels,values,kActions,v.action,"TURN: SELECT",v.volumeEdit?"CLICK: OK":"CLICK: OPEN");
    return;
  }
  c.setTextDatum(TL_DATUM);c.setFont(&lgfx::fonts::Orbitron_Light_24);c.setTextColor(CwMenuUi::kWhite);
  char frequency[22];snprintf(frequency,sizeof(frequency),"%lu",static_cast<unsigned long>(v.frequency));
  const int width=c.drawString(frequency,8,3);
  c.setFont(&lgfx::fonts::Font0);c.setTextColor(CwMenuUi::kCyan);c.drawString("kHz",width+13,17);
  c.setTextDatum(TR_DATUM);c.setFont(&lgfx::fonts::Font2);char heading[22];snprintf(heading,sizeof(heading),"JS8 %s",Js8Mode::label(v.mode));c.drawString(heading,312,8);
  c.setTextDatum(TL_DATUM);c.setFont(&lgfx::fonts::Font0);
  if(!v.status)return;
  const auto& s=*v.status;
  char info[58];snprintf(info,sizeof(info),"%s  OK %lu  %s",s.utc?"UTC":s.offlineLocked?"OFFLINE LOCK":"OFFLINE SEARCH",static_cast<unsigned long>(s.frames),s.decoding?"DECODING":"RX");
  const char* dict=dictionaryText(s.dictionary);
  // Font0 uses top datums here: both status strings above the y=45 bar.
  // Keep the text clear even with long offline/error states.
  if(c.textWidth(info)+c.textWidth(dict)>290)
    snprintf(info,sizeof(info),"%s OK %lu %s",s.utc?"UTC":s.offlineLocked?"LOCK":"SEARCH",static_cast<unsigned long>(s.frames),s.decoding?"DEC":"RX");
  c.drawString(info,11,31);c.setTextDatum(TR_DATUM);c.drawString(dict,312,31);
  c.drawRect(8,45,304,8,CwMenuUi::kBlue);c.fillRect(10,47,3*s.fillPercent,4,CwMenuUi::kCyan);
  c.drawFastHLine(8,56,304,CwMenuUi::kBlue);
  c.setFont(&lgfx::fonts::Font2);c.setTextDatum(TL_DATUM);c.setTextColor(CwMenuUi::kWhite);
  if(!s.count){c.drawString("WAITING FOR JS8 SIGNAL...",8,75);}
  else{
    const auto& line=s.lines[s.count-1-v.history];
    char meta[42];if(Js8Mode::automatic(v.mode))snprintf(meta,sizeof(meta),"%s  %u Hz   %u/%u",Js8Mode::label(line.mode),unsigned(line.offsetHz),unsigned(s.count-v.history),unsigned(s.count));
    else snprintf(meta,sizeof(meta),"%u Hz   %u/%u",unsigned(line.offsetHz),unsigned(s.count-v.history),unsigned(s.count));
    c.setTextDatum(TR_DATUM);c.setTextColor(CwMenuUi::kCyan);c.drawString(meta,312,59);
    c.setTextDatum(TL_DATUM);c.setTextColor(CwMenuUi::kWhite);
    const char* p=line.text;
    for(int row=0;row<4&&*p;++row){
      char buf[56]{};size_t n=0;
      while(*p&&n+2<sizeof(buf)){
        const size_t glyph=(static_cast<uint8_t>(*p)&0xe0u)==0xc0u&&p[1]?2:1;
        for(size_t i=0;i<glyph;++i)buf[n++]=*p++;
        buf[n]=0;
        if(c.textWidth(buf)>300){p-=glyph;n-=glyph;buf[n]=0;break;}
      }
      if(n)c.drawString(buf,8,78+row*18);
      else break;
    }
  }
  c.setFont(&lgfx::fonts::Font0);c.setTextColor(CwMenuUi::kMuted);c.setTextDatum(BC_DATUM);
  c.drawString("TURN: LOG   CLICK: ACTIONS   HOLD: EXIT",160,169);
}
}

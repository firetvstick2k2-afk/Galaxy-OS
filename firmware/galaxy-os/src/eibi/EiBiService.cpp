#include "EiBiService.h"

#include <LittleFS.h>
#include <WiFi.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "../storage/StorageDiscovery.h"

namespace {
constexpr char kSchedulePath[] = "/schedules.bin"; // legacy only, never overwritten
bool validV2(const char* path){File f=LittleFS.open(path,"r");if(!f)return false;size_t n=f.size();f.close();return n>0&&n%sizeof(EiBiV2::Entry)==0;}
}

void EiBiService::refreshAvailability(){
  v2Available_=false;v2Backup_=false;available_=false;
  if(!StorageDiscovery::ready())return;
  v2Available_=validV2(EiBiV2::kSchedulePath);
  if(!v2Available_&&validV2(EiBiV2::kBackupPath)){v2Available_=true;v2Backup_=true;}
  available_=v2Available_||LittleFS.exists(kSchedulePath);
}
void EiBiService::begin() {
  refreshAvailability();
  if (available_) strncpy(statusText_, v2Available_?"EiBi CSV ready":"EiBi legacy cache ready", sizeof(statusText_) - 1);
}
File EiBiService::openOnAirFile() const {
  if(!onAirAvailable())return File{};
  return LittleFS.open(v2Backup_?EiBiV2::kBackupPath:EiBiV2::kSchedulePath,"r");
}

bool EiBiService::beginDownload(bool wifiConnected) {
  if (downloading_) return false;
  if (!wifiConnected || WiFi.status() != WL_CONNECTED) {
    strncpy(statusText_, "EiBi: WLAN unavailable", sizeof(statusText_) - 1);
    return false;
  }
  if (!StorageDiscovery::ready()) {
    strncpy(statusText_, "EiBi: storage unavailable", sizeof(statusText_) - 1);
    return false;
  }

  http_.setTimeout(12000);
  http_.setConnectTimeout(12000);
  if (!http_.begin(EiBiV2::kSource)) {
    strncpy(statusText_, "EiBi: HTTP init failed", sizeof(statusText_) - 1);
    return false;
  }
  const int code = http_.GET();
  if (code != HTTP_CODE_OK) {
    http_.end();
    snprintf(statusText_, sizeof(statusText_), "EiBi: HTTP error %d", code);
    return false;
  }

  output_ = LittleFS.open(EiBiV2::kTempPath, "w");
  if (!output_) {
    http_.end();
    strncpy(statusText_, "EiBi: cannot create temp file", sizeof(statusText_) - 1);
    return false;
  }

  bytesRead_ = 0;
  lineLength_ = 0;
  entryCount_ = 0;
  progressPercent_ = 0;
  contentLength_ = http_.getSize();
  streamFinished_ = false;lineOverflow_=downloadFailed_=false;
  lastWrittenFrequency_=0;lastReadMs_=millis();lookupPending_=false;
  downloading_ = true;
  strncpy(statusText_, "Downloading EiBi Schedules ...", sizeof(statusText_) - 1);
  statusText_[sizeof(statusText_) - 1] = '\0';
  Serial.printf("[EIBI] download started: %s\n", EiBiV2::kSource);
  return true;
}

void EiBiService::update(bool wifiConnected, bool clockSynchronized, const struct tm& utc, uint32_t frequencyKHz) {
  if (downloading_) {
    if (!wifiConnected) {
      finishDownload(false, "EiBi: WLAN lost");
    } else {
      auto* stream = http_.getStreamPtr();
      uint16_t budget = 512;
      while (stream && budget-- && stream->available()) {
        const int value = stream->read();
        if (value < 0) break;
        ++bytesRead_;lastReadMs_=millis();
        const char c = static_cast<char>(value);
        if (c == '\n') {
          line_[lineLength_] = '\0';
          if(!lineOverflow_)processLine();
          lineLength_ = 0;lineOverflow_=false;
          if(downloadFailed_)break;
        } else if (!lineOverflow_&&lineLength_ < sizeof(line_) - 1) {
          line_[lineLength_++] = c;
        } else {
          // Discard the whole overlong row, not just its prefix.
          lineOverflow_=true;
        }
      }

      if(downloadFailed_){finishDownload(false,"EiBi: invalid order/write failed");return;}
      if(millis()-lastReadMs_>=12000){finishDownload(false,"EiBi: stream timeout");return;}
      if (contentLength_ > 0) {
        uint32_t calculatedPercent = (bytesRead_ * 100UL) / static_cast<uint32_t>(contentLength_);
        if (calculatedPercent > 99) calculatedPercent = 99;
        const uint8_t percent = static_cast<uint8_t>(calculatedPercent);
        if (percent != progressPercent_) {
          progressPercent_ = percent;
          snprintf(statusText_, sizeof(statusText_), "Downloading EiBi Schedules %u%%",
                   static_cast<unsigned>(progressPercent_));
        }
      }

      if (stream && !http_.connected() && !stream->available()) streamFinished_ = true;
      if (contentLength_ >= 0 && bytesRead_ >= static_cast<size_t>(contentLength_))
        streamFinished_ = true;

      if (streamFinished_) {
        if (lineLength_&&!lineOverflow_) {
          line_[lineLength_] = '\0';
          processLine();
          lineLength_ = 0;
        }
        const bool complete=contentLength_<0||bytesRead_>=static_cast<size_t>(contentLength_);
        const bool okay=complete&&!downloadFailed_&&entryCount_>0;
        finishDownload(okay,okay?"EiBi CSV updated":"EiBi: incomplete or invalid CSV");
      }
    }
  }

  if (!downloading_ && available_ && clockSynchronized && frequencyKHz > 0 &&
      frequencyKHz <= UINT16_MAX) {
    const uint32_t minuteKey = static_cast<uint32_t>(utc.tm_yday) * 1440UL +
                               static_cast<uint32_t>(utc.tm_hour) * 60UL +
                               static_cast<uint32_t>(utc.tm_min);
    if (minuteKey != lastLookupMinute_ || frequencyKHz != lastLookupFrequency_) {
      lastLookupMinute_ = minuteKey;
      lastLookupFrequency_ = frequencyKHz;
      lookupPending_=false;
      if(v2Available_)lookupV2(frequencyKHz,static_cast<uint8_t>((utc.tm_wday+6)%7),static_cast<uint16_t>(utc.tm_hour*60+utc.tm_min),true);
      else lookup(frequencyKHz, static_cast<uint8_t>(utc.tm_hour),static_cast<uint8_t>(utc.tm_min));
    }else if(v2Available_&&lookupPending_)lookupV2(frequencyKHz,static_cast<uint8_t>((utc.tm_wday+6)%7),static_cast<uint16_t>(utc.tm_hour*60+utc.tm_min),false);
  }
  else if (!downloading_) {
    stationName_[0] = '\0';
    lastLookupMinute_ = UINT32_MAX;
    lastLookupFrequency_ = UINT32_MAX;lookupPending_=false;
  }
}

void EiBiService::processLine() {
  const char* p=line_;
  while(*p&&static_cast<unsigned char>(*p)<=' ')++p;
  if(!isdigit(static_cast<unsigned char>(*p)))return;
  EiBiV2::Entry e{};
  if(!EiBiV2::parse(p,e))return;
  // Binary lookup requires sorted frequencies, so keep the old cache if the source is unsorted.
  if(entryCount_&&e.frequencyKHz<lastWrittenFrequency_){downloadFailed_=true;return;}
  if(output_.write(reinterpret_cast<const uint8_t*>(&e),sizeof(e))!=sizeof(e)){downloadFailed_=true;return;}
  ++entryCount_;lastWrittenFrequency_=e.frequencyKHz;
}

void EiBiService::lookupV2(uint32_t frequencyKHz,uint8_t day,uint16_t minute,bool reset){
  if(reset){stationName_[0]=0;lookupPending_=false;lookupOffset_=0;}
  File f=openOnAirFile();if(!f){lookupPending_=false;return;}
  const size_t count=f.size()/sizeof(EiBiV2::Entry);
  EiBiV2::Entry e{};
  if(reset){
    size_t low=0,high=count;
    while(low<high){
      const size_t mid=low+(high-low)/2;
      if(!f.seek(mid*sizeof(e),SeekSet)||f.read(reinterpret_cast<uint8_t*>(&e),sizeof(e))!=sizeof(e)){f.close();return;}
      if(e.frequencyKHz<frequencyKHz)low=mid+1;else high=mid;
    }
    lookupOffset_=low;lookupPending_=true;
  }
  // At most 16 same-frequency records per call after the logarithmic lower bound.
  if(!f.seek(lookupOffset_*sizeof(e),SeekSet)){lookupPending_=false;f.close();return;}
  for(uint8_t budget=16;budget&&lookupOffset_<count;--budget,++lookupOffset_){
    if(f.read(reinterpret_cast<uint8_t*>(&e),sizeof(e))!=sizeof(e)||e.frequencyKHz!=frequencyKHz){lookupPending_=false;break;}
    if(EiBiV2::onAir(e,day,minute)){memcpy(stationName_,e.name,sizeof(stationName_));stationName_[sizeof(stationName_)-1]=0;lookupPending_=false;break;}
  }
  if(lookupOffset_>=count)lookupPending_=false;
  f.close();
}

bool EiBiService::entryIsNow(const ScheduleEntry& entry, int now) {
  if (entry.startHour < 0 || entry.endHour < 0) return true;
  const int start = entry.startHour * 60 + entry.startMinute;
  const int end = entry.endHour * 60 + entry.endMinute;
  if (start <= end) return now >= start && now <= end;
  return now >= start || now <= end;
}

void EiBiService::lookup(uint32_t frequencyKHz, uint8_t hour, uint8_t minute) {
  stationName_[0] = '\0';
  if (!available_ || frequencyKHz > UINT16_MAX) return;
  File file = LittleFS.open(kSchedulePath, "r");
  if (!file) return;
  const size_t count = file.size() / sizeof(ScheduleEntry);
  if (!count) { file.close(); return; }

  size_t low = 0, high = count;
  while (low < high) {
    const size_t mid = low + (high - low) / 2;
    ScheduleEntry entry{};
    if (!file.seek(mid * sizeof(entry), SeekSet) ||
        file.read(reinterpret_cast<uint8_t*>(&entry), sizeof(entry)) != sizeof(entry)) {
      file.close();
      return;
    }
    if (entry.frequencyKHz < frequencyKHz) low = mid + 1;
    else high = mid;
  }

  const int now = hour * 60 + minute;
  for (size_t i = low; i < count; ++i) {
    ScheduleEntry entry{};
    if (!file.seek(i * sizeof(entry), SeekSet) ||
        file.read(reinterpret_cast<uint8_t*>(&entry), sizeof(entry)) != sizeof(entry))
      break;
    if (entry.frequencyKHz != frequencyKHz) break;
    if (entryIsNow(entry, now)) {
      strncpy(stationName_, entry.name, sizeof(stationName_) - 1);
      stationName_[sizeof(stationName_) - 1] = '\0';
      break;
    }
  }
  file.close();
}

void EiBiService::finishDownload(bool success, const char* message) {
  if(output_){output_.flush();output_.close();}
  http_.end();downloading_=false;lookupPending_=false;
  success=success&&entryCount_>0&&validV2(EiBiV2::kTempPath);
  if(success){
    const bool hadValid=validV2(EiBiV2::kSchedulePath);
    // Keep an existing valid backup if the primary is absent/invalid.
    if(hadValid){
      LittleFS.remove(EiBiV2::kBackupPath);
      if(!LittleFS.rename(EiBiV2::kSchedulePath,EiBiV2::kBackupPath)){
        LittleFS.remove(EiBiV2::kTempPath);refreshAvailability();
        strncpy(statusText_,"EiBi: cannot stage old CSV",sizeof(statusText_)-1);return;
      }
    }else if(LittleFS.exists(EiBiV2::kSchedulePath))LittleFS.remove(EiBiV2::kSchedulePath);
    if(!LittleFS.rename(EiBiV2::kTempPath,EiBiV2::kSchedulePath)){
      if(hadValid) LittleFS.rename(EiBiV2::kBackupPath,EiBiV2::kSchedulePath);
      LittleFS.remove(EiBiV2::kTempPath);refreshAvailability();
      strncpy(statusText_,"EiBi: install failed",sizeof(statusText_)-1);return;
    }
    LittleFS.remove(EiBiV2::kBackupPath);progressPercent_=100;
  }else{
    LittleFS.remove(EiBiV2::kTempPath);
    if(entryCount_&&strcmp(message,"EiBi CSV updated")==0)message="EiBi: invalid temporary file";
  }
  refreshAvailability();lastLookupFrequency_=UINT32_MAX;
  strncpy(statusText_,message,sizeof(statusText_)-1);statusText_[sizeof(statusText_)-1]=0;
  Serial.printf("[EIBI] %s: %lu entries, %lu bytes\n",success?"CSV updated":"CSV failed",
    static_cast<unsigned long>(entryCount_),static_cast<unsigned long>(bytesRead_));
}

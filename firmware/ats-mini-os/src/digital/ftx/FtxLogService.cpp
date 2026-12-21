#include "FtxLogService.h"

#include <LittleFS.h>
#include "../../storage/StorageDiscovery.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

bool FtxLogService::begin() {
  if (enabled_) return true;
  if (!StorageDiscovery::ready()) return false;
  if (!LittleFS.exists("/FTX") && !LittleFS.mkdir("/FTX")) return false;

  time_t now = time(nullptr);
  struct tm parts = {};
  char stamp[24] = "session";
  if (now > 1704067200 && localtime_r(&now, &parts)) {
    snprintf(stamp, sizeof(stamp), "%04d%02d%02d_%02d%02d%02d",
      parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday,
      parts.tm_hour, parts.tm_min, parts.tm_sec);
  }
  snprintf(path_, sizeof(path_), "/FTX/FTX_%s.log", stamp);
  File file = LittleFS.open(path_, "a");
  if (!file) { path_[0] = 0; return false; }
  if (file.size() == 0) file.println("slot_utc;slot_id;snr_db;audio_hz;message");
  file.flush();
  file.close();
  memset(seen_, 0, sizeof(seen_));
  seenWrite_ = 0;
  enabled_ = true;
  return true;
}

void FtxLogService::stop() {
  enabled_ = false;
}

uint64_t FtxLogService::messageHash(const FtxDecodedMessage& message) const {
  uint64_t hash = 1469598103934665603ULL;
  hash ^= message.slotId; hash *= 1099511628211ULL;
  hash ^= static_cast<uint64_t>(message.slotUtc); hash *= 1099511628211ULL;
  for (const char* p = message.text; *p; ++p) {
    hash ^= static_cast<uint8_t>(*p);
    hash *= 1099511628211ULL;
  }
  return hash ? hash : 1;
}

bool FtxLogService::alreadySeen(uint64_t hash) const {
  for (uint8_t i = 0; i < 32; ++i) if (seen_[i] == hash) return true;
  return false;
}

void FtxLogService::remember(uint64_t hash) {
  seen_[seenWrite_] = hash;
  seenWrite_ = static_cast<uint8_t>((seenWrite_ + 1) % 32);
}

void FtxLogService::update(FtxDecoderService& service) {
  if (!enabled_ || !service.active() || !path_[0]) return;
  FtxDecodedMessage messages[8] = {};
  const size_t count = service.copyResults(messages, 8);
  if (!count) return;
  bool hasNewMessage = false;
  for (size_t i = 0; i < count; ++i) {
    if (messages[i].text[0] && !alreadySeen(messageHash(messages[i]))) {
      hasNewMessage = true;
      break;
    }
  }
  if (!hasNewMessage) return;

  File file = LittleFS.open(path_, "a");
  if (!file) { enabled_ = false; return; }
  for (size_t i = 0; i < count; ++i) {
    const FtxDecodedMessage& message = messages[i];
    if (!message.text[0]) continue;
    const uint64_t hash = messageHash(message);
    if (alreadySeen(hash)) continue;

    char safeText[FTX_MAX_MESSAGE_LENGTH + 1];
    strncpy(safeText, message.text, sizeof(safeText) - 1);
    safeText[sizeof(safeText) - 1] = 0;
    for (char* p = safeText; *p; ++p) if (*p == ';' || *p == '\n' || *p == '\r') *p = ' ';

    char line[FTX_MAX_MESSAGE_LENGTH + 112];
    const int length = snprintf(line, sizeof(line), "%lld;%llu;%.1f;%.1f;%s\n",
      static_cast<long long>(message.slotUtc),
      static_cast<unsigned long long>(message.slotId),
      message.snrDb, message.audioFrequencyHz, safeText);
    if (length > 0 && static_cast<size_t>(length) < sizeof(line) &&
        file.write(reinterpret_cast<const uint8_t*>(line), static_cast<size_t>(length)) ==
          static_cast<size_t>(length)) {
      remember(hash);
    }
  }
  file.flush();
  file.close();
}

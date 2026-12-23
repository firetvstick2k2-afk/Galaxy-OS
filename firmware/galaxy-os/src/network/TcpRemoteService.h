#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "RemoteCommandLine.h"
#include "../radio/RadioCore.h"
#include "../radio/MemoryService.h"
#include "../display/DisplayDriver.h"
#include "../settings/SettingsStore.h"
#include "../input/EncoderInput.h"

class BleAdhocService;

// ATS-Mini-Dev compatible TCP control endpoint (port 60000).
// The listener is opt-in and is only serviced while a WLAN interface is up.
class TcpRemoteService {
public:
  void begin(RadioCore* radio, MemoryService* memories, DisplayDriver* display,
             SettingsStore* settings, EncoderInput* encoder);
  void update(bool networkAvailable, bool enabled);
  void stop();
  void updateUsb(bool enabled, bool receiverBusy);
  void updateBle(BleAdhocService& ble, bool receiverBusy);
  void servicePersistence(bool receiverBusy);
  void setReceiverBusy(bool busy);
  // Local RF sweep temporarily owns radio tuning; never persist its samples.
  void setLocalSweepActive(bool active);

private:
  static constexpr uint16_t PORT = 60000;
  static constexpr size_t LINE_CAPACITY = RemoteCommandLine::Capacity;
  struct Session {
    RemoteCommandLine parser;
    bool logOn = false;
    uint8_t sequence = 0;
    uint32_t lastStatusMs = 0;
    uint8_t memoryNext = 0;
    bool listing = false;
  };
  // Small, fixed response staging area; no per-command allocation or blocking output.
  class UsbOutput : public Print {
  public:
    size_t write(uint8_t c) override { return write(&c, 1); }
    size_t write(const uint8_t* bytes, size_t count) override;
    void drain();
    void drainBle(BleAdhocService& ble);
    void clear() { used_ = 0; }
    bool empty() const { return used_ == 0; }
  private:
    uint8_t data_[384] = {};
    size_t used_ = 0;
  };
  Session tcpSession_{}, usbSession_{}, bleSession_{};
  Session* session_ = &tcpSession_;
  Print* output_ = nullptr;
  UsbOutput usbOutput_, bleOutput_;
  uint32_t bleEpoch_=0,bleOutputSince_=0;
  bool bleReady_=false;
  bool usbEnabled_ = false, usbClean_ = false, usbBusy_ = false;
  bool processByte(char value, bool blocked);

  WiFiServer server_{PORT, 1};
  WiFiClient client_;
  RadioCore* radio_ = nullptr;
  MemoryService* memories_ = nullptr;
  DisplayDriver* display_ = nullptr;
  SettingsStore* settings_ = nullptr;
  EncoderInput* encoder_ = nullptr;
  bool serverStarted_ = false;
  uint32_t lastListenAttemptMs_ = 0;
  uint32_t persistDueMs_ = 0;
  bool persistPending_ = false;
  bool localSweepActive_ = false;
  bool receiverBusy_ = false;

  void processCommand(char command);
  void processLineCommand(char command, char* line);
  void printStatus();
  void printMemories();
  void printMemory(uint8_t slot);
  void sendError(const char* message);
  bool setFrequency(const char* value);
  bool setMemory(char* value);
  bool cycleModulation(int8_t direction);
  void persistRadioState();
  static const char* modeName(RadioModulation mode);
};

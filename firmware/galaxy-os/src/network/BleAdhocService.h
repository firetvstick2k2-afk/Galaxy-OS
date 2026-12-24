#pragma once
#include <Arduino.h>
#include <atomic>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEService.h>
#include <BLECharacteristic.h>
#include <BLESecurity.h>
#include <freertos/task.h>
#include <host/ble_gap.h>
#include <host/ble_hs.h>

// Galaxy OS: only the explicitly selected, authenticated Nordic UART service.
// Callbacks do not touch RadioCore, settings, display or the encoder.
class BleAdhocService final : private BLEServerCallbacks, private BLECharacteristicCallbacks {
public:
  static constexpr uint8_t kStatusPage=77;
  enum class State : uint8_t { Off, Waiting, Starting, Advertising, Pairing, Connected, LowMemory, Failed, Unpaired, Timeout };
  struct View { State state=State::Off; uint32_t pin=0; bool unpairConfirm=false; bool confirmSelected=false; bool hidMode=false; bool hidConfirm=false; uint8_t hidState=0,hidModel=0; char hidAddress[18]={}; };
  void request(bool on);
  void requestUnpair();
  void requestFramework();
  bool frameworkReady() const { return initialised_&&!task_; }
  bool frameworkFailed() const { return failed_||timedOut_||state_==State::LowMemory; }
  bool peripheralIdle();
  void tick(bool canStart,bool receiverBusy);
  bool waitingForInitialisation() const { return (wanted_||unpair_||frameworkRequested_)&&!initialised_&&!failed_&&!timedOut_; }
  bool initialising() const { return task_!=nullptr&&!timedOut_; }
  bool allowsNetworkWorkers() const;
  bool ready();
  uint32_t epoch();
  int available();
  int read();
  void discardRx();
  void disconnectPeer();
  size_t send(const uint8_t* bytes,size_t length);
  View view() const { return {state_,pin_,false}; }
private:
  static constexpr uint16_t kNoPeer=BLE_HS_CONN_HANDLE_NONE;
  static constexpr size_t kRxCapacity=256;
  // Only allocate the callback mailbox while explicitly enabled; release after
  // atomically disengaging it. Framework GATT objects stay owned by NimBLE.
  struct Mailbox { uint8_t bytes[kRxCapacity]; uint16_t head=0,count=0; };
  portMUX_TYPE mux_=portMUX_INITIALIZER_UNLOCKED;
  Mailbox* rx_=nullptr;
  uint16_t peer_=kNoPeer;
  uint32_t epoch_=0;
  bool accepting_=false,subscribed_=false,overflow_=false;
  bool wanted_=false,unpair_=false,frameworkRequested_=false,initialised_=false,failed_=false,timedOut_=false;
  bool advertising_=false,started_=false,busy_=false,retiringPeer_=false;
  uint32_t pin_=0,startedAt_=0,lastAdvertiseMs_=0,lastSendMs_=0,lastHeapCheckMs_=0;
  State state_=State::Off;
  TaskHandle_t task_=nullptr;
  std::atomic<bool> complete_{false};
  bool initSucceeded_=false;  // published before complete_, read after suspension
  BLEServer* server_=nullptr;
  BLECharacteristic* tx_=nullptr;
  BLECharacteristic* rxChar_=nullptr;

  static void initEntry(void* arg);
  void initWorker();
  void stopRadio();
  bool allocateMailbox();
  void releaseMailbox();
  void onConnect(BLEServer* server,ble_gap_conn_desc* desc) override;
  void onDisconnect(BLEServer* server,ble_gap_conn_desc* desc) override;
  void onWrite(BLECharacteristic* characteristic,ble_gap_conn_desc* desc) override;
  void onSubscribe(BLECharacteristic* characteristic,ble_gap_conn_desc* desc,uint16_t value) override;
};

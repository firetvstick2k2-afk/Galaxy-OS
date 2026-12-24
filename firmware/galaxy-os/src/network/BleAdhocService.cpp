#include "BleAdhocService.h"
#include "../system/MemoryManager.h"
#include "../system/BootDiagnostics.h"
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <host/ble_store.h>
#include <new>
#include <string.h>

namespace {
constexpr char kName[]="Galaxy OS";
constexpr char kUart[]="6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr char kRx[]="6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr char kTx[]="6E400003-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr uint32_t kInitTimeoutMs=15000;
constexpr uint32_t kCaps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
bool heapAllowsInit() {
  // Conservative runtime admission, not a measured ESP32 minimum.
  return heap_caps_get_free_size(kCaps)>=70U*1024U &&
         heap_caps_get_largest_free_block(kCaps)>=24U*1024U;
}
bool peerAuthenticated(uint16_t conn) {
  ble_gap_conn_desc desc{};
  return conn!=BLE_HS_CONN_HANDLE_NONE&&ble_gap_conn_find(conn,&desc)==0&&
         desc.sec_state.encrypted&&desc.sec_state.authenticated;
}
}

void BleAdhocService::request(bool on) {
  if(!on) {
    wanted_=false;unpair_=false;frameworkRequested_=false;
    stopRadio();
    if(!task_)state_=State::Off;
    return;
  }
  if(wanted_)return;
  wanted_=true;unpair_=false;frameworkRequested_=false;
  // Do not repeatedly initialize framework state after a failed/timeout init.
  if(failed_||timedOut_){state_=timedOut_?State::Timeout:State::Failed;return;}
  pin_=100000U+(esp_random()%900000U);
  if(pin_==123456U)++pin_;
  state_=State::Waiting;
}

void BleAdhocService::requestFramework() {
  if(!initialised_&&!failed_&&!timedOut_){frameworkRequested_=true;state_=State::Waiting;}
}
bool BleAdhocService::peripheralIdle(){
  portENTER_CRITICAL(&mux_);const bool noPeer=peer_==kNoPeer;portEXIT_CRITICAL(&mux_);
  return !started_&&!unpair_&&noPeer&&(!initialised_||!BLEDevice::getAdvertising()->isAdvertising());
}
void BleAdhocService::requestUnpair() {
  wanted_=false;frameworkRequested_=false;
  stopRadio();
  if(failed_||timedOut_){state_=timedOut_?State::Timeout:State::Failed;return;}
  unpair_=true;startedAt_=millis();state_=State::Waiting;
}

bool BleAdhocService::allocateMailbox() {
  if(rx_)return true;
  auto* raw=MemoryManager::allocate(sizeof(Mailbox),kCaps,"BleAdhoc");
  if(!raw)return false;
  auto* mailbox=new(raw)Mailbox{};
  portENTER_CRITICAL(&mux_);
  rx_=mailbox;
  portEXIT_CRITICAL(&mux_);
  return true;
}

void BleAdhocService::releaseMailbox() {
  portENTER_CRITICAL(&mux_);
  Mailbox* old=rx_;rx_=nullptr;accepting_=false;subscribed_=false;
  ++epoch_;
  portEXIT_CRITICAL(&mux_);
  if(old){old->~Mailbox();MemoryManager::deallocate(old);}
}

void BleAdhocService::stopRadio() {
  portENTER_CRITICAL(&mux_);
  accepting_=false;subscribed_=false;overflow_=false;
  const uint16_t conn=peer_;
  if(rx_){rx_->head=0;rx_->count=0;}
  ++epoch_;
  portEXIT_CRITICAL(&mux_);
  if(started_&&initialised_) {
    BLEDevice::getAdvertising()->stop();
    advertising_=false;
    if(conn!=kNoPeer)ble_gap_terminate(conn,BLE_ERR_REM_USER_CONN_TERM);
  }
  started_=false;retiringPeer_=conn!=kNoPeer;
  releaseMailbox();
}

void BleAdhocService::initEntry(void* arg) {
  static_cast<BleAdhocService*>(arg)->initWorker();
}
void BleAdhocService::initWorker() {
  // Arduino 3.3.12 BLEDevice::init() can wait for NimBLE sync; never run it
  // from the radio loop. On timeout retain the worker until it really exits.
  bool ok=BLEDevice::init(kName);
  if(ok) {
    BLEDevice::setMTU(64);
    BLESecurity::setCapability(ESP_IO_CAP_OUT);
    BLESecurity::setAuthenticationMode(true,true,true);
    BLESecurity::setForceAuthentication(true);
    server_=BLEDevice::createServer();
    if(server_) {
      server_->setCallbacks(this);
      server_->advertiseOnDisconnect(false);
      BLEService* service=server_->createService(kUart);
      if(service){
        tx_=service->createCharacteristic(kTx,BLECharacteristic::PROPERTY_NOTIFY);
        rxChar_=service->createCharacteristic(kRx,BLECharacteristic::PROPERTY_WRITE |
          BLECharacteristic::PROPERTY_WRITE_NR | BLECharacteristic::PROPERTY_WRITE_ENC |
          BLECharacteristic::PROPERTY_WRITE_AUTHEN);
        if(tx_&&rxChar_){
          tx_->setCallbacks(this);rxChar_->setCallbacks(this);
          service->start();
          BLEDevice::getAdvertising()->addServiceUUID(kUart);
        }
      }
    }
    ok=server_&&tx_&&rxChar_;
  }
  initSucceeded_=ok;
  BootDiagnostics::printf("[BLE] init=%d heap=%u block=%u hwm=%u",ok,
     static_cast<unsigned>(heap_caps_get_free_size(kCaps)),
     static_cast<unsigned>(heap_caps_get_largest_free_block(kCaps)),
     static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  complete_.store(true);
  vTaskSuspend(nullptr);
}

bool BleAdhocService::allowsNetworkWorkers() const {
  return !waitingForInitialisation()&&!initialising()&&
         (!initialised_||(heap_caps_get_free_size(kCaps)>=40U*1024U&&
                          heap_caps_get_largest_free_block(kCaps)>=12U*1024U));
}
void BleAdhocService::tick(bool canStart,bool receiverBusy) {
  if(task_) {
    if(complete_.load()&&eTaskGetState(task_)==eSuspended){
      vTaskDelete(task_);task_=nullptr;
      initialised_=initSucceeded_;
      failed_=!initialised_;
      if(!initialised_){wanted_=false;unpair_=false;frameworkRequested_=false;state_=State::Failed;return;}
      if(timedOut_){wanted_=false;unpair_=false;frameworkRequested_=false;state_=State::Timeout;return;}
    }else{
      if(millis()-startedAt_>=kInitTimeoutMs){
        timedOut_=true;wanted_=false;unpair_=false;frameworkRequested_=false;state_=State::Timeout;
      }
      return;
    }
  }
  if(!wanted_&&!unpair_&&!frameworkRequested_){
    // Wrapper retries advertising after a failed connection; ensure Off stays Off.
    if(initialised_&&millis()-lastAdvertiseMs_>=1000){
      lastAdvertiseMs_=millis();
      if(BLEDevice::getAdvertising()->isAdvertising())BLEDevice::getAdvertising()->stop();
      portENTER_CRITICAL(&mux_);const auto conn=peer_;portEXIT_CRITICAL(&mux_);
      if(conn!=kNoPeer){ble_gap_terminate(conn,BLE_ERR_REM_USER_CONN_TERM);}
    }
    return;
  }
  if(!initialised_){
    if(failed_||timedOut_)return;
    if(!canStart)return;
    if(!heapAllowsInit()){
      wanted_=false;unpair_=false;frameworkRequested_=false;state_=State::LowMemory;return;
    }
    complete_.store(false);startedAt_=millis();
    if(xTaskCreatePinnedToCore(initEntry,"BleInitWorker",8192,this,1,&task_,0)!=pdPASS){
      task_=nullptr;wanted_=false;unpair_=false;frameworkRequested_=false;state_=State::LowMemory;return;
    }
    state_=State::Starting;
    return;
  }
  if(frameworkRequested_){frameworkRequested_=false;state_=State::Off;return;}
  if(unpair_) {
    // No pairing table changes while a remote connection is still retiring.
    portENTER_CRITICAL(&mux_);const bool disconnected=peer_==kNoPeer;portEXIT_CRITICAL(&mux_);
    if(!disconnected){if(millis()-startedAt_>=5000){unpair_=false;state_=State::Failed;}return;}
    const int rc=ble_store_clear();
    unpair_=false;state_=rc==0?State::Unpaired:State::Failed;
    return;
  }
  if(!started_){
    if(!canStart)return;
    portENTER_CRITICAL(&mux_);const bool previousPeer=peer_!=kNoPeer;portEXIT_CRITICAL(&mux_);
    if(previousPeer)return;
    retiringPeer_=false;
    if(heap_caps_get_free_size(kCaps)<24U*1024U||!allocateMailbox()){
      wanted_=false;state_=State::LowMemory;return;
    }
    BLESecurity::setCapability(ESP_IO_CAP_OUT);
    BLESecurity::setAuthenticationMode(true,true,true);
    BLESecurity::setForceAuthentication(true);
    BLESecurity::setPassKey(true,pin_);
    portENTER_CRITICAL(&mux_);accepting_=!receiverBusy;portEXIT_CRITICAL(&mux_);
    started_=true;lastAdvertiseMs_=millis()-1000;
  }
  if(millis()-lastHeapCheckMs_>=1000){
    lastHeapCheckMs_=millis();
    if(heap_caps_get_free_size(kCaps)<12U*1024U){
      wanted_=false;stopRadio();state_=State::LowMemory;return;
    }
  }
  if(receiverBusy!=busy_){
    portENTER_CRITICAL(&mux_);
    busy_=receiverBusy;
    if(busy_&&peer_!=kNoPeer)retiringPeer_=true;
    accepting_=!busy_&&!retiringPeer_;
    if(rx_){rx_->head=0;rx_->count=0;}
    ++epoch_;
    portEXIT_CRITICAL(&mux_);
  }
  portENTER_CRITICAL(&mux_);
  const auto conn=peer_;const bool overflow=overflow_;
  const bool subscribed=subscribed_;
  portEXIT_CRITICAL(&mux_);
  if(retiringPeer_&&conn==kNoPeer){
    retiringPeer_=false;
    portENTER_CRITICAL(&mux_);accepting_=!busy_;portEXIT_CRITICAL(&mux_);
  }
  if(busy_||retiringPeer_){
    if(millis()-lastAdvertiseMs_>=250){
      lastAdvertiseMs_=millis();
      if(BLEDevice::getAdvertising()->isAdvertising())BLEDevice::getAdvertising()->stop();
      if(conn!=kNoPeer)ble_gap_terminate(conn,BLE_ERR_REM_USER_CONN_TERM);
    }
    advertising_=false;
    state_=State::Waiting;
    return;
  }
  if(conn!=kNoPeer){
    advertising_=false;
    if(overflow){disconnectPeer();return;}
    state_=subscribed&&peerAuthenticated(conn)?State::Connected:State::Pairing;
    return;
  }
  if(millis()-lastAdvertiseMs_>=1000){
    advertising_=BLEDevice::getAdvertising()->isAdvertising();
    if(advertising_){lastAdvertiseMs_=millis();state_=State::Advertising;return;}
    lastAdvertiseMs_=millis();
    advertising_=BLEDevice::getAdvertising()->start();
    if(!advertising_){state_=State::Waiting;return;}
  }
  if(advertising_)state_=State::Advertising;
}

void BleAdhocService::onConnect(BLEServer*,ble_gap_conn_desc* desc) {
  if(!desc)return;
  portENTER_CRITICAL(&mux_);
  const bool reject=!rx_||!accepting_||peer_!=kNoPeer;
  if(!reject){
    peer_=desc->conn_handle;subscribed_=false;overflow_=false;
    rx_->head=0;rx_->count=0;++epoch_;
  }
  portEXIT_CRITICAL(&mux_);
  if(reject)ble_gap_terminate(desc->conn_handle,BLE_ERR_REM_USER_CONN_TERM);
}
void BleAdhocService::onDisconnect(BLEServer*,ble_gap_conn_desc* desc) {
  if(!desc)return;
  portENTER_CRITICAL(&mux_);
  if(peer_==desc->conn_handle){
    peer_=kNoPeer;subscribed_=false;overflow_=false;
    if(rx_){rx_->head=0;rx_->count=0;}
    ++epoch_;
  }
  portEXIT_CRITICAL(&mux_);
}
void BleAdhocService::onSubscribe(BLECharacteristic* c,ble_gap_conn_desc* desc,uint16_t value) {
  if(c!=tx_||!desc)return;
  portENTER_CRITICAL(&mux_);
  if(peer_==desc->conn_handle){
    subscribed_=(value&1)!=0;
    if(!subscribed_&&rx_){rx_->head=0;rx_->count=0;}
    ++epoch_;
  }
  portEXIT_CRITICAL(&mux_);
}
void BleAdhocService::onWrite(BLECharacteristic* c,ble_gap_conn_desc* desc) {
  if(c!=rxChar_||!desc||!desc->sec_state.encrypted||!desc->sec_state.authenticated)return;
  const uint8_t* data=c->getData();const size_t length=c->getLength();
  if(!data||!length)return;
  portENTER_CRITICAL(&mux_);
  if(rx_&&accepting_&&subscribed_&&peer_==desc->conn_handle&&!overflow_){
    if(length>kRxCapacity-rx_->count) {
      // Never execute a partial overflowing command stream.
      overflow_=true;rx_->head=0;rx_->count=0;++epoch_;
    }else{
      for(size_t n=0;n<length;++n)rx_->bytes[(rx_->head+rx_->count+n)%kRxCapacity]=data[n];
      rx_->count+=length;
    }
  }
  portEXIT_CRITICAL(&mux_);
}

uint32_t BleAdhocService::epoch(){
  portENTER_CRITICAL(&mux_);const auto value=epoch_;portEXIT_CRITICAL(&mux_);return value;
}
bool BleAdhocService::ready(){
  portENTER_CRITICAL(&mux_);
  const uint16_t conn=peer_;const bool can=accepting_&&subscribed_&&!overflow_&&rx_;
  portEXIT_CRITICAL(&mux_);
  return started_&&can&&conn!=kNoPeer&&state_==State::Connected;
}
int BleAdhocService::available(){
  portENTER_CRITICAL(&mux_);const int n=rx_&&accepting_&&!overflow_?rx_->count:0;portEXIT_CRITICAL(&mux_);return n;
}
int BleAdhocService::read(){
  int value=-1;
  portENTER_CRITICAL(&mux_);
  if(rx_&&accepting_&&!overflow_&&rx_->count){
    value=rx_->bytes[rx_->head];rx_->head=(rx_->head+1)%kRxCapacity;--rx_->count;
  }
  portEXIT_CRITICAL(&mux_);
  return value;
}
void BleAdhocService::discardRx(){
  portENTER_CRITICAL(&mux_);if(rx_){rx_->head=0;rx_->count=0;}portEXIT_CRITICAL(&mux_);
}
void BleAdhocService::disconnectPeer() {
  portENTER_CRITICAL(&mux_);
  const auto conn=peer_;accepting_=false;retiringPeer_=conn!=kNoPeer;
  if(rx_){rx_->head=0;rx_->count=0;}
  ++epoch_;
  portEXIT_CRITICAL(&mux_);
  if(conn!=kNoPeer)ble_gap_terminate(conn,BLE_ERR_REM_USER_CONN_TERM);
}
size_t BleAdhocService::send(const uint8_t* bytes,size_t length){
  if(!bytes||!length||!tx_||!started_||millis()-lastSendMs_<30)return 0;
  portENTER_CRITICAL(&mux_);
  const uint16_t conn=peer_;const bool can=accepting_&&subscribed_&&!overflow_&&rx_;
  portEXIT_CRITICAL(&mux_);
  if(!can||!peerAuthenticated(conn))return 0;
  lastSendMs_=millis();
  // Default ATT MTU supports 20 payload bytes. Target the one authenticated
  // peer; ble_gatts_notify_custom consumes the mbuf even on an error.
  if(length>20)length=20;
  os_mbuf* packet=ble_hs_mbuf_from_flat(bytes,length);
  if(!packet)return 0;
  const int rc=ble_gatts_notify_custom(conn,tx_->getHandle(),packet);
  return rc==0?length:0;
}

#pragma once
#include <Arduino.h>
#include <host/ble_hs.h>
#include <host/ble_gap.h>
#include <host/ble_gatt.h>
#include "BleHidInput.h"
#include "../input/EncoderInput.h"

// Native asynchronous NimBLE Central: no BLEClient blocking connect/discovery,
// no private descriptor-map hack, no application task and no radio operations
// in callbacks. Shared framework initialization is owned by BLE Ad hoc.
class BleHidService {
public:
  enum class State:uint8_t { Off,Waiting,Scanning,Connecting,Securing,Discovering,Confirm,Ready,Stopping,StopTimeout,Error };
  struct View { State state=State::Off; BleHidInput::Model model=BleHidInput::Model::None; char address[18]={}; };
  void request(bool enabled);
  bool retired();
  bool wantsBudget() const { return wanted_&&state_!=State::Ready&&state_!=State::Confirm&&state_!=State::Error&&!stopTimedOut_; }
  void tick(bool frameworkReady,bool frameworkFailed,bool canStart,bool busy,EncoderInput& encoder);
  void confirm();
  void cancelCandidate();
  View view() const;
private:
  static constexpr uint16_t kNone=BLE_HS_CONN_HANDLE_NONE;
  enum class Proc:uint8_t { None,InfoSvc,PnpChr,PnpRead,HidSvc,HidChars,Desc,Subscribe };
  struct Result { bool done=false; int status=0; uint16_t start=0,end=0,value=0,nextDef=0; uint8_t pnp[7]={}; size_t pnpLength=0; };
  struct Report { uint16_t raw; uint8_t length; uint32_t time; };
  portMUX_TYPE mux_=portMUX_INITIALIZER_UNLOCKED;
  State state_=State::Off;
  bool wanted_=false,failAfterStop_=false,approved_=false,nativeUsed_=false;
  uint8_t attempts_=0,ownAddrType_=0;
  uint32_t phaseAt_=0,quietSince_=0,cancelAt_=0,stopStartedAt_=0;
  bool stopTimedOut_=false;
  ble_addr_t candidate_{},lastFailed_{};
  bool candidateFound_=false,haveFailedAddress_=false,acceptReports_=false,acceptScan_=false;
  ble_addr_t seen_[6]{};uint8_t seenCount_=0,seenNext_=0;
  uint16_t conn_=kNone,report_=0;
  int connectionStatus_=-1,encryptionStatus_=-1;
  bool connectionDone_=false,scanDone_=false,encDone_=false,overflow_=false;
  Proc proc_=Proc::None;
  Result result_{};
  uint16_t serviceStart_=0,serviceEnd_=0,cccd_=0;
  BleHidInput::Model model_=BleHidInput::Model::None;
  Report reports_[12]{};
  uint8_t readAt_=0,reportCount_=0;
  BleHidInput::Mapper mapper_;

  void startScan();
  void startConnect();
  void startProc(Proc p);
  void advanceProc();
  void stop(bool failed);
  void failCandidate();
  void clearReports();
  void collectInput(EncoderInput& encoder);
  static int gapCallback(ble_gap_event* event,void* arg);
  static int svcCallback(uint16_t conn,const ble_gatt_error* error,const ble_gatt_svc* svc,void* arg);
  static int chrCallback(uint16_t conn,const ble_gatt_error* error,const ble_gatt_chr* chr,void* arg);
  static int attrCallback(uint16_t conn,const ble_gatt_error* error,ble_gatt_attr* attr,void* arg);
  static int dscCallback(uint16_t conn,const ble_gatt_error* error,uint16_t chr,const ble_gatt_dsc* dsc,void* arg);
};

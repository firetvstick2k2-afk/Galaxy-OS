#include "BleHidService.h"
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <host/ble_hs.h>
#include <host/ble_hs_adv.h>
#include <host/ble_hs_id.h>
#include <os/os_mbuf.h>
#include <esp_heap_caps.h>
#include <string.h>

namespace {
const ble_uuid16_t infoUuid=BLE_UUID16_INIT(0x180a);
const ble_uuid16_t pnpUuid=BLE_UUID16_INIT(0x2a50);
const ble_uuid16_t hidUuid=BLE_UUID16_INIT(0x1812);
constexpr uint32_t kHeapCaps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
bool sameAddress(const ble_addr_t& a,const ble_addr_t& b){
  return a.type==b.type&&memcmp(a.val,b.val,6)==0;
}
bool heapAllowsConnection(){
  return heap_caps_get_free_size(kHeapCaps)>=32U*1024U&&
         heap_caps_get_largest_free_block(kHeapCaps)>=12U*1024U;
}
bool isEncrypted(uint16_t conn){
  ble_gap_conn_desc desc{};
  return conn!=BLE_HS_CONN_HANDLE_NONE&&ble_gap_conn_find(conn,&desc)==0&&desc.sec_state.encrypted;
}
}

void BleHidService::request(bool enabled){
  if(!enabled){
    wanted_=false;
    if(state_!=State::Off&&state_!=State::Stopping)stop(false);
    return;
  }
  if(wanted_&&state_!=State::Error)return;
  wanted_=true;attempts_=0;haveFailedAddress_=false;approved_=false;
  if(state_!=State::Stopping)state_=State::Waiting;
}

bool BleHidService::retired(){
  portENTER_CRITICAL(&mux_);const bool noPeer=conn_==kNone;portEXIT_CRITICAL(&mux_);
  return noPeer&&(!nativeUsed_||(!ble_gap_conn_active()&&!ble_gap_disc_active()))&&state_!=State::Stopping;
}

BleHidService::View BleHidService::view() const{
  View v;v.state=stopTimedOut_&&state_==State::Stopping?State::StopTimeout:state_;v.model=model_;
  if(model_!=BleHidInput::Model::None)
    snprintf(v.address,sizeof(v.address),"%02X:%02X:%02X:%02X:%02X:%02X",
      candidate_.val[5],candidate_.val[4],candidate_.val[3],candidate_.val[2],candidate_.val[1],candidate_.val[0]);
  return v;
}

void BleHidService::clearReports(){
  portENTER_CRITICAL(&mux_);acceptReports_=false;reportCount_=0;readAt_=0;overflow_=false;portEXIT_CRITICAL(&mux_);
  mapper_.reset();approved_=false;
}

void BleHidService::stop(bool failed){
  clearReports();
  portENTER_CRITICAL(&mux_);acceptScan_=false;proc_=Proc::None;result_={};portEXIT_CRITICAL(&mux_);
  failAfterStop_=failed;state_=State::Stopping;phaseAt_=millis()-500;quietSince_=0;stopStartedAt_=millis();stopTimedOut_=false;
}

void BleHidService::failCandidate(){
  portENTER_CRITICAL(&mux_);
  if(candidateFound_){lastFailed_=candidate_;haveFailedAddress_=true;}
  portEXIT_CRITICAL(&mux_);
  stop(attempts_>=3);
}

void BleHidService::startScan(){
  if(!heapAllowsConnection()){stop(true);return;}
  if(ble_hs_id_infer_auto(0,&ownAddrType_)!=0){stop(true);return;}
  // Consumer HID devices use displayless Just Works encrypted bonding, as in ATS.
  // Never authorize reports until the known model and connection are confirmed
  // on the radio's own Bluetooth status page.
  BLESecurity::setCapability(ESP_IO_CAP_NONE);
  BLESecurity::setAuthenticationMode(true,false,true);
  BLESecurity::setForceAuthentication(false);
  clearReports();model_=BleHidInput::Model::None;
  portENTER_CRITICAL(&mux_);
  candidateFound_=false;scanDone_=false;seenCount_=0;seenNext_=0;acceptScan_=true;
  portEXIT_CRITICAL(&mux_);
  ble_gap_disc_params params{};
  params.itvl=640;params.window=160;params.filter_duplicates=1;params.passive=0;
  nativeUsed_=true;state_=State::Scanning;phaseAt_=millis();cancelAt_=phaseAt_-250;++attempts_;
  const int rc=ble_gap_disc(ownAddrType_,5000,&params,gapCallback,this);
  if(rc!=0)failCandidate();
}

void BleHidService::startConnect(){
  if(!heapAllowsConnection()){stop(true);return;}
  portENTER_CRITICAL(&mux_);
  acceptScan_=false;connectionDone_=false;connectionStatus_=-1;encDone_=false;
  const auto addr=candidate_;
  portEXIT_CRITICAL(&mux_);
  state_=State::Connecting;phaseAt_=millis();
  const int rc=ble_gap_connect(ownAddrType_,&addr,7000,nullptr,gapCallback,this);
  if(rc!=0)failCandidate();
}

void BleHidService::startProc(Proc p){
  portENTER_CRITICAL(&mux_);
  proc_=p;result_={};const uint16_t conn=conn_;
  portEXIT_CRITICAL(&mux_);
  state_=State::Discovering;phaseAt_=millis();
  int rc=BLE_HS_EINVAL;
  switch(p){
    case Proc::InfoSvc:rc=ble_gattc_disc_svc_by_uuid(conn,&infoUuid.u,svcCallback,this);break;
    case Proc::PnpChr:rc=ble_gattc_disc_chrs_by_uuid(conn,serviceStart_,serviceEnd_,&pnpUuid.u,chrCallback,this);break;
    case Proc::PnpRead:rc=ble_gattc_read(conn,cccd_,attrCallback,this);break;
    case Proc::HidSvc:rc=ble_gattc_disc_svc_by_uuid(conn,&hidUuid.u,svcCallback,this);break;
    case Proc::HidChars:rc=ble_gattc_disc_all_chrs(conn,serviceStart_,serviceEnd_,chrCallback,this);break;
    case Proc::Desc:rc=ble_gattc_disc_all_dscs(conn,report_,serviceEnd_,dscCallback,this);break;
    case Proc::Subscribe:{
      const uint8_t on[]={1,0};
      rc=ble_gattc_write_flat(conn,cccd_,on,sizeof(on),attrCallback,this);break;
    }
    default:break;
  }
  if(rc!=0)failCandidate();
}

void BleHidService::advanceProc(){
  portENTER_CRITICAL(&mux_);const Result result=result_;const Proc proc=proc_;portEXIT_CRITICAL(&mux_);
  if(!result.done)return;
  if(result.status!=0){failCandidate();return;}
  switch(proc){
    case Proc::InfoSvc:
      if(!result.start||result.end<result.start){failCandidate();return;}
      serviceStart_=result.start;serviceEnd_=result.end;startProc(Proc::PnpChr);return;
    case Proc::PnpChr:
      if(!result.value){failCandidate();return;}
      cccd_=result.value;startProc(Proc::PnpRead);return;
    case Proc::PnpRead:
      model_=BleHidInput::identify(result.pnp,result.pnpLength);
      if(model_==BleHidInput::Model::None){failCandidate();return;}
      portENTER_CRITICAL(&mux_);report_=BleHidInput::reportHandle(model_);portEXIT_CRITICAL(&mux_);
      startProc(Proc::HidSvc);return;
    case Proc::HidSvc:
      if(!result.start||report_<result.start||report_>result.end){failCandidate();return;}
      serviceStart_=result.start;serviceEnd_=result.end;startProc(Proc::HidChars);return;
    case Proc::HidChars:
      if(result.value!=report_){failCandidate();return;}
      if(result.nextDef&&result.nextDef<=serviceEnd_)serviceEnd_=result.nextDef-1;
      if(serviceEnd_<=report_){failCandidate();return;}
      startProc(Proc::Desc);return;
    case Proc::Desc:
      if(!result.value||result.value<=report_||result.value>serviceEnd_){failCandidate();return;}
      cccd_=result.value;startProc(Proc::Subscribe);return;
    case Proc::Subscribe:
      portENTER_CRITICAL(&mux_);proc_=Proc::None;portEXIT_CRITICAL(&mux_);
      state_=State::Confirm;phaseAt_=millis();return;
    default:failCandidate();return;
  }
}

void BleHidService::confirm(){
  if(state_!=State::Confirm||!wanted_)return;
  portENTER_CRITICAL(&mux_);const auto conn=conn_;portEXIT_CRITICAL(&mux_);
  if(!isEncrypted(conn)){failCandidate();return;}
  clearReports();
  portENTER_CRITICAL(&mux_);
  if(conn_==conn){acceptReports_=true;approved_=true;}
  portEXIT_CRITICAL(&mux_);
  if(approved_){state_=State::Ready;attempts_=0;}
}

void BleHidService::cancelCandidate(){
  if(state_==State::Confirm){wanted_=false;stop(false);}
}

void BleHidService::collectInput(EncoderInput& encoder){
  Report report{};bool available=false,overflow=false;
  portENTER_CRITICAL(&mux_);
  overflow=overflow_;
  if(reportCount_){
    report=reports_[readAt_];readAt_=(readAt_+1)%12;--reportCount_;available=true;
  }
  portEXIT_CRITICAL(&mux_);
  if(overflow){stop(true);return;}
  BleHidInput::Event event;
  if(available){uint8_t mask=0;if(!BleHidInput::decode(model_,report.raw,report.length,mask))return;event=mapper_.feed(model_,mask,report.time);}
  else event=mapper_.tick(millis());
  if(event.delta)encoder.injectHid(event.delta>0?EncoderEventType::RotateClockwise:
                                   EncoderEventType::RotateCounterClockwise,event.delta,event.held);
  if(event.click)encoder.injectHid(EncoderEventType::ShortPress,0,false);
  if(event.longPress)encoder.injectHid(EncoderEventType::LongPress,0,false);
}

void BleHidService::tick(bool frameworkReady,bool frameworkFailed,bool canStart,bool busy,EncoderInput& encoder){
  const uint32_t now=millis();
  if(state_==State::Stopping){
    portENTER_CRITICAL(&mux_);const auto conn=conn_;portEXIT_CRITICAL(&mux_);
    if(now-stopStartedAt_>=5000)stopTimedOut_=true;
    if(nativeUsed_&&!stopTimedOut_&&now-phaseAt_>=500){
      phaseAt_=now;
      if(ble_gap_disc_active())ble_gap_disc_cancel();
      if(ble_gap_conn_active())ble_gap_conn_cancel();
      if(conn!=kNone)ble_gap_terminate(conn,BLE_ERR_REM_USER_CONN_TERM);
    }
    // Retire only once native procedures and the connection really ended.
    if(conn!=kNone||(nativeUsed_&&(ble_gap_conn_active()||ble_gap_disc_active()))){quietSince_=0;return;}
    if(!quietSince_){quietSince_=now?now:1;return;}
    if(now-quietSince_<250)return;
    model_=BleHidInput::Model::None;
    stopTimedOut_=false;
    state_=failAfterStop_&&wanted_?State::Error:wanted_?State::Waiting:State::Off;
    return;
  }
  if(!wanted_)return;
  if(frameworkFailed){state_=State::Error;return;}
  if(!frameworkReady)return;
  if(busy){
    if(state_!=State::Waiting&&state_!=State::Off&&state_!=State::Error){
      attempts_=0;stop(false);
    }
    return;
  }
  if(state_==State::Error)return;
  if(state_==State::Waiting){if(canStart)startScan();return;}
  portENTER_CRITICAL(&mux_);
  const auto conn=conn_;const bool found=candidateFound_,scanDone=scanDone_,connectionDone=connectionDone_,encDone=encDone_;
  const int connStatus=connectionStatus_,encStatus=encryptionStatus_;
  portEXIT_CRITICAL(&mux_);
  if(state_==State::Scanning){
    if(found){
      if(ble_gap_disc_active()){
        if(now-phaseAt_>6500){failCandidate();return;}
        if(now-cancelAt_>=250){cancelAt_=now;ble_gap_disc_cancel();}
        return;
      }
      startConnect();
    }else if(scanDone||now-phaseAt_>6000)failCandidate();
    return;
  }
  if(state_==State::Connecting){
    if(connectionDone){
      if(connStatus!=0||conn==kNone){failCandidate();return;}
      if(isEncrypted(conn)){startProc(Proc::InfoSvc);return;}
      portENTER_CRITICAL(&mux_);encDone_=false;portEXIT_CRITICAL(&mux_);
      state_=State::Securing;phaseAt_=now;
      const int rc=ble_gap_security_initiate(conn);
      if(rc!=0&&rc!=BLE_HS_EALREADY)failCandidate();
    }else if(now-phaseAt_>8000)failCandidate();
    return;
  }
  if(conn==kNone){
    if(state_==State::Ready){attempts_=0;haveFailedAddress_=false;stop(false);}
    else failCandidate();
    return;
  }
  if(state_==State::Securing){
    if(isEncrypted(conn)){startProc(Proc::InfoSvc);return;}
    if((encDone&&encStatus!=0)||now-phaseAt_>15000)failCandidate();
    return;
  }
  if(!isEncrypted(conn)){failCandidate();return;}
  if(state_==State::Discovering){
    if(now-phaseAt_>5000){failCandidate();return;}
    advanceProc();return;
  }
  if(state_==State::Confirm){
    if(now-phaseAt_>45000)failCandidate();
    return;
  }
  if(state_==State::Ready&&approved_)collectInput(encoder);
}

int BleHidService::gapCallback(ble_gap_event* e,void* arg){
  auto& s=*static_cast<BleHidService*>(arg);
  if(!e)return 0;
  if(e->type==BLE_GAP_EVENT_DISC){
    const auto& d=e->disc;
    ble_hs_adv_fields fields{};
    if(ble_hs_adv_parse_fields(&fields,d.data,d.length_data)!=0)return 0;
    bool hid=false;
    for(uint8_t n=0;n<fields.num_uuids16;++n)if(fields.uuids16[n].value==0x1812){hid=true;break;}
    portENTER_CRITICAL(&s.mux_);
    if(s.acceptScan_&&!s.candidateFound_&&(!s.haveFailedAddress_||!sameAddress(d.addr,s.lastFailed_))){
      const bool primary=d.event_type==BLE_HCI_ADV_RPT_EVTYPE_ADV_IND||d.event_type==BLE_HCI_ADV_RPT_EVTYPE_DIR_IND;
      bool connectable=primary;
      for(uint8_t n=0;n<s.seenCount_;++n)if(sameAddress(s.seen_[n],d.addr)){connectable=true;break;}
      if(primary){s.seen_[s.seenNext_]=d.addr;s.seenNext_=(s.seenNext_+1)%6;if(s.seenCount_<6)++s.seenCount_;}
      if(connectable&&hid){s.candidate_=d.addr;s.candidateFound_=true;s.acceptScan_=false;}
    }
    portEXIT_CRITICAL(&s.mux_);return 0;
  }
  if(e->type==BLE_GAP_EVENT_REPEAT_PAIRING)return BLE_GAP_REPEAT_PAIRING_IGNORE;
  // Displayless remote support only; an unexpected passkey action must not
  // silently confirm an arbitrary peer.
  if(e->type==BLE_GAP_EVENT_PASSKEY_ACTION){ble_gap_terminate(e->passkey.conn_handle,BLE_ERR_REM_USER_CONN_TERM);return 0;}
  if(e->type==BLE_GAP_EVENT_NOTIFY_RX){
    const auto& n=e->notify_rx;
    if(!n.om)return 0;
    const uint16_t len=OS_MBUF_PKTLEN(n.om);
    uint8_t bytes[2]{};
    if(len<2||len>64||os_mbuf_copydata(n.om,0,2,bytes)!=0)return 0;
    const Report value{static_cast<uint16_t>(bytes[0]|(bytes[1]<<8)),static_cast<uint8_t>(len),millis()};
    portENTER_CRITICAL(&s.mux_);
    if(s.acceptReports_&&s.conn_==n.conn_handle&&s.report_==n.attr_handle&&!s.overflow_){
      if(s.reportCount_>=12){s.overflow_=true;s.acceptReports_=false;s.reportCount_=0;}
      else {s.reports_[(s.readAt_+s.reportCount_)%12]=value;++s.reportCount_;}
    }
    portEXIT_CRITICAL(&s.mux_);return 0;
  }
  portENTER_CRITICAL(&s.mux_);
  switch(e->type){
    case BLE_GAP_EVENT_DISC_COMPLETE:s.scanDone_=true;s.acceptScan_=false;break;
    case BLE_GAP_EVENT_CONNECT:
      s.connectionDone_=true;s.connectionStatus_=e->connect.status;
      if(!e->connect.status)s.conn_=e->connect.conn_handle;break;
    case BLE_GAP_EVENT_DISCONNECT:
      if(s.conn_==e->disconnect.conn.conn_handle){
        s.conn_=kNone;s.acceptReports_=false;s.reportCount_=0;s.proc_=Proc::None;
      }break;
    case BLE_GAP_EVENT_ENC_CHANGE:
      if(s.conn_==e->enc_change.conn_handle){s.encDone_=true;s.encryptionStatus_=e->enc_change.status;}break;
    default:break;
  }
  portEXIT_CRITICAL(&s.mux_);
  return 0;
}

int BleHidService::svcCallback(uint16_t conn,const ble_gatt_error* err,const ble_gatt_svc* svc,void* arg){
  auto& s=*static_cast<BleHidService*>(arg);
  portENTER_CRITICAL(&s.mux_);
  if(s.conn_==conn&&(s.proc_==Proc::InfoSvc||s.proc_==Proc::HidSvc)){
    if(err->status==0&&svc&&!s.result_.start){s.result_.start=svc->start_handle;s.result_.end=svc->end_handle;}
    else if(err->status!=0){s.result_.done=true;s.result_.status=err->status==BLE_HS_EDONE?0:err->status;}
  }
  portEXIT_CRITICAL(&s.mux_);return 0;
}
int BleHidService::chrCallback(uint16_t conn,const ble_gatt_error* err,const ble_gatt_chr* chr,void* arg){
  auto& s=*static_cast<BleHidService*>(arg);
  portENTER_CRITICAL(&s.mux_);
  if(s.conn_==conn&&(s.proc_==Proc::PnpChr||s.proc_==Proc::HidChars)){
    if(err->status==0&&chr){
      const uint16_t uuid=ble_uuid_u16(&chr->uuid.u);
      if(s.proc_==Proc::PnpChr&&uuid==0x2a50&&!s.result_.value)s.result_.value=chr->val_handle;
      if(s.proc_==Proc::HidChars){
        if(chr->val_handle==s.report_&&uuid==0x2a4d&&(chr->properties&BLE_GATT_CHR_PROP_NOTIFY))s.result_.value=chr->val_handle;
        if(chr->def_handle>s.report_&&(!s.result_.nextDef||chr->def_handle<s.result_.nextDef))s.result_.nextDef=chr->def_handle;
      }
    }else if(err->status!=0){s.result_.done=true;s.result_.status=err->status==BLE_HS_EDONE?0:err->status;}
  }
  portEXIT_CRITICAL(&s.mux_);return 0;
}
int BleHidService::attrCallback(uint16_t conn,const ble_gatt_error* err,ble_gatt_attr* attr,void* arg){
  auto& s=*static_cast<BleHidService*>(arg);
  uint8_t data[7]{};size_t len=0;
  if(!err->status&&attr&&attr->om&&OS_MBUF_PKTLEN(attr->om)==7&&os_mbuf_copydata(attr->om,0,7,data)==0)len=7;
  portENTER_CRITICAL(&s.mux_);
  if(s.conn_==conn&&(s.proc_==Proc::PnpRead||s.proc_==Proc::Subscribe)){
    s.result_.status=err->status;s.result_.done=true;
    if(s.proc_==Proc::PnpRead&&len){memcpy(s.result_.pnp,data,7);s.result_.pnpLength=len;}
  }
  portEXIT_CRITICAL(&s.mux_);return 0;
}
int BleHidService::dscCallback(uint16_t conn,const ble_gatt_error* err,uint16_t chr,const ble_gatt_dsc* dsc,void* arg){
  auto& s=*static_cast<BleHidService*>(arg);
  portENTER_CRITICAL(&s.mux_);
  if(s.conn_==conn&&s.proc_==Proc::Desc){
    if(!err->status&&dsc&&chr==s.report_&&ble_uuid_u16(&dsc->uuid.u)==0x2902&&!s.result_.value)s.result_.value=dsc->handle;
    else if(err->status!=0){s.result_.done=true;s.result_.status=err->status==BLE_HS_EDONE?0:err->status;}
  }
  portEXIT_CRITICAL(&s.mux_);return 0;
}

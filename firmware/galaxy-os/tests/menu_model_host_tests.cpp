#include <initializer_list>
#include "../src/menus/MenuModelCatalog.h"
#include "../src/display/GermanMenuGlyph.h"
#include "../src/system/UtcDateTimeEditor.h"
#include "../src/eibi/EiBiScheduleV2.h"
#include <assert.h>
#include <string.h>

#include "../src/programmes/RfSweepPlan.h"
#include "../src/network/RemoteCommandLine.h"
#include "../src/network/BleHidInput.h"
#include "../src/programmes/VfoRecord.h"
#include "../src/programmes/FrequencyDigits.h"
#include "../src/programmes/SpectrumPlan.h"
#include "../src/audio/LiveWaterfallModel.h"

// Host-side regression test for the Amberwave-derived 6 kHz CW decoder.
// Copyright (c) 2025 ESP32-SI4732 Radio. MIT License; see repository LICENSE.
#include "../src/cw/NewCWDecoder.cpp"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>
namespace CwHostRegression {
static const char* code(char c){
 static const char* letters[]={".-","-...","-.-.","-..",".","..-.","--.","....","..",".---","-.-",".-..","--","-.","---",".--.","--.-",".-.","...","-","..-","...-",".--","-..-","-.--","--.."};
 static const char* digits[]={"-----",".----","..---","...--","....-",".....","-....","--...","---..","----."};
 if(c>='A'&&c<='Z')return letters[c-'A'];if(c>='0'&&c<='9')return digits[c-'0'];return "";
}
static void emit(std::vector<int16_t>&v,bool on,float units,float wpm,float hz,float&phase){
 int n=(int)(units*1.2f/wpm*6000.0f);
 for(int i=0;i<n;i++){phase+=6.28318530718f*hz/6000.0f;v.push_back((int16_t)(on?12000.0f*sinf(phase):0));}
}
static void collect(void*ctx,char c){static_cast<std::string*>(ctx)->push_back(c);}
int run(){
 const char* message="CQ TEST 123";std::vector<int16_t> pcm;float phase=0;
 emit(pcm,false,20,20,700,phase);
 for(const char*p=message;*p;p++){
  if(*p==' '){emit(pcm,false,7,20,700,phase);continue;}
  const char*m=code(*p);
  for(;*m;m++){emit(pcm,true,*m=='-'?3:1,20,700,phase);emit(pcm,false,1,20,700,phase);}
  emit(pcm,false,3,20,700,phase);
 }
 emit(pcm,false,20,20,700,phase);
 cw::Decoder decoder;std::string decoded;decoder.ctx=&decoded;decoder.onChar=collect;decoder.reset();decoder.process(pcm.data(),pcm.size());
 printf("CW decoded: %s (%d WPM, %.0f Hz)\n",decoded.c_str(),decoder.wpm(),decoder.pitchHz());
 assert(decoded.find("CQ TEST 123")!=std::string::npos);
 puts("TestCwDecoder: passed");return 0;
}

}


// Synthetic 6 kHz ITA2 vectors for the exact ATS RTTY decoder, both polarities
// and 45.45 Bd/170 Hz and 50 Bd/450 Hz. A RY preamble provides both tones
// while the real tone-search FFT converges. No fabricated decoded text.
#include "../src/digital/rtty/RttyDecoder.cpp"
namespace RttyHostRegression {
static void collect(void* ctx,char c){static_cast<std::string*>(ctx)->push_back(c);}
static std::string runOne(int bitLen,int shift,bool reverse){
  const float lo=2125.0f,hi=lo+shift;
  std::vector<int16_t> pcm;float phase=0;
  auto tone=[&](bool mark,int count){
    const float hz=(mark!=reverse)?hi:lo;
    for(int i=0;i<count;++i){phase+=6.28318530718f*hz/6000.0f;if(phase>6.28318530718f)phase-=6.28318530718f;pcm.push_back(static_cast<int16_t>(12000.0f*sinf(phase)));}
  };
  auto ch=[&](uint8_t code){tone(false,bitLen);for(int b=0;b<5;++b)tone((code&(1u<<b))!=0,bitLen);tone(true,bitLen+bitLen/2);};
  tone(true,3*bitLen);
  for(int n=0;n<12;++n){ch(10);ch(21);}
  ch(31);ch(16);ch(1);ch(5);ch(16);tone(true,5*bitLen);
  rtty::Decoder decoder;std::string decoded;decoder.ctx=&decoded;decoder.onChar=collect;
  decoder.setReverse(reverse);decoder.configure(bitLen,lo,400,2900-shift,shift);decoder.reset();
  for(size_t i=0;i<pcm.size();i+=30){const size_t count=pcm.size()-i<30?pcm.size()-i:30;decoder.process(pcm.data()+i,count);}
  printf("RTTY %d/%d %s: %s\n",bitLen,shift,reverse?"REVERSE":"NORMAL",decoded.c_str());
  assert(decoded.find("TEST")!=std::string::npos);
  return decoded;
}
static void run(){runOne(132,170,false);runOne(132,170,true);runOne(120,450,false);runOne(120,450,true);}
}

#include "navtex_host_vectors.h"
#include "wefax_host_vectors.h"

using namespace MiniOsMenu;
int main() {
  assert(CwHostRegression::run()==0);
  RttyHostRegression::run();
  NavtexHostRegression::run();
  WefaxHostRegression::run();
  // Native transport parser: independent partial lines, bounded length, invalidation on busy.
  RemoteCommandLine tcp,usbLine;
  using Result=RemoteCommandLine::Result;
  char command=0;
  assert(usbLine.feed('F',false,command)==Result::None);
  assert(usbLine.feed('9',false,command)==Result::None);
  assert(tcp.feed('V',false,command)==Result::Single&&command=='V');
  assert(usbLine.feed('5',false,command)==Result::None);
  assert(usbLine.feed('\n',false,command)==Result::Line&&command=='F'&&strcmp(usbLine.data,"95")==0);
  assert(usbLine.feed('#',false,command)==Result::None);
  usbLine.invalidate();
  assert(usbLine.feed('R',false,command)==Result::None);
  assert(usbLine.feed('\r',false,command)==Result::Rejected);
  assert(usbLine.feed('r',false,command)==Result::Single&&command=='r');
  assert(usbLine.feed('F',true,command)==Result::None);
  assert(usbLine.feed('V',false,command)==Result::None);
  assert(usbLine.feed('\n',false,command)==Result::Rejected);
  assert(usbLine.feed('F',false,command)==Result::None);
  for(size_t n=0;n<RemoteCommandLine::Capacity+3;++n) assert(usbLine.feed('1',false,command)==Result::None);
  assert(usbLine.feed('\n',false,command)==Result::Rejected);
  const auto* vfo=findMenuEntry(MenuId::Main,MenuEntryId::MainVfoAB);
  const auto* dual=findMenuEntry(MenuId::Main,MenuEntryId::MainDualRx);
  assert(vfo&&isMenuEntryRoutable(*vfo)&&mainTargetPage(vfo->id)==78&&strchr(vfo->label,'*')==nullptr);
  assert(dual&&isMenuEntryRoutable(*dual)&&mainTargetPage(dual->id)==79&&strchr(dual->label,'*')==nullptr);
  VfoRecord::Store vfoRecord{};
  assert(!VfoRecord::validHeader(vfoRecord));
  vfoRecord.slot[0]={95400,0,0,2,0};vfoRecord.slot[1]={7100,12,2,1,4};
  assert(VfoRecord::validHeader(vfoRecord)&&!VfoRecord::same(vfoRecord.slot[0],vfoRecord.slot[1]));
  vfoRecord.active=2;assert(!VfoRecord::validHeader(vfoRecord));vfoRecord.active=0;
  assert(VfoRecord::contains(VfoRecord::fmBounds(0),95400));
  assert(!VfoRecord::contains(VfoRecord::fmBounds(2),95400));
  assert(!VfoRecord::contains(VfoRecord::fmBounds(1),87800));
  uint32_t enteredFrequency=0;
  assert(FrequencyDigits::parse("95.40",true,enteredFrequency)&&enteredFrequency==95400);
  assert(FrequencyDigits::parse("7100",false,enteredFrequency)&&enteredFrequency==7100);
  assert(!FrequencyDigits::parse("95.401",true,enteredFrequency));
  assert(!FrequencyDigits::parse("7100.2",false,enteredFrequency));
  assert(!FrequencyDigits::parse("99999999999",false,enteredFrequency));
  assert(!FrequencyDigits::parse("95.",true,enteredFrequency));
  for(auto id:{MenuEntryId::MainVhfSpectrum,MenuEntryId::MainAllBandSpectrum}){
    const auto* e=findMenuEntry(MenuId::Main,id);
    assert(e&&isMenuEntryRoutable(*e)&&strchr(e->label,'*')==nullptr);
    assert(mainTargetPage(id)==(id==MenuEntryId::MainVhfSpectrum?80:81));
  }
  // Agreed Dual RX: same modulation, broad ALL frequency range (MW/KW).
  assert(VfoRecord::contains(VfoRecord::allBounds(1),810)&&VfoRecord::contains(VfoRecord::allBounds(1),6100));
  assert(!VfoRecord::contains(VfoRecord::allBounds(2),810)&&VfoRecord::contains(VfoRecord::allBounds(2),6100));
  assert(VfoRecord::contains(VfoRecord::allBounds(3),30000)&&!VfoRecord::contains(VfoRecord::allBounds(3),30001));
  // Real bounded spectrum plan: exact endpoints, region, modulation and sample cap.
  auto vhfPlan=NativeSpectrum::plan(VfoRecord::fmBounds(0),88000,108000,100,true);
  assert(vhfPlan.count==201&&vhfPlan.frequency(200)==108000);
  const auto euPlan=NativeSpectrum::plan(VfoRecord::fmBounds(0),87500,108000,100,true);
  assert(euPlan.count==206&&euPlan.frequency(205)==108000);
  assert(!NativeSpectrum::plan(VfoRecord::fmBounds(0),87400,108000,100,true).count);
  static_assert(FmRegionOptions::kDefault==3,"FULL VHF is the default");
  const auto fullPlan=NativeSpectrum::plan(VfoRecord::fmBounds(FmRegionOptions::kDefault),64000,108000,100,true);
  assert(fullPlan.count==441&&fullPlan.frequency(0)==64000&&fullPlan.frequency(440)==108000);
  assert(!NativeSpectrum::plan(VfoRecord::fmBounds(3),63900,108000,100,true).count);
  assert(!NativeSpectrum::plan(VfoRecord::fmBounds(3),64000,108100,100,true).count);
  assert(!NativeSpectrum::plan(VfoRecord::fmBounds(3),64000,108000,50,true).count);
  assert(FmRegionOptions::contains(3,64000)&&FmRegionOptions::contains(3,108000));
  assert(!FmRegionOptions::contains(3,63990)&&!FmRegionOptions::contains(3,108010));
  assert(!NativeSpectrum::plan(VfoRecord::fmBounds(2),88000,108000,100,true).count);
  assert(NativeSpectrum::plan(VfoRecord::fmBounds(2),76000,95000,100,true).count==191);
  const auto amPlan=NativeSpectrum::plan(VfoRecord::allBounds(1),6100,7100,5,false);
  assert(amPlan.count==201&&amPlan.frequency(200)==7100);
  assert(!NativeSpectrum::plan(VfoRecord::allBounds(1),6100,7101,5,false).count);
  assert(!NativeSpectrum::plan(VfoRecord::allBounds(1),6100,7105,5,false).count);
  assert(!NativeSpectrum::plan(VfoRecord::allBounds(2),1700,1800,5,false).count);
  const NativeSpectrum::Point peaks[]={{1,2},{20,3},{2,2},{30,4},{1,1}};
  assert(NativeSpectrum::peak(peaks,5,1,1)==3&&NativeSpectrum::peak(peaks,5,3,-1)==1);
  const NativeSpectrum::Point missing[]={{NativeSpectrum::kMissing,NativeSpectrum::kMissing},{4,3},{NativeSpectrum::kMissing,NativeSpectrum::kMissing}};
  assert(NativeSpectrum::midpoint(missing,3)==1&&NativeSpectrum::peak(missing,3,1,1)==1);
  const auto* bluetooth=findMenuEntry(MenuId::Settings,MenuEntryId::SettingsBluetooth);
  assert(bluetooth&&isMenuEntryRoutable(*bluetooth)&&strchr(bluetooth->label,'*')==nullptr);
  const auto bleChoices=choiceList(kBluetoothPage);
  assert(bleChoices.count==5&&bleChoices.choices[1].value==0&&bleChoices.choices[2].value==1);
  assert(bleChoices.choices[3].value==2&&strcmp(bleChoices.choices[3].label,"HID")==0);
  assert(bleChoices.choices[4].value==3&&currentChoiceIndex(kBluetoothPage,1)==2);
  assert(radioOverlayPage(true,kBluetoothPage,1,false,false)==kBluetoothPage);
  // Reference consumer remotes, no generic/guessed HID report format.
  using HidModel=BleHidInput::Model;
  const uint8_t miniPnp[]={0x02,0xac,0x05,0x2c,0x02,0x1b,0x01};
  const uint8_t volPnp[]={0x01,0xd7,0x07,0x00,0x00,0x10,0x01};
  assert(BleHidInput::identify(miniPnp,7)==HidModel::MiniKeyboard);
  assert(BleHidInput::identify(volPnp,7)==HidModel::Vol20);
  assert(BleHidInput::identify(volPnp,6)==HidModel::None);
  assert(BleHidInput::reportHandle(HidModel::MiniKeyboard)==50&&BleHidInput::reportHandle(HidModel::Vol20)==56);
  uint8_t hidMask=0;
  assert(BleHidInput::decode(HidModel::MiniKeyboard,0xe9,2,hidMask)&&hidMask==BleHidInput::Up);
  assert(!BleHidInput::decode(HidModel::MiniKeyboard,0xe9,3,hidMask));
  assert(BleHidInput::decode(HidModel::Vol20,(1<<3)|(1<<5),2,hidMask)&&hidMask==(BleHidInput::Prev|BleHidInput::Play));
  BleHidInput::Mapper hidMapper;
  auto hidEvent=hidMapper.feed(HidModel::MiniKeyboard,BleHidInput::Up,100);
  assert(hidEvent.delta==1&&!hidEvent.held);
  assert(!hidMapper.feed(HidModel::MiniKeyboard,BleHidInput::Up,110).delta);
  hidMapper.feed(HidModel::MiniKeyboard,0,120);
  hidEvent=hidMapper.feed(HidModel::MiniKeyboard,BleHidInput::Next,200);
  assert(hidEvent.delta==1&&hidEvent.held);
  hidMapper.reset();
  hidMapper.feed(HidModel::MiniKeyboard,BleHidInput::Play,300);
  hidEvent=hidMapper.feed(HidModel::MiniKeyboard,0,900);
  assert(hidEvent.longPress&&!hidEvent.click);
  hidMapper.reset();
  hidMapper.feed(HidModel::MiniKeyboard,BleHidInput::Play,1000);
  assert(!hidMapper.feed(HidModel::MiniKeyboard,0,1020).click);
  hidMapper.feed(HidModel::MiniKeyboard,BleHidInput::Play,1100);
  assert(hidMapper.feed(HidModel::MiniKeyboard,0,1120).longPress);
  hidMapper.reset();
  hidMapper.feed(HidModel::MiniKeyboard,BleHidInput::Play,2000);
  assert(!hidMapper.feed(HidModel::MiniKeyboard,0,2020).click);
  assert(!hidMapper.tick(2400).click&&hidMapper.tick(2420).click);
  hidMapper.reset();
  hidMapper.feed(HidModel::Vol20,BleHidInput::Play,3000);
  assert(hidMapper.feed(HidModel::Vol20,0,3020).click);
  const auto* usbPort=findMenuEntry(MenuId::Settings,MenuEntryId::SettingsUsbPort);
  assert(usbPort&&isMenuEntryRoutable(*usbPort)&&strchr(usbPort->label,'*')==nullptr);
  const auto usbChoices=choiceList(kUsbPortPage);
  assert(usbChoices.count==3&&usbChoices.choices[1].value==0&&usbChoices.choices[2].value==1);
  assert(currentChoiceIndex(kUsbPortPage,0)==1&&currentChoiceIndex(kUsbPortPage,1)==2);
  assert(radioOverlayPage(true,kUsbPortPage,1,false,false)==kUsbPortPage);
  for(auto id:{MenuEntryId::RfWaterfall,MenuEntryId::RfBandMonitor}){
    const auto* entry=findMenuEntry(MenuId::RfMonitor,id);
    assert(entry&&isMenuEntryRoutable(*entry)&&strchr(entry->label,'*')==nullptr);
  }
  for(uint8_t speed=0;speed<4;++speed) for(uint8_t span=0;span<3;++span){
    for(uint32_t center:{87500u,95400u,108000u}){
      auto plan=RfSweep::makePlan(87500,108000,center,RfSweep::spanFor(true,span),RfSweep::pointsFor(speed,false),10);
      assert(plan.count>=2&&plan.count<=RfSweep::pointsFor(speed,false));
      assert(plan.first>=87500&&plan.last<=108000&&plan.first%10==0&&plan.step%10==0);
      assert(plan.frequency(plan.count-1)==plan.last&&RfSweep::nearest(plan,plan.last)==plan.count-1);
      assert(RfSweep::pixelSample(0,300,plan.count)==0&&RfSweep::pixelSample(299,300,plan.count)==plan.count-1);
    }
    auto ssb=RfSweep::makePlan(1800,30000,1800,RfSweep::spanFor(false,span),RfSweep::pointsFor(speed,true),1);
    assert(ssb.first>=1800&&ssb.last<=30000&&ssb.count<=80&&ssb.count>=2);
  }
  assert(RfSweep::makePlan(100,100,100,25,120,1).count==0);
  const auto* hf=findMenuEntry(MenuId::Programmes,MenuEntryId::ProgrammeHfBandMonitor);
  assert(hf&&isMenuEntryRoutable(*hf)&&strchr(hf->label,'*')==nullptr);
  const auto* ei=findMenuEntry(MenuId::Programmes,MenuEntryId::ProgrammeEibiOnAir);
  assert(ei&&isMenuEntryRoutable(*ei)&&strchr(ei->label,'*')==nullptr);
  EiBiV2::Entry e{};
  assert(EiBiV2::parse("6100;2300-0100;Mo;D;Test;E;EU",e));
  assert(e.frequencyKHz==6100&&strcmp(e.lang,"E")==0&&strcmp(e.itu,"D")==0);
  assert(EiBiV2::onAir(e,0,23*60+30)&&EiBiV2::onAir(e,1,30));
  assert(!EiBiV2::onAir(e,0,30)&&!EiBiV2::onAir(e,1,60));
  assert(EiBiV2::parse("7200;0000-2400;1234567;D;All day;G;EU",e));
  assert(EiBiV2::onAir(e,6,1439));
  assert(!EiBiV2::parse("7200;2300-2460;Mo;D;Bad;E;EU",e));
  assert(!EiBiV2::parse("7200;2300-2401;Mo;D;Bad;E;EU",e));
  const auto* dx=findMenuEntry(MenuId::Programmes,MenuEntryId::ProgrammeFmDx);
  const auto* hist=findMenuEntry(MenuId::RfMonitor,MenuEntryId::RfSignalHistory);
  assert(dx&&isMenuEntryRoutable(*dx)&&strchr(dx->label,'*')==nullptr);
  assert(hist&&isMenuEntryRoutable(*hist)&&strchr(hist->label,'*')==nullptr);
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::RfMonitor,MenuEntryId::RfWaterfall)));
  const auto* cwTrainer=findMenuEntry(MenuId::Programmes,MenuEntryId::ProgrammeCwTrainer);
  assert(cwTrainer&&isMenuEntryRoutable(*cwTrainer)&&strchr(cwTrainer->label,'*')==nullptr);
  const MenuDefinition* settings = findMenuDefinition(MenuId::Settings);
  assert(settings && settings->entryCount == 21);
  assert(menuEntryAt(MenuId::Settings, 0)->id == MenuEntryId::SettingsBack);
  assert(strcmp(menuEntryAt(MenuId::Settings, 0)->label, "BACK") == 0);
  assert(isMenuEntryRoutable(*menuEntryAt(MenuId::Settings, 0)));
  assert(menuEntryAt(MenuId::Settings, 0)->targetMenu == MenuId::Main);
  assert(menuEntryAt(MenuId::Settings, 1)->id == MenuEntryId::SettingsBrightness);
  assert(menuEntryAt(MenuId::Settings, 2)->id == MenuEntryId::SettingsDateTime);
  assert(menuEntryAt(MenuId::Settings, 21) == nullptr);
  assert(menuEntryAt(MenuId::Invalid, 0) == nullptr);
  assert(menuEntryAt(MenuId::Settings, menuEntryIndex(MenuId::Settings, MenuEntryId::SettingsWifi))->command == CommandId::OpenWifiSettings);
  const auto* about = findMenuEntry(MenuId::Settings, MenuEntryId::SettingsAbout);
  assert(about && isMenuEntryRoutable(*about));
  assert(about->view == ViewKind::ProgramScreen);
  const auto* usb = findMenuEntry(MenuId::Settings, MenuEntryId::SettingsUsbLogging);
  assert(usb && strcmp(usb->label, "USB-LOGGING") == 0 && isMenuEntryRoutable(*usb));
  for (size_t x = 0; x < settings->entryCount; ++x) {
    const auto* entry = menuEntryAt(MenuId::Settings, x);
    assert(entry && menuEntryIndex(MenuId::Settings, entry->id) == x);
    for (size_t y = 0; y < x; ++y) assert(entry->id != menuEntryAt(MenuId::Settings, y)->id);
    assert(strstr(entry->label, "BOOT") == nullptr);
    assert(strstr(entry->label, "DIAGNOSE-LOG") == nullptr);
  }
  // No invented category layer remains reachable; actual Galaxy features remain.
  assert(!findMenuDefinition(MenuId::SettingsStorage));
  assert(!findMenuDefinition(MenuId::SettingsSystem));
  assert(!findMenuDefinition(MenuId::SettingsConnection));
  assert(!findMenuDefinition(MenuId::SettingsRadioReception));
  assert(!findMenuEntry(MenuId::Settings, MenuEntryId::SettingsCategoryConnection));
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::Settings, MenuEntryId::SettingsFileManager)));
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::Settings, MenuEntryId::SettingsCpuProfile)));
  assert(!findMenuEntry(MenuId::Settings, MenuEntryId::SettingsAttenuation));
  assert(findMenuEntry(MenuId::Main, MenuEntryId::MainUiLayouts)->view == ViewKind::ParameterPopup);
  assert(findMenuEntry(MenuId::Settings, MenuEntryId::SettingsUiDesigns)->view == ViewKind::ParameterPopup);
  const uint8_t directPages[] = {kFmStereoPage, kFmRegionPage, kAgcPage, kDirectLayoutPage, kSoftMutePage};
  for (auto page : directPages) {
    const auto list = choiceList(page);
    assert(list.count > 1 && strcmp(list.choices[0].label, "BACK") == 0);
    for (size_t i = 1; i < list.count; ++i) {
      const auto& c = list.choices[i];
      assert(currentChoiceIndex(page, c.value, c.alternate) == i);
    }
    assert(currentChoiceIndex(page, 255) == 0);
  }
  assert(choiceList(kFmStereoPage).choices[2].value == 2); // Mono, not priority.
  assert(choiceList(kFmStereoPage).choices[3].value == 1); // Galaxy priority extension.
  assert(choiceList(kFmRegionPage).choices[3].value == 2); // Japan band remains selectable.
  assert(choiceList(kFmRegionPage).count==5&&choiceList(kFmRegionPage).choices[4].value==FmRegionOptions::kDefault);
  assert(choiceList(kAgcPage).choices[10].value == 25 && choiceList(kAgcPage).choices[10].alternate);
  assert(currentChoiceIndex(kAgcPage, 25, true) != currentChoiceIndex(kAgcPage, 25, false));
  assert(choiceList(kSoftMutePage).count == 5 && choiceList(kSoftMutePage).choices[4].value == 12);
  // Original eleven stable ATS IDs plus additive live test layout.
  static_assert(AtsLayouts::LiveWaterfallTest==11,"Layout IDs remain compatible");
  static_assert(quickMenuItemCount(false)==7&&quickMenuItemCount(true)==8,"Only live waterfall adds a quick action");
  assert(strcmp(quickMenuLabel(false,6),"BACK")==0&&strcmp(quickMenuLabel(true,6),"WASSERFALL")==0&&strcmp(quickMenuLabel(true,7),"BACK")==0);
  for(uint8_t i=0;i<kLiveWaterfallClockCount;++i)assert(liveWaterfallClockIndex(kLiveWaterfallClockChoices[i])==i);
  assert(liveWaterfallClockIndex(0)==1&&strcmp(liveWaterfallClockLabel(3),"BACK")==0);
  {
    LiveWaterfall::History history;LiveWaterfall::Contrast contrast;
    float re[LiveWaterfall::kFftSize]{},im[LiveWaterfall::kFftSize]{};
    uint8_t measured[LiveWaterfall::kBins]{};
    auto tone=[&](float f){
      for(size_t i=0;i<LiveWaterfall::kFftSize;++i){re[i]=2048.0f+180.0f*sinf(6.28318530718f*f*i/LiveWaterfall::kSampleRate);im[i]=0;}
      LiveWaterfall::window(re);LiveWaterfall::transform(re,im);contrast.consume(re,im,measured);
      size_t maxBin=0;for(size_t b=1;b<LiveWaterfall::kBins;++b)if(measured[b]>measured[maxBin])maxBin=b;
      // Saturated neighbor bins can tie; still require the real tone peak at its frequency.
      const size_t expected=static_cast<size_t>(f/LiveWaterfall::kBinHz);
      assert(measured[expected]>=200);assert(measured[10]<100);assert(maxBin+4>=expected&&maxBin<=expected+4);
      history.add(measured);return expected;
    };
    const size_t a=tone(550.0f),b=tone(1100.0f);
    assert(history.generation==2&&history.count==2&&history.newest(2)==nullptr);
    assert(history.newest(0)[b]>=200&&history.newest(1)[a]>=200);
    for(size_t i=0;i<LiveWaterfall::kRows+2;++i){memset(measured,static_cast<int>(i),sizeof(measured));history.add(measured);}
    assert(history.count==LiveWaterfall::kRows&&history.newest(0)[0]==LiveWaterfall::kRows+1&&history.newest(1)[0]==LiveWaterfall::kRows);
    LiveWaterfall::Contrast quiet;
    for(size_t i=0;i<LiveWaterfall::kFftSize;++i){re[i]=2048;im[i]=0;}
    LiveWaterfall::window(re);LiveWaterfall::transform(re,im);quiet.consume(re,im,measured);
    for(auto level:measured)assert(level==0);
    assert(LiveWaterfall::color(0)==0x0005&&LiveWaterfall::color(255)==0xFFFF);
    // Confirm earlier visible blue/cyan for weaker measurements, without
    // lighting up bins at the measured background level.
    assert(LiveWaterfall::color(60)==0x01BF&&LiveWaterfall::color(115)==0x07FF&&LiveWaterfall::color(190)==0xFFE0);
    LiveWaterfall::Contrast weak;
    for(size_t i=0;i<LiveWaterfall::kFftSize;++i){re[i]=262.144f;im[i]=0;}
    re[50]=658.0f; // approximately 8 dB above the measured background
    re[100]=4650.0f; // approximately 25 dB above background
    weak.consume(re,im,measured);
    assert(measured[9]==0&&measured[49]>=50&&measured[99]>measured[49]);
    assert(LiveWaterfall::color(measured[49])!=LiveWaterfall::color(0));
    puts("Live waterfall: actual audio tone shift, weak-bin contrast, ring wrap and silence passed");
  }
  const auto commonLayouts=choiceList(kDirectLayoutPage);
  assert(commonLayouts.count==AtsLayouts::kCount+1);
  assert(strcmp(commonLayouts.choices[AtsLayouts::LiveWaterfallTest+1].label,"Robo Rocky Waterfall")==0);
  for(uint8_t id=0;id<AtsLayouts::kCount;++id) {
    assert(currentChoiceIndex(kDirectLayoutPage,id)==id+1);
    assert(commonLayouts.choices[id+1].value==id&&!commonLayouts.choices[id+1].alternate);
    assert(AtsLayouts::effective(id,true)==id);
    assert(AtsLayouts::effective(id,false)==(id==AtsLayouts::DAB?AtsLayouts::Phys1cs:id));
  }
  assert(AtsLayouts::migrateFM(0)==AtsLayouts::DAB && AtsLayouts::migrateFM(2)==AtsLayouts::TEF6686);
  assert(AtsLayouts::migrateFM(1)==AtsLayouts::HJB && AtsLayouts::migrateFM(4)==AtsLayouts::Waterfall);
  assert(AtsLayouts::migrateFM(5)==AtsLayouts::NeonBars && AtsLayouts::migrateFM(255)==AtsLayouts::kDefault);
  static_assert(AtsLayouts::kDefault==AtsLayouts::Phys1cs,"Phys1cs is the new default");
  assert(AtsLayouts::normalize(255)==AtsLayouts::Phys1cs&&AtsLayouts::normalize(AtsLayouts::TEF6686)==AtsLayouts::TEF6686);
  assert(choiceList(10).count==AtsLayouts::kThemeCount+1);
  for(uint8_t id=0;id<AtsLayouts::kThemeCount;++id)assert(currentChoiceIndex(10,id)==id+1);
  assert(AtsLayouts::migrateTheme(2)==4&&AtsLayouts::normalizeTheme(255)==0);
  assert(AtsLayouts::physStepKHz(1,true)==100000&&AtsLayouts::physStepKHz(5,true)==10);
  assert(AtsLayouts::physStepKHz(1,false)==10000&&AtsLayouts::physStepKHz(5,false)==1);
  assert(AtsLayouts::physStepKHz(0,true)==0&&AtsLayouts::physStepKHz(6,false)==0);
  assert(AtsLayouts::nextPhysArea(0,-1)==6&&AtsLayouts::nextPhysArea(6,1)==0);
  for (uint8_t v = 0; v <= kSquelchLimit; ++v) {
    for (int mode = 0; mode < 2; ++mode) {
      const bool snr = mode != 0;
      auto selection = squelchSelection(v, snr);
      assert(selection != 0 && squelchSelectionValue(selection) == v && squelchSelectionSnr(selection) == snr);
      if (v == 0) assert(rotateSquelchSelection(selection, -1, snr) == 0);
      if (v == kSquelchLimit) assert(rotateSquelchSelection(selection, 1, snr) == 0);
      assert(rotateSquelchSelection(0, 1, snr) == squelchSelection(0, snr));
      assert(rotateSquelchSelection(0, -1, snr) == squelchSelection(kSquelchLimit, snr));
    }
  }
  assert(kWifiModeCount == 5 && kWifiInfoIndex == 5 && kWifiBackIndex == 6);
  assert(strcmp(kWifiMenuLabels[0], "Off") == 0);
  assert(strcmp(kWifiMenuLabels[1], "WEB CTRL") == 0);
  assert(strcmp(kWifiMenuLabels[2], "WEB+Conn") == 0);
  assert(strcmp(kWifiMenuLabels[3], "Connect") == 0);
  assert(strcmp(kWifiMenuLabels[4], "Sync Only") == 0);
  assert(strcmp(kWifiMenuLabels[kWifiInfoIndex], "WLAN-Info") == 0);
  assert(strcmp(kWifiMenuLabels[kWifiBackIndex], "BACK") == 0);
  // Every implemented main entry has an actual target; pending entries never route.
  for (size_t i=0; i<findMenuDefinition(MenuId::Main)->entryCount; ++i) {
    const auto* entry = menuEntryAt(MenuId::Main,i);
    if (entry->kind == MenuEntryKind::Back) continue;
    assert((mainTargetPage(entry->id) != 255) == isMenuEntryRoutable(*entry));
  }
  assert(mainTargetPage(MenuEntryId::MainFrequencyLine)==kFrequencyLinePage);
  const auto fmSteps=radioChoiceList(9,true,false,false);
  assert(fmSteps.count==6 && fmSteps.choices[5].value==4 && strcmp(fmSteps.choices[5].label,"1 MHz")==0);
  assert(radioChoiceIndex(fmSteps,4)==5);
  assert(radioChoiceList(9,false,false,true).count==5);
  const auto ssbModes=radioChoiceList(16,false,true,true);
  assert(ssbModes.count==4 && ssbModes.choices[1].value==2 && ssbModes.choices[2].value==3 && ssbModes.choices[3].value==1);
  assert(radioChoiceIndex(ssbModes,1)==3);
  assert(radioChoiceList(16,true,false,false).count==2 && radioChoiceList(16,false,false,false).count==2);
  assert(radioChoiceList(7,true,false,false).count==6);
  assert(radioChoiceList(7,false,false,true).count==8);
  assert(radioChoiceList(7,false,true,true).count==7);
  assert(frequencyLineStep(0,false)==1 && frequencyLineStep(3,false)==50 && frequencyLineStep(6,true)==1 && frequencyLineStep(7,true)==5);
  // Overlay selection is independent of real menu/navigation paths.
  assert(radioOverlayPage(true,1,1,true,false)==1);
  assert(radioOverlayPage(true,2,1,true,false)==2);
  assert(radioOverlayPage(true,1,0,true,false)==0);
  assert(radioOverlayPage(true,1,1,false,false)==0);
  assert(radioOverlayPage(false,0,0,false,true)==kQuickOverlayPage);
  assert(radioOverlayPage(false,0,0,false,false)==0);
  const uint8_t overlayPages[]={7,8,9,10,16,17,27,kDirectLayoutPage,kSquelchPage,kAgcPage,kBfoPage,kSoftMutePage,kFmStereoPage,kFmRegionPage,kFrequencyLinePage};
  for(uint8_t page:overlayPages) assert(radioOverlayPage(true,page,0,false,false)==page);
  const uint8_t fullPages[]={0,4,6,18,19,20,21,22,23,24,26,28,41,42,43,44,45,46,47,48,49,kAboutPage,kWifiInfoPage};
  for(uint8_t page:fullPages) assert(radioOverlayPage(true,page,0,false,false)==0);
  // New real settings: complete ATS quarter-hour table and explicit TCP opt-in.
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::Settings,MenuEntryId::SettingsUtcOffset)));
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::Settings,MenuEntryId::SettingsTcpPort)));
  const auto timezoneList=choiceList(kUtcOffsetPage);
  assert(timezoneList.count==2+sizeof(ClockZoneOptions::kFixedQuarters)/sizeof(int8_t));
  assert(timezoneList.choices[1].value==ClockZoneOptions::kAutomatic);
  assert(currentChoiceIndex(kUtcOffsetPage,ClockZoneOptions::kAutomatic)==1);
  for(size_t i=2;i<timezoneList.count;++i) {
    const auto code=timezoneList.choices[i].value;
    assert(ClockZoneOptions::valid(code));
    assert(currentChoiceIndex(kUtcOffsetPage,code)==i);
    assert(ClockZoneOptions::quarterHours(code)==ClockZoneOptions::kFixedQuarters[i-2]);
  }
  assert(!ClockZoneOptions::valid(255));
  char tzText[64];
  assert(ClockZoneOptions::formatPosix(ClockZoneOptions::kAutomatic,tzText,sizeof(tzText)));
  assert(strcmp(tzText,"CET-1CEST,M3.5.0/2,M10.5.0/3")==0);
  assert(ClockZoneOptions::formatPosix(49+23,tzText,sizeof(tzText)) && strcmp(tzText,"UTC-5:45")==0);
  assert(ClockZoneOptions::formatPosix(49-14,tzText,sizeof(tzText)) && strcmp(tzText,"UTC+3:30")==0);
  assert(ClockZoneOptions::formatPosix(49,tzText,sizeof(tzText)) && strcmp(tzText,"UTC+0:00")==0);
  assert(!ClockZoneOptions::formatPosix(255,tzText,sizeof(tzText)));
  assert(!ClockZoneOptions::formatPosix(49,tzText,3));
  const auto tcpChoices=choiceList(kTcpPortPage);
  assert(tcpChoices.count==3 && tcpChoices.choices[1].value==0 && tcpChoices.choices[2].value==1);
  assert(currentChoiceIndex(kTcpPortPage,0)==1 && currentChoiceIndex(kTcpPortPage,1)==2);
  assert(radioOverlayPage(true,kUtcOffsetPage,1,false,false)==kUtcOffsetPage);
  assert(radioOverlayPage(true,kTcpPortPage,1,false,false)==kTcpPortPage);
  // ATS RDS flags, EU/RBDS programme types and actual text selection.
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::Settings,MenuEntryId::SettingsRdsText)));
  const auto rdsList=choiceList(kRdsTextPage);
  assert(rdsList.count==RdsViewOptions::kModeCount+1);
  for(uint8_t mode=0;mode<RdsViewOptions::kModeCount;++mode)
    assert(currentChoiceIndex(kRdsTextPage,mode)==mode+1);
  assert(RdsViewOptions::flags(1)==RdsViewOptions::kPs);
  assert(RdsViewOptions::flags(2)==(RdsViewOptions::kPs|RdsViewOptions::kCt));
  assert(RdsViewOptions::flags(3)==(RdsViewOptions::kPs|RdsViewOptions::kPi));
  assert(RdsViewOptions::flags(4)==(RdsViewOptions::kPs|RdsViewOptions::kPi|RdsViewOptions::kCt));
  assert(!(RdsViewOptions::flags(5)&RdsViewOptions::kCt));
  assert(RdsViewOptions::flags(6)&RdsViewOptions::kRbds);
  assert(RdsViewOptions::flags(7)&RdsViewOptions::kCt);
  assert((RdsViewOptions::flags(8)&(RdsViewOptions::kCt|RdsViewOptions::kRbds))==(RdsViewOptions::kCt|RdsViewOptions::kRbds));
  assert(strcmp(RdsViewOptions::programType(4,false),GalaxyLocale::ProgramText::PtyRdsSport)==0);
  assert(strcmp(RdsViewOptions::programType(4,true),GalaxyLocale::ProgramText::PtyRbdsTalk)==0);
  assert(strcmp(RdsViewOptions::programType(27,true),"")==0);
  char rdsText[65];
  RdsViewOptions::text(1,0x1234,4,true,"RT",12000,rdsText,sizeof(rdsText)); assert(rdsText[0]=='\0');
  RdsViewOptions::text(3,0x1234,4,true,"RT",0,rdsText,sizeof(rdsText)); assert(strcmp(rdsText,"PI:1234")==0);
  RdsViewOptions::text(7,0x1234,4,true,"RT",0,rdsText,sizeof(rdsText)); assert(strcmp(rdsText,"RT")==0);
  char expectedPty[96]; snprintf(expectedPty,sizeof(expectedPty),"PI:1234  %s",GalaxyLocale::ProgramText::PtyRdsSport);
  RdsViewOptions::text(7,0x1234,4,true,"RT",10000,rdsText,sizeof(rdsText)); assert(strcmp(rdsText,expectedPty)==0);
  snprintf(expectedPty,sizeof(expectedPty),"PI:1234  %s",GalaxyLocale::ProgramText::PtyRbdsTalk);
  RdsViewOptions::text(8,0x1234,4,true,"RT",10000,rdsText,sizeof(rdsText)); assert(strcmp(rdsText,expectedPty)==0);
  RdsViewOptions::text(0,0x1234,4,true,"RT",10000,rdsText,sizeof(rdsText)); assert(strcmp(rdsText,"RT")==0);
  // UTC editor stages changes, validates Gregorian dates and requires an explicit save in UI.
  assert(isMenuEntryRoutable(*findMenuEntry(MenuId::Settings,MenuEntryId::SettingsDateTime)));
  UtcDateTimeEditor::State editor;
  editor.year=2024; editor.month=2; editor.day=29;
  int64_t epoch=0;
  assert(UtcDateTimeEditor::epoch(editor,epoch)&&epoch==1709164800LL);
  editor.field=UtcDateTimeEditor::Field::Year;
  UtcDateTimeEditor::adjust(editor,1);
  assert(editor.year==2025&&editor.day==28);
  editor.day=29; assert(!UtcDateTimeEditor::epoch(editor,epoch));editor.day=28;
  editor.field=UtcDateTimeEditor::Field::Month;UtcDateTimeEditor::adjust(editor,-2);
  assert(editor.month==12);
  editor.field=UtcDateTimeEditor::Field::Hour;UtcDateTimeEditor::adjust(editor,-1);assert(editor.hour==23);
  editor.field=UtcDateTimeEditor::Field::Second;UtcDateTimeEditor::next(editor);assert(editor.field==UtcDateTimeEditor::Field::Save);
  UtcDateTimeEditor::adjust(editor,1);assert(editor.field==UtcDateTimeEditor::Field::Back);
  editor.blocked=true;UtcDateTimeEditor::adjust(editor,1);assert(editor.field==UtcDateTimeEditor::Field::Back);
  assert(radioOverlayPage(true,kRdsTextPage,1,false,false)==kRdsTextPage);
  assert(radioOverlayPage(true,kDateTimePage,0,false,false)==0);
  // One UTF-8 glyph mapping for quick menu, measuring and rendering.
  const char* german="ÄÖÜäöüß";
  const char glyphBases[]={'A','O','U','a','o','u','s'};
  for(size_t i=0;i<sizeof(glyphBases);++i) {
    const auto glyph=GermanMenuGlyph::next(german);
    assert(glyph.base==glyphBases[i] && glyph.bytes==2);
    assert(glyph.umlaut==(i<6) && glyph.repeat==(i==6?2:1));
    german+=glyph.bytes;
  }
  assert(GermanMenuGlyph::next(german).bytes==0);
  const auto latin=GermanMenuGlyph::next("MÜNSTER");
  assert(latin.base=='M'&&latin.bytes==1&&!latin.umlaut);
  const auto unknownGlyph=GermanMenuGlyph::next("€");
  assert(unknownGlyph.base=='?'&&unknownGlyph.bytes==3);
  assert(GermanMenuGlyph::next("\xC3").bytes==1);
  assert(kAboutPage != kWifiInfoPage && kWifiInfoPage > 56);
  assert(findMenuDefinition(MenuId::Main)->entryCount == 22);
  assert(findMenuDefinition(MenuId::Decoder)->entryCount == 15);
  const auto* cwEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderCw);
  assert(cwEntry&&isMenuEntryRoutable(*cwEntry)&&strchr(cwEntry->label,'*')==nullptr);
  const auto* rttyEntry=findMenuEntry(MenuId::Decoder, MenuEntryId::DecoderRtty);
  assert(rttyEntry&&isMenuEntryRoutable(*rttyEntry)&&strchr(rttyEntry->label,'*')==nullptr);
  const auto* navEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderNavtex);
  assert(navEntry&&isMenuEntryRoutable(*navEntry)&&strchr(navEntry->label,'*')==nullptr);
  const auto* js8Entry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderJs8);
  assert(js8Entry&&isMenuEntryRoutable(*js8Entry)&&js8Entry->command==CommandId::OpenJs8Decoder&&strchr(js8Entry->label,'*')==nullptr);
  const auto* pskEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderPsk31);
  assert(pskEntry&&isMenuEntryRoutable(*pskEntry)&&pskEntry->command==CommandId::OpenPsk31Decoder&&strchr(pskEntry->label,'*')==nullptr);
  assert(menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderPsk31)==9);
  const auto* aprsEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderHfAprs);
  assert(aprsEntry&&isMenuEntryRoutable(*aprsEntry)&&aprsEntry->command==CommandId::OpenHfAprsDecoder&&strchr(aprsEntry->label,'*')==nullptr);
  assert(menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderHfAprs)==10);
  const auto* sstvEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderSstv);
  assert(sstvEntry&&isMenuEntryRoutable(*sstvEntry)&&sstvEntry->command==CommandId::OpenSstvDecoder&&strchr(sstvEntry->label,'*')==nullptr);
  assert(menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderSstv)==11);
  const auto* oliviaEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderOlivia);
  assert(oliviaEntry&&isMenuEntryRoutable(*oliviaEntry)&&oliviaEntry->command==CommandId::OpenOliviaDecoder);
  assert(menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderOlivia)==12);
  const auto* wsprEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderWspr);
  assert(wsprEntry&&isMenuEntryRoutable(*wsprEntry)&&wsprEntry->command==CommandId::OpenWsprDecoder);
  assert(menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderWspr)==13);
  const auto* hellEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderFeldHell);
  assert(hellEntry&&isMenuEntryRoutable(*hellEntry)&&hellEntry->command==CommandId::OpenFeldHellDecoder);
  assert(menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderFeldHell)==14);
  const auto* wxEntry=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderWefax);
  assert(wxEntry&&isMenuEntryRoutable(*wxEntry)&&strchr(wxEntry->label,'*')==nullptr);
}

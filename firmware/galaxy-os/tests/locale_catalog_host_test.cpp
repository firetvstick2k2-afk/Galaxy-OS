#include "../src/menus/MenuModelCatalog.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

static bool validUtf8(const char* text){
  if(!text||!*text)return false;
  size_t glyphs=0;
  for(const auto* p=reinterpret_cast<const unsigned char*>(text);*p;){
    const unsigned char c=*p++;
    if(c<0x20||c==0x7f)return false;
    if(c<0x80){++glyphs;continue;}
    if(c<0xc2||c>0xf4)return false;
    const unsigned n=c<0xe0?1u:c<0xf0?2u:3u;
    if(!p[0]||(c==0xe0&&p[0]<0xa0)||(c==0xed&&p[0]>=0xa0)||(c==0xf0&&p[0]<0x90)||(c==0xf4&&p[0]>=0x90))return false;
    for(unsigned i=0;i<n;++i){if(!*p||(*p&0xc0)!=0x80)return false;++p;}
    ++glyphs;
  }
  return glyphs>0&&glyphs<=48;
}
static uint32_t mix(uint32_t hash,uint32_t n){return (hash^n)*16777619u;}
int main(){
  using namespace MiniOsMenu;
  uint32_t hash=2166136261u;size_t total=0;
  for(const auto& menu:kMenuCatalog){
    hash=mix(hash,static_cast<uint32_t>(menu.id));hash=mix(hash,menu.entryCount);
    for(size_t n=0;n<menu.entryCount;++n){
      const auto& item=menu.entries[n];assert(validUtf8(item.label));
      assert(menuEntryAt(menu.id,n)==&item);
      hash=mix(hash,static_cast<uint32_t>(item.id));
      hash=mix(hash,static_cast<uint32_t>(item.command));
      hash=mix(hash,static_cast<uint32_t>(item.kind));
      hash=mix(hash,static_cast<uint32_t>(item.availability));
      hash=mix(hash,static_cast<uint32_t>(item.targetMenu));
      hash=mix(hash,static_cast<uint32_t>(item.view));
      ++total;
    }
  }
  // Feld-Hell appended after the previously verified 73 entries.
  assert(total==74);
  const auto* psk=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderPsk31);
  assert(psk && menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderPsk31)==9);
  assert(psk->command==CommandId::OpenPsk31Decoder && strcmp(psk->label,"PSK31/63/125")==0);
  const auto* aprs=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderHfAprs);
  assert(aprs && menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderHfAprs)==10);
  assert(aprs->command==CommandId::OpenHfAprsDecoder && strcmp(aprs->label,"HF APRS / AX.25")==0);
  const auto* sstv=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderSstv);
  assert(sstv && menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderSstv)==11);
  assert(sstv->command==CommandId::OpenSstvDecoder && strcmp(sstv->label,"SSTV / M1 / ROBOT 36")==0);
  const auto* olivia=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderOlivia);
  assert(olivia&&menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderOlivia)==12);
  assert(olivia->command==CommandId::OpenOliviaDecoder&&strcmp(olivia->label,"OLIVIA / CONTESTIA")==0);
  const auto* wspr=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderWspr);
  assert(wspr&&menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderWspr)==13);
  assert(wspr->command==CommandId::OpenWsprDecoder&&strcmp(wspr->label,"WSPR")==0);
  const auto* hell=findMenuEntry(MenuId::Decoder,MenuEntryId::DecoderFeldHell);
  assert(hell&&menuEntryIndex(MenuId::Decoder,MenuEntryId::DecoderFeldHell)==14);
  assert(hell->command==CommandId::OpenFeldHellDecoder&&strcmp(hell->label,"FELD-HELL")==0);
  for(unsigned n=0;n<quickMenuItemCount(true);++n)assert(validUtf8(quickMenuLabel(true,n)));
  for(const char* label:kWifiMenuLabels)assert(validUtf8(label));
  const uint8_t pages[]={kFmStereoPage,kFmRegionPage,kAgcPage,kSoftMutePage,kDirectLayoutPage,10,kUtcOffsetPage,kBluetoothPage,kUsbPortPage,kTcpPortPage,kRdsTextPage};
  for(uint8_t page:pages){
    const auto list=choiceList(page);assert(list.count&&validUtf8(list.title));hash=mix(hash,page);
    for(size_t n=0;n<list.count;++n){const auto& choice=list.choices[n];assert(validUtf8(choice.label));hash=mix(hash,choice.value);hash=mix(hash,choice.alternate);}
  }
  const char* volume=findMenuEntry(MenuId::Main,MenuEntryId::MainVolume)->label;
#if GALAXY_LOCALE == GALAXY_LOCALE_EN
  assert(strcmp(GalaxyLocale::code(),"en")==0&&strcmp(volume,"VOLUME")==0);
#elif GALAXY_LOCALE == GALAXY_LOCALE_IT
  assert(strcmp(GalaxyLocale::code(),"it")==0&&strcmp(volume,"VOLUME")==0);
  assert(strcmp(findMenuEntry(MenuId::Main,MenuEntryId::MainKeypad)->label,"TASTIERA")==0);
#elif GALAXY_LOCALE == GALAXY_LOCALE_RU
  assert(strcmp(GalaxyLocale::code(),"ru")==0&&strcmp(volume,"ГРОМКОСТЬ")==0);
#else
  assert(strcmp(GalaxyLocale::code(),"de")==0&&strcmp(volume,"LAUTSTÄRKE")==0);
#endif
  std::printf("%08lx\n",static_cast<unsigned long>(hash));
}

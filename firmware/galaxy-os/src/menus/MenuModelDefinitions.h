#ifndef ATS_MINI_OS_MENU_MODEL_DEFINITIONS_H
#define ATS_MINI_OS_MENU_MODEL_DEFINITIONS_H

#include "MenuModelIds.h"
#include "../locale/MenuText.h"
#include <stddef.h>

namespace MiniOsMenu {

// Array order is the visible order. Do not sort these tables by ID.
// A trailing '*' in a visible label marks an ATS program/function that is not yet fully ported.
// The two FT8 decoder entries are already integrated and intentionally have no '*'.
// This layer is declarative only: it does not dispatch actions or render UI.
struct MenuEntryDefinition {
  MenuId parent;
  MenuEntryId id;
  CommandId command;
  MenuEntryKind kind;
  AvailabilityId availability;
  MenuId targetMenu;
  ViewKind view;
  const char *label;
};

// Main menu: exact ATS Mini Dev order (22 entries).
static const MenuEntryDefinition kMainMenuEntries[] = {
  {MenuId::Main, MenuEntryId::MainVolume, CommandId::OpenVolume, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Volume},
  {MenuId::Main, MenuEntryId::MainKeypad, CommandId::OpenKeypad, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::Keypad},
  {MenuId::Main, MenuEntryId::MainBand, CommandId::OpenBand, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Band},
  {MenuId::Main, MenuEntryId::MainModulation, CommandId::OpenModulation, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Modulation},
  {MenuId::Main, MenuEntryId::MainBfo, CommandId::OpenBfo, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "BFO"},
  {MenuId::Main, MenuEntryId::MainSteps, CommandId::OpenSteps, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Steps},
  {MenuId::Main, MenuEntryId::MainSeek, CommandId::StartSeek, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::Seek},
  {MenuId::Main, MenuEntryId::MainScan, CommandId::OpenScanner, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::Scan},
  {MenuId::Main, MenuEntryId::MainMemory, CommandId::OpenMemory, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::Memory},
  {MenuId::Main, MenuEntryId::MainSquelch, CommandId::OpenSquelch, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Squelch},
  {MenuId::Main, MenuEntryId::MainBandwidth, CommandId::OpenBandwidth, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Bandwidth},
  // Existing frequency-line digit tuning is distinct from the keypad.
  {MenuId::Main, MenuEntryId::MainFrequencyLine, CommandId::OpenFrequencyLine, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::FrequencyLine},
  {MenuId::Main, MenuEntryId::MainAgcAttenuation, CommandId::OpenAgcAttenuation, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Agc},
  {MenuId::Main, MenuEntryId::MainSoftMute, CommandId::OpenSoftMute, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::SoftMute},
  // TODO(PORT): DUAL RX separat portieren; bestehende Mini_OS-Platzhalter sind kein Funktionsnachweis.
  {MenuId::Main, MenuEntryId::MainDualRx, CommandId::OpenDualRx, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::DualRx},
  // TODO(PORT): VFO A/B-Umschaltung samt Zustands-/Speicherverhalten abgleichen und portieren.
  {MenuId::Main, MenuEntryId::MainVfoAB, CommandId::OpenVfoAB, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "VFO A/B"},
  // TODO(PORT): ATS VHF-Spektrum nicht mit Scanner/Seek gleichsetzen.
  {MenuId::Main, MenuEntryId::MainVhfSpectrum, CommandId::OpenVhfSpectrum, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::VhfSpectrum},
  // TODO(PORT): Gesamtes Bandspektrum separat portieren.
  {MenuId::Main, MenuEntryId::MainAllBandSpectrum, CommandId::OpenAllBandSpectrum, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::AllSpectrum},
  {MenuId::Main, MenuEntryId::MainUiLayouts, CommandId::OpenUiLayouts, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Layouts},
  {MenuId::Main, MenuEntryId::MainProgrammes, CommandId::OpenProgrammes, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::Programmes, ViewKind::FullScreenList, GalaxyLocale::MenuText::Programmes},
  {MenuId::Main, MenuEntryId::MainSettings, CommandId::OpenSettings, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::Settings, ViewKind::FullScreenList, GalaxyLocale::MenuText::Settings},
  {MenuId::Main, MenuEntryId::MainBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::BackGerman}
};

// PROGRAMME submenu: exact ATS Mini Dev order (9 entries).
static const MenuEntryDefinition kProgrammesMenuEntries[] = {
  {MenuId::Programmes, MenuEntryId::ProgrammeDecoder, CommandId::OpenDecoderMenu, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::Decoder, ViewKind::FullScreenList, GalaxyLocale::MenuText::Decoder},
  {MenuId::Programmes, MenuEntryId::ProgrammeRfMonitor, CommandId::OpenRfMonitorMenu, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::RfMonitor, ViewKind::FullScreenList, GalaxyLocale::MenuText::RfMonitor},
  // CW Trainer: local WebServer page, encoder paddle and explicit BACK.
  {MenuId::Programmes, MenuEntryId::ProgrammeCwTrainer, CommandId::OpenCwTrainer, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::CwTrainer},
  // HF Bandmonitor: actual MapForHAM, WSPR and Skeds data via serialized network worker.
  {MenuId::Programmes, MenuEntryId::ProgrammeHfBandMonitor, CommandId::OpenHfBandMonitor, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::HfMonitor},
  // FM-DX: existing public radio bandwidth API, cooperative adaptive filter.
  {MenuId::Programmes, MenuEntryId::ProgrammeFmDx, CommandId::OpenFmDx, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "FM-DX"},
  // EiBi ON AIR: actual UTC/Band/Language indexed schedule, user tune.
  {MenuId::Programmes, MenuEntryId::ProgrammeEibiOnAir, CommandId::OpenEibiOnAir, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "EiBi ON AIR"},
  {MenuId::Programmes, MenuEntryId::ProgrammeWeather, CommandId::OpenWeather, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::Weather},
  {MenuId::Programmes, MenuEntryId::ProgrammeMoonCalendar, CommandId::OpenMoonCalendar, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::Moon},
  {MenuId::Programmes, MenuEntryId::ProgrammesBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Main, ViewKind::SpecialFlow, GalaxyLocale::MenuText::BackGerman}
};

// PROGRAMME -> DECODER: FT8 remains an existing Mini_OS implementation.
static const MenuEntryDefinition kDecoderMenuEntries[] = {
  {MenuId::Decoder, MenuEntryId::DecoderBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Programmes, ViewKind::SpecialFlow, GalaxyLocale::MenuText::BackGerman},
  {MenuId::Decoder, MenuEntryId::DecoderFrequencies, CommandId::OpenDecoderFrequencies, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::DecoderFreq},
  {MenuId::Decoder, MenuEntryId::DecoderCw, CommandId::OpenCwDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::CwDecoder},
  {MenuId::Decoder, MenuEntryId::DecoderRtty, CommandId::OpenRttyDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::RttyDecoder},
  {MenuId::Decoder, MenuEntryId::DecoderFt8Original, CommandId::OpenFt8Original, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "FT8 ORIGINAL"},
  // FT8 FFT ist die kurze sichtbare Bezeichnung der zweiten FT8-Engine; Engine-ID bleibt stabil.
  {MenuId::Decoder, MenuEntryId::DecoderFt8Amberwave, CommandId::OpenFt8Amberwave, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "FT8 FFT"},
  {MenuId::Decoder, MenuEntryId::DecoderNavtex, CommandId::OpenNavtexDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "NAVTEX"},
  {MenuId::Decoder, MenuEntryId::DecoderWefax, CommandId::OpenWefaxDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "WEFAX"},
  {MenuId::Decoder, MenuEntryId::DecoderJs8, CommandId::OpenJs8Decoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "JS8 NORMAL"},
  {MenuId::Decoder, MenuEntryId::DecoderPsk31, CommandId::OpenPsk31Decoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "PSK31/63/125"},
  {MenuId::Decoder, MenuEntryId::DecoderHfAprs, CommandId::OpenHfAprsDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "HF APRS / AX.25"},
  {MenuId::Decoder, MenuEntryId::DecoderSstv, CommandId::OpenSstvDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "SSTV / M1 / ROBOT 36"},
  {MenuId::Decoder, MenuEntryId::DecoderOlivia, CommandId::OpenOliviaDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "OLIVIA / CONTESTIA"},
  {MenuId::Decoder, MenuEntryId::DecoderWspr, CommandId::OpenWsprDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "WSPR"},
  {MenuId::Decoder, MenuEntryId::DecoderFeldHell, CommandId::OpenFeldHellDecoder, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "FELD-HELL"}
};

// PROGRAMME -> RF-MONITOR. Existing FM panorama is not proven equivalent.
static const MenuEntryDefinition kRfMonitorMenuEntries[] = {
  // TODO(PORT): Eigenständigen RF-Waterfall portieren; FM-Panorama nicht als Ersatz deklarieren.
  {MenuId::RfMonitor, MenuEntryId::RfWaterfall, CommandId::OpenRfWaterfall, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::RfWaterfall},
  // Signal history: bounded PSRAM ring of actual RadioCore RSSI/SNR snapshots.
  {MenuId::RfMonitor, MenuEntryId::RfSignalHistory, CommandId::OpenRfSignalHistory, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::History},
  // TODO(PORT): RF-Bandmonitor portieren.
  {MenuId::RfMonitor, MenuEntryId::RfBandMonitor, CommandId::OpenRfBandMonitor, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::BandMonitor},
  {MenuId::RfMonitor, MenuEntryId::RfMonitorBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Programmes, ViewKind::SpecialFlow, GalaxyLocale::MenuText::BackGerman}
};

// ATS spectrum list is retained as a distinct reference menu.
// TODO(PORT): Connect this menu only after spectrum semantics are ported.
static const MenuEntryDefinition kSpectrumMenuEntries[] = {
  {MenuId::Spectrum, MenuEntryId::SpectrumVhf, CommandId::OpenVhfSpectrum, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::VhfSpectrum},
  {MenuId::Spectrum, MenuEntryId::SpectrumAllBand, CommandId::OpenAllBandSpectrum, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::FullSpectrum},
  {MenuId::Spectrum, MenuEntryId::SpectrumBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Main, ViewKind::SpecialFlow, GalaxyLocale::MenuText::BackGerman}
};

// Mini_OS layout groups are retained behind the ATS UI LAYOUTS entry.
// SETTINGS: ATS ordering with explicit back, currently supported subset and Galaxy-specific
// functions follow directly as a separate extension block.
static const MenuEntryDefinition kSettingsMenuEntries[] = {
  {MenuId::Settings, MenuEntryId::SettingsBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Main, ViewKind::FullScreenList, GalaxyLocale::MenuText::Back},
  {MenuId::Settings, MenuEntryId::SettingsBrightness, CommandId::SetBrightness, MenuEntryKind::Value, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Brightness},
  {MenuId::Settings, MenuEntryId::SettingsDateTime, CommandId::OpenDateTime, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::DateTime},
  {MenuId::Settings, MenuEntryId::SettingsUtcOffset, CommandId::SetUtcOffset, MenuEntryKind::Value, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::UtcOffset},
  {MenuId::Settings, MenuEntryId::SettingsThemes, CommandId::OpenThemes, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Themes},
  {MenuId::Settings, MenuEntryId::SettingsUiDesigns, CommandId::OpenUiDesigns, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Designs},
  {MenuId::Settings, MenuEntryId::SettingsRdsText, CommandId::SetRdsText, MenuEntryKind::Value, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::RdsText},
  {MenuId::Settings, MenuEntryId::SettingsFmStereo, CommandId::SetFmStereo, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::FmStereo},
  {MenuId::Settings, MenuEntryId::SettingsFmRegion, CommandId::SetFmRegion, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::FmRegion},
  // TODO(PORT): Kalibrierung nur nach Abgleich der unterstützten Hardware-/DSP-Pfade portieren.
  {MenuId::Settings, MenuEntryId::SettingsCalibration, CommandId::Calibrate, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Calibrate},
  {MenuId::Settings, MenuEntryId::SettingsDspPatches, CommandId::OpenDspPatches, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::DspPatches},
  {MenuId::Settings, MenuEntryId::SettingsLoadEibi, CommandId::LoadEibiSchedule, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::LoadEibi},
  // TODO(PORT): Firmware-Updatepfad und Sicherheits-/Rollback-Verhalten separat prüfen.
  {MenuId::Settings, MenuEntryId::SettingsFirmwareUpdate, CommandId::UpdateFirmware, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::UpdateFirmware},
  // TODO(PORT): USB-Port-Konfiguration prüfen und portieren.
  {MenuId::Settings, MenuEntryId::SettingsUsbPort, CommandId::ConfigureUsbPort, MenuEntryKind::Value, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::UsbPort},
  {MenuId::Settings, MenuEntryId::SettingsTcpPort, CommandId::ConfigureTcpPort, MenuEntryKind::Value, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::TcpPort},
  // Ad hoc und HID Central sowie explizites Unpair All implementiert.
  {MenuId::Settings, MenuEntryId::SettingsBluetooth, CommandId::ConfigureBluetooth, MenuEntryKind::Value, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "BLUETOOTH"},
  {MenuId::Settings, MenuEntryId::SettingsWifi, CommandId::OpenWifiSettings, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::Wifi},
  {MenuId::Settings, MenuEntryId::SettingsAbout, CommandId::OpenAbout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, GalaxyLocale::MenuText::About},
  {MenuId::Settings, MenuEntryId::SettingsUsbLogging, CommandId::ToggleUsbLogging, MenuEntryKind::Toggle, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::UsbLogging},

  // Only actual Galaxy extensions; no duplicate settings subcategories.
  {MenuId::Settings, MenuEntryId::SettingsFileManager, CommandId::OpenFileManager, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, GalaxyLocale::MenuText::FileManager},
  {MenuId::Settings, MenuEntryId::SettingsCpuProfile, CommandId::OpenCpuProfile, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, GalaxyLocale::MenuText::CpuProfile}
};

// Compile-time guards for the ATS hierarchy and settings extension boundary.
static_assert(sizeof(kMainMenuEntries) / sizeof(kMainMenuEntries[0]) == 22, "ATS main menu must retain 22 entries");
static_assert(sizeof(kProgrammesMenuEntries) / sizeof(kProgrammesMenuEntries[0]) == 9, "ATS PROGRAMME menu must retain 9 entries");
static_assert(sizeof(kDecoderMenuEntries) / sizeof(kDecoderMenuEntries[0]) == 15, "Decoder menu includes fifteen entries with Feld-Hell");
static_assert(sizeof(kRfMonitorMenuEntries) / sizeof(kRfMonitorMenuEntries[0]) == 4, "ATS RF-MONITOR menu must retain 4 entries");
static_assert(sizeof(kSettingsMenuEntries) / sizeof(kSettingsMenuEntries[0]) == 21, "Settings menu entry count");

template <typename T, size_t N>
inline size_t menuEntryCount(const T (&)[N]) {
  return N;
}

} // namespace MiniOsMenu

#endif // ATS_MINI_OS_MENU_MODEL_DEFINITIONS_H

#ifndef ATS_MINI_OS_MENU_MODEL_DEFINITIONS_H
#define ATS_MINI_OS_MENU_MODEL_DEFINITIONS_H

#include "MenuModelIds.h"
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

// Main menu: exact ATS Mini Dev order (23 entries).
static const MenuEntryDefinition kMainMenuEntries[] = {
  {MenuId::Main, MenuEntryId::MainVolume, CommandId::OpenVolume, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "LAUTSTÄRKE"},
  {MenuId::Main, MenuEntryId::MainKeypad, CommandId::OpenKeypad, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "KEYPAD"},
  {MenuId::Main, MenuEntryId::MainBand, CommandId::OpenBand, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::RadioSidebar, "BAND"},
  {MenuId::Main, MenuEntryId::MainModulation, CommandId::OpenModulation, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::RadioSidebar, "MODULATION"},
  {MenuId::Main, MenuEntryId::MainBfo, CommandId::OpenBfo, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "BFO"},
  {MenuId::Main, MenuEntryId::MainSteps, CommandId::OpenSteps, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::RadioSidebar, "STEPS"},
  {MenuId::Main, MenuEntryId::MainSeek, CommandId::StartSeek, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "SUCHE"},
  {MenuId::Main, MenuEntryId::MainScan, CommandId::OpenScanner, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "SCANNEN"},
  {MenuId::Main, MenuEntryId::MainMemory, CommandId::OpenMemory, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "SPEICHER"},
  {MenuId::Main, MenuEntryId::MainSquelch, CommandId::OpenSquelch, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::RadioSidebar, "RAUSCHSPERRE"},
  {MenuId::Main, MenuEntryId::MainBandwidth, CommandId::OpenBandwidth, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::RadioSidebar, "BANDBREITE"},
  // TODO(PORT): ATS-FREQUENZ-LINE ist nicht mit dem vorhandenen Keypad gleichzusetzen.
  {MenuId::Main, MenuEntryId::MainFrequencyLine, CommandId::OpenFrequencyLine, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "FREQUENZ-LINE"},
  {MenuId::Main, MenuEntryId::MainAgcAttenuation, CommandId::OpenAgcAttenuation, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::RadioSidebar, "AGC/DÄMPFUNG"},
  {MenuId::Main, MenuEntryId::MainAutoVolume, CommandId::OpenAutoVolume, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::RadioSidebar, "AUTO-LAUTSTÄRKE"},
  {MenuId::Main, MenuEntryId::MainSoftMute, CommandId::OpenSoftMute, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::RadioSidebar, "SOFT-MUTE"},
  // TODO(PORT): DUAL RX separat portieren; bestehende Mini_OS-Platzhalter sind kein Funktionsnachweis.
  {MenuId::Main, MenuEntryId::MainDualRx, CommandId::OpenDualRx, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "DUAL RX"},
  // TODO(PORT): VFO A/B-Umschaltung samt Zustands-/Speicherverhalten abgleichen und portieren.
  {MenuId::Main, MenuEntryId::MainVfoAB, CommandId::OpenVfoAB, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::SpecialFlow, "VFO A/B"},
  // TODO(PORT): ATS VHF-Spektrum nicht mit Scanner/Seek gleichsetzen.
  {MenuId::Main, MenuEntryId::MainVhfSpectrum, CommandId::OpenVhfSpectrum, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "VHF SPEKTRUM"},
  // TODO(PORT): Gesamtes Bandspektrum separat portieren.
  {MenuId::Main, MenuEntryId::MainAllBandSpectrum, CommandId::OpenAllBandSpectrum, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "ALL BAND SPEKTRUM"},
  {MenuId::Main, MenuEntryId::MainUiLayouts, CommandId::OpenUiLayouts, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::UiLayouts, ViewKind::FullScreenList, "UI LAYOUTS"},
  {MenuId::Main, MenuEntryId::MainProgrammes, CommandId::OpenProgrammes, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::Programmes, ViewKind::FullScreenList, "PROGRAMME"},
  {MenuId::Main, MenuEntryId::MainSettings, CommandId::OpenSettings, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::Settings, ViewKind::FullScreenList, "EINSTELLUNGEN"},
  {MenuId::Main, MenuEntryId::MainBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Invalid, ViewKind::SpecialFlow, "ZURÜCK"}
};

// PROGRAMME submenu: exact ATS Mini Dev order (9 entries).
static const MenuEntryDefinition kProgrammesMenuEntries[] = {
  {MenuId::Programmes, MenuEntryId::ProgrammeDecoder, CommandId::OpenDecoderMenu, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::Decoder, ViewKind::FullScreenList, "DECODER"},
  {MenuId::Programmes, MenuEntryId::ProgrammeRfMonitor, CommandId::OpenRfMonitorMenu, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::RfMonitor, ViewKind::FullScreenList, "RF-MONITOR"},
  // TODO(PORT): CW Trainer (ATS Morse Remote) nach Mini_OS portieren; Stern markiert die offene Portierung.
  {MenuId::Programmes, MenuEntryId::ProgrammeCwTrainer, CommandId::OpenCwTrainer, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "CW TRAINER *"},
  // TODO(PORT): HF Bandmonitor portieren; nicht mit EiBi-Ladeliste gleichsetzen.
  {MenuId::Programmes, MenuEntryId::ProgrammeHfBandMonitor, CommandId::OpenHfBandMonitor, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "HF BANDMONITOR *"},
  // TODO(PORT): FM-DX Empfangs-/Adaptivfunktion separat portieren.
  {MenuId::Programmes, MenuEntryId::ProgrammeFmDx, CommandId::OpenFmDx, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "FM-DX *"},
  // TODO(PORT): EiBi ON AIR ist ein Stationsbrowser, nicht nur EiBi-Datei laden.
  {MenuId::Programmes, MenuEntryId::ProgrammeEibiOnAir, CommandId::OpenEibiOnAir, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "EiBi ON AIR *"},
  {MenuId::Programmes, MenuEntryId::ProgrammeWeather, CommandId::OpenWeather, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "WETTERBERICHT"},
  {MenuId::Programmes, MenuEntryId::ProgrammeMoonCalendar, CommandId::OpenMoonCalendar, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "MONDKALENDER"},
  {MenuId::Programmes, MenuEntryId::ProgrammesBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Main, ViewKind::SpecialFlow, "ZURÜCK"}
};

// PROGRAMME -> DECODER: FT8 remains an existing Mini_OS implementation.
static const MenuEntryDefinition kDecoderMenuEntries[] = {
  {MenuId::Decoder, MenuEntryId::DecoderBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Programmes, ViewKind::SpecialFlow, "ZURÜCK"},
  {MenuId::Decoder, MenuEntryId::DecoderFrequencies, CommandId::OpenDecoderFrequencies, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "DECODER-FREQUENZEN"},
  {MenuId::Decoder, MenuEntryId::DecoderCw, CommandId::OpenCwDecoder, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "CW-DECODER *"},
  // TODO(PORT): RTTY-Decoder nach ATS portieren.
  {MenuId::Decoder, MenuEntryId::DecoderRtty, CommandId::OpenRttyDecoder, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "RTTY-DECODER *"},
  {MenuId::Decoder, MenuEntryId::DecoderFt8Original, CommandId::OpenFt8Original, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "FT8 ORIGINAL"},
  // FT8 WATERFALL (Amberwave) ist bereits in Mini_OS integriert und gilt als portiert.
  {MenuId::Decoder, MenuEntryId::DecoderFt8Amberwave, CommandId::OpenFt8Amberwave, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ProgramScreen, "FT8 WATERFALL (AMBERWAVE)"},
  // TODO(PORT): NAVTEX/SITOR-B-Decoder nach ATS portieren.
  {MenuId::Decoder, MenuEntryId::DecoderNavtex, CommandId::OpenNavtexDecoder, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "NAVTEX *"}
};

// PROGRAMME -> RF-MONITOR. Existing FM panorama is not proven equivalent.
static const MenuEntryDefinition kRfMonitorMenuEntries[] = {
  // TODO(PORT): Eigenständigen RF-Waterfall portieren; FM-Panorama nicht als Ersatz deklarieren.
  {MenuId::RfMonitor, MenuEntryId::RfWaterfall, CommandId::OpenRfWaterfall, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "RF-WATERFALL *"},
  // TODO(PORT): RF-Signalhistorie portieren.
  {MenuId::RfMonitor, MenuEntryId::RfSignalHistory, CommandId::OpenRfSignalHistory, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "SIGNALHISTORIE *"},
  // TODO(PORT): RF-Bandmonitor portieren.
  {MenuId::RfMonitor, MenuEntryId::RfBandMonitor, CommandId::OpenRfBandMonitor, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "BANDMONITOR *"},
  {MenuId::RfMonitor, MenuEntryId::RfMonitorBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Programmes, ViewKind::SpecialFlow, "ZURÜCK"}
};

// ATS spectrum list is retained as a distinct reference menu.
// TODO(PORT): Connect this menu only after spectrum semantics are ported.
static const MenuEntryDefinition kSpectrumMenuEntries[] = {
  {MenuId::Spectrum, MenuEntryId::SpectrumVhf, CommandId::OpenVhfSpectrum, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "VHF SPEKTRUM"},
  {MenuId::Spectrum, MenuEntryId::SpectrumAllBand, CommandId::OpenAllBandSpectrum, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "GESAMTES BANDSPEKTRUM"},
  {MenuId::Spectrum, MenuEntryId::SpectrumBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Main, ViewKind::SpecialFlow, "ZURÜCK"}
};

// Mini_OS layout groups are retained behind the ATS UI LAYOUTS entry.
static const MenuEntryDefinition kUiLayoutsMenuEntries[] = {
  {MenuId::UiLayouts, MenuEntryId::UiLayoutsFm, CommandId::OpenUiDesigns, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::UiLayoutsFm, ViewKind::FullScreenList, "UKW / FM"},
  {MenuId::UiLayouts, MenuEntryId::UiLayoutsAmKwMwLw, CommandId::OpenUiDesigns, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::UiLayoutsAmKwMwLw, ViewKind::FullScreenList, "LW / MW / KW"},
  {MenuId::UiLayouts, MenuEntryId::UiLayoutsBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Main, ViewKind::SpecialFlow, "ZURÜCK"}
};

// Existing Mini_OS layout choices are represented separately so later routing
// can preserve the current page-14/page-15 selection behavior.
static const MenuEntryDefinition kUiLayoutsFmEntries[] = {
  {MenuId::UiLayoutsFm, MenuEntryId::UiLayoutsFmDabStyle, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "DAB STYLE"},
  {MenuId::UiLayoutsFm, MenuEntryId::UiLayoutsFmTefVersion, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "TEF6686 - FM VERSION"},
  {MenuId::UiLayoutsFm, MenuEntryId::UiLayoutsFmNewsfeed, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "TEF6686 - NEWSFEED"},
  {MenuId::UiLayoutsFm, MenuEntryId::UiLayoutsFmDecoder, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "DECODER"},
  {MenuId::UiLayoutsFm, MenuEntryId::UiLayoutsFmLiveFft, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "LIVE FFT WATERFALL"},
  {MenuId::UiLayoutsFm, MenuEntryId::UiLayoutsFmBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::UiLayouts, ViewKind::SpecialFlow, "ZURÜCK"}
};

static const MenuEntryDefinition kUiLayoutsAmKwMwLwEntries[] = {
  {MenuId::UiLayoutsAmKwMwLw, MenuEntryId::UiLayoutsAmHjb, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "HJB"},
  {MenuId::UiLayoutsAmKwMwLw, MenuEntryId::UiLayoutsAmDecoderWaterfall, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "DECODER / WASSERFALL"},
  {MenuId::UiLayoutsAmKwMwLw, MenuEntryId::UiLayoutsAmTinyRadio, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "TINYRADIO"},
  {MenuId::UiLayoutsAmKwMwLw, MenuEntryId::UiLayoutsAmTefKwMwLw, CommandId::SelectUiLayout, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "TEF6686 - KW/MW/LW"},
  {MenuId::UiLayoutsAmKwMwLw, MenuEntryId::UiLayoutsAmBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::UiLayouts, ViewKind::SpecialFlow, "ZURÜCK"}
};

// SETTINGS: first 22 entries are the exact ATS order. Mini_OS-only
// categories follow as a separate extension block and never enter the main menu.
static const MenuEntryDefinition kSettingsMenuEntries[] = {
  {MenuId::Settings, MenuEntryId::SettingsBrightness, CommandId::SetBrightness, MenuEntryKind::Value, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "HELLIGKEIT"},
  // TODO(PORT): Manuellen Datum-/Zeit-Editor ergänzen; NTP allein ist nicht gleichwertig.
  {MenuId::Settings, MenuEntryId::SettingsDateTime, CommandId::OpenDateTime, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "DATUM-ZEIT"},
  // TODO(PORT): Konfigurierbaren UTC-Offset statt festem Anzeigetext bereitstellen.
  {MenuId::Settings, MenuEntryId::SettingsUtcOffset, CommandId::SetUtcOffset, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "UTC OFFSET"},
  // TODO(PORT): Schlaf-Timer nach ATS-Verhalten ergänzen.
  {MenuId::Settings, MenuEntryId::SettingsSleep, CommandId::SetSleep, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "SCHLAF"},
  // TODO(PORT): Schlafmodus separat ergänzen und Hardwareverhalten prüfen.
  {MenuId::Settings, MenuEntryId::SettingsSleepMode, CommandId::SetSleepMode, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "SCHLAFMODUS"},
  {MenuId::Settings, MenuEntryId::SettingsThemes, CommandId::OpenThemes, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::FullScreenList, "THEMEN"},
  {MenuId::Settings, MenuEntryId::SettingsUiDesigns, CommandId::OpenUiDesigns, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::FullScreenList, "UI DESIGNS"},
  // TODO(PORT): Zoom-Menü-Einstellung ergänzen.
  {MenuId::Settings, MenuEntryId::SettingsMenuZoom, CommandId::SetMenuZoom, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "ZOOM-MENÜ"},
  // TODO(PORT): Scrollrichtung-Einstellung ergänzen.
  {MenuId::Settings, MenuEntryId::SettingsScrollDirection, CommandId::SetScrollDirection, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "SCROLLRICHTUNG"},
  // TODO(PORT): RDS-Radiotext-Anzeige prüfen und ergänzen.
  {MenuId::Settings, MenuEntryId::SettingsRdsText, CommandId::SetRdsText, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "RDS-RADIO TEXT"},
  {MenuId::Settings, MenuEntryId::SettingsFmStereo, CommandId::SetFmStereo, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "UKW STEREO"},
  {MenuId::Settings, MenuEntryId::SettingsFmRegion, CommandId::SetFmRegion, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "UKW REGION"},
  // TODO(PORT): Kalibrierung nur nach Abgleich der unterstützten Hardware-/DSP-Pfade portieren.
  {MenuId::Settings, MenuEntryId::SettingsCalibration, CommandId::Calibrate, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "KALIBRIEREN"},
  {MenuId::Settings, MenuEntryId::SettingsDspPatches, CommandId::OpenDspPatches, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::FullScreenList, "DSP PATCHES"},
  {MenuId::Settings, MenuEntryId::SettingsLoadEibi, CommandId::LoadEibiSchedule, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "LADE EiBi"},
  // TODO(PORT): Firmware-Updatepfad und Sicherheits-/Rollback-Verhalten separat prüfen.
  {MenuId::Settings, MenuEntryId::SettingsFirmwareUpdate, CommandId::UpdateFirmware, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::SpecialFlow, "UPDATE FIRMWARE"},
  // TODO(PORT): USB-Port-Konfiguration prüfen und portieren.
  {MenuId::Settings, MenuEntryId::SettingsUsbPort, CommandId::ConfigureUsbPort, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "USB PORT"},
  // TODO(PORT): TCP-Port-Konfiguration prüfen und portieren.
  {MenuId::Settings, MenuEntryId::SettingsTcpPort, CommandId::ConfigureTcpPort, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "TCP PORT"},
  // TODO(PORT): Bluetooth-Konfiguration prüfen und portieren.
  {MenuId::Settings, MenuEntryId::SettingsBluetooth, CommandId::ConfigureBluetooth, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ParameterPopup, "BLUETOOTH"},
  {MenuId::Settings, MenuEntryId::SettingsWifi, CommandId::OpenWifiSettings, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::FullScreenList, "WLAN-VERBINDUNG"},
  // TODO(PORT): ATS-About-/Versionsansicht ergänzen; keine Lizenz-/Claim-Logik verändern.
  {MenuId::Settings, MenuEntryId::SettingsAbout, CommandId::OpenAbout, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "ÜBER"},
  {MenuId::Settings, MenuEntryId::SettingsDiagnosticLog, CommandId::ToggleDiagnosticLog, MenuEntryKind::Toggle, AvailabilityId::Conditional, MenuId::Invalid, ViewKind::ParameterPopup, "DIAGNOSE-LOG"},

  // Mini_OS extension categories: appended after the complete ATS block.
  {MenuId::Settings, MenuEntryId::SettingsCategoryStorage, CommandId::OpenSettingsStorage, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::SettingsStorage, ViewKind::FullScreenList, "SPEICHER"},
  {MenuId::Settings, MenuEntryId::SettingsCategorySystem, CommandId::OpenSettingsSystem, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::SettingsSystem, ViewKind::FullScreenList, "SYSTEM/LEISTUNG"},
  {MenuId::Settings, MenuEntryId::SettingsCategoryConnection, CommandId::OpenSettingsConnection, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::SettingsConnection, ViewKind::FullScreenList, "VERBINDUNG"},
  {MenuId::Settings, MenuEntryId::SettingsCategoryRadioReception, CommandId::OpenSettingsRadioReception, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::SettingsRadioReception, ViewKind::FullScreenList, "RADIOEMPFANG"},
  {MenuId::Settings, MenuEntryId::SettingsCategoryDiagnostics, CommandId::OpenSettingsDiagnostics, MenuEntryKind::Submenu, AvailabilityId::Implemented, MenuId::SettingsDiagnostics, ViewKind::FullScreenList, "DIAGNOSE"}
};

static const MenuEntryDefinition kSettingsStorageEntries[] = {
  {MenuId::SettingsStorage, MenuEntryId::SettingsStorageFileManager, CommandId::OpenFileManager, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::SpecialFlow, "DATEIMANAGER"},
  {MenuId::SettingsStorage, MenuEntryId::SettingsStorageBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Settings, ViewKind::SpecialFlow, "ZURÜCK"}

};

static const MenuEntryDefinition kSettingsSystemEntries[] = {
  {MenuId::SettingsSystem, MenuEntryId::SettingsSystemCpuProfile, CommandId::OpenCpuProfile, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "CPU-PROFIL"},
  // TODO(PORT): Systeminfo erst nach Prüfung der vorhandenen Telemetrieansicht ergänzen.
  {MenuId::SettingsSystem, MenuEntryId::SettingsSystemInfo, CommandId::OpenSystemInfo, MenuEntryKind::PortPending, AvailabilityId::PortPending, MenuId::Invalid, ViewKind::ProgramScreen, "SYSTEMINFO"},
  {MenuId::SettingsSystem, MenuEntryId::SettingsSystemBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Settings, ViewKind::SpecialFlow, "ZURÜCK"}

};

static const MenuEntryDefinition kSettingsConnectionEntries[] = {
  {MenuId::SettingsConnection, MenuEntryId::SettingsConnectionWifiModes, CommandId::OpenWifiModes, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "WLAN-MODI"},
  {MenuId::SettingsConnection, MenuEntryId::SettingsConnectionNtp, CommandId::OpenNtpSettings, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "ZEITSYNCHRONISATION (NTP)"},
  {MenuId::SettingsConnection, MenuEntryId::SettingsConnectionBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Settings, ViewKind::SpecialFlow, "ZURÜCK"}

};

static const MenuEntryDefinition kSettingsRadioReceptionEntries[] = {
  {MenuId::SettingsRadioReception, MenuEntryId::SettingsRadioRssiSnr, CommandId::OpenRadioReceptionExtras, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "RSSI/SNR"},
  {MenuId::SettingsRadioReception, MenuEntryId::SettingsRadioSquelchExtras, CommandId::OpenRadioReceptionExtras, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "RAUSCHSPERREN-OPTIONEN"},
  {MenuId::SettingsRadioReception, MenuEntryId::SettingsRadioAttenuation, CommandId::OpenRadioReceptionExtras, MenuEntryKind::Command, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "DÄMPFUNG"},
  {MenuId::SettingsRadioReception, MenuEntryId::SettingsRadioReceptionBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Settings, ViewKind::SpecialFlow, "ZURÜCK"}

};

static const MenuEntryDefinition kSettingsDiagnosticsEntries[] = {
  {MenuId::SettingsDiagnostics, MenuEntryId::SettingsDiagnosticsBootLog, CommandId::ToggleBootLog, MenuEntryKind::Toggle, AvailabilityId::Implemented, MenuId::Invalid, ViewKind::ParameterPopup, "BOOT-LOG"},
  {MenuId::SettingsDiagnostics, MenuEntryId::SettingsDiagnosticsBack, CommandId::Back, MenuEntryKind::Back, AvailabilityId::Always, MenuId::Settings, ViewKind::SpecialFlow, "ZURÜCK"}

};

// Compile-time guards for the ATS hierarchy and settings extension boundary.
static_assert(sizeof(kMainMenuEntries) / sizeof(kMainMenuEntries[0]) == 23, "ATS main menu must retain 23 entries");
static_assert(sizeof(kProgrammesMenuEntries) / sizeof(kProgrammesMenuEntries[0]) == 9, "ATS PROGRAMME menu must retain 9 entries");
static_assert(sizeof(kDecoderMenuEntries) / sizeof(kDecoderMenuEntries[0]) == 7, "ATS DECODER menu must retain 7 entries");
static_assert(sizeof(kRfMonitorMenuEntries) / sizeof(kRfMonitorMenuEntries[0]) == 4, "ATS RF-MONITOR menu must retain 4 entries");
static_assert(sizeof(kSettingsMenuEntries) / sizeof(kSettingsMenuEntries[0]) == 27, "Settings must contain 22 ATS entries followed by 5 Mini_OS categories");

template <typename T, size_t N>
inline size_t menuEntryCount(const T (&)[N]) {
  return N;
}

} // namespace MiniOsMenu

#endif // ATS_MINI_OS_MENU_MODEL_DEFINITIONS_H

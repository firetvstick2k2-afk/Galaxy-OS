#ifndef ATS_MINI_OS_MENU_MODEL_IDS_H
#define ATS_MINI_OS_MENU_MODEL_IDS_H

#include <stdint.h>

// Stable, typed identifiers for the ATS-compatible menu model.
//
// These identifiers are deliberately independent from:
// - legacy Mini_OS numeric menuPage values (0..45),
// - ATS CMD_* action values,
// - visible list positions / selection indices.
//
// Keep this header declarative. Runtime routing and legacy-page adapters are
// introduced in later, separately reviewed steps.
namespace MiniOsMenu {

enum class MenuId : uint8_t {
  Invalid = 0x00,
  Main = 0x01,
  Programmes = 0x02,
  Decoder = 0x03,
  RfMonitor = 0x04,
  Spectrum = 0x05,
  UiLayouts = 0x06,
  Settings = 0x07,
  SettingsStorage = 0x08,
  SettingsSystem = 0x09,
  SettingsConnection = 0x0A,
  SettingsRadioReception = 0x0B,
  UiLayoutsFm = 0x0D,
  UiLayoutsAmKwMwLw = 0x0E
};

enum class MenuEntryId : uint16_t {
  None = 0x0000,

  // Main menu: ATS order, stable IDs (not display indices).
  MainVolume = 0x0101,
  MainKeypad = 0x0102,
  MainBand = 0x0103,
  MainModulation = 0x0104,
  MainBfo = 0x0105,
  MainSteps = 0x0106,
  MainSeek = 0x0107,
  MainScan = 0x0108,
  MainMemory = 0x0109,
  MainSquelch = 0x010A,
  MainBandwidth = 0x010B,
  MainFrequencyLine = 0x010C,
  MainAgcAttenuation = 0x010D,
  MainAutoVolume = 0x010E, // Retired/reserved: AUTO-LAUTSTÄRKE/AVC is not in the visible menu.
  MainSoftMute = 0x010F,
  MainDualRx = 0x0110,
  MainVfoAB = 0x0111,
  MainVhfSpectrum = 0x0112,
  MainAllBandSpectrum = 0x0113,
  MainUiLayouts = 0x0114,
  MainProgrammes = 0x0115,
  MainSettings = 0x0116,
  MainBack = 0x0117,

  // PROGRAMME submenu.
  ProgrammeDecoder = 0x0201,
  ProgrammeRfMonitor = 0x0202,
  ProgrammeCwTrainer = 0x0203,
  ProgrammeHfBandMonitor = 0x0204,
  ProgrammeFmDx = 0x0205,
  ProgrammeEibiOnAir = 0x0206,
  ProgrammeWeather = 0x0207,
  ProgrammeMoonCalendar = 0x0208,
  ProgrammesBack = 0x0209,

  // PROGRAMME -> DECODER.
  DecoderBack = 0x0301,
  DecoderFrequencies = 0x0302,
  DecoderCw = 0x0303,
  DecoderRtty = 0x0304,
  DecoderFt8Original = 0x0305,
  DecoderFt8Amberwave = 0x0306,
  DecoderNavtex = 0x0307,
  DecoderWefax = 0x0308,
  DecoderJs8 = 0x0309,
  DecoderPsk31 = 0x030A,
  DecoderHfAprs = 0x030B,
  DecoderSstv = 0x030C,
  DecoderOlivia = 0x030D,
  DecoderWspr = 0x030E,
  DecoderFeldHell = 0x030F,

  // PROGRAMME -> RF-MONITOR.
  RfWaterfall = 0x0401,
  RfSignalHistory = 0x0402,
  RfBandMonitor = 0x0403,
  RfMonitorBack = 0x0404,

  // Spectrum submenu.
  SpectrumVhf = 0x0501,
  SpectrumAllBand = 0x0502,
  SpectrumBack = 0x0503,

  // UI LAYOUTS and retained Mini_OS layout groups.
  UiLayoutsFm = 0x0601,
  UiLayoutsAmKwMwLw = 0x0602,
  UiLayoutsBack = 0x0603,
  UiLayoutsFmDabStyle = 0x0610,
  UiLayoutsFmTefVersion = 0x0611,
  UiLayoutsFmDecoder = 0x0613,
  UiLayoutsFmLiveFft = 0x0614,
  UiLayoutsFmBack = 0x061F,
  UiLayoutsAmHjb = 0x0620,
  UiLayoutsAmDecoderWaterfall = 0x0621,
  UiLayoutsAmTinyRadio = 0x0622,
  UiLayoutsAmTefKwMwLw = 0x0623,
  UiLayoutsAmBack = 0x062F,

  // ATS Settings: stable semantic IDs, independent of visible order.
  SettingsBack = 0x0700,
  SettingsBrightness = 0x0701,
  SettingsDateTime = 0x0702,
  SettingsUtcOffset = 0x0703,
  SettingsThemes = 0x0706,
  SettingsUiDesigns = 0x0707,
  SettingsRdsText = 0x070A,
  SettingsFmStereo = 0x070B,
  SettingsFmRegion = 0x070C,
  SettingsCalibration = 0x070D,
  SettingsDspPatches = 0x070E,
  SettingsLoadEibi = 0x070F,
  SettingsFirmwareUpdate = 0x0710,
  SettingsUsbPort = 0x0711,
  SettingsTcpPort = 0x0712,
  SettingsBluetooth = 0x0713,
  SettingsWifi = 0x0714,
  SettingsAbout = 0x0715,
  SettingsUsbLogging = 0x0716,
  SettingsFileManager = 0x0717,
  SettingsCpuProfile = 0x0718,
  SettingsAttenuation = 0x0719,

  // Mini_OS-only category entries are appended after the exact ATS Settings list.
  SettingsCategoryStorage = 0x0800,
  SettingsStorageFileManager = 0x0801,
  SettingsStorageBack = 0x0802,
  SettingsCategorySystem = 0x0900,
  SettingsSystemCpuProfile = 0x0901,
  SettingsSystemInfo = 0x0902,
  SettingsSystemBack = 0x0903,
  SettingsCategoryConnection = 0x0A00,
  SettingsConnectionWifiModes = 0x0A01,
  SettingsConnectionNtp = 0x0A02,
  SettingsConnectionBack = 0x0A03,
  SettingsCategoryRadioReception = 0x0B00,
  SettingsRadioRssiSnr = 0x0B01,
  SettingsRadioSquelchExtras = 0x0B02,
  SettingsRadioAttenuation = 0x0B03,
  SettingsRadioReceptionBack = 0x0B04,
};

enum class CommandId : uint16_t {
  None = 0x0000,

  // Radio / main-menu actions.
  OpenVolume = 0x1001,
  OpenKeypad = 0x1002,
  OpenBand = 0x1003,
  OpenModulation = 0x1004,
  OpenBfo = 0x1005,
  OpenSteps = 0x1006,
  StartSeek = 0x1007,
  OpenScanner = 0x1008,
  OpenMemory = 0x1009,
  OpenSquelch = 0x100A,
  OpenBandwidth = 0x100B,
  OpenFrequencyLine = 0x100C,
  OpenAgcAttenuation = 0x100D,
  OpenAutoVolume = 0x100E,
  OpenSoftMute = 0x100F,
  OpenDualRx = 0x1010,
  OpenVfoAB = 0x1011,
  OpenVhfSpectrum = 0x1012,
  OpenAllBandSpectrum = 0x1013,
  OpenUiLayouts = 0x1014,
  OpenProgrammes = 0x1015,
  OpenSettings = 0x1016,

  // Programmes and decoder actions. Port-pending commands are identifiers
  // only; they do not imply that the corresponding feature is implemented.
  OpenDecoderMenu = 0x2001,
  OpenRfMonitorMenu = 0x2002,
  OpenCwTrainer = 0x2003,
  OpenHfBandMonitor = 0x2004,
  OpenFmDx = 0x2005,
  OpenEibiOnAir = 0x2006,
  OpenWeather = 0x2007,
  OpenMoonCalendar = 0x2008,
  OpenDecoderFrequencies = 0x2010,
  OpenCwDecoder = 0x2011,
  OpenRttyDecoder = 0x2012,
  OpenFt8Original = 0x2013,
  OpenFt8Amberwave = 0x2014,
  OpenNavtexDecoder = 0x2015,
  OpenWefaxDecoder = 0x2016,
  OpenJs8Decoder = 0x2017,
  OpenPsk31Decoder = 0x2018,
  OpenHfAprsDecoder = 0x2019,
  OpenSstvDecoder = 0x201A,
  OpenOliviaDecoder = 0x201B,
  OpenWsprDecoder = 0x201C,
  OpenFeldHellDecoder = 0x201D,
  OpenRfWaterfall = 0x2020,
  OpenRfSignalHistory = 0x2021,
  OpenRfBandMonitor = 0x2022,

  // Settings actions. Availability is decided by the later adapter layer.
  SetBrightness = 0x3001,
  OpenDateTime = 0x3002,
  SetUtcOffset = 0x3003,
  OpenThemes = 0x3006,
  OpenUiDesigns = 0x3007,
  SetRdsText = 0x300A,
  SetFmStereo = 0x300B,
  SetFmRegion = 0x300C,
  Calibrate = 0x300D,
  OpenDspPatches = 0x300E,
  LoadEibiSchedule = 0x300F,
  UpdateFirmware = 0x3010,
  ConfigureUsbPort = 0x3011,
  ConfigureTcpPort = 0x3012,
  ConfigureBluetooth = 0x3013,
  OpenWifiSettings = 0x3014,
  OpenAbout = 0x3015,
  ToggleUsbLogging = 0x3016,

  // Mini_OS extensions retained under Settings.
  OpenFileManager = 0x4001,
  OpenCpuProfile = 0x4002,
  OpenSystemInfo = 0x4003,
  OpenWifiModes = 0x4004,
  OpenNtpSettings = 0x4005,
  OpenRadioReceptionExtras = 0x4006,
  OpenSettingsStorage = 0x4008,
  OpenSettingsSystem = 0x4009,
  OpenSettingsConnection = 0x400A,
  OpenSettingsRadioReception = 0x400B,
  SelectUiLayout = 0x400D,

  Back = 0x7F00
};

enum class MenuEntryKind : uint8_t {
  Submenu = 0x01,
  Command = 0x02,
  Value = 0x03,
  Toggle = 0x04,
  Back = 0x05,
  PortPending = 0x06
};

enum class ViewKind : uint8_t {
  FullScreenList = 0x01,
  RadioSidebar = 0x02,
  ParameterPopup = 0x03,
  ProgramScreen = 0x04,
  SpecialFlow = 0x05
};

enum class AvailabilityId : uint8_t {
  Always = 0x00,
  Implemented = 0x01,
  PortPending = 0x02,
  Conditional = 0x03
};

} // namespace MiniOsMenu

#endif // ATS_MINI_OS_MENU_MODEL_IDS_H

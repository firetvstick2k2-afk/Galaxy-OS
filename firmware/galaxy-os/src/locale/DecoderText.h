#pragma once
#include "LocaleConfig.h"
#include <cstring>
#if GALAXY_LOCALE == GALAXY_LOCALE_EN
#include "DecoderText_en.h"
#elif GALAXY_LOCALE == GALAXY_LOCALE_IT
#include "DecoderText_it.h"
#elif GALAXY_LOCALE == GALAXY_LOCALE_RU
#include "DecoderText_ru.h"
#else
#include "DecoderText_de.h"
#endif
namespace GalaxyLocale::DecoderText {
inline const char* error(const char* original){
  if(!original||!*original)return original;
#if GALAXY_LOCALE != GALAXY_LOCALE_EN
  if(std::strcmp(original,"AUDIO / WLAN BUSY")==0)return ErrAudioWifi;
  if(std::strcmp(original,"AUDIO INPUT UNAVAILABLE")==0)return ErrAudioInput;
  if(std::strcmp(original,"RADIO RESTORE FAILED")==0)return ErrRadioRestore;
  if(std::strcmp(original,"AUDIO RESTORE FAILED")==0)return ErrAudioRestore;
  if(std::strcmp(original,"PREVIEW AUDIO FAILED")==0)return ErrPreviewAudio;
  if(std::strcmp(original,"VOLUME RESTORE FAILED")==0)return ErrVolumeRestore;
  if(std::strcmp(original,"PREVIEW MUTE FAILED")==0)return ErrPreviewMute;
  if(std::strcmp(original,"RADIO STATE UNAVAILABLE")==0)return ErrRadioState;
  if(std::strcmp(original,"RESTORE MUTE FAILED")==0)return ErrRestoreMute;
  if(std::strcmp(original,"AUDIO OUTPUT FAILED")==0)return ErrAudioOut;
  if(std::strcmp(original,"BFO RESTORE FAILED")==0)return ErrBfoRestore;
  if(std::strcmp(original,"PSRAM / AUDIO UNAVAILABLE")==0)return ErrPsram;
  if(std::strcmp(original,"SLANT SAVE FAILED")==0)return ErrSlant;
  if(std::strcmp(original,"JS8 PSRAM / WORKER FAILED")==0)return ErrJs8Mem;
  if(std::strcmp(original,"JS8 PREPARE FAILED")==0)return ErrJs8Prepare;
  if(std::strcmp(original,"JSC PREPARE TIMEOUT")==0)return ErrJscTimeout;
  if(std::strcmp(original,"WLAN BUSY")==0)return ErrWifiBusy;
  if(std::strcmp(original,"JS8 TUNING FAILED")==0)return ErrJs8Tune;
  if(std::strcmp(original,"JS8 CAPTURE FAILED")==0)return ErrJs8Capture;
  if(std::strcmp(original,"JS8 WORKER BUSY")==0)return ErrJs8Busy;
  if(std::strcmp(original,"JS8 CAPTURE RESTART FAILED")==0)return ErrJs8Restart;
  if(std::strcmp(original,"RECEIVER RESTORE FAILED")==0)return ErrReceiverRestore;
  if(std::strcmp(original,"CW PRESET FAILED")==0)return ErrCWPreset;
  if(std::strcmp(original,"CW PRESET INVALID")==0)return ErrCWInvalid;
  if(std::strcmp(original,"RTTY PRESET FAILED")==0)return ErrRTTYPreset;
  if(std::strcmp(original,"RTTY PRESET INVALID")==0)return ErrRTTYInvalid;
  if(std::strcmp(original,"NAVTEX PRESET FAILED")==0)return ErrNAVTEXPreset;
  if(std::strcmp(original,"NAVTEX PRESET INVALID")==0)return ErrNAVTEXInvalid;
  if(std::strcmp(original,"WEFAX PRESET FAILED")==0)return ErrWEFAXPreset;
  if(std::strcmp(original,"WEFAX PRESET INVALID")==0)return ErrWEFAXInvalid;
  if(std::strcmp(original,"MF EXIT RESTORE FAILED")==0)return ErrMfExit;
  if(std::strcmp(original,"MF PREVIEW RESTORE FAILED")==0)return ErrMfPreview;
  if(std::strcmp(original,"MF BAND RESTORE FAILED")==0)return ErrMfBand;
  if(std::strcmp(original,"MF USB TUNE FAILED")==0)return ErrMfTune;
#endif
  return original;
}
}

#pragma once
#include <Arduino.h>
#include <SI4735.h>
#include "../radio/BandManager.h"
#include "../radio/FmRegionOptions.h"

// Thin adapter: PU2CLR keeps the individual RT buffer-clear helpers protected.
class TunerSI4735 : public SI4735 {
public:
  // AM patch transfer follows the working ATS Mini Dev SI4735-fixed sequence.
  // Unlike loadPatch(), this does not configure the SSB DSP.
  bool loadAMPatch(const uint8_t* content, uint16_t size) {
    if (content) {
      if (size < 24) return false;
      queryLibraryId();
      setPowerUp(ctsIntEnable, 0, 1, currentClockType, 1, currentAudioMode);
      radioPowerUp();
      delay(50);
      const bool ok = downloadPatch(content, size);
      delay(25);
      if (!ok) return false;
    } else {
      powerDown();
      setPowerUp(ctsIntEnable, 0, 0, currentClockType, 1, currentAudioMode);
      radioPowerUp();
    }
    setAvcAmMaxGain(currentAvcAmMaxGain);
    setVolume(volume);
    currentSsbStatus = 0;
    currentFrequencyParams.arg.USBLSB = 0;
    lastMode = 1;
    return true;
  }

  // Native spectrum only: a single, checked TUNE_STATUS transaction.
  // Unlike the upstream getStatus() this never loops on an ERR response.
  bool spectrumTuneStatus(bool acknowledge, si47x_response_status& status) {
    if(Wire.requestFrom(static_cast<uint8_t>(deviceAddress),static_cast<size_t>(1))!=1)return false;
    const int ready=Wire.read();if(ready<0 || !(ready&0x80) || (ready&0x40))return false;
    Wire.beginTransmission(deviceAddress);
    Wire.write(static_cast<uint8_t>(currentTune==FM_TUNE_FREQ?FM_TUNE_STATUS:AM_TUNE_STATUS));
    Wire.write(static_cast<uint8_t>(acknowledge?1:0));
    if(Wire.endTransmission()!=0)return false;
    delay(1);
    if(Wire.requestFrom(static_cast<uint8_t>(deviceAddress),static_cast<size_t>(8))!=8)return false;
    for(uint8_t n=0;n<8;++n){const int b=Wire.read();if(b<0)return false;status.raw[n]=static_cast<uint8_t>(b);}
    return status.resp.CTS&&!status.resp.ERR;
  }
  // TUNE_STATUS confirms the channel, but its metrics may lag behind
  // tuning. Match ATS MiniDev's separate RSQ read for FM and AM/SSB.
  // Keep the scanner's bounded polling/timeout: no library waitToSend loop.
  bool spectrumSignalQuality(si47x_rqs_status& quality) {
    const bool fm=currentTune==FM_TUNE_FREQ;
    if(!fm&&currentTune!=AM_TUNE_FREQ)return false;
    const size_t responseSize=fm?8:6;
    if(Wire.requestFrom(static_cast<uint8_t>(deviceAddress),static_cast<size_t>(1))!=1)return false;
    const int ready=Wire.read();if(ready<0 || !(ready&0x80) || (ready&0x40))return false;
    Wire.beginTransmission(deviceAddress);
    Wire.write(static_cast<uint8_t>(fm?FM_RSQ_STATUS:AM_RSQ_STATUS));
    Wire.write(static_cast<uint8_t>(0)); // preserve interrupts, including STC
    if(Wire.endTransmission()!=0)return false;
    delay(1);
    if(Wire.requestFrom(static_cast<uint8_t>(deviceAddress),responseSize)!=responseSize)return false;
    for(size_t n=0;n<responseSize;++n){const int b=Wire.read();if(b<0)return false;quality.raw[n]=static_cast<uint8_t>(b);}
    return quality.resp.CTS&&!quality.resp.ERR;
  }
  void spectrumSetFrequency(uint16_t frequency){
    const uint16_t previous=maxDelaySetFrequency;
    setMaxDelaySetFrequency(60);setFrequency(frequency);setMaxDelaySetFrequency(previous);
  }
  void clearRadioTextBuffers() {
    clearRdsBuffer2A();
    clearRdsBuffer2B();
  }

  // Read the complete current RDS group already fetched by pollRds().
  // SI4735 2.1.8 getRdsPI() returns only BLOCKAL, so combine both PI bytes here.
  uint16_t currentPiCode() const {
    return static_cast<uint16_t>(
      (static_cast<uint16_t>(currentRdsStatus.resp.BLOCKAH) << 8) |
      currentRdsStatus.resp.BLOCKAL);
  }

  uint8_t currentBlockCError() const {
    return currentRdsStatus.resp.BLEC;
  }

  uint8_t currentBlockDError() const {
    return currentRdsStatus.resp.BLED;
  }

  uint16_t currentBlockC() const {
    return static_cast<uint16_t>(
      (static_cast<uint16_t>(currentRdsStatus.resp.BLOCKCH) << 8) |
      currentRdsStatus.resp.BLOCKCL);
  }

  uint16_t currentBlockB() const {
    return static_cast<uint16_t>(
      (static_cast<uint16_t>(currentRdsStatus.resp.BLOCKBH) << 8) |
      currentRdsStatus.resp.BLOCKBL);
  }

  uint16_t currentBlockD() const {
    return static_cast<uint16_t>(
      (static_cast<uint16_t>(currentRdsStatus.resp.BLOCKDH) << 8) |
      currentRdsStatus.resp.BLOCKDL);
  }

  // Decode RDS group 4A Clock-Time and apply its transmitted local-time offset.
  bool currentRdsClock(uint8_t& hour, uint8_t& minute) {
    if (getRdsGroupType() != 4 || getRdsVersionCode() != 0 ||
        currentBlockCError() >= 3 || currentBlockDError() >= 3) return false;
    const uint16_t blockB = currentBlockB();
    const uint16_t blockC = currentBlockC();
    const uint16_t blockD = currentBlockD();
    const uint32_t mjd = (static_cast<uint32_t>(blockB & 0x0003) << 15) | (blockC >> 1);
    (void)mjd; // Date is not displayed; the transmitted time and offset are used.
    int utcMinutes = static_cast<int>(((blockC & 0x0001) << 4) | (blockD >> 12)) * 60
                   + static_cast<int>((blockD >> 6) & 0x003F);
    if (utcMinutes >= 24 * 60 || ((blockD >> 6) & 0x003F) > 59) return false;
    const int offsetHalfHours = blockD & 0x001F;
    if (offsetHalfHours > 24) return false;
    const int offsetMinutes = offsetHalfHours * 30;
    utcMinutes += (blockD & 0x0020) ? -offsetMinutes : offsetMinutes;
    utcMinutes = (utcMinutes % 1440 + 1440) % 1440;
    hour = static_cast<uint8_t>(utcMinutes / 60);
    minute = static_cast<uint8_t>(utcMinutes % 60);
    return true;
  }
};

struct TunerAudioOutputState {
  bool amplifierEnabled = false;
  bool muted = true;
};

struct TunerRdsData {
  bool received = false;
  bool piValid = false;
  bool ptyValid = false;
  bool stationNameUpdated = false;
  bool radioTextUpdated = false;
  bool clockValid = false;
  uint16_t piCode = 0;
  uint8_t pty = 0;
  uint8_t clockHour = 0;
  uint8_t clockMinute = 0;
  char stationName[9] = {};
  char radioText[65] = {};
};

class TunerDriver {
public:
  bool begin(uint32_t initialFrequencyKHz);
  bool tune(uint32_t frequencyKHz);
  bool setBand(const RadioBandDefinition& band);
  bool setPatchProfile(uint8_t profile);
  uint8_t patchProfile() const;
  bool setModulation(const RadioBandDefinition& band, RadioModulation modulation);
  bool tune(uint32_t frequencyKHz, const RadioBandDefinition& band);
  bool beginSpectrumPoint(uint32_t frequencyKHz);
  bool readSpectrumPoint(uint32_t frequencyKHz,int16_t& rssi,int16_t& snr);
  RadioModulation modulation() const { return modulation_; }
  bool setVolume(uint8_t volume);
  bool captureAudioOutputState(TunerAudioOutputState& state) const;
  bool setAudioOutputState(bool amplifierEnabled, bool muted);
  bool restoreAudioOutputState(const TunerAudioOutputState& state);
  bool setAgcAutomatic(bool automatic);
  bool setAgcManualGain(uint8_t index);
  bool setAttenuationIndex(uint8_t index);
  bool setSquelch(uint8_t threshold, bool useSnr);
  bool setFmRegion(uint8_t region);
  bool setFmStereoMode(uint8_t mode);
  uint8_t attenuationIndex() const { return attenuationIndex_; }
  uint8_t squelchThreshold() const { return squelchThreshold_; }
  bool squelchUsesSnr() const { return squelchUseSnr_; }
  uint8_t fmRegion() const { return fmRegion_; }
  uint8_t fmStereoMode() const { return fmStereoMode_; }
  bool setSoftMuteEnabled(bool enabled);
  bool setSoftMuteAttenuation(uint8_t attenuationDb);
  bool setAvcGain(uint8_t gain);
  bool setBfoOffsetHz(int16_t offsetHz);
  int16_t bfoOffsetHz() const { return bfoOffsetHz_; }
  bool setSsbBandwidthChoice(uint8_t choice);
  uint8_t ssbBandwidthChoice() const { return ssbBandwidthChoice_; }
  bool agcAutomatic() const { return agcAutomatic_; }
  uint8_t agcGainIndex() const { return agcGainIndex_; }
  uint8_t softMuteAttenuationDb() const { return softMuteAttenuationDb_; }
  uint8_t avcGain() const { return avcGain_; }
  bool setBandwidthChoice(uint8_t choice);
  bool setStepKHz(uint16_t stepKHz);
  uint16_t stepKHz() const { return stepKHz_; }
  uint8_t stepChoiceCount() const;
  uint8_t stepChoice() const;
  uint8_t bandwidthChoice() const { return bandwidthChoice_; }
  uint8_t bandwidthChoiceCount() const;
  uint8_t volume() const { return volume_; }
  uint32_t frequencyKHz() const;
  void refreshSignalQuality();
  bool pollRds(TunerRdsData& out);
  int16_t rssi() const;
  int16_t snr() const;
  bool stereo() const;
  bool ready() const { return ready_; }
private:
  static constexpr uint8_t kRadioLdoPin = 15;
  static constexpr uint8_t kRadioResetPin = 16;
  static constexpr uint32_t kMinFrequencyKHz = 64000;
  static constexpr uint32_t kMaxFrequencyKHz = 108000;
  TunerSI4735 radio_;
  bool ready_ = false;
  bool ssbPatchLoaded_ = false;
  bool amPatchLoaded_ = false;
  bool amPatchRestorePending_ = false;
  uint8_t volume_ = 25;
  bool agcAutomatic_ = true;
  uint8_t agcGainIndex_ = 20;
  uint8_t attenuationIndex_ = 0;
  uint8_t squelchThreshold_ = 0;
  bool squelchUseSnr_ = false;
  bool squelchMuted_ = false;
  uint8_t fmRegion_ = FmRegionOptions::kDefault;
  uint8_t fmStereoMode_ = 0;
  bool softMuteEnabled_ = true;
  uint8_t softMuteAttenuationDb_ = 8;
  uint8_t avcGain_ = 90;
  int16_t bfoOffsetHz_ = 0;
  uint8_t ssbBandwidthChoice_ = 4;
  uint8_t bandwidthChoice_ = 0;
  uint16_t lastPiCode_ = 0;
  RadioModulation modulation_ = RadioModulation::FM;
  uint32_t minimumFrequencyKHz_ = FmRegionOptions::at(FmRegionOptions::kDefault).lowKHz;
  uint32_t maximumFrequencyKHz_ = 108000;
  uint16_t stepKHz_ = 100;
};

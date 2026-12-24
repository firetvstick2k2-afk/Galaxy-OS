#pragma once
#include <stdint.h>
namespace AtsLayouts {
// Read-only projection of already available services; no hardware commands
// are issued by a layout. All UI input remains in the Galaxy sketch.
struct State {
 const char* stepLabel="--"; const char* bandwidthLabel="--";
 uint8_t volume=0,agcGain=0,attenuation=0,softMute=0,avc=0,fmStereoMode=0;
 uint8_t wifiMode=0,rdsMode=0,physArea=0;
 bool fastTuneActive=false;
 bool quickWaterfallAvailable=false,quickWaterfallSpeed=false;
 bool agcAuto=true,muted=false,wifiActive=false,wifiApActive=false,savePending=false,physEditing=false,seekSchedule=false,themePreview=false,eibiDownloading=false;
};
}

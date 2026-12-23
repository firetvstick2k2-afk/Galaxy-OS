#pragma once
#include "VfoRecord.h"
#include <stddef.h>
namespace NativeSpectrum {
constexpr uint16_t kMaxPoints=201,kMaxVhfPoints=441;
constexpr uint8_t kMissing=255;
constexpr uint16_t kAllSteps[]={5,10,25,50,100,250,500,1000};
struct Plan {
  uint32_t first=0,last=0;
  uint16_t step=0,count=0;
  uint32_t frequency(uint16_t i)const{return first+static_cast<uint32_t>(step)*i;}
};
inline Plan plan(VfoRecord::Bounds bounds,uint32_t first,uint32_t last,uint16_t step,bool vhf){
  if(!step||!VfoRecord::contains(bounds,first)||!VfoRecord::contains(bounds,last)||last<=first||
     (last-first)%step||step%bounds.quantum||
     (vhf?step!=100:(last-first)>1000))return {};
  const uint32_t count=(last-first)/step+1;
  if(count>(vhf?kMaxVhfPoints:kMaxPoints))return {};
  return {first,last,step,static_cast<uint16_t>(count)};
}
struct Point {uint8_t rssi=kMissing,snr=kMissing;};
inline uint16_t peak(const Point* data,uint16_t count,uint16_t selected,int8_t direction){
  if(!data||count<2||!direction)return selected;
  if(selected>=count)selected=0;
  uint8_t lo=kMissing,hi=0;
  for(uint16_t n=0;n<count;++n)if(data[n].rssi!=kMissing){
    if(data[n].rssi<lo)lo=data[n].rssi;if(data[n].rssi>hi)hi=data[n].rssi;
  }
  if(lo==kMissing)return selected;
  const uint8_t threshold=lo+(hi-lo)*5/100;
  int i=selected,best=-1;uint8_t bestR=0;
  for(uint16_t n=0;n<count-1;++n){
    i=(i+count+(direction>0?1:-1))%count;
    const auto value=data[i].rssi;if(value==kMissing)continue;
    if(i>0&&i<count-1&&data[i-1].rssi!=kMissing&&data[i+1].rssi!=kMissing&&
       value>=threshold&&value>=data[i-1].rssi&&value>data[i+1].rssi)return static_cast<uint16_t>(i);
    if(best<0||value>bestR){best=i;bestR=value;}
  }
  return best<0?selected:static_cast<uint16_t>(best);
}
inline uint16_t midpoint(const Point* points,uint16_t count){
  if(!points||!count)return 0;
  const uint16_t mid=count/2;
  for(uint16_t offset=0;offset<count;++offset){
    if(mid+offset<count&&points[mid+offset].rssi!=kMissing)return mid+offset;
    if(offset<=mid&&points[mid-offset].rssi!=kMissing)return mid-offset;
  }
  return mid;
}
}

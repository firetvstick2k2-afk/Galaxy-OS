#pragma once
#include "FeldHellDecoder.h"
namespace feldhell {
inline constexpr uint16_t kRasterColumns=144;
struct RasterColumn{
  Column pixels{};
  bool discontinuity=false;
};
class Raster {
public:
  void clear(){head_=count_=0;}
  uint16_t count()const{return count_;}
  const RasterColumn* at(uint16_t index)const{
    return index<count_?&columns_[(head_+kRasterColumns-count_+index)%kRasterColumns]:nullptr;
  }
  void append(const Column& column){push({column,false});}
  void markGap(){
    // A gap is an explicit separator, never a synthetic column of text.
    if(count_&&!at(count_-1)->discontinuity)push({{},true});
  }
private:
  void push(const RasterColumn& column){
    columns_[head_]=column;head_=(head_+1)%kRasterColumns;
    if(count_<kRasterColumns)++count_;
  }
  RasterColumn columns_[kRasterColumns]{};
  uint16_t head_=0,count_=0;
};
static_assert(sizeof(Raster)<=2304,"Feld-Hell bounded rolling raster");
}

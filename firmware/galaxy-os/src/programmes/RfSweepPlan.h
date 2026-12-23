/* Adapted RF span/point mapping and display concept from ATS MiniDev
 * ats-mini/RfMonitor.cpp, f018c5181657a5199d897a88bc505a9ba48509d3.
 * MIT License, Copyright (c) 2025 ESP32-SI4732 Radio.
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#pragma once
#include <stdint.h>

namespace RfSweep {
constexpr uint16_t kWidth=300,kHeight=96,kMaxPoints=120;
constexpr uint8_t kEmpty=255;
struct Plan {
  uint32_t first=0,step=0,last=0;
  uint16_t count=0;
  uint32_t frequency(uint16_t i) const {return first+uint32_t(i<count?i:count?count-1:0)*step;}
};
inline uint16_t pointsFor(uint8_t speed,bool band) {
  constexpr uint16_t points[]={120,80,40,20};
  const uint16_t n=points[speed<4?speed:0];
  return band&&n>80?80:n;
}
inline uint32_t spanFor(bool fm,uint8_t span) {
  return (fm?1000UL:25UL)<<(span<3?span:1);
}
// All points are on the hardware frequency unit; never leave the selected band.
inline Plan makePlan(uint32_t low,uint32_t high,uint32_t center,uint32_t span,
                     uint16_t limit,uint32_t unit) {
  Plan out{};
  if(!unit||limit<2||high<=low)return out;
  low=((low+unit-1)/unit)*unit;high=(high/unit)*unit;
  if(high<=low)return out;
  uint32_t desired=high-low;
  if(desired>span)desired=span;
  if(desired<unit)return out;
  const uint32_t groups=(desired+(uint32_t(limit)-1)*unit-1)/((uint32_t(limit)-1)*unit);
  uint32_t step=(groups?groups:1)*unit;
  uint32_t n=desired/step+1;
  if(n<2){step=unit;n=2;}
  if(n>limit)n=limit;
  const uint32_t actual=(n-1)*step;
  int64_t first=int64_t(center)-actual/2;
  if(first<int64_t(low))first=low;
  if(first>int64_t(high)-actual)first=high-actual;
  first=((first+unit-1)/unit)*unit;
  if(first+actual>high)first-=unit;
  out.first=uint32_t(first);out.step=step;out.count=uint16_t(n);out.last=out.first+actual;
  return out;
}
inline uint16_t nearest(const Plan& p,uint32_t freq) {
  if(!p.count||!p.step||freq<=p.first)return 0;
  if(freq>=p.last)return p.count-1;
  const uint32_t n=(freq-p.first+p.step/2)/p.step;
  return uint16_t(n<p.count?n:p.count-1);
}
inline uint16_t pixelSample(uint16_t pixel,uint16_t pixels,uint16_t count) {
  if(pixels<2||count<2)return 0;
  return uint16_t((uint32_t(pixel<pixels?pixel:pixels-1)*(count-1)+(pixels-1)/2)/(pixels-1));
}
}

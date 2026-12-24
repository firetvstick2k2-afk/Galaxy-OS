// Independently inferred mathematical parity relations, sorted lexicographically.
// Derived solely from observable numeric reference codewords (no upstream
// source/array copied), with two independent derivations and real WAV checks.
// See docs/JS8_RX_IMPLEMENTATION.md and test fixture provenance.
#include "Js8NormalFec.h"
#if (defined(GALAXY_JS8_RX_HOST_TEST) && GALAXY_JS8_RX_HOST_TEST) || defined(ARDUINO_ARCH_ESP32)
#include <algorithm>
#include <cmath>

namespace {
constexpr uint16_t offsets[]={
  0, 6, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66,
  73, 79, 84, 89, 95, 101, 107, 113, 119, 125, 131, 137,
  143, 149, 155, 161, 167, 173, 179, 185, 191, 197, 203, 209,
  214, 220, 226, 232, 238, 245, 251, 257, 263, 269, 275, 281,
  287, 293, 299, 305, 311, 317, 323, 329, 335, 341, 347, 353,
  359, 365, 371, 377, 383, 390, 396, 402, 408, 414, 420, 426,
  432, 438, 444, 450, 456, 462, 468, 474, 480, 487, 493, 498,
  504, 510, 516, 522
};
constexpr uint16_t nodes[]={
  0, 29, 59, 88, 117, 146,
  0, 31, 76, 104, 135, 163,
  0, 35, 81, 107, 126, 173,
  1, 30, 60, 89, 118, 146,
  1, 33, 63, 92, 121, 149,
  1, 56, 62, 102, 137, 156,
  2, 31, 61, 90, 119, 147,
  2, 47, 62, 106, 123, 166,
  2, 53, 69, 100, 139, 169,
  3, 32, 62, 91, 120, 148,
  3, 50, 75, 114, 126, 167,
  3, 58, 71, 113, 118, 162, 172,
  4, 32, 64, 93, 122, 147,
  4, 43, 77, 108, 140,
  4, 52, 80, 104, 139,
  5, 31, 86, 103, 144, 168,
  5, 33, 65, 94, 123, 150,
  5, 50, 66, 110, 133, 154,
  6, 29, 71, 109, 142, 150,
  6, 34, 66, 95, 119, 151,
  6, 54, 82, 100, 130, 167,
  7, 35, 67, 96, 124, 152,
  7, 36, 64, 101, 128, 169,
  7, 51, 82, 110, 117, 165,
  8, 36, 68, 97, 125, 151,
  8, 49, 58, 92, 127, 163,
  8, 53, 83, 89, 140, 168,
  9, 32, 59, 94, 127, 155,
  9, 37, 69, 98, 126, 153,
  9, 45, 68, 102, 135, 164,
  10, 38, 70, 99, 125, 154,
  10, 47, 80, 88, 145, 168,
  10, 51, 65, 87, 118, 147,
  11, 37, 76, 101, 133, 162,
  11, 39, 60, 100, 127, 144,
  11, 55, 83, 87, 138,
  12, 40, 71, 96, 125, 156,
  12, 41, 72, 89, 128, 155,
  12, 55, 61, 110, 145, 170,
  13, 38, 73, 98, 129, 157,
  13, 40, 86, 107, 116, 148, 169,
  13, 56, 57, 108, 119, 165,
  14, 29, 85, 114, 122, 149,
  14, 42, 74, 101, 130, 158,
  14, 57, 87, 111, 120, 163,
  15, 42, 70, 102, 117, 159,
  15, 44, 86, 113, 124, 171,
  15, 49, 81, 90, 128, 157,
  16, 30, 81, 112, 120, 160,
  16, 43, 75, 97, 129, 155,
  16, 54, 61, 115, 124, 153,
  17, 41, 79, 108, 138, 153,
  17, 44, 59, 95, 131, 160,
  17, 48, 73, 96, 114, 166,
  18, 38, 84, 113, 138, 149,
  18, 45, 72, 82, 132, 161,
  18, 46, 77, 103, 134, 146,
  19, 39, 67, 116, 140, 159,
  19, 44, 75, 111, 139, 156,
  19, 47, 72, 105, 122, 162,
  20, 35, 63, 91, 129, 158,
  20, 40, 78, 106, 136, 164,
  20, 52, 83, 112, 137, 167,
  21, 41, 65, 107, 137, 151,
  21, 43, 74, 106, 132, 154, 171,
  21, 53, 84, 109, 135, 160,
  22, 34, 74, 112, 144, 152,
  22, 45, 63, 90, 143, 172,
  22, 48, 80, 109, 134, 165,
  23, 34, 76, 99, 121, 161,
  23, 49, 77, 105, 142, 148,
  23, 56, 67, 94, 136, 141,
  24, 39, 84, 93, 123, 158,
  24, 50, 78, 88, 121, 157,
  24, 57, 68, 115, 142, 173,
  25, 36, 79, 104, 143, 150,
  25, 37, 78, 111, 134, 170,
  25, 54, 70, 92, 141, 166,
  26, 33, 73, 105, 130, 164,
  26, 46, 85, 97, 133, 152,
  26, 55, 64, 95, 132, 159, 173,
  27, 30, 85, 99, 116, 170,
  27, 48, 58, 93, 136,
  27, 51, 69, 103, 131, 143,
  28, 42, 60, 115, 131, 161,
  28, 46, 79, 91, 145, 171,
  28, 52, 66, 98, 141, 172
};
static_assert(sizeof(offsets)/sizeof(offsets[0])==88,"87 checks");
static_assert(sizeof(nodes)/sizeof(nodes[0])==522,"174 variables times 3");
constexpr Js8SparseLdpc::Graph graph{offsets,nodes,174,87,522};
constexpr size_t nbits=Js8NormalCrc12::kCodewordBits;
constexpr uint8_t maxIterations=30;

bool verify(const uint8_t* bits,Js8NormalFec::Result& out){
  if(!Js8NormalFec::syndrome(bits,nbits,out.unsatisfiedChecks))return false;
  out.parityPassed=out.unsatisfiedChecks==0;
  if(!out.parityPassed)return false;
  out.crcPassed=Js8NormalCrc12::extractAndVerify(bits,nbits,out.payload,out.flags);
  out.verified=out.crcPassed;
  return out.verified;
}
}
bool Js8NormalFec::syndrome(const uint8_t* bits,size_t count,uint16_t& failures){
  failures=87;
  if(!bits||count!=nbits)return false;
  for(size_t i=0;i<count;++i)if(bits[i]>1)return false;
  failures=0;
  for(size_t check=0;check<graph.checkCount;++check){
    uint8_t parity=0;
    for(size_t i=offsets[check];i<offsets[check+1];++i)parity^=bits[nodes[i]];
    if(parity)++failures;
  }
  return true;
}
bool Js8NormalFec::decode(const float* llr,size_t count,Workspace& w,Result& out){
  out=Result{};
  if(!llr||count!=nbits)return false;
  float sum=0;
  for(size_t i=0;i<count;++i){
    if(!std::isfinite(llr[i]))return false;
    w.boundedLlr[i]=std::clamp(llr[i],-20.0f,20.0f);
    sum+=std::fabs(w.boundedLlr[i]);
    w.bits[i]=w.boundedLlr[i]<0.0f?1:0;
  }
  if(sum<=0.0f)return true;
  if(verify(w.bits,out))return true; // fast path only if BOTH parity and CRC agree
  out=Result{};
  Js8SparseLdpc::Result ldpc{};
  if(!Js8SparseLdpc::decode(graph,w.boundedLlr,maxIterations,w.ldpc,w.bits,ldpc))return false;
  out.iterations=ldpc.iterations;
  for(size_t i=0;i<count;++i)if(w.bits[i]!=(w.boundedLlr[i]<0.0f?1:0))++out.changedBits;
  verify(w.bits,out);
  return true; // performed; verified is the only success gate for message output
}
#endif

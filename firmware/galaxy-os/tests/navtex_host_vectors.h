#pragma once
// Adapted from ATS MiniDev tools/navtex_test.cpp (MIT; see decoder license).
// Host test of the NAVTEX decoder (ats-mini/NavtexDecoder.cpp on the demodulator of RttyDecoder.cpp)
// with a generated SITOR-B signal at 6 kHz with white noise. Build and run:
//   g++ -O2 -std=c++17 -Iats-mini/src/navtex -Iats-mini/src/rtty tools/navtex_test.cpp ats-mini/src/navtex/NavtexDecoder.cpp ats-mini/src/rtty/RttyDecoder.cpp -o /tmp/navtex_test
//   /tmp/navtex_test                    the tests
//   /tmp/navtex_test write out.wav      the generated test message as a 16-bit mono WAV
//   /tmp/navtex_test decode in.wav      decode a 6 kHz 16-bit mono WAV (a recording of the radio)
// SNR is signal power over noise power in a 2.5 kHz bandwidth.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>
#include "../src/digital/navtex/NavtexDecoder.cpp"

namespace NavtexHostRegression {
static const int FS = 6000;
static const double PI2 = 6.283185307179586;
static std::mt19937 rng(1);

// CCIR 476, written again here (as the bit strings B/Y of ITU-R M.476, first bit first) so that a
// wrong table in the decoder cannot pass
struct Key { char letter, figure; const char *by; };
static const Key KEYS[] = {
  {'A','-',"BBBYYYB"}, {'B','?',"YBYYBBB"}, {'C',':',"BYBBBYY"}, {'D','$',"BBYYBYB"}, {'E','3',"YBBYBYB"},
  {'F','!',"BBYBBYY"}, {'G','&',"BYBYBBY"}, {'H','#',"BYYBYBB"}, {'I','8',"BYBBYYB"}, {'J',0,"BBBYBYY"},
  {'K','(',"YBBBBYY"}, {'L',')',"BYBYYBB"}, {'M','.',"BYYBBBY"}, {'N',',',"BYYBBYB"}, {'O','9',"BYYYBBB"},
  {'P','0',"BYBBYBY"}, {'Q','1',"YBBBYBY"}, {'R','4',"BYBYBYB"}, {'S','\'',"BBYBYYB"}, {'T','5',"YYBYBBB"},
  {'U','7',"YBBBYYB"}, {'V','=',"YYBBBBY"}, {'W','2',"BBBYYBY"}, {'X','/',"YBYBBBY"}, {'Y','6',"BBYBYBY"},
  {'Z','+',"BBYYYBB"} };
static const char *CR = "YYYBBBB", *LF = "YYBBYBB", *LTRS = "YBYBBYB", *FIGS = "YBBYBBY",
                  *SPACE = "YYBBBYB", *ALPHA = "BBBBYYY", *RQ = "YBBYYBB";

// The character codes of a text, with the shifts
static std::vector<const char *> encode(const std::string &text)
{
  std::vector<const char *> out = { LTRS };
  bool figs = false;
  for (char c : text) {
    if (c == ' ') { out.push_back(SPACE); continue; }
    if (c == '\n') { out.push_back(CR); out.push_back(LF); continue; }
    for (const Key &k : KEYS) {
      if (k.letter != c && k.figure != c) continue;
      bool f = k.figure == c;
      if (f != figs) { out.push_back(f ? FIGS : LTRS); figs = f; }
      out.push_back(k.by);
      break;
    }
  }
  return out;
}

// Collective B-mode: the DX and RX slots alternate, the RX copy follows five slots later
static std::string stream(const std::string &text, int phasingPairs)
{
  std::vector<const char *> chars = encode(text), dx(phasingPairs, RQ);
  dx.insert(dx.end(), chars.begin(), chars.end());
  for (int i = 0; i < 3; i++) dx.push_back(ALPHA);           // End of emission
  std::vector<const char *> slot(2 * dx.size() + 6, ALPHA);
  for (size_t i = 0; i < dx.size(); i++) {
    slot[2 * i] = dx[i];
    slot[2 * i + 5] = (int)i < phasingPairs ? ALPHA : dx[i];
  }
  std::string bits;
  for (const char *s : slot) bits += s;
  return bits;
}

struct Case {
  double centre = 1000, snr = 10, skipSec = 0, clockPpm = 0;
  bool inverted = false;
  double burstEvery = 0, burstSec = 0;      // Signal drops (fading), the noise stays
  double spur = 0;                          // Two steady tones at 400 and 570 Hz, times the signal
};

static std::vector<int16_t> modulate(const std::string &bits, const Case &c, double amp = 6000)
{
  double sigma = amp / sqrt(2.0) * pow(10.0, -c.snr / 20) * sqrt(3.0 / 2.5);
  std::normal_distribution<double> noise(0, sigma);
  std::vector<int16_t> out;
  double phase = 0, perBit = FS / 100.0 * (1 + c.clockPpm * 1e-6);
  size_t lead = FS, total = lead + (size_t)(bits.size() * perBit) + 2 * FS;
  for (size_t i = 0; i < total; i++) {
    double x = noise(rng) + c.spur * amp * (sin(PI2 * 400 * i / FS) + sin(PI2 * 570 * i / FS));
    if (i >= lead) {
      size_t b = (size_t)((i - lead) / perBit);
      if (b < bits.size()) {
        bool high = (bits[b] == 'B') != c.inverted;
        phase += PI2 * (c.centre + (high ? 85 : -85)) / FS;
        double t = (double)(i - lead) / FS;
        bool faded = c.burstEvery > 0 && fmod(t, c.burstEvery) > c.burstEvery - c.burstSec;
        if (!faded) x += amp * sin(phase);
      }
    }
    out.push_back((int16_t)std::max(-32767.0, std::min(32767.0, x)));
  }
  out.erase(out.begin(), out.begin() + std::min(out.size(), (size_t)(c.skipSec * FS)));
  return out;
}

static rtty::Decoder demod;
static navtex::Decoder nav;

static std::string decode(const std::vector<int16_t> &pcm)
{
  std::string got;
  nav.onChar = [](void *ctx, char ch) { *(std::string *)ctx += ch; };
  nav.ctx = &got;
  nav.reset();
  const int low = navtex::CENTER_HZ - rtty::DEFAULT_SHIFT_HZ / 2;
  demod.configure(navtex::SAMPLES_PER_BIT,low,navtex::CENTER_HZ-navtex::SEARCH_HZ,navtex::CENTER_HZ+navtex::SEARCH_HZ,170);
  demod.onSoft = [](void *, float v) { nav.sample(v); };
  demod.reset();
  for (size_t i = 0; i < pcm.size(); i += 300)
    demod.process(pcm.data() + i, std::min<size_t>(300, pcm.size() - i));
  return got;
}

static int editDistance(const std::string &a, const std::string &b)
{
  std::vector<int> row(b.size() + 1);
  for (size_t j = 0; j <= b.size(); j++) row[j] = j;
  for (size_t i = 1; i <= a.size(); i++) {
    int diag = row[0]++;
    for (size_t j = 1; j <= b.size(); j++) {
      int next = std::min({ row[j] + 1, row[j - 1] + 1, diag + (a[i - 1] != b[j - 1]) });
      diag = row[j];
      row[j] = next;
    }
  }
  return row[b.size()];
}

// Errors of the part of `want` that matches best: text before and after does not count
static int innerDistance(const std::string &want, const std::string &got)
{
  std::vector<int> row(got.size() + 1, 0);
  for (size_t i = 1; i <= want.size(); i++) {
    int diag = row[0]++;
    for (size_t j = 1; j <= got.size(); j++) {
      int next = std::min({ row[j] + 1, row[j - 1] + 1, diag + (want[i - 1] != got[j - 1]) });
      diag = row[j];
      row[j] = next;
    }
  }
  return *std::min_element(row.begin(), row.end());
}

static const std::string MESSAGE =
  "ZCZC XE42\n301200 UTC NOV 26\nWEATHER FORECAST FOR THE EASTERN SEA:\nWIND NE 6-7, GUSTS 8. SEA ROUGH "
  "(3.0 TO 4.0 M).\nVISIBILITY 4/10 KM. QUICK BROWN FOX = 0123456789 + ?'\nNNNN\n";


static void run(){
  // Three deterministic vectors of the actual service's demodulator and
  // CCIR-476/FEC decoder; original ATS generator, no live RF claims.
  const Case cases[]={ {1000,20}, {1000,5,0,0,true}, {1000,0} };
  for(const auto& item:cases){
    const std::string got=decode(modulate(stream(MESSAGE,50),item));
    const auto& header=nav.header();
    const int errors=innerDistance(MESSAGE.substr(0,MESSAGE.size()-1),got);
    printf("NAVTEX %.0f dB %s: errors %d, station %c type %c serial %u open %u\n",item.snr,item.inverted?"INVERTED":"NORMAL",errors,header.station,header.type,unsigned(header.serial),unsigned(header.open));
    assert(errors==0&&header.station=='X'&&header.type=='E'&&header.serial==42&&!header.open);
  }
}
}

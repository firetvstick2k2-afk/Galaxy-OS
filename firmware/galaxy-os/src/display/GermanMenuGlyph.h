#pragma once
#include <stdint.h>
#include <stddef.h>

// LovyanGFX's small digital fonts lack some German glyphs. Decode German
// UTF-8 once, identically for measurement, clipping and drawing. Unknown
// characters consume one whole valid UTF-8 codepoint instead of stray bytes.
namespace GermanMenuGlyph {
struct Glyph { char base; uint8_t bytes; uint8_t repeat; bool umlaut; };
inline Glyph next(const char* text) {
  if(!text || !*text) return {'\0',0,0,false};
  const uint8_t first=static_cast<uint8_t>(*text);
  if(first<0x80) return {*text,1,1,false};
  if(first==0xC3 && text[1]) {
    switch(static_cast<uint8_t>(text[1])){
      case 0x84:return {'A',2,1,true};
      case 0x96:return {'O',2,1,true};
      case 0x9C:return {'U',2,1,true};
      case 0xA4:return {'a',2,1,true};
      case 0xB6:return {'o',2,1,true};
      case 0xBC:return {'u',2,1,true};
      case 0x9F:return {'s',2,2,false}; // ATS digital type renders sharp-s as ss
    }
  }
  const uint8_t expected=(first>=0xC2&&first<=0xDF)?2:
    ((first>=0xE0&&first<=0xEF)?3:((first>=0xF0&&first<=0xF4)?4:1));
  uint8_t bytes=1;
  while(bytes<expected && text[bytes] && (static_cast<uint8_t>(text[bytes])&0xC0)==0x80)++bytes;
  return {'?',bytes,1,false};
}
}

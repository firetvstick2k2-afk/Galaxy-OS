#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// The eight ATS MiniDev display modes use the same flags and PTY/kRbds
// tables. Mode 0 preserves Galaxy OS's previous PS/RT/CT presentation.
// This module is presentation-only; the radio/RDS service keeps raw data.
namespace RdsViewOptions {
constexpr uint8_t kPs=1, kCt=2, kPi=4, kRt=8, kPt=16, kRbds=32;
constexpr uint8_t kDefault=0;
constexpr uint8_t kFlags[]={kPs|kCt|kRt,kPs,kPs|kCt,kPs|kPi,kPs|kPi|kCt,
  kPs|kPi|kRt|kPt,kPs|kPi|kRt|kPt|kRbds,kPs|kPi|kRt|kPt|kCt,kPs|kPi|kRt|kPt|kCt|kRbds};
constexpr uint8_t kModeCount=sizeof(kFlags)/sizeof(kFlags[0]);
inline bool valid(uint8_t mode){ return mode<kModeCount; }
inline uint8_t flags(uint8_t mode){ return kFlags[valid(mode)?mode:kDefault]; }

inline const char* programType(uint8_t type,bool us) {
  // ATS MiniDev Station.cpp, RDS and US RBDS programme-type tables.
  static const char* const eu[]={
    "", "News", "Current Affairs", "Information", "Sport", "Education", "Drama", "Culture",
    "Science", "Varied", "Pop Music", "Rock Music", "Easy Listening", "Light Classical", "Serious Classical", "Other Music",
    "Weather", "Finance", "Children's Program", "Social Affairs", "Religion", "Phone-In", "Travel", "Leisure",
    "Jazz Music", "Country Music", "National Music", "Oldies Music", "Folk Music", "Documentary", "TEST", "! ALERT !"
  };
  static const char* const rbds[]={
    "", "News", "Information", "Sports", "Talk", "Rock", "Classic Rock", "Adult Hits",
    "Soft Rock", "Top 40", "Country", "Oldies", "Soft Music", "Nostalgia", "Jazz", "Classical",
    "R & B", "Soft R & B", "Foreign Language", "Religious Music", "Religious Talk", "Personality", "Public", "College",
    "Spanish Talk", "Spanish Music", "Hip Hop", "", "", "Weather", "TEST", "! ALERT !"
  };
  return type<32?(us?rbds[type]:eu[type]):"";
}

// Use the existing radio-text area of each compatible layout without
// moving the user's tested frequency, meter, kPs or time rows. If RT is
// enabled and present, give it ten seconds, then PI/PTY four seconds.
inline void text(uint8_t mode,uint16_t pi,uint8_t pty,bool available,
                 const char* original,uint32_t now,char* out,size_t capacity) {
  if(!out || !capacity) return;
  const uint8_t f=flags(mode);
  const char* rt=(f&kRt)&&original?original:"";
  char meta[65]={};
  const char* type=(f&kPt)&&available?programType(pty,(f&kRbds)!=0):"";
  if((f&kPi)&&pi){
    if(type[0]) snprintf(meta,sizeof(meta),"PI:%04X  %s",static_cast<unsigned>(pi),type);
    else snprintf(meta,sizeof(meta),"PI:%04X",static_cast<unsigned>(pi));
  } else if(type[0]) snprintf(meta,sizeof(meta),"%s",type);
  const bool showMeta=meta[0]&&(!rt[0]||now%14000U>=10000U);
  snprintf(out,capacity,"%s",showMeta?meta:rt);
}
}

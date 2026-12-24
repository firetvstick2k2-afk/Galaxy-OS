#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../locale/ProgramText.h"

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
  static constexpr const char* eu[]={
    "", GalaxyLocale::ProgramText::PtyRdsNews, GalaxyLocale::ProgramText::PtyRdsCurrent, GalaxyLocale::ProgramText::PtyRdsInfo,
    GalaxyLocale::ProgramText::PtyRdsSport, GalaxyLocale::ProgramText::PtyRdsEducation, GalaxyLocale::ProgramText::PtyRdsDrama, GalaxyLocale::ProgramText::PtyRdsCulture,
    GalaxyLocale::ProgramText::PtyRdsScience, GalaxyLocale::ProgramText::PtyRdsVaried, GalaxyLocale::ProgramText::PtyRdsPop, GalaxyLocale::ProgramText::PtyRdsRock,
    GalaxyLocale::ProgramText::PtyRdsEasy, GalaxyLocale::ProgramText::PtyRdsLightClassic, GalaxyLocale::ProgramText::PtyRdsSeriousClassic, GalaxyLocale::ProgramText::PtyRdsOtherMusic,
    GalaxyLocale::ProgramText::PtyRdsWeather, GalaxyLocale::ProgramText::PtyRdsFinance, GalaxyLocale::ProgramText::PtyRdsChildren, GalaxyLocale::ProgramText::PtyRdsSocial,
    GalaxyLocale::ProgramText::PtyRdsReligion, GalaxyLocale::ProgramText::PtyRdsPhone, GalaxyLocale::ProgramText::PtyRdsTravel, GalaxyLocale::ProgramText::PtyRdsLeisure,
    GalaxyLocale::ProgramText::PtyRdsJazz, GalaxyLocale::ProgramText::PtyRdsCountry, GalaxyLocale::ProgramText::PtyRdsNational, GalaxyLocale::ProgramText::PtyRdsOldies,
    GalaxyLocale::ProgramText::PtyRdsFolk, GalaxyLocale::ProgramText::PtyRdsDocumentary, GalaxyLocale::ProgramText::PtyRdsTest, GalaxyLocale::ProgramText::PtyRdsAlert
  };
  static constexpr const char* rbds[]={
    "", GalaxyLocale::ProgramText::PtyRbdsNews, GalaxyLocale::ProgramText::PtyRbdsInfo, GalaxyLocale::ProgramText::PtyRbdsSport,
    GalaxyLocale::ProgramText::PtyRbdsTalk, GalaxyLocale::ProgramText::PtyRbdsRock, GalaxyLocale::ProgramText::PtyRbdsClassicRock, GalaxyLocale::ProgramText::PtyRbdsAdultHits,
    GalaxyLocale::ProgramText::PtyRbdsSoftRock, GalaxyLocale::ProgramText::PtyRbdsTop40, GalaxyLocale::ProgramText::PtyRbdsCountry, GalaxyLocale::ProgramText::PtyRbdsOldies,
    GalaxyLocale::ProgramText::PtyRbdsSoftMusic, GalaxyLocale::ProgramText::PtyRbdsNostalgia, GalaxyLocale::ProgramText::PtyRbdsJazz, GalaxyLocale::ProgramText::PtyRbdsClassic,
    GalaxyLocale::ProgramText::PtyRbdsRnB, GalaxyLocale::ProgramText::PtyRbdsSoftRnB, GalaxyLocale::ProgramText::PtyRbdsForeign, GalaxyLocale::ProgramText::PtyRbdsReligiousMusic,
    GalaxyLocale::ProgramText::PtyRbdsReligiousTalk, GalaxyLocale::ProgramText::PtyRbdsPersonality, GalaxyLocale::ProgramText::PtyRbdsPublic, GalaxyLocale::ProgramText::PtyRbdsCollege,
    GalaxyLocale::ProgramText::PtyRbdsSpanishTalk, GalaxyLocale::ProgramText::PtyRbdsSpanishMusic, GalaxyLocale::ProgramText::PtyRbdsHipHop, "",
    "", GalaxyLocale::ProgramText::PtyRbdsWeather, GalaxyLocale::ProgramText::PtyRbdsTest, GalaxyLocale::ProgramText::PtyRbdsAlert
  };
  static_assert(sizeof(eu)/sizeof(eu[0])==32 && sizeof(rbds)/sizeof(rbds[0])==32, "PTY indices must remain unchanged");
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

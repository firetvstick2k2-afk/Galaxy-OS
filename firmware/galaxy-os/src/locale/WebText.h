#pragma once
#include "LocaleConfig.h"
#include <stddef.h>
#include <string.h>

// The browser renders Unicode itself; no LCD glyph data or four-language strings in a BIN.
#if GALAXY_LOCALE == GALAXY_LOCALE_EN
#define GALAXY_WEB_SELECT(de,en,it,ru) en
#elif GALAXY_LOCALE == GALAXY_LOCALE_IT
#define GALAXY_WEB_SELECT(de,en,it,ru) it
#elif GALAXY_LOCALE == GALAXY_LOCALE_RU
#define GALAXY_WEB_SELECT(de,en,it,ru) ru
#else
#define GALAXY_WEB_SELECT(de,en,it,ru) de
#endif
namespace GalaxyLocale::WebText {
#define GALAXY_WEB_TEXT(key,de,en,it,ru) inline constexpr const char* key = GALAXY_WEB_SELECT(de,en,it,ru);
#include "WebTextCatalog.inc"
#undef GALAXY_WEB_TEXT
struct Entry { const char* key; const char* text; };
inline constexpr Entry entries[]={
#define GALAXY_WEB_TEXT(key,de,en,it,ru) {#key,key},
#include "WebTextCatalog.inc"
#undef GALAXY_WEB_TEXT
};
inline const char* lookup(const char* key,size_t length) {
  for (const auto& entry:entries)
    if (strlen(entry.key)==length && !strncmp(entry.key,key,length)) return entry.text;
  return nullptr;
}
}
#undef GALAXY_WEB_SELECT

#pragma once
// Exactly one locale is selected at compile time. No run-time language pack.
#define GALAXY_LOCALE_DE 0
#define GALAXY_LOCALE_EN 1
#define GALAXY_LOCALE_IT 2
#define GALAXY_LOCALE_RU 3
#ifndef GALAXY_LOCALE
#define GALAXY_LOCALE GALAXY_LOCALE_DE
#endif
#if GALAXY_LOCALE < GALAXY_LOCALE_DE || GALAXY_LOCALE > GALAXY_LOCALE_RU
#error Unsupported Galaxy OS locale
#endif
namespace GalaxyLocale {
constexpr const char* code(){
#if GALAXY_LOCALE == GALAXY_LOCALE_EN
  return "en";
#elif GALAXY_LOCALE == GALAXY_LOCALE_IT
  return "it";
#elif GALAXY_LOCALE == GALAXY_LOCALE_RU
  return "ru";
#else
  return "de";
#endif
}
}

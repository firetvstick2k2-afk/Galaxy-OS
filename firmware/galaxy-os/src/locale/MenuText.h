#pragma once
#include "LocaleConfig.h"
#if GALAXY_LOCALE == GALAXY_LOCALE_EN
#include "MenuText_en.h"
#elif GALAXY_LOCALE == GALAXY_LOCALE_IT
#include "MenuText_it.h"
#elif GALAXY_LOCALE == GALAXY_LOCALE_RU
#include "MenuText_ru.h"
#else
#include "MenuText_de.h"
#endif

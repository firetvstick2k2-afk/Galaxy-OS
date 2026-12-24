#pragma once
#include "LocaleConfig.h"
#if GALAXY_LOCALE == GALAXY_LOCALE_EN
#include "ProgramText_en.h"
#elif GALAXY_LOCALE == GALAXY_LOCALE_IT
#include "ProgramText_it.h"
#elif GALAXY_LOCALE == GALAXY_LOCALE_RU
#include "ProgramText_ru.h"
#else
#include "ProgramText_de.h"
#endif

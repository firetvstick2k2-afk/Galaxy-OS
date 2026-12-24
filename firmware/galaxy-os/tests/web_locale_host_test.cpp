#include "../src/locale/WebText.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
  using namespace GalaxyLocale::WebText;
#if GALAXY_LOCALE == GALAXY_LOCALE_EN
  assert(!strcmp(Language,"en") && !strcmp(NavConfig,"Config"));
#elif GALAXY_LOCALE == GALAXY_LOCALE_IT
  assert(!strcmp(Language,"it") && !strcmp(NavConfig,"Impostazioni"));
#elif GALAXY_LOCALE == GALAXY_LOCALE_RU
  assert(!strcmp(Language,"ru") && !strcmp(NavConfig,"Настройки"));
#else
  assert(!strcmp(Language,"de") && !strcmp(NavConfig,"Einstellungen"));
#endif
  for (size_t i=0;i<sizeof(entries)/sizeof(entries[0]);++i) {
    const auto& entry=entries[i];
    assert(*entry.key && *entry.text);
    assert(!strcmp(lookup(entry.key,strlen(entry.key)),entry.text));
    for (size_t j=i+1;j<sizeof(entries)/sizeof(entries[0]);++j)
      assert(strcmp(entry.key,entries[j].key));
  }
  assert(!lookup("missing",7));
  assert(!lookup("NavConfigX",10));
  printf("Web locale %s: %zu keys passed\n",Language,sizeof(entries)/sizeof(entries[0]));
}

// SPDX-License-Identifier: GPL-3.0
//
// Strong ESP-IDF application descriptor for GALAXY OS.
// Arduino-ESP32 provides a weak descriptor named "arduino-lib-builder".
// This strong definition is stored in .rodata_desc so the ATS Mini Dual-Boot
// manager can read the product name and version directly from the app image.

#include <string_view>

#include "sdkconfig.h"
#include "esp_app_desc.h"

#ifndef IDF_VER
#define IDF_VER "unknown"
#endif

namespace {

constexpr std::string_view kProjectName = "GALAXY OS";
constexpr std::string_view kProjectVersion = "1.0";

static_assert(kProjectName.size() < sizeof(esp_app_desc_t::project_name),
              "Project name must fit in esp_app_desc_t::project_name");
static_assert(kProjectVersion.size() < sizeof(esp_app_desc_t::version),
              "Project version must fit in esp_app_desc_t::version");

constexpr esp_app_desc_t makeGalaxyOsAppDescription()
{
  esp_app_desc_t desc = {};

  desc.magic_word = ESP_APP_DESC_MAGIC_WORD;
  kProjectName.copy(desc.project_name, sizeof(desc.project_name) - 1U);
  kProjectVersion.copy(desc.version, sizeof(desc.version) - 1U);
  std::string_view(__TIME__).copy(desc.time, sizeof(desc.time) - 1U);
  std::string_view(__DATE__).copy(desc.date, sizeof(desc.date) - 1U);
  std::string_view(IDF_VER).copy(desc.idf_ver, sizeof(desc.idf_ver) - 1U);

  // Preserve the compatibility fields expected by the ESP-IDF bootloader.
  desc.min_efuse_blk_rev_full = CONFIG_ESP_EFUSE_BLOCK_REV_MIN_FULL;
  desc.max_efuse_blk_rev_full = CONFIG_ESP_EFUSE_BLOCK_REV_MAX_FULL;
  desc.mmu_page_size = 31 - __builtin_clz(CONFIG_MMU_PAGE_SIZE);

  // The signing/tooling stage fills app_elf_sha256 when enabled.
  return desc;
}

} // namespace

// Strong symbol overrides Arduino-ESP32's weak application descriptor.
extern "C" constinit const __attribute__((section(".rodata_desc"), used))
esp_app_desc_t esp_app_desc = makeGalaxyOsAppDescription();

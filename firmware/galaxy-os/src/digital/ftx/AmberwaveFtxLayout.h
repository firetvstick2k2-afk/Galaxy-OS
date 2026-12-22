#pragma once
#include <stdint.h>
#include <LovyanGFX.hpp>
#include "AmberwaveFtxPresentation.h"

enum class AmberwaveFtxView : uint8_t { Split=0, Waterfall=1, Log=2, Map=3 };
void amberwaveFtxLayoutReset();
void amberwaveFtxLayoutRotate(int steps);
AmberwaveFtxView amberwaveFtxLayoutView();
void amberwaveFtxLayoutSetView(AmberwaveFtxView view);
void drawAmberwaveFtxLayout(lgfx::LGFX_Device& canvas,
                            const AmberwaveFtxPresentation::Snapshot& snapshot,
                            uint32_t frequencyKHz);
void drawAmberwaveFtxLayout(lgfx::LGFX_Sprite& canvas,
                            const AmberwaveFtxPresentation::Snapshot& snapshot,
                            uint32_t frequencyKHz);

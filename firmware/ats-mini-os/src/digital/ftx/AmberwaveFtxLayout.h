#pragma once
#include <LovyanGFX.hpp>
#include "../../radio/RadioSnapshot.h"
#include "AmberwaveFtxPresentation.h"

enum class AmberwaveFtxView : uint8_t {
  Split = 0,
  Waterfall = 1,
  Log = 2,
  Map = 3
};

void amberwaveFtxLayoutReset();
void amberwaveFtxLayoutRotate(int steps);
void amberwaveFtxLayoutSetView(AmberwaveFtxView view);
AmberwaveFtxView amberwaveFtxLayoutView();
void drawAmberwaveFtxLayout(lgfx::LGFX_Device& canvas,
                            const AmberwaveFtxPresentation::Snapshot& snapshot,
                            uint32_t frequencyKHz);

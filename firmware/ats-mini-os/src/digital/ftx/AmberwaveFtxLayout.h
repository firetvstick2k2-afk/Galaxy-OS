#pragma once
#include <stdint.h>
#include "AmberwaveFtxPresentation.h"

enum class AmberwaveFtxView : uint8_t { Split=0, Waterfall=1, Log=2, Map=3 };
void amberwaveFtxLayoutReset();
void amberwaveFtxLayoutRotate(int steps);
AmberwaveFtxView amberwaveFtxLayoutView();

template <typename Canvas>
void drawAmberwaveFtxLayout(Canvas& canvas,
                            const AmberwaveFtxPresentation::Snapshot& snapshot,
                            uint32_t frequencyKHz);

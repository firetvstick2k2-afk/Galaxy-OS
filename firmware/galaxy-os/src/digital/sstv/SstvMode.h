#pragma once
#include <cstddef>
#include <cstdint>
namespace SstvMode {
enum class Mode:uint8_t{MartinM1,Robot36};
inline constexpr bool valid(Mode mode){return mode==Mode::MartinM1||mode==Mode::Robot36;}
inline constexpr uint16_t width=320;
inline constexpr uint16_t height(Mode mode){return mode==Mode::MartinM1?256:mode==Mode::Robot36?240:0;}
inline constexpr size_t imageBytes(Mode mode){return static_cast<size_t>(width)*height(mode)*sizeof(uint16_t);}
inline constexpr const char* label(Mode mode){return mode==Mode::Robot36?"ROBOT 36":"MARTIN M1";}
inline constexpr Mode alternate(Mode mode){return mode==Mode::MartinM1?Mode::Robot36:Mode::MartinM1;}
}

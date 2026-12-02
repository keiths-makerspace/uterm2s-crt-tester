// Host stub: just enough of FabGL for modes.cpp. Not used by the firmware build.
#pragma once
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#define GPIO_NUM_22 22
#define GPIO_NUM_21 21
#define GPIO_NUM_19 19
#define GPIO_NUM_18 18
#define GPIO_NUM_5 5
#define GPIO_NUM_4 4
#define GPIO_NUM_23 23
#define GPIO_NUM_15 15
#define GPIO_NUM_27 27
#define GPIO_NUM_26 26
#define GPIO_NUM_12 12
#define HIGH 1
namespace fabgl {
template <typename T> const T & tmax(const T & a, const T & b) { return (a < b) ? b : a; }
template <typename T> const T & tmin(const T & a, const T & b) { return !(b < a) ? a : b; }
template <typename T> const T & tclamp(const T & v, const T & lo, const T & hi) { return (v < lo ? lo : (v > hi ? hi : v)); }
enum VGAScanStart { FrontPorch, Sync, BackPorch, VisibleArea };
struct VGATimings { char label[22]; int frequency; int16_t HVisibleArea, HFrontPorch, HSyncPulse, HBackPorch, VVisibleArea, VFrontPorch, VSyncPulse, VBackPorch; char HSyncLogic, VSyncLogic; uint8_t scanCount, multiScanBlack; VGAScanStart HStartingBlock; };
struct FontInfo { int width, height; };
extern const FontInfo FONT_8x8, FONT_8x14;
struct APLLParams { uint8_t sdm0, sdm1, sdm2, o_div; };
void APLLCalcParams(double freq, APLLParams * params, uint8_t * a, uint8_t * b, double * out_freq, double * error);
}

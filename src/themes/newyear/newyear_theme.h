#ifndef NEWYEAR_THEME_H
#define NEWYEAR_THEME_H

#include <FastLED.h>

// New Year pattern (kadomatsu / Mt. Fuji)
extern const uint8_t newYearPattern[8][8];

// Animation functions
void drawNewYear(uint8_t brightnessMult = 255);
void newYearSparkle();
void newYearSlideIn();
void newYearGoldWave();
void newYearFireworks();
void newYearSpinningEdge();

// Theme interface - run animation by mode number
bool runNewYearAnimation(int mode);

#endif

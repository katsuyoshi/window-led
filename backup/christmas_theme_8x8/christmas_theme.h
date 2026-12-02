#ifndef CHRISTMAS_THEME_H
#define CHRISTMAS_THEME_H

#include <FastLED.h>

// Christmas tree pattern
extern const uint8_t christmasTreePattern[8][8];

// Animation functions
void drawChristmasTree(uint8_t brightnessMult = 255);
void christmasFallingSnow();
void christmasSlideIn();
void christmasNeonBlink();
void christmasNeonWave();
void christmasSpinningEdge();

// Theme interface - run animation by mode number
void runChristmasAnimation(int mode);

#endif

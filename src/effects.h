#ifndef EFFECTS_H
#define EFFECTS_H

// Shared effects for the 16x16 themes: falling snow, particles, lines.
// Positions marked "1/256 pixel" are fixed-point (256 = 1 pixel).

#include <FastLED.h>

// ---- Falling snow (sways like a falling leaf) ----
#define MAX_FLAKES 24

void initSnow();
// count: number of flakes, groundY: flakes disappear at this row
void updateAndDrawSnow(int count, int groundY, uint8_t brightScale = 255);

// Draw a point at a sub-pixel position (1/256 pixel) spread over 2x2 pixels
void drawSoftPoint(int32_t x, int32_t y, uint8_t bright);
void drawSoftPoint(int32_t x, int32_t y, const CRGB& color);

// ---- Particles (sparkles, trails, bursts, fireworks) ----
#define MAX_PARTICLES 96

void clearParticles();
void spawnParticle(int16_t x, int16_t y, int16_t vx, int16_t vy,
                   int8_t gravity, uint8_t life, CRGB color);
void updateAndDrawParticles();

// ---- Straight line ----
void drawLine(int x0, int y0, int x1, int y1, const CRGB& color);

#endif

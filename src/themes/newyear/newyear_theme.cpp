#include "newyear_theme.h"
#include <Arduino.h>

// External references from main
extern CRGB leds[];
extern int XY(int x, int y);
extern void clearMatrix();
extern unsigned long animationStep;

// New Year pattern - Mt. Fuji design (wider at bottom - suehirogari)
// 1 = mountain (gold), 2 = peak (white), 3 = sun (red circle)
const uint8_t newYearPattern[8][8] = {
  {3, 3, 0, 0, 0, 0, 0, 0},  // Row 0 (top) - sun at left top
  {3, 3, 0, 0, 2, 0, 0, 0},  // Row 1 - sun + peak (1 pixel)
  {0, 0, 0, 2, 2, 2, 0, 0},  // Row 2 - snow spreads
  {0, 0, 2, 2, 2, 2, 2, 0},  // Row 3 - more snow
  {0, 0, 1, 1, 1, 1, 1, 0},  // Row 4 - mountain
  {0, 1, 1, 1, 1, 1, 1, 1},  // Row 5 - wider
  {1, 1, 1, 1, 1, 1, 1, 1},  // Row 6 - full width
  {1, 1, 1, 1, 1, 1, 1, 1},  // Row 7 (bottom) - full width
};

// Draw New Year design with specific brightness and sunrise effect
void drawNewYear(uint8_t brightnessMult) {
  // Calculate sunrise progress (0-255, cycles every 10 seconds)
  uint8_t sunriseProgress = beatsin8(6, 0, 255);

  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      int idx = XY(x, y);
      uint8_t pixelType = newYearPattern[y][x];

      if (pixelType == 0) continue;

      if (pixelType == 2) {
        // Peak - white (snow)
        leds[idx] = CRGB::White;
        leds[idx].nscale8(brightnessMult);
      } else if (pixelType == 3) {
        // Sun - red/orange with pulsing
        int brightness = beatsin8(40, 200, 255, 0, x * 16);
        brightness = (brightness * brightnessMult) / 255;
        leds[idx] = CHSV(0, 255, brightness); // Red
      } else {
        // Mountain - transitions from dark gold to red based on sunrise
        // Lower parts (higher y values) get more red tint
        int redAmount = map(y, 2, 7, 0, sunriseProgress); // Bottom gets more red
        redAmount = constrain(redAmount, 0, 255);

        if (redAmount < 80) {
          // Dark gold (before sunrise)
          int brightness = beatsin8(20, 100, 180, 0, (y * 8 + x) % 32);
          brightness = (brightness * brightnessMult) / 255;
          leds[idx] = CHSV(45, 200, brightness); // Gold
        } else {
          // Red tint (sunrise)
          int brightness = beatsin8(20, 150, 255, 0, (y * 8 + x) % 32);
          brightness = (brightness * brightnessMult) / 255;
          // Mix between gold (45) and red (0) based on redAmount
          uint8_t hue = map(redAmount, 80, 255, 45, 0);
          leds[idx] = CHSV(hue, 255, brightness);
        }
      }
    }
  }
}


// Kagami-mochi pattern
// 1 = bottom mochi (white), 2 = top mochi (white), 3 = orange (mikan), 4 = border
const uint8_t kagamiMochiPattern[8][8] = {
  {0, 0, 0, 3, 3, 0, 0, 0},  // Row 0 (top) - larger mikan
  {0, 0, 3, 3, 3, 3, 0, 0},  // Row 1 - larger mikan
  {0, 0, 0, 3, 3, 0, 0, 0},  // Row 2 - top mochi
  {0, 0, 1, 1, 1, 1, 0, 0},  // Row 3 - border between mochi
  {0, 1, 1, 1, 1, 1, 1, 0},  // Row 4 - bottom mochi
  {0, 0, 1, 1, 1, 1, 0, 0},  // Row 5 - bottom mochi
  {0, 1, 1, 1, 1, 1, 1, 0},  // Row 6 - bottom mochi
  {1, 1, 1, 1, 1, 1, 1, 1},  // Row 7 - bottom mochi
};

// Mode: Kagami-mochi animation
void newYearKagamiMochi() {
  clearMatrix();

  int cycle = (animationStep / 3) % 50;  // 50 step cycle, faster animation

  // Phase 1: Build up (0-15) - bottom(2 rows), middle(3 rows), top(3 rows)
  // Phase 2: Shimmer (15-50) - all parts show with varying brightness

  int showBottom = (cycle >= 0) ? 1 : 0;   // Rows 7-6 (bottom 2 rows)
  int showMiddle = (cycle >= 5) ? 1 : 0;   // Rows 5-3 (middle 3 rows)
  int showTop = (cycle >= 10) ? 1 : 0;     // Rows 2-0 (top 3 rows)

  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      int idx = XY(x, y);
      uint8_t pixelType = kagamiMochiPattern[y][x];

      if (pixelType == 0) continue;

      // Determine which layer this pixel belongs to
      int layer = 0; // 0=top(0-2), 1=middle(3-5), 2=bottom(6-7)
      if (y >= 6) layer = 2;
      else if (y >= 3) layer = 1;
      else layer = 0;

      // Skip if this layer shouldn't be shown yet
      if (layer == 0 && !showTop) continue;
      if (layer == 1 && !showMiddle) continue;
      if (layer == 2 && !showBottom) continue;

      if (pixelType == 3) {
        // Mikan (orange) - bright pulsing orange
        int brightness = 255;
        if (cycle >= 15) {
          // Shimmer phase
          brightness = beatsin8(30, 220, 255, 0, x * 20);
        }
        leds[idx] = CHSV(16, 255, brightness);
      } else if (pixelType == 2 || pixelType == 1) {
        // Mochi parts - white
        int brightness = 255;
        if (cycle >= 15) {
          // Shimmer phase with varying brightness based on position
          brightness = beatsin8(25, 180, 255, 0, (y * 8 + x) * 10);
        }
        leds[idx] = CRGB::White;
        leds[idx].nscale8(brightness);
      }
    }
  }
}

// Mode: Mt. Fuji with sunrise animation (sun rises from bottom)
void newYearGoldWave() {
  clearMatrix();

  // 15 seconds = 15000ms / 50ms per frame = 300 frames
  // Use full animationStep range
  int totalFrames = 300;
  int cycle = animationStep % totalFrames;

  // Sun starts at 1/3 from bottom (y=5) and rises to top (y=-1)
  // y=5 is approximately 1/3 from bottom of 8 rows
  int sunY = 5 - (cycle * 7 / totalFrames);  // 5 to -2
  sunY = constrain(sunY, -2, 7);

  // Calculate sunrise progress based on sun height (0-255)
  uint8_t sunriseProgress = map(cycle, 0, totalFrames, 0, 255);
  sunriseProgress = constrain(sunriseProgress, 0, 255);

  // First draw the mountain (shifted right by 1 pixel)
  int shiftX = 1;
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      uint8_t pixelType = newYearPattern[y][x];

      if (pixelType == 0) continue;

      // Shift right by 3 pixels
      int displayX = x + shiftX;
      if (displayX >= 8) continue;  // Skip if off-screen

      int idx = XY(displayX, y);

      if (pixelType == 2) {
        // Peak - white (snow)
        leds[idx] = CRGB::White;
      } else if (pixelType == 3) {
        // Skip sun pixels in pattern - we'll draw it separately
        continue;
      } else if (pixelType == 1) {
        // Mountain - transitions from dark gold to red based on sunrise
        // Lower parts (higher y values) get more red tint as sun rises
        int redAmount = map(y, 4, 7, 0, sunriseProgress);
        redAmount = constrain(redAmount, 0, 255);

        if (redAmount < 50) {
          // Dark gold (before sunrise)
          int brightness = beatsin8(20, 60, 120, 0, (y * 8 + x) % 32);
          leds[idx] = CHSV(30, 255, brightness);  // Darker gold
        } else {
          // Red tint (sunrise) - more aggressive red
          int brightness = beatsin8(20, 180, 255, 0, (y * 8 + x) % 32);
          // Mix between orange (16) and deep red (0) based on redAmount
          uint8_t hue = map(redAmount, 50, 255, 20, 0);  // 20=orange to 0=red
          uint8_t sat = 255;  // Full saturation for vivid red
          leds[idx] = CHSV(hue, sat, brightness);
        }
      }
    }
  }

  // Draw the rising sun (2x2, moving right as it rises)
  if (sunY >= 0 && sunY < 8) {
    // Sun moves from x=0 to x=2 as it rises
    int sunX = map(cycle, 0, totalFrames, 0, 2);
    sunX = constrain(sunX, 0, 6);  // Keep on screen

    int brightness = beatsin8(40, 220, 255);
    for (int dy = 0; dy < 2; dy++) {
      for (int dx = 0; dx < 2; dx++) {
        int sy = sunY + dy;
        int sx = sunX + dx;
        if (sy >= 0 && sy < 8 && sx >= 0 && sx < 8) {
          leds[XY(sx, sy)] = CHSV(0, 255, brightness);
        }
      }
    }
  }
}

// Mode: Fireworks effect (burst patterns without background)
void newYearFireworks() {
  clearMatrix();

  int cycle = (animationStep / 2) % 16;  // 16 step cycle, no blank period

  // Firework burst at different positions
  int burstPhase = cycle / 8;  // 0 or 1
  int centerX = (burstPhase == 0) ? 2 : 5;
  int centerY = (burstPhase == 0) ? 3 : 4;
  int radius = (cycle % 8) / 2;  // 0, 0, 1, 1, 2, 2, 3, 3

  // Determine color based on burst phase
  CRGB color;
  int colorIndex = burstPhase % 3;
  if (colorIndex == 0) {
    color = CRGB::Red;
  } else if (colorIndex == 1) {
    color = CRGB::Gold;
  } else {
    color = CRGB::White;
  }

  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      int dist = abs(x - centerX) + abs(y - centerY);
      if (dist == radius && radius > 0 && dist <= 4) {
        leds[XY(x, y)] = color;
      }
    }
  }
}


// Theme interface implementation
// Each scene runs for 15 seconds (300 frames x 50 ms)
bool runNewYearAnimation(int mode) {
  switch (mode) {
    case 0:
      newYearKagamiMochi();
      break;
    case 1:
      newYearGoldWave();
      break;
    case 2:
      newYearFireworks();
      break;
  }
  return animationStep >= 300;
}

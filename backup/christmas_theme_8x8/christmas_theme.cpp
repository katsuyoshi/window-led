#include "christmas_theme.h"
#include <Arduino.h>

// External references from main
extern CRGB leds[];
extern int XY(int x, int y);
extern void clearMatrix();
extern unsigned long animationStep;
extern int spinningPatternIndex;

// Christmas tree pattern (1 = tree filled, 2 = star, 3 = trunk)
const uint8_t christmasTreePattern[8][8] = {
  {0, 0, 0, 2, 2, 0, 0, 0},  // Row 0 (top) - star
  {0, 0, 1, 1, 1, 1, 0, 0},  // Row 1
  {0, 0, 1, 1, 1, 1, 0, 0},  // Row 2
  {0, 1, 1, 1, 1, 1, 1, 0},  // Row 3
  {0, 1, 1, 1, 1, 1, 1, 0},  // Row 4
  {1, 1, 1, 1, 1, 1, 1, 1},  // Row 5
  {0, 0, 0, 3, 3, 0, 0, 0},  // Row 6 - trunk
  {0, 0, 0, 3, 3, 0, 0, 0},  // Row 7 (bottom) - trunk
};

// Draw tree with specific brightness multiplier
void drawChristmasTree(uint8_t brightnessMult) {
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      int idx = XY(x, y);
      uint8_t pixelType = christmasTreePattern[y][x];

      if (pixelType == 0) continue;

      if (pixelType == 2) {
        // Star - yellow/gold
        int brightness = beatsin8(60, 100, 255, 0, x * 16);
        brightness = (brightness * brightnessMult) / 255;
        leds[idx] = CHSV(45, 200, brightness);
      } else if (pixelType == 3) {
        // Trunk - brown
        leds[idx] = CRGB(139, 69, 19);
        leds[idx].nscale8(brightnessMult);
      } else {
        // Tree outline - green
        int brightness = beatsin8(30, 150, 255, 0, (y * 8 + x) % 32);
        brightness = (brightness * brightnessMult) / 255;
        leds[idx] = CHSV(96, 255, brightness);
      }
    }
  }
}

// Mode: Falling snow animation (random white dots on tree only)
void christmasFallingSnow() {
  // Draw the tree (dim background)
  drawChristmasTree(100);

  // Ornaments
  if ((animationStep / 4) % 2 == 0) {
    leds[XY(3, 2)] = CRGB::Red;
    leds[XY(2, 4)] = CRGB::Red;
    leds[XY(5, 4)] = CRGB::Red;
  } else {
    leds[XY(4, 2)] = CRGB::Blue;
    leds[XY(3, 4)] = CRGB::Blue;
    leds[XY(4, 4)] = CRGB::Blue;
  }

  // Random snow effect - only on tree pixels, slower blinking
  random16_set_seed(animationStep / 10); // Slower change

  for (int i = 0; i < 3; i++) {
    int x = random8(8);
    int y = random8(8);

    // Only show on tree pixels (not background)
    if (christmasTreePattern[y][x] == 1) {
      leds[XY(x, y)] = CRGB::White;
    }
  }
}

// Mode: Slide in animation with 4 directions
void christmasSlideIn() {
  clearMatrix();

  // Change direction every 5 seconds
  int direction = (animationStep / 100) % 4; // 0=left, 1=right, 2=top, 3=bottom
  int progress = (animationStep * 2) % 96; // 0-95

  if (progress < 80) {
    // Sliding in phase (0-79) = 10 steps per line
    int currentLine = progress / 10;

    if (direction == 0) {
      // From left (columns)
      for (int x = 0; x <= currentLine && x < 8; x++) {
        for (int y = 0; y < 8; y++) {
          uint8_t pixelType = christmasTreePattern[y][x];
          if (pixelType == 0) continue;

          uint8_t brightness = (x == currentLine) ? ((progress % 10) * 25) : 255;
          int idx = XY(x, y);

          if (pixelType == 2) {
            leds[idx] = CHSV(45, 200, brightness);
          } else if (pixelType == 3) {
            leds[idx] = CRGB(139, 69, 19);
            leds[idx].nscale8(brightness);
          } else {
            leds[idx] = CHSV(96, 255, brightness);
          }
        }
      }
    } else if (direction == 1) {
      // From right (columns)
      for (int x = 7; x >= 7 - currentLine && x >= 0; x--) {
        for (int y = 0; y < 8; y++) {
          uint8_t pixelType = christmasTreePattern[y][x];
          if (pixelType == 0) continue;

          uint8_t brightness = (x == 7 - currentLine) ? ((progress % 10) * 25) : 255;
          int idx = XY(x, y);

          if (pixelType == 2) {
            leds[idx] = CHSV(45, 200, brightness);
          } else if (pixelType == 3) {
            leds[idx] = CRGB(139, 69, 19);
            leds[idx].nscale8(brightness);
          } else {
            leds[idx] = CHSV(96, 255, brightness);
          }
        }
      }
    } else if (direction == 2) {
      // From top (rows)
      for (int y = 0; y <= currentLine && y < 8; y++) {
        for (int x = 0; x < 8; x++) {
          uint8_t pixelType = christmasTreePattern[y][x];
          if (pixelType == 0) continue;

          uint8_t brightness = (y == currentLine) ? ((progress % 10) * 25) : 255;
          int idx = XY(x, y);

          if (pixelType == 2) {
            leds[idx] = CHSV(45, 200, brightness);
          } else if (pixelType == 3) {
            leds[idx] = CRGB(139, 69, 19);
            leds[idx].nscale8(brightness);
          } else {
            leds[idx] = CHSV(96, 255, brightness);
          }
        }
      }
    } else {
      // From bottom (rows)
      for (int y = 7; y >= 7 - currentLine && y >= 0; y--) {
        for (int x = 0; x < 8; x++) {
          uint8_t pixelType = christmasTreePattern[y][x];
          if (pixelType == 0) continue;

          uint8_t brightness = (y == 7 - currentLine) ? ((progress % 10) * 25) : 255;
          int idx = XY(x, y);

          if (pixelType == 2) {
            leds[idx] = CHSV(45, 200, brightness);
          } else if (pixelType == 3) {
            leds[idx] = CRGB(139, 69, 19);
            leds[idx].nscale8(brightness);
          } else {
            leds[idx] = CHSV(96, 255, brightness);
          }
        }
      }
    }
  } else {
    // Fully visible phase
    drawChristmasTree();
  }

  // Add blinking ornaments when fully visible
  if (progress >= 80) {
    if ((animationStep / 4) % 2 == 0) {
      leds[XY(3, 2)] = CRGB::Red;
      leds[XY(2, 4)] = CRGB::Red;
      leds[XY(5, 4)] = CRGB::Red;
    } else {
      leds[XY(4, 2)] = CRGB::Blue;
      leds[XY(3, 4)] = CRGB::Blue;
      leds[XY(4, 4)] = CRGB::Blue;
    }
  }
}

// Mode: Whole tree blink on/off (neon flicker)
void christmasNeonBlink() {
  clearMatrix();
  int blinkPhase = (animationStep / 2) % 40;

  if (blinkPhase < 30) {
    // On phase with subtle flicker
    uint8_t brightness = 255;
    if (blinkPhase == 0 || blinkPhase == 2) brightness = 100; // Quick flicker
    drawChristmasTree(brightness);

    // Ornaments
    if ((animationStep / 4) % 2 == 0) {
      leds[XY(3, 2)] = CRGB::Red;
      leds[XY(2, 4)] = CRGB::Red;
      leds[XY(5, 4)] = CRGB::Red;
    } else {
      leds[XY(4, 2)] = CRGB::Blue;
      leds[XY(3, 4)] = CRGB::Blue;
      leds[XY(4, 4)] = CRGB::Blue;
    }
  } else {
    // Off phase (dim)
    drawChristmasTree(30);
  }
}

// Mode: Wave animation (flowing neon)
void christmasNeonWave() {
  clearMatrix();

  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      int idx = XY(x, y);
      uint8_t pixelType = christmasTreePattern[y][x];

      if (pixelType == 0) continue;

      int pixelDelay = (y * 8 + x) % 32;

      if (pixelType == 2) {
        int brightness = beatsin8(60, 100, 255, 0, x * 16);
        leds[idx] = CHSV(45, 200, brightness);
      } else if (pixelType == 3) {
        leds[idx] = CRGB(139, 69, 19);
      } else {
        if ((animationStep + pixelDelay) % 64 < 32) {
          int brightness = beatsin8(30, 150, 255, 0, pixelDelay);
          leds[idx] = CHSV(96, 255, brightness);
        } else {
          leds[idx] = CHSV(96, 255, 40);
        }
      }
    }
  }

  // Ornaments
  if ((animationStep / 4) % 2 == 0) {
    leds[XY(3, 2)] = CRGB::Red;
    leds[XY(2, 4)] = CRGB::Red;
    leds[XY(5, 4)] = CRGB::Red;
  } else {
    leds[XY(4, 2)] = CRGB::Blue;
    leds[XY(3, 4)] = CRGB::Blue;
    leds[XY(4, 4)] = CRGB::Blue;
  }
}

// Mode: Spinning edge lights around tree outline
void christmasSpinningEdge() {
  // Clear first, then draw the tree
  clearMatrix();
  drawChristmasTree(180);

  // Tree outline coordinates - complete loop around green tree
  const int outlineCount = 18;
  const int outline[outlineCount][2] = {
    {3, 0},   // 0: Star left
    {4, 0},   // 1: Star right
    {5, 1},   // 2: Right side going down
    {5, 2},   // 3:
    {6, 3},   // 4:
    {6, 4},   // 5:
    {7, 5},   // 6: Right bottom corner
    {6, 5},   // 7: Bottom edge going left
    {5, 5},   // 8:
    {4, 5},   // 9:
    {3, 5},   // 10:
    {2, 5},   // 11:
    {1, 5},   // 12:
    {0, 5},   // 13: Left bottom corner
    {1, 4},   // 14: Left side going up
    {1, 3},   // 15:
    {2, 2},   // 16:
    {2, 1}    // 17: Left top, loops back to position 0
  };

  int speed = 2; // Very fast rotation

  // Pattern cycles every 5 seconds within this mode
  int pattern = (animationStep / 100) % 3;

  if (pattern == 0) {
    // Pattern 0: Clockwise (left rotation)
    int basePosition = (animationStep / speed) % outlineCount;

    for (int offset = 0; offset < 3; offset++) {
      int pos = (basePosition + offset) % outlineCount;
      int x = outline[pos][0];
      int y = outline[pos][1];

      if (offset == 0) {
        leds[XY(x, y)] = CRGB::Yellow;
      } else if (offset == 1) {
        leds[XY(x, y)] = CRGB::Orange;
      } else {
        leds[XY(x, y)] = CRGB::OrangeRed;
      }
    }
  } else if (pattern == 1) {
    // Pattern 1: Counter-clockwise (right rotation)
    int basePosition = (animationStep / speed) % outlineCount;
    for (int offset = 0; offset < 3; offset++) {
      int pos = (outlineCount - basePosition - offset + outlineCount * 2) % outlineCount;
      int x = outline[pos][0];
      int y = outline[pos][1];

      if (offset == 0) {
        leds[XY(x, y)] = CRGB::Yellow;
      } else if (offset == 1) {
        leds[XY(x, y)] = CRGB::Orange;
      } else {
        leds[XY(x, y)] = CRGB::OrangeRed;
      }
    }
  } else {
    // Pattern 2: All edges blink
    int blinkPhase = (animationStep / 10) % 2;
    if (blinkPhase == 0) {
      for (int i = 0; i < outlineCount; i++) {
        int x = outline[i][0];
        int y = outline[i][1];
        leds[XY(x, y)] = CRGB::Yellow;
      }
    }
  }
}

// Theme interface implementation
void runChristmasAnimation(int mode) {
  switch (mode) {
    case 0:
      christmasSpinningEdge();
      break;
    case 1:
      christmasFallingSnow();
      break;
    case 2:
      christmasSlideIn();
      break;
    case 3:
      christmasNeonBlink();
      break;
    case 4:
      christmasNeonWave();
      break;
  }
}

#ifndef DISPLAY_H
#define DISPLAY_H

#include <FastLED.h>

// ---- Logical display size (4 x 8x8 panels = 16x16) ----
#define PANEL_SIZE   8
#define PANELS_X     2
#define PANELS_Y     2
#define NUM_PANELS   (PANELS_X * PANELS_Y)
#define MATRIX_W     (PANEL_SIZE * PANELS_X)   // 16
#define MATRIX_H     (PANEL_SIZE * PANELS_Y)   // 16
#define NUM_LEDS     (MATRIX_W * MATRIX_H)     // 256

// 16x16 canvas that high-resolution themes draw into.
// (x, y) = (0, 0) is the top-left corner.
extern CRGB canvas[NUM_LEDS];

// Clear the whole canvas
void clearCanvas();

// Set / add a pixel. Coordinates outside the screen are ignored,
// so sprites and text can be drawn partly off-screen (for scrolling).
void setPixel(int x, int y, const CRGB& color);
void addPixel(int x, int y, const CRGB& color);

// ---- Sprites ----
// A sprite is a 2D char array; each char is looked up in a palette.
// ' ' and '.' are transparent.
typedef CRGB (*PaletteFunc)(char c, int x, int y);

// rows: pointer to the first char of a [h][w + 1] char array
void drawSprite(const char* rows, int w, int h, int x, int y,
                PaletteFunc palette, uint8_t brightness = 255);

// ---- Text (5x7 font, 1 pixel spacing) ----
// Supported: A-Z, 0-9, space, ! - * (star) and < (heart)
#define FONT_W 5
#define FONT_H 7
#define CHAR_SPACING 1

void drawChar(char c, int x, int y, const CRGB& color);
int textWidth(const char* text);

// ---- Japanese text (12-dot font, UTF-8 strings) ----
// Characters must be included in jp_font.h: after changing any Japanese
// text, run "python3 tools/gen_jp_font.py" to regenerate it.
#define JP_TEXT_H 12

// Read one UTF-8 character and advance the pointer (returns 0 at end)
uint32_t utf8Next(const char*& p);
// Draw one character; returns its width in pixels
int drawJpChar(uint32_t code, int x, int y, const CRGB& color);
int jpCharWidth(uint32_t code);
int jpTextWidth(const char* utf8);

#endif

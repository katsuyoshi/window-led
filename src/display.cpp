#include "display.h"
#include "jp_font.h"

CRGB canvas[NUM_LEDS];

static inline bool inBounds(int x, int y) {
  return x >= 0 && x < MATRIX_W && y >= 0 && y < MATRIX_H;
}

void clearCanvas() {
  fill_solid(canvas, NUM_LEDS, CRGB::Black);
}

void setPixel(int x, int y, const CRGB& color) {
  if (inBounds(x, y)) canvas[y * MATRIX_W + x] = color;
}

void addPixel(int x, int y, const CRGB& color) {
  if (inBounds(x, y)) canvas[y * MATRIX_W + x] += color;
}

void drawSprite(const char* rows, int w, int h, int x, int y,
                PaletteFunc palette, uint8_t brightness) {
  for (int sy = 0; sy < h; sy++) {
    const char* row = rows + sy * (w + 1);
    for (int sx = 0; sx < w; sx++) {
      char c = row[sx];
      if (c == '\0') break;            // short row
      if (c == ' ' || c == '.') continue;  // transparent
      CRGB color = palette(c, sx, sy);
      if (brightness < 255) color.nscale8_video(brightness);
      setPixel(x + sx, y + sy, color);
    }
  }
}

// ---- 5x7 font (column-major, bit 0 = top row) ----
static const uint8_t FONT_LETTERS[26][5] = {
  {0x7E, 0x11, 0x11, 0x11, 0x7E},  // A
  {0x7F, 0x49, 0x49, 0x49, 0x36},  // B
  {0x3E, 0x41, 0x41, 0x41, 0x22},  // C
  {0x7F, 0x41, 0x41, 0x22, 0x1C},  // D
  {0x7F, 0x49, 0x49, 0x49, 0x41},  // E
  {0x7F, 0x09, 0x09, 0x09, 0x01},  // F
  {0x3E, 0x41, 0x49, 0x49, 0x7A},  // G
  {0x7F, 0x08, 0x08, 0x08, 0x7F},  // H
  {0x00, 0x41, 0x7F, 0x41, 0x00},  // I
  {0x20, 0x40, 0x41, 0x3F, 0x01},  // J
  {0x7F, 0x08, 0x14, 0x22, 0x41},  // K
  {0x7F, 0x40, 0x40, 0x40, 0x40},  // L
  {0x7F, 0x02, 0x0C, 0x02, 0x7F},  // M
  {0x7F, 0x04, 0x08, 0x10, 0x7F},  // N
  {0x3E, 0x41, 0x41, 0x41, 0x3E},  // O
  {0x7F, 0x09, 0x09, 0x09, 0x06},  // P
  {0x3E, 0x41, 0x51, 0x21, 0x5E},  // Q
  {0x7F, 0x09, 0x19, 0x29, 0x46},  // R
  {0x46, 0x49, 0x49, 0x49, 0x31},  // S
  {0x01, 0x01, 0x7F, 0x01, 0x01},  // T
  {0x3F, 0x40, 0x40, 0x40, 0x3F},  // U
  {0x1F, 0x20, 0x40, 0x20, 0x1F},  // V
  {0x3F, 0x40, 0x38, 0x40, 0x3F},  // W
  {0x63, 0x14, 0x08, 0x14, 0x63},  // X
  {0x07, 0x08, 0x70, 0x08, 0x07},  // Y
  {0x61, 0x51, 0x49, 0x45, 0x43},  // Z
};

static const uint8_t FONT_DIGITS[10][5] = {
  {0x3E, 0x51, 0x49, 0x45, 0x3E},  // 0
  {0x00, 0x42, 0x7F, 0x40, 0x00},  // 1
  {0x42, 0x61, 0x51, 0x49, 0x46},  // 2
  {0x21, 0x41, 0x45, 0x4B, 0x31},  // 3
  {0x18, 0x14, 0x12, 0x7F, 0x10},  // 4
  {0x27, 0x45, 0x45, 0x45, 0x39},  // 5
  {0x3C, 0x4A, 0x49, 0x49, 0x30},  // 6
  {0x01, 0x71, 0x09, 0x05, 0x03},  // 7
  {0x36, 0x49, 0x49, 0x49, 0x36},  // 8
  {0x06, 0x49, 0x49, 0x29, 0x1E},  // 9
};

static const uint8_t FONT_EXCLAM[5] = {0x00, 0x00, 0x5F, 0x00, 0x00};
static const uint8_t FONT_DASH[5]   = {0x08, 0x08, 0x08, 0x08, 0x08};
static const uint8_t FONT_STAR[5]   = {0x2A, 0x1C, 0x7F, 0x1C, 0x2A};
static const uint8_t FONT_HEART[5]  = {0x0E, 0x1F, 0x3E, 0x1F, 0x0E};
static const uint8_t FONT_SPACE[5]  = {0x00, 0x00, 0x00, 0x00, 0x00};

static const uint8_t* glyphFor(char c) {
  if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
  if (c >= 'A' && c <= 'Z') return FONT_LETTERS[c - 'A'];
  if (c >= '0' && c <= '9') return FONT_DIGITS[c - '0'];
  switch (c) {
    case '!': return FONT_EXCLAM;
    case '-': return FONT_DASH;
    case '*': return FONT_STAR;
    case '<': return FONT_HEART;
    default:  return FONT_SPACE;
  }
}

void drawChar(char c, int x, int y, const CRGB& color) {
  const uint8_t* glyph = glyphFor(c);
  for (int col = 0; col < FONT_W; col++) {
    for (int row = 0; row < FONT_H; row++) {
      if (glyph[col] & (1 << row)) setPixel(x + col, y + row, color);
    }
  }
}

int textWidth(const char* text) {
  int n = strlen(text);
  return n == 0 ? 0 : n * (FONT_W + CHAR_SPACING) - CHAR_SPACING;
}

// ---- Japanese text ----
uint32_t utf8Next(const char*& p) {
  uint8_t c = (uint8_t)*p;
  if (c == 0) return 0;
  uint32_t code;
  int extra;
  if (c < 0x80)              { code = c;        extra = 0; }
  else if ((c & 0xE0) == 0xC0) { code = c & 0x1F; extra = 1; }
  else if ((c & 0xF0) == 0xE0) { code = c & 0x0F; extra = 2; }
  else                         { code = c & 0x07; extra = 3; }
  p++;
  for (int i = 0; i < extra && (*p & 0xC0) == 0x80; i++, p++) {
    code = (code << 6) | (*p & 0x3F);
  }
  return code;
}

static const JpGlyph* findJpGlyph(uint32_t code) {
  int lo = 0, hi = JP_FONT_COUNT - 1;   // JP_FONT is sorted by code
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (JP_FONT[mid].code == code) return &JP_FONT[mid];
    if (JP_FONT[mid].code < code) lo = mid + 1; else hi = mid - 1;
  }
  return nullptr;
}

int jpCharWidth(uint32_t code) {
  const JpGlyph* g = findJpGlyph(code);
  if (g) return g->width;
  return code < 0x80 ? 6 : 12;  // missing glyph: blank
}

int drawJpChar(uint32_t code, int x, int y, const CRGB& color) {
  const JpGlyph* g = findJpGlyph(code);
  if (!g) return jpCharWidth(code);
  for (int row = 0; row < JP_FONT_H_PX; row++) {
    uint16_t bits = g->rows[row];
    for (int col = 0; col < g->width; col++) {
      if (bits & (0x8000 >> col)) setPixel(x + col, y + row, color);
    }
  }
  return g->width;
}

int jpTextWidth(const char* utf8) {
  int w = 0;
  const char* p = utf8;
  uint32_t code;
  while ((code = utf8Next(p)) != 0) w += jpCharWidth(code);
  return w;
}

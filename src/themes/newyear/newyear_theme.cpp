#include "newyear_theme.h"
#include <Arduino.h>
#include <time.h>
#include "../../display.h"
#include "../../effects.h"
#include "../christmas/christmas_theme.h"   // snowman / crystal (winter scenes)

// External references from main
extern unsigned long animationStep;   // frames since the scene started (50 ms each)

// ============================================================
//  Date helpers
// ============================================================
static int testMode = 0;   // see newYearSetTest()

// Check mode 6: a simulated clock that starts at Dec 31 23:58:50
static const int SIM_START_SECONDS_BEFORE_MIDNIGHT = 70;
static time_t simStart = 0;
static unsigned long simStartMillis = 0;

static void startSimulatedClock() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  int year = (t.tm_year + 1900 >= 2024) ? t.tm_year + 1900 : 2026;
  struct tm eve = {};
  eve.tm_year = year - 1900;
  eve.tm_mon = 11;
  eve.tm_mday = 31;
  eve.tm_hour = 24;   // = Jan 1 00:00 (mktime normalizes it)
  eve.tm_isdst = -1;
  simStart = mktime(&eve) - SIM_START_SECONDS_BEFORE_MIDNIGHT;
  simStartMillis = millis();
}

static bool getNow(struct tm& t) {
  time_t now = time(nullptr);
  if (testMode == 6) {
    // Start on first use (after NTP has set the time zone in setup)
    if (simStart == 0) startSimulatedClock();
    now = simStart + (millis() - simStartMillis) / 1000;
  }
  localtime_r(&now, &t);
  return t.tm_year + 1900 >= 2024;   // false = time not synced yet
}

void newYearSetTest(int mode) {
  testMode = mode;
  simStart = 0;   // mode 6: restart the simulated clock from 23:58:50
}

// Periods of this theme
enum {
  PERIOD_WINTER,     // Dec 26 - Dec 30, and after matsu-no-uchi: winter scenes
  PERIOD_EVE,        // Dec 31: New Year's Eve
  PERIOD_JOYA,       // Dec 31 from JOYA_START_HOUR: with the temple bell
  PERIOD_NEW_YEAR,   // Jan 1 - MATSUNOUCHI_LAST_DAY
};

// Last day of matsu-no-uchi (New Year decorations). 7 = until Jan 7, 15 = until Jan 15
static const int MATSUNOUCHI_LAST_DAY = 7;

// Late on New Year's Eve (Dec 31, from this hour): the temple bell starts ringing
static const int JOYA_START_HOUR = 22;

static int currentPeriod() {
  switch (testMode) {
    case 1: return PERIOD_JOYA;
    case 2: return PERIOD_NEW_YEAR;
    case 5: return PERIOD_WINTER;
  }
  struct tm t;
  if (!getNow(t)) return PERIOD_WINTER;   // time unknown
  if (t.tm_mon == 11 && t.tm_mday == 31) {
    return (t.tm_hour >= JOYA_START_HOUR) ? PERIOD_JOYA : PERIOD_EVE;
  }
  if (t.tm_mon == 0 && t.tm_mday <= MATSUNOUCHI_LAST_DAY) return PERIOD_NEW_YEAR;
  return PERIOD_WINTER;   // Dec 26 - 30, and from Jan 8
}

// The year being celebrated (next year while in the year-end period)
static int celebratedYear() {
  struct tm t;
  if (!getNow(t)) return 0;
  int year = t.tm_year + 1900;
  return (t.tm_mon == 11) ? year + 1 : year;
}

// Zodiac (eto) of the year: 0 = rat ... 7 = sheep ... 11 = boar
static const char* ETO_KANJI[12] = {
  "子", "丑", "寅", "卯", "辰", "巳", "午", "未", "申", "酉", "戌", "亥",
};
static const char* ETO_YOMI[12] = {
  "ね", "うし", "とら", "う", "たつ", "み", "うま", "ひつじ", "さる", "とり", "いぬ", "い",
};
static const int ETO_SHEEP = 7;

static int etoIndex(int year) {
  return ((year - 4) % 12 + 12) % 12;
}

// ============================================================
//  Shared colors
// ============================================================
static CRGB nyPalette(char c, int x, int y) {
  switch (c) {
    case 'R': return CRGB(210, 0, 0);       // red
    case 'D': return CRGB(90, 0, 0);        // dark red
    case 'Y': return CRGB(255, 160, 0);     // gold
    case 'W': return CRGB(190, 180, 160);   // white (mochi, snow)
    case 'w': return CRGB(90, 85, 75);      // shade of white
    case 'O': return CRGB(255, 90, 0);      // orange (mikan)
    case 'g': return CRGB(0, 120, 20);      // leaf green
    case 'G': return CRGB(20, 150, 30);     // bamboo
    case 'H': return CRGB(40, 190, 50);     // bamboo (front, lighter)
    case 'n': return CRGB(10, 70, 10);      // bamboo node
    case 'c': return CRGB(170, 190, 90);    // bamboo cut face
    case 'P': return CRGB(0, 80, 25);       // pine
    case 'U': return CRGB(255, 60, 120);    // plum blossom
    case 'S': return CRGB(150, 110, 40);    // straw
    case 'T': return CRGB(140, 80, 25);     // wood
    case 'F': return CRGB(200, 170, 140);   // daruma face
    case 'K': return CRGB::Black;
    default:  return CRGB::White;
  }
}

static CRGB lerpColor(const CRGB& a, const CRGB& b, float t) {
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  return CRGB(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t);
}

// ---- Twinkling stars ----
#define NUM_STARS 14
static int8_t starX[NUM_STARS], starY[NUM_STARS];
static uint8_t starPhase[NUM_STARS];

static void initStars(int maxY) {
  for (int i = 0; i < NUM_STARS; i++) {
    starX[i] = random8(MATRIX_W);
    starY[i] = random8(maxY);
    starPhase[i] = random8();
  }
}

static void drawStars(unsigned long step, uint8_t brightness) {
  for (int i = 0; i < NUM_STARS; i++) {
    uint8_t b = scale8(scale8(sin8(step * 6 + starPhase[i]), 140), brightness);
    setPixel(starX[i], starY[i], CRGB(b * 3 / 4, b * 3 / 4, b));
  }
}

// ---- Fireworks ----
struct Rocket {
  int16_t x, y, vy;   // 1/256 pixel
  uint8_t hue;
  uint8_t type;       // 0: ring, 1: gold willow, 2: two-color ring
  bool active;
};
static Rocket rockets[3];
static uint8_t skyFlash = 0;

static void clearFireworks() {
  for (auto& r : rockets) r.active = false;
  clearParticles();
  skyFlash = 0;
}

static void burst(const Rocket& r) {
  int n = (r.type == 2) ? 14 : 20;
  for (int i = 0; i < n; i++) {
    uint8_t angle = i * 256 / n + random8(6);
    int speed = random8(45, 65);
    int16_t vx = ((int)cos8(angle) - 128) * speed / 128;
    int16_t vy = ((int)sin8(angle) - 128) * speed / 128;
    if (r.type == 1) {
      spawnParticle(r.x, r.y, vx, vy, 2, random8(35, 50), CRGB(255, 150, 20));
    } else {
      spawnParticle(r.x, r.y, vx, vy, 1, random8(25, 35), CHSV(r.hue, 220, 255));
    }
  }
  if (r.type == 2) {   // inner ring in another color
    for (int i = 0; i < 8; i++) {
      uint8_t angle = i * 32;
      int16_t vx = ((int)cos8(angle) - 128) * 25 / 128;
      int16_t vy = ((int)sin8(angle) - 128) * 25 / 128;
      spawnParticle(r.x, r.y, vx, vy, 1, 25, CHSV(r.hue + 100, 200, 255));
    }
  }
  skyFlash = 40;
}

// chance: 0-255 probability per frame of launching a rocket
static void updateAndDrawFireworks(uint8_t chance) {
  // Brief flash of the sky when a firework bursts
  if (skyFlash > 0) {
    for (int i = 0; i < NUM_LEDS; i++) canvas[i] += CRGB(skyFlash / 4, skyFlash / 5, skyFlash / 6);
    skyFlash = skyFlash > 8 ? skyFlash - 8 : 0;
  }

  if (random8() < chance) {
    for (auto& r : rockets) {
      if (!r.active) {
        r = {(int16_t)(random8(3, 13) * 256), (int16_t)(MATRIX_H * 256),
             (int16_t)-random8(110, 140), random8(), (uint8_t)random8(3), true};
        break;
      }
    }
  }

  for (auto& r : rockets) {
    if (!r.active) continue;
    r.y += r.vy;
    r.vy += 3;
    // Sparks trailing behind the rocket
    spawnParticle(r.x + (int)random8(80) - 40, r.y, 0, 10, 0, random8(4, 8), CRGB(120, 70, 20));
    if (r.vy >= -10) {
      r.active = false;
      burst(r);
    }
  }
  updateAndDrawParticles();
  for (auto& r : rockets) {
    if (r.active) setPixel(r.x >> 8, r.y >> 8, CRGB(255, 200, 120));
  }
}

// ---- Scrolling text helper ----
// Draws text scrolled by "offset" pixels; colorFor(index, code, inFirst) picks colors.
// Returns the total width in pixels.
typedef CRGB (*TextColorFunc)(int letterIndex, uint32_t code, bool inFirst);

static int drawScrollText(const char* text, int firstBytes, int x, int y, TextColorFunc colorFor) {
  int cx = x;
  int letterIndex = 0;
  const char* p = text;
  while (true) {
    bool inFirst = (p - text) < firstBytes;
    uint32_t code = utf8Next(p);
    if (code == 0) break;
    int w = jpCharWidth(code);
    if (cx > -w && cx < MATRIX_W) drawJpChar(code, cx, y, colorFor(letterIndex, code, inFirst));
    if (code != ' ') letterIndex++;
    cx += w;
  }
  return cx - x;
}

// ============================================================
//  Scene: Message (year end / New Year)
// ============================================================
// ---- Messages (UTF-8). After changing Japanese text, run:
//        python3 tools/gen_jp_font.py
//      to add the new characters to the font (src/jp_font.h).
static const char* MSG_WINTER     = "寒い日が続きます";          // Dec 26-30
static const char* MSG_WINTER2    = "あたたかくしてね";
static const char* MSG_NEW_YEARS_EVE = "今日は大みそか";         // Dec 31
static const char* MSG_YEAR_END   = "よいお年を！";
static const char* MSG_GREETING   = "あけましておめでとう";
static const char* MSG_ETO        = "%d年 %s年";                  // year, eto reading
static const char* MSG_KOTOSHIMO  = "ことしもよろしく";
static const char* MSG_SEPARATOR  = " ◆ ";

static char message[200];
static int messageFirstBytes = 0;
static bool messageWinter = false;   // winter colors (Dec 26-30)
static const int TEXT_Y = 2;   // rows 2-13 (between the red and white bands)

static void buildMessage() {
  int period = currentPeriod();
  messageWinter = (period == PERIOD_WINTER);
  if (period == PERIOD_WINTER) {
    messageFirstBytes = strlen(MSG_WINTER);
    snprintf(message, sizeof(message), "%s%s%s", MSG_WINTER, MSG_SEPARATOR, MSG_WINTER2);
  } else if (period == PERIOD_EVE || period == PERIOD_JOYA) {
    messageFirstBytes = strlen(MSG_NEW_YEARS_EVE);
    snprintf(message, sizeof(message), "%s%s%s", MSG_NEW_YEARS_EVE, MSG_SEPARATOR, MSG_YEAR_END);
  } else {
    messageFirstBytes = strlen(MSG_GREETING);
    int year = celebratedYear();
    if (year > 0) {
      char eto[48];
      snprintf(eto, sizeof(eto), MSG_ETO, year, ETO_YOMI[etoIndex(year)]);
      snprintf(message, sizeof(message), "%s%s%s%s%s", MSG_GREETING, MSG_SEPARATOR,
               eto, MSG_SEPARATOR, MSG_KOTOSHIMO);
    } else {
      snprintf(message, sizeof(message), "%s%s%s", MSG_GREETING, MSG_SEPARATOR, MSG_KOTOSHIMO);
    }
  }
}

// Red and white (kohaku) bands on the top and bottom 2 rows
// (white and icy blue in winter)
static void drawKohakuBands(unsigned long step) {
  for (int y = 0; y < MATRIX_H; y++) {
    if (y >= 2 && y < MATRIX_H - 2) continue;
    int shift = (y < 2) ? step / 3 : -(int)(step / 3);   // top and bottom move in opposite ways
    for (int x = 0; x < MATRIX_W; x++) {
      bool red = (((x + shift) % 8 + 8) % 8) < 4;
      if (messageWinter) setPixel(x, y, red ? CRGB(0, 50, 140) : CRGB(120, 130, 150));
      else setPixel(x, y, red ? CRGB(200, 0, 0) : CRGB(130, 130, 130));
    }
  }
}

static CRGB messageColor(int letterIndex, uint32_t code, bool inFirst) {
  if (messageWinter) {
    if (code == 0x25C6) return CRGB(80, 160, 255);                   // ◆
    return inFirst ? CRGB(140, 200, 255) : CRGB(255, 200, 140);      // icy blue / warm
  }
  if (code == 0x25C6) return CRGB(220, 0, 0);                        // ◆
  if (inFirst) return CHSV(32 + (letterIndex % 2) * 8, 230, 255);   // gold
  return CRGB(255, 210, 150);                                        // warm white
}

static bool sceneMessage() {
  unsigned long step = animationStep;
  if (step == 0) {
    buildMessage();
    clearParticles();
  }
  clearCanvas();

  // Gold sparkles behind the text (snow in winter)
  if (messageWinter) {
    if (step == 0) initSnow();
    updateAndDrawSnow(8, MATRIX_H, 90);
  } else if (random8() < 40) {
    spawnParticle(random8(MATRIX_W) * 256, random8(2, MATRIX_H - 2) * 256, 0, 0, 0,
                  random8(8, 16), CRGB(120, 80, 0));
  }
  updateAndDrawParticles();
  drawKohakuBands(step);

  int width = drawScrollText(message, messageFirstBytes, MATRIX_W - (int)step, TEXT_Y, messageColor);
  return MATRIX_W - (int)step + width < 0;
}

// ============================================================
//  Scene: First sunrise (hatsuhinode) over the sea, Mt. Fuji on the left
// ============================================================
static const int HORIZON_Y = 12;          // rows 12-15 are the sea
static const int FUJI_TOP = 6;
static const char FUJI[6][11] = {
  "    WW    ",
  "   WWWW   ",
  "  WbWWbW  ",
  " bbbbbbbb ",
  "bbbbbbbbbb",
  "bbbbbbbbbb",
};

static const int SUNRISE_FRAMES = 320;   // 16 s
static const float SUN_X = 12.0f;        // sun center (between pixels 11 and 12)
static const float SUN_R = 3.2f;
static float sunriseDawn = 0;            // 0 = night, 1 = morning

static CRGB fujiPalette(char c, int x, int y) {
  if (c == 'W') return lerpColor(CRGB(40, 40, 70), CRGB(230, 170, 160), sunriseDawn);
  // Silhouette turns reddish in the morning light
  return lerpColor(CRGB(8, 8, 30), CRGB(70, 20, 40), sunriseDawn);
}

static bool sceneSunrise() {
  unsigned long step = animationStep;
  if (step == 0) initStars(9);

  // Sun rises from below the horizon
  float t = constrain(((float)step - 30) / 190.0f, 0.0f, 1.0f);
  t = t * (2 - t);                          // ease out (slows down at the top)
  float sunY = HORIZON_Y + SUN_R + 0.5f - 9.0f * t;
  sunriseDawn = constrain(((float)step - 10) / 150.0f, 0.0f, 1.0f);

  // Sky: dark blue at the top, glowing orange near the horizon around the sun
  for (int y = 0; y < HORIZON_Y; y++) {
    float k = y / (float)(HORIZON_Y - 1);
    for (int x = 0; x < MATRIX_W; x++) {
      float near = 1.0f - fabsf(x + 0.5f - SUN_X) / 16.0f;   // brighter on the sun side
      CRGB top = lerpColor(CRGB(0, 0, 12), CRGB(10, 25, 80), sunriseDawn);
      CRGB low = lerpColor(CRGB(4, 0, 16), CRGB(255, 80, 0), sunriseDawn * near);
      canvas[y * MATRIX_W + x] = lerpColor(top, low, k * k * k);
    }
  }
  drawStars(step, (uint8_t)(255 * (1 - sunriseDawn)));

  // The sun (only above the horizon)
  CRGB sunColor = lerpColor(CRGB(255, 25, 0), CRGB(255, 150, 20), t);
  for (int y = 0; y < HORIZON_Y; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      float dx = x + 0.5f - SUN_X, dy = y + 0.5f - sunY;
      float d = sqrtf(dx * dx + dy * dy);
      float a = constrain(SUN_R - d + 0.5f, 0.0f, 1.0f);
      if (a <= 0) continue;
      canvas[y * MATRIX_W + x] = lerpColor(canvas[y * MATRIX_W + x], sunColor, a);
    }
  }

  // Rays once the sun is up
  if (t > 0.9f) {
    uint8_t pulse = beatsin8(20, 60, 140);
    for (int a = 0; a < 8; a++) {
      uint8_t ang = a * 32 + 16;
      for (int r = 5; r <= 8; r++) {
        int x = (int)(SUN_X + ((int)cos8(ang) - 128) / 128.0f * r);
        int y = (int)(sunY + ((int)sin8(ang) - 128) / 128.0f * r);
        if (y >= HORIZON_Y) continue;
        uint8_t b = scale8(pulse, 255 - (r - 5) * 60);
        addPixel(x, y, CRGB(b, b * 3 / 5, 0));
      }
    }
  }

  // Thin clouds drifting in front of the sun, lit from below
  CRGB cloud = lerpColor(CRGB(15, 5, 30), CRGB(200, 90, 80), sunriseDawn);
  for (int k = 0; k < 2; k++) {
    int len = 6 - k;
    int cy = 6 + k * 3;
    int cx = (int)((step / (5 + k * 2) + k * 9) % 26) - 7;
    for (int i = 0; i < len; i++) setPixel(cx + i, cy, cloud);
  }

  drawSprite(&FUJI[0][0], 10, 6, 0, FUJI_TOP, fujiPalette);

  // Sea with the sun's reflection shimmering on the waves
  for (int y = HORIZON_Y; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      CRGB sea = lerpColor(CRGB(0, 2, 15), CRGB(10, 30, 70), sunriseDawn);
      uint8_t wave = sin8(x * 50 + y * 90 + step * 6);
      if (wave > 200) sea += CRGB(10, 10, 20);
      // Reflection: a column under the sun, wider near the horizon
      float w = (sunY < HORIZON_Y + SUN_R) ? (2.5f - (y - HORIZON_Y) * 0.4f) : 0;
      float dx = fabsf(x + 0.5f - SUN_X);
      if (dx < w && sin8(y * 70 + x * 30 + step * 9) > 90) {
        CRGB glint = sunColor;
        glint.nscale8_video((uint8_t)(200 * sunriseDawn));
        sea += glint;
      }
      canvas[y * MATRIX_W + x] = sea;
    }
  }

  return step >= SUNRISE_FRAMES;
}

// ============================================================
//  Scene: Kadomatsu (bamboo and pine decoration)
// ============================================================
static const char KADOMATSU[16][17] = {
  "       c        ",
  "       Hc       ",
  "       HH       ",
  "     c HH c     ",
  "     GcHHcG     ",
  "     GGnnGG     ",
  "     GGHHGG     ",
  "  PP GGHHGG PP  ",
  " PUPPnnHHnnPPUP ",
  "PPPPPGGHHGGPPPPP",
  " PPPPGGHHGGPPPP ",
  "   SSSSSSSSSS   ",
  "   TTTTTTTTTT   ",
  "   SSSSSSSSSS   ",
  "   TTTTTTTTTT   ",
  "    SSSSSSSS    ",
};

static const int KADOMATSU_FRAMES = 260;   // 13 s
static unsigned long kadoStep = 0;

static CRGB kadomatsuPalette(char c, int x, int y) {
  if (c == 'G' || c == 'H') {
    // Light shimmer running up the bamboo
    CRGB base = nyPalette(c, x, y);
    uint8_t wave = sin8(y * 24 + kadoStep * 6);
    base.nscale8_video(170 + scale8(wave, 85));
    return base;
  }
  if (c == 'U') return CHSV(240, 160, beatsin8(30, 150, 255));
  return nyPalette(c, x, y);
}

static bool sceneKadomatsu() {
  unsigned long step = kadoStep = animationStep;
  if (step == 0) { initSnow(); clearParticles(); }
  clearCanvas();
  updateAndDrawSnow(6, MATRIX_H, 120);

  // Grows from the pot upward (2 frames per row)
  int topRow = MATRIX_H - (int)(step / 2);
  if (topRow < 0) topRow = 0;
  for (int y = topRow; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      char c = KADOMATSU[y][x];
      if (c != ' ') setPixel(x, y, kadomatsuPalette(c, x, y));
    }
  }

  // Gold sparkles floating up once it is complete
  if (step > 32 && random8() < 70) {
    spawnParticle(random8(2, 14) * 256, random8(6, 12) * 256, (int)random8(20) - 10,
                  -random8(10, 25), 0, random8(12, 24), CRGB(255, 170, 30));
  }
  updateAndDrawParticles();

  return step >= KADOMATSU_FRAMES;
}

// ============================================================
//  Scene: Kagami mochi (parts drop and stack up)
// ============================================================
static const char KAGAMI[16][17] = {
  "       gg       ",
  "      OOOO      ",
  "     OOOOOO     ",
  "      OOOO      ",
  "    WWWWWWWW    ",
  "   WWWWWWWWWW   ",
  "    wwwwwwww    ",
  "  WWWWWWWWWWWW  ",
  " WWWWWWWWWWWWWW ",
  " WWWWWWWWWWWWWW ",
  "  wwwwwwwwwwww  ",
  "RRWWWWWWWWWWWWRR",
  "TTTTTTTTTTTTTTTT",
  "  TT  TTTT  TT  ",
  "  TTTTTTTTTTTT  ",
  "                ",
};
// Row ranges of each part: {first row, last row, drop start frame}
static const int KAGAMI_PARTS[4][3] = {
  {11, 15, 0},    // stand
  {7, 10, 12},    // bottom mochi
  {4, 6, 34},     // top mochi
  {0, 3, 56},     // mikan
};
static const int KAGAMI_DROP = 14;        // frames to fall
static const int KAGAMI_FRAMES = 220;     // 11 s
static unsigned long kagamiStep = 0;

static CRGB kagamiPalette(char c, int x, int y) {
  CRGB col = nyPalette(c, x, y);
  // A band of light sweeps across the mochi after it is complete
  if ((c == 'W' || c == 'O') && kagamiStep > 90) {
    int band = (int)((kagamiStep - 90) % 60) - 10;
    int d = abs(x + y / 2 - band);
    if (d < 3) col += CRGB(60 - d * 20, 60 - d * 20, 50 - d * 16);
  }
  return col;
}

static bool sceneKagamiMochi() {
  unsigned long step = kagamiStep = animationStep;
  if (step == 0) { clearParticles(); initSnow(); }
  clearCanvas();
  updateAndDrawSnow(5, MATRIX_H, 100);

  for (int part = 0; part < 4; part++) {
    int start = KAGAMI_PARTS[part][2];
    if ((int)step < start) continue;
    int u = step - start;
    int dy = 0;
    if (u < KAGAMI_DROP) {
      int r = KAGAMI_DROP - u;
      dy = -16 * r * r / (KAGAMI_DROP * KAGAMI_DROP);   // falling with gravity
    } else if (part == 3 && u < KAGAMI_DROP + 8) {
      dy = -(4 - abs(u - KAGAMI_DROP - 4)) / 2;          // the mikan bounces
    }
    if (u == KAGAMI_DROP && part > 0) {
      // Little puff when a part lands
      int y = KAGAMI_PARTS[part][1];
      for (int i = 0; i < 6; i++) {
        spawnParticle((i < 3 ? 2 : 13) * 256, y * 256, (i < 3 ? -1 : 1) * random8(20, 50),
                      -random8(10, 30), 2, random8(8, 14), CRGB(120, 110, 100));
      }
    }
    for (int y = KAGAMI_PARTS[part][0]; y <= KAGAMI_PARTS[part][1]; y++) {
      for (int x = 0; x < MATRIX_W; x++) {
        char c = KAGAMI[y][x];
        if (c != ' ') setPixel(x, y + dy, kagamiPalette(c, x, y));
      }
    }
  }
  updateAndDrawParticles();

  return step >= KAGAMI_FRAMES;
}

// ============================================================
//  Scene: Fireworks
// ============================================================
static const int FIREWORKS_FRAMES = 300;   // 15 s

static bool sceneFireworks() {
  unsigned long step = animationStep;
  if (step == 0) { clearFireworks(); initStars(12); }
  clearCanvas();
  drawStars(step, 160);
  updateAndDrawFireworks(step < FIREWORKS_FRAMES - 40 ? 14 : 0);
  return step >= FIREWORKS_FRAMES;
}

// ============================================================
//  Scene: Kite flying
// ============================================================
static const char KITE[8][9] = {
  "RRRRRRRR",
  "RWWWWWWR",
  "RWWRRWWR",
  "RWRRRRWR",
  "RWRRRRWR",
  "RWWRRWWR",
  "RWWWWWWR",
  "RRRRRRRR",
};
static const int KITE_FRAMES = 260;   // 13 s

static bool sceneKite() {
  unsigned long step = animationStep;

  // Blue sky
  for (int y = 0; y < MATRIX_H; y++) {
    CRGB c = lerpColor(CRGB(0, 20, 90), CRGB(40, 100, 170), y / 15.0f);
    for (int x = 0; x < MATRIX_W; x++) canvas[y * MATRIX_W + x] = c;
  }
  // Clouds drifting by
  for (int k = 0; k < 2; k++) {
    int cx = MATRIX_W - (int)((step / 3 + k * 14) % 30);
    int cy = 3 + k * 8;
    CRGB w(110, 110, 120);
    for (int i = 0; i < 5; i++) setPixel(cx + i, cy, w);
    for (int i = 1; i < 4; i++) setPixel(cx + i, cy - 1, w);
  }

  // The kite sways in the wind
  int kx = 6 + ((int)sin8(step * 3) - 128) * 3 / 128;
  int ky = 2 + ((int)sin8(step * 5 + 60) - 128) * 1 / 100;

  // String to the bottom-left corner
  drawLine(kx + 3, ky + 7, 0, MATRIX_H - 1, CRGB(70, 60, 50));

  // Two tails waving under the kite
  for (int tail = 0; tail < 2; tail++) {
    int tx = kx + (tail == 0 ? 1 : 6);
    for (int i = 0; i < 7; i++) {
      int wx = tx + ((int)sin8(i * 40 - step * 12 + tail * 50) - 128) * (i + 1) / 256;
      setPixel(wx, ky + 8 + i, (i % 2 == 0) ? CRGB(255, 180, 0) : CRGB(220, 0, 0));
    }
  }
  drawSprite(&KITE[0][0], 8, 8, kx, ky, nyPalette);

  return step >= KITE_FRAMES;
}

// ============================================================
//  Scene: Eto (zodiac of the year) - sheep walks by, then a seal stamp
//  (New Year only)
// ============================================================
static const char SHEEP[6][13] = {
  "  wWwWwW    ",
  " wWwWwWwWff ",
  "wWwWwWwWwfKf",
  "WwWwWwWwWfff",
  "wWwWwWwWw ff",
  " WwWwWwWw   ",
};
static const char SHEEP_LEGS[2][2][13] = {
  {"  f f  f f  ", "  f f  f f  "},
  {"  f f  f f  ", " f  f f  f  "},
};
static const int SHEEP_WALK_FRAMES = (MATRIX_W + 12) * 3;   // 3 frames per pixel
static const int STAMP_FRAMES = 120;

static CRGB sheepPalette(char c, int x, int y) {
  switch (c) {
    case 'W': return CRGB(190, 180, 150);
    case 'w': return CRGB(130, 120, 100);
    case 'f': return CRGB(90, 60, 40);
    default:  return nyPalette(c, x, y);
  }
}

static bool sceneEto() {
  unsigned long step = animationStep;
  int year = celebratedYear();
  int eto = (year > 0) ? etoIndex(year) : ETO_SHEEP;
  int walk = (eto == ETO_SHEEP) ? SHEEP_WALK_FRAMES : 0;   // the sheep only in sheep years
  if (step == 0) { clearParticles(); initSnow(); }
  clearCanvas();

  if ((int)step < walk) {
    // Snowy field and a walking sheep
    updateAndDrawSnow(6, MATRIX_H - 2, 120);
    for (int x = 0; x < MATRIX_W; x++) {
      setPixel(x, MATRIX_H - 2, CRGB(80, 80, 95));
      setPixel(x, MATRIX_H - 1, CRGB(50, 50, 60));
    }
    int x = -12 + (int)step / 3;
    int bob = ((step / 6) % 2 == 0) ? 0 : 1;
    drawSprite(&SHEEP[0][0], 12, 6, x, 6 + bob, sheepPalette);
    drawSprite(&SHEEP_LEGS[(step / 6) % 2][0][0], 12, 2, x, 12, sheepPalette);
    return false;
  }

  // Seal stamp with the zodiac kanji
  int u = step - walk;
  int dy = (u < 4) ? -(4 - u) : 0;                      // pressed down
  CRGB red = (u < 4) ? CRGB(255, 120, 120) : CRGB(190, 0, 0);
  for (int y = 1; y < 15; y++)
    for (int x = 1; x < 15; x++) setPixel(x, y + dy, red);
  const char* p = ETO_KANJI[eto];
  drawJpChar(utf8Next(p), 2, 2 + dy, CRGB(230, 220, 200));

  if (u == 4) {
    for (int i = 0; i < 24; i++) {
      uint8_t a = random8();
      spawnParticle(8 * 256, 8 * 256, ((int)cos8(a) - 128) / 2, ((int)sin8(a) - 128) / 2, 0,
                    random8(15, 25), CRGB(255, 170, 30));
    }
  }
  updateAndDrawParticles();

  return u >= STAMP_FRAMES;
}

// ============================================================
//  Scene: Daruma (rocks, then the eyes are painted in)
// ============================================================
static const char DARUMA[16][17] = {
  "                ",
  "     RRRRRR     ",
  "   RRRRRRRRRR   ",
  "  RRRRRRRRRRRR  ",
  " RRRFFFFFFFFRRR ",
  " RRFKKFFFFKKFRR ",
  "RRFeeeFFFFeeeFRR",
  "RRFepeFFFFeqeFRR",
  "RRFeeeFFFFeeeFRR",
  "RRFFFFKKKKFFFFRR",
  "RRRFKFFFFFFKFRRR",
  "RRRRFKKKKKKFRRRR",
  "RRRRRRRRRRRRRRRR",
  " RRYYYYYYYYYYRR ",
  "  RRRRRRRRRRRR  ",
  "    RRRRRRRR    ",
};
static const int DARUMA_EYE1 = 90;    // the right eye (viewer's right) is painted first
static const int DARUMA_EYE2 = 170;
static const int DARUMA_FRAMES = 260;

static bool sceneDaruma() {
  unsigned long step = animationStep;
  if (step == 0) { clearParticles(); initSnow(); }
  clearCanvas();
  updateAndDrawSnow(6, MATRIX_H, 100);

  // Rocking: upper rows shift more (pivot at the bottom)
  int rock = (int)sin8(step * 4) - 128;
  if (step > DARUMA_EYE2) rock = rock * 3 / 2;   // happy rocking with both eyes
  for (int y = 0; y < MATRIX_H; y++) {
    int shift = rock * (15 - y) / (15 * 64);   // up to about 2 pixels at the top
    for (int x = 0; x < MATRIX_W; x++) {
      char c = DARUMA[y][x];
      if (c == ' ') continue;
      CRGB col;
      if (c == 'e') col = CRGB(220, 220, 220);
      else if (c == 'q') col = (step >= DARUMA_EYE1) ? CRGB::Black : CRGB(220, 220, 220);
      else if (c == 'p') col = (step >= DARUMA_EYE2) ? CRGB::Black : CRGB(220, 220, 220);
      else col = nyPalette(c, x, y);
      setPixel(x + shift, y, col);
    }
  }

  // Sparkles when each eye is painted
  if (step == DARUMA_EYE1 || step == DARUMA_EYE2) {
    int ex = (step == DARUMA_EYE1) ? 11 : 4;
    int n = (step == DARUMA_EYE2) ? 30 : 12;
    for (int i = 0; i < n; i++) {
      uint8_t a = random8();
      spawnParticle(ex * 256, 7 * 256, ((int)cos8(a) - 128) / 2, ((int)sin8(a) - 128) / 2, 1,
                    random8(12, 24), CRGB(255, 170, 30));
    }
  }
  updateAndDrawParticles();

  return step >= DARUMA_FRAMES;
}

// ============================================================
//  Scene: Joya no kane (temple bell on New Year's Eve)
// ============================================================
static const char TEMPLE_BELL[10][11] = {
  "  ZZZZZZ  ",
  " ZzZZZZzZ ",
  " ZZZZZZZZ ",
  " zzzzzzzz ",
  " ZZzZZzZZ ",
  " ZZZZZZZZ ",
  " ZZZYYZZZ ",
  " ZZZZZZZZ ",
  "zzzzzzzzzz",
  "ZZZZZZZZZZ",
};
static const int BELL_X = 4, BELL_Y = 2;
static const int BELL_CYCLE = 64;      // one strike
static const int BELL_HIT = 36;        // frame in the cycle when the log hits
static const int BELL_FRAMES = BELL_CYCLE * 4;
static uint8_t bellGlow = 0;

static CRGB bellPalette(char c, int x, int y) {
  CRGB col;
  switch (c) {
    case 'Z': col = CRGB(120, 85, 35); break;
    case 'z': col = CRGB(60, 40, 15); break;
    case 'Y': col = CRGB(200, 140, 40); break;
    default:  col = nyPalette(c, x, y);
  }
  col += CRGB(bellGlow, bellGlow * 3 / 4, bellGlow / 4);
  return col;
}

static bool sceneBell() {
  unsigned long step = animationStep;
  if (step == 0) { initSnow(); initStars(6); }
  clearCanvas();
  drawStars(step, 120);
  updateAndDrawSnow(8, MATRIX_H, 110);

  int t = step % BELL_CYCLE;
  int sinceHit = t - BELL_HIT;
  if (sinceHit < 0) sinceHit += BELL_CYCLE;
  if (step < BELL_HIT) sinceHit = 999;   // no ripple before the first strike

  // Ripples of sound spreading out
  if (sinceHit < 40) {
    float r = sinceHit * 0.35f + 3;
    uint8_t b = 120 - sinceHit * 3;
    for (int y = 0; y < MATRIX_H; y++) {
      for (int x = 0; x < MATRIX_W; x++) {
        float dx = x - 8.5f, dy = y - 7.0f;
        float d = fabsf(sqrtf(dx * dx + dy * dy) - r);
        if (d < 0.7f) addPixel(x, y, CRGB(b, b * 3 / 4, b / 4));
      }
    }
  }

  // Roof beam and hanger
  for (int x = 0; x < MATRIX_W; x++) setPixel(x, 0, CRGB(70, 35, 10));
  setPixel(8, 1, CRGB(70, 35, 10)); setPixel(9, 1, CRGB(70, 35, 10));

  // Log (shumoku): pulled back slowly, then swings into the bell
  int logX;
  if (t < 30) logX = -(t / 10);               // 0 .. -3
  else if (t < BELL_HIT) logX = -3 + (t - 30) / 2;
  else logX = 0;
  CRGB rope(60, 50, 30);
  drawLine(1, 0, logX + 1, 7, rope);
  drawLine(3, 0, logX + 3, 7, rope);
  for (int i = 0; i < 4; i++) setPixel(logX + i, 8, CRGB(140, 80, 25));

  // The bell shakes and glows after the strike
  int shake = (sinceHit < 8) ? ((sinceHit % 2) ? 1 : -1) : 0;
  bellGlow = (sinceHit < 30) ? (30 - sinceHit) * 3 : 0;
  drawSprite(&TEMPLE_BELL[0][0], 10, 10, BELL_X + shake, BELL_Y, bellPalette);

  return step >= BELL_FRAMES;
}

// ============================================================
//  Scene: Toshikoshi soba (noodles on New Year's Eve)
// ============================================================
static const char SOBA[9][17] = {
  "          rr    ",
  "   NnNn  EEEr   ",
  " nNnLnNnEEEEEnn ",
  "DDDDDDDDDDDDDDDD",
  " RRRRRRRRRRRRRR ",
  "  RRRRRRRRRRRR  ",
  "   RRRYYYYRRR   ",
  "    RRRRRRRR    ",
  "     DDDDDD     ",
};
static const int SOBA_Y = 6;
static const int SOBA_FRAMES = 220;

static CRGB sobaPalette(char c, int x, int y) {
  switch (c) {
    case 'n': return CRGB(110, 80, 45);    // soba noodles
    case 'N': return CRGB(70, 50, 25);
    case 'L': return CRGB(30, 160, 20);    // green onion
    case 'E': return CRGB(230, 150, 30);   // tempura
    case 'r': return CRGB(230, 40, 0);     // shrimp tail
    default:  return nyPalette(c, x, y);
  }
}

static bool sceneSoba() {
  unsigned long step = animationStep;
  clearCanvas();

  // Chopsticks
  drawLine(11, 0, 14, 7, CRGB(110, 70, 25));
  drawLine(13, 0, 15, 6, CRGB(110, 70, 25));

  // Steam rising in three wisps
  for (int k = 0; k < 3; k++) {
    int baseX = (3 + k * 4) * 256;
    for (int y = 0; y < SOBA_Y + 1; y++) {
      int32_t x = baseX + ((int)sin8(y * 35 - step * 5 + k * 85) - 128) * 3;
      uint8_t b = 15 + y * 9;
      drawSoftPoint(x, y * 256, b);
    }
  }

  drawSprite(&SOBA[0][0], 16, 9, 0, SOBA_Y, sobaPalette);
  return step >= SOBA_FRAMES;
}

// ============================================================
//  Scene: Kamakura (snow hut lit from inside, winter)
// ============================================================
static const char KAMAKURA[10][17] = {
  "     WWWWWW     ",
  "   WWWWWWWWWW   ",
  "  WWWWWWWWWWWW  ",
  " WWWWWLLLLWWWWW ",
  " WWWWLLLLLLWWWW ",
  "WWWWWLLCLLLWWWWW",
  "WWWWWLLLLLLWWWWW",
  "wwwwwwwwwwwwwwww",
  "wwwwwwwwwwwwwwww",
  "wwwwwwwwwwwwwwww",
};
static const int KAMAKURA_Y = 6;
static const int KAMAKURA_FRAMES = 280;
static uint8_t kamakuraFlicker = 200;

static CRGB kamakuraPalette(char c, int x, int y) {
  switch (c) {
    case 'W': {   // dome, lighter at the top-left
      uint8_t b = 120 - y * 6 - x * 2;
      return CRGB(b, b, b + 20);
    }
    case 'w': {   // snow on the ground, lit by the entrance
      int d = abs(x - 7);
      uint8_t warm = (y == 7 && d < 4) ? (4 - d) * 12 : 0;
      return CRGB(45 + warm, 45 + warm / 2, 60);
    }
    case 'L': return CRGB(scale8(255, kamakuraFlicker), scale8(110, kamakuraFlicker), 0);
    case 'C': return CRGB(255, 230, 120);
    default:  return nyPalette(c, x, y);
  }
}

static bool sceneKamakura() {
  unsigned long step = animationStep;
  if (step == 0) { initSnow(); initStars(6); }
  clearCanvas();
  drawStars(step, 150);
  // Moon
  setPixel(2, 1, CRGB(200, 180, 80)); setPixel(3, 1, CRGB(200, 180, 80));
  setPixel(2, 2, CRGB(200, 180, 80)); setPixel(3, 2, CRGB(160, 140, 60));

  // Candle light flickers
  kamakuraFlicker = qadd8(170, scale8(inoise8(step * 20), 85));
  drawSprite(&KAMAKURA[0][0], 16, 10, 0, KAMAKURA_Y, kamakuraPalette);
  updateAndDrawSnow(12, MATRIX_H - 3, 200);

  return step >= KAMAKURA_FRAMES;
}

// ============================================================
//  Scene: Snowy village at night (winter)
// ============================================================
static const char VILLAGE[9][17] = {
  "  WWWW          ",
  " WWWWWW    WWW  ",
  "WWWWWWWW  WWWWW ",
  " BBBBBB  WWWWWWW",
  " BYYBBB   BBBBB ",
  " BYYBBB   BYBYB ",
  " BBBBBB   BBBBB ",
  "wwwwwwwwwwwwwwww",
  "wwwwwwwwwwwwwwww",
};
static const int VILLAGE_Y = 7;
static const int VILLAGE_FRAMES = 280;
static unsigned long villageStep = 0;

static CRGB villagePalette(char c, int x, int y) {
  switch (c) {
    case 'W': return CRGB(110, 110, 130);   // snow on the roofs
    case 'w': return CRGB(45, 45, 60);
    case 'B': return CRGB(40, 20, 8);       // wooden walls
    case 'Y': {                             // lit windows
      uint8_t f = 200 + scale8(inoise8(x * 40, villageStep * 8), 55);
      return CRGB(f, f * 3 / 5, f / 6);
    }
    default:  return nyPalette(c, x, y);
  }
}

static bool sceneVillage() {
  unsigned long step = villageStep = animationStep;
  if (step == 0) { initSnow(); initStars(6); }
  clearCanvas();
  drawStars(step, 150);
  // Moon (crescent)
  setPixel(12, 1, CRGB(200, 180, 80)); setPixel(13, 1, CRGB(200, 180, 80));
  setPixel(12, 2, CRGB(200, 180, 80));
  setPixel(12, 3, CRGB(200, 180, 80)); setPixel(13, 3, CRGB(200, 180, 80));

  // Smoke from the chimney
  for (int y = 0; y < 7; y++) {
    int32_t x = 5 * 256 + ((int)sin8(y * 30 - step * 4) - 128) * 2 + y * 40;
    drawSoftPoint(x, (VILLAGE_Y - 1 - y) * 256, (uint8_t)(50 - y * 6));
  }
  setPixel(5, VILLAGE_Y - 1, CRGB(60, 30, 15));   // chimney

  drawSprite(&VILLAGE[0][0], 16, 9, 0, VILLAGE_Y, villagePalette);
  updateAndDrawSnow(14, MATRIX_H - 2, 200);

  return step >= VILLAGE_FRAMES;
}

// ============================================================
//  Special: countdown and celebration
// ============================================================
enum { SPECIAL_NONE, SPECIAL_COUNTDOWN, SPECIAL_CELEBRATE };

static int specialMode(struct tm* out = nullptr) {
  struct tm t;
  if (testMode == 3 || testMode == 4) {
    // Check mode: pretend it is Dec 31 23:59 / Jan 1 00:00
    memset(&t, 0, sizeof(t));
    t.tm_sec = (millis() / 1000) % 60;
    if (out) *out = t;
    return (testMode == 3) ? SPECIAL_COUNTDOWN : SPECIAL_CELEBRATE;
  }
  if (!getNow(t)) return SPECIAL_NONE;
  if (out) *out = t;
  if (t.tm_mon == 11 && t.tm_mday == 31 && t.tm_hour == 23 && t.tm_min == 59) return SPECIAL_COUNTDOWN;
  if (t.tm_mon == 0 && t.tm_mday == 1 && t.tm_hour == 0 && t.tm_min < 3) return SPECIAL_CELEBRATE;
  return SPECIAL_NONE;
}

bool newYearSpecialActive() {
  return specialMode() != SPECIAL_NONE;
}

// Border pixel number i (0-59) clockwise from the top-left corner
static void borderPixel(int i, int& x, int& y) {
  if (i < 16)      { x = i;           y = 0; }
  else if (i < 31) { x = 15;          y = i - 15; }
  else if (i < 46) { x = 45 - i;      y = 15; }
  else             { x = 0;           y = 60 - i; }
}

static void drawCountdown(const struct tm& t) {
  static int lastSec = -1;
  static int flash = 0;
  if (t.tm_sec != lastSec) { lastSec = t.tm_sec; flash = 6; }
  int left = 60 - t.tm_sec;   // 60 .. 1

  clearCanvas();
  bool finalTen = left <= 10;
  for (int i = 0; i < left; i++) {
    int x, y;
    borderPixel(i, x, y);
    setPixel(x, y, finalTen ? CRGB(200, 0, 0) : CRGB(160, 100, 0));
  }

  char num[4];
  snprintf(num, sizeof(num), "%d", left);
  int w = jpTextWidth(num);
  CRGB color = finalTen ? CRGB(255, 40, 20) : CRGB(255, 190, 80);
  if (flash > 0) { color += CRGB(flash * 20, flash * 20, flash * 20); flash--; }
  const char* p = num;
  int x = (MATRIX_W - w) / 2;
  uint32_t code;
  while ((code = utf8Next(p)) != 0) x += drawJpChar(code, x, 2, color);
}

static CRGB celebrateColor(int letterIndex, uint32_t code, bool inFirst) {
  return CHSV(letterIndex * 25 + animationStep * 2, 200, 255);   // rainbow
}

static void drawCelebration() {
  static unsigned long frame = 0;
  static bool started = false;
  if (!started) { clearFireworks(); started = true; }
  clearCanvas();
  updateAndDrawFireworks(40);   // lots of fireworks
  // Dim the fireworks behind the text a little
  for (int i = 0; i < NUM_LEDS; i++) canvas[i].nscale8_video(170);
  // Scroll the greeting over and over
  int loop = MATRIX_W + jpTextWidth(MSG_GREETING) + 4;
  drawScrollText(MSG_GREETING, 0, MATRIX_W - (int)(frame % loop), TEXT_Y, celebrateColor);
  frame++;
}

// ============================================================
//  Theme interface
// ============================================================
typedef bool (*SceneFunc)();

struct SceneEntry {
  SceneFunc func;
  const char* id;   // shown in the web preview (see web_page.h)
};

// Scene order for each period - add / remove / reorder scenes here
static const SceneEntry WINTER_SCENES[] = {   // Dec 26 - Dec 30, and after matsu-no-uchi
  {sceneMessage, "message"},
  {sceneKamakura, "kamakura"},
  {christmasSceneSnowman, "snowman"},
  {sceneVillage, "village"},
  {christmasSceneCrystal, "crystal"},
};
static const SceneEntry YEAR_END_SCENES[] = {   // Dec 31 until JOYA_START_HOUR
  {sceneMessage, "message"},
  {sceneKadomatsu, "kadomatsu"},
  {sceneSoba, "soba"},
  {sceneKagamiMochi, "kagami"},
};
static const SceneEntry NEW_YEARS_EVE_SCENES[] = {   // Dec 31 from JOYA_START_HOUR
  {sceneMessage, "message"},
  {sceneBell, "bell"},
  {sceneSoba, "soba"},
  {sceneKadomatsu, "kadomatsu"},
  {sceneBell, "bell"},
  {sceneKagamiMochi, "kagami"},
};
static const SceneEntry NEW_YEAR_SCENES[] = {   // Jan 1 - MATSUNOUCHI_LAST_DAY
  {sceneSunrise, "sunrise"},
  {sceneMessage, "message"},
  {sceneFireworks, "fireworks"},
  {sceneKadomatsu, "kadomatsu"},
  {sceneKagamiMochi, "kagami"},
  {sceneKite, "kite"},
  {sceneEto, "eto"},
  {sceneDaruma, "daruma"},
};
static const int WINTER_COUNT = sizeof(WINTER_SCENES) / sizeof(WINTER_SCENES[0]);
static const int YEAR_END_COUNT = sizeof(YEAR_END_SCENES) / sizeof(YEAR_END_SCENES[0]);
static const int NEW_YEARS_EVE_COUNT = sizeof(NEW_YEARS_EVE_SCENES) / sizeof(NEW_YEARS_EVE_SCENES[0]);
static const int NEW_YEAR_COUNT = sizeof(NEW_YEAR_SCENES) / sizeof(NEW_YEAR_SCENES[0]);

static const char* currentSceneId = "";
static int currentPeriodValue = PERIOD_NEW_YEAR;

const char* newYearSceneId() { return currentSceneId; }

const char* newYearPeriodId() {
  switch (currentPeriodValue) {
    case PERIOD_WINTER: return "winter";
    case PERIOD_EVE:    return "eve";
    case PERIOD_JOYA:   return "joya";
    default:            return "newyear";
  }
}

bool runNewYearAnimation(int mode) {
  (void)mode;   // scenes are chosen here by date
  static int sceneIndex = 0;
  static int lastPeriod = -1;
  static bool wasSpecial = false;

  struct tm t;
  int special = specialMode(&t);
  if (special != SPECIAL_NONE) {
    if (special == SPECIAL_COUNTDOWN) { drawCountdown(t); currentSceneId = "countdown"; }
    else { drawCelebration(); currentSceneId = "celebration"; }
    wasSpecial = true;
    return false;   // stays until the special time is over
  }
  if (wasSpecial) {   // start a fresh scene afterwards
    wasSpecial = false;
    clearCanvas();
    return true;
  }

  int period = currentPeriodValue = currentPeriod();
  if (period != lastPeriod) {
    if (lastPeriod >= 0 && animationStep > 0) {   // the date changed: restart the list
      lastPeriod = period;
      sceneIndex = 0;
      clearCanvas();
      return true;
    }
    lastPeriod = period;
    sceneIndex = 0;
  }

  const SceneEntry* scenes = NEW_YEAR_SCENES;
  int count = NEW_YEAR_COUNT;
  if (period == PERIOD_WINTER)    { scenes = WINTER_SCENES;        count = WINTER_COUNT; }
  else if (period == PERIOD_EVE)  { scenes = YEAR_END_SCENES;      count = YEAR_END_COUNT; }
  else if (period == PERIOD_JOYA) { scenes = NEW_YEARS_EVE_SCENES; count = NEW_YEARS_EVE_COUNT; }
  if (sceneIndex >= count) sceneIndex = 0;

  currentSceneId = scenes[sceneIndex].id;
  bool done = scenes[sceneIndex].func();
  if (done) sceneIndex = (sceneIndex + 1) % count;
  return done;
}

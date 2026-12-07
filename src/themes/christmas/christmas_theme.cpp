#include "christmas_theme.h"
#include <Arduino.h>
#include <time.h>
#include "../../display.h"

// External references from main
extern unsigned long animationStep;   // frames since the scene started (50 ms each)

// ============================================================
//  Colors / palette
// ============================================================
static CRGB basePalette(char c, int x, int y) {
  switch (c) {
    case 'G': return CRGB(0, 170, 30);     // green
    case 'R': return CRGB(220, 0, 0);      // red
    case 'D': return CRGB(110, 0, 0);      // dark red
    case 'Y': return CRGB(255, 170, 0);    // gold
    case 'B': return CRGB(90, 40, 5);      // brown
    case 'W': return CRGB(170, 170, 190);  // snow white
    case 'w': return CRGB(60, 60, 80);     // dim white (ground)
    case 'O': return CRGB(255, 70, 0);     // orange (carrot)
    case 'F': return CRGB(255, 140, 90);   // skin
    case 'M': return CRGB(200, 180, 80);   // moon
    case 'K': return CRGB::Black;          // black (drawn as "off")
    default:  return CRGB::White;
  }
}

static const CRGB ORNAMENT_COLORS[] = {
  CRGB(255, 0, 0), CRGB(0, 60, 255), CRGB(255, 160, 0), CRGB(255, 0, 140),
};

// ============================================================
//  Falling snow
// ============================================================
// ---- Snow settings (adjust here) ----
#define MAX_FLAKES 24
static const uint8_t SNOW_FALL_MIN  = 10;   // fall speed, 1/256 pixel per frame
static const uint8_t SNOW_FALL_MAX  = 24;   //   (20 = about 1.6 pixel/s)
static const uint8_t SNOW_SWAY_MIN  = 90;   // sway width, 1/256 pixel (256 = 1 pixel each side)
static const uint8_t SNOW_SWAY_MAX  = 220;
static const uint8_t SNOW_SWAY_SPEED_MIN = 2;  // sway speed (phase step per frame)
static const uint8_t SNOW_SWAY_SPEED_MAX = 5;

// Number of flakes per scene
static const int SNOW_TREE     = 8;
static const int SNOW_MESSAGE  = 6;
static const int SNOW_SNOWMAN  = 14;
static const int SNOW_PRESENT  = 5;
static const int SNOW_BELLS    = 6;
static const int SNOW_REINDEER = 6;

struct Flake {
  int16_t baseX;     // center of the sway, 1/256 pixel
  int16_t y;         // 1/256 pixel
  uint8_t fall;      // fall speed
  uint8_t sway;      // sway width
  uint8_t swaySpeed; // sway speed
  uint8_t phase;     // sway phase
  uint8_t bright;
};
static Flake flakes[MAX_FLAKES];

static void resetFlake(Flake& f, bool anywhere) {
  f.baseX = random16(MATRIX_W * 256);
  f.y = anywhere ? random16(MATRIX_H * 256) : -(int16_t)random16(256, 4 * 256);
  f.fall = random8(SNOW_FALL_MIN, SNOW_FALL_MAX + 1);
  f.sway = random8(SNOW_SWAY_MIN, SNOW_SWAY_MAX + 1);
  f.swaySpeed = random8(SNOW_SWAY_SPEED_MIN, SNOW_SWAY_SPEED_MAX + 1);
  f.phase = random8();
  f.bright = random8(90, 200);
}

static void initSnow() {
  for (int i = 0; i < MAX_FLAKES; i++) resetFlake(flakes[i], true);
}

// Draw a point at sub-pixel position (1/256 pixel) spread over 2x2 pixels,
// so it glides smoothly instead of jumping pixel by pixel.
static void drawSoftPoint(int32_t x, int32_t y, uint8_t bright) {
  int px = x >> 8, py = y >> 8;
  uint8_t fx = x & 0xFF, fy = y & 0xFF;
  uint8_t w00 = scale8(255 - fx, 255 - fy);
  uint8_t w10 = scale8(fx, 255 - fy);
  uint8_t w01 = scale8(255 - fx, fy);
  uint8_t w11 = scale8(fx, fy);
  uint8_t b;
  b = scale8(bright, w00); addPixel(px,     py,     CRGB(b, b, b));
  b = scale8(bright, w10); addPixel(px + 1, py,     CRGB(b, b, b));
  b = scale8(bright, w01); addPixel(px,     py + 1, CRGB(b, b, b));
  b = scale8(bright, w11); addPixel(px + 1, py + 1, CRGB(b, b, b));
}

// count: number of flakes, groundY: flakes disappear at this row
static void updateAndDrawSnow(int count, int groundY, uint8_t brightScale = 255) {
  if (count > MAX_FLAKES) count = MAX_FLAKES;
  for (int i = 0; i < count; i++) {
    Flake& f = flakes[i];
    f.y += f.fall;
    f.phase += f.swaySpeed;
    if ((f.y >> 8) >= groundY) resetFlake(f, false);

    // Sway left and right like a falling leaf
    int32_t x = f.baseX + (((int32_t)sin8(f.phase) - 128) * f.sway) / 128;
    // Wrap horizontally
    int32_t w = MATRIX_W * 256;
    x = ((x % w) + w) % w;

    drawSoftPoint(x, f.y, scale8(f.bright, brightScale));
  }
}

// ============================================================
//  Particles (sparkles, sleigh trail, present burst)
// ============================================================
#define MAX_PARTICLES 64

struct Particle {
  int16_t x, y;     // 1/256 pixel
  int16_t vx, vy;   // 1/256 pixel per frame
  int8_t gravity;
  uint8_t life, maxLife;
  CRGB color;
};
static Particle particles[MAX_PARTICLES];

static void clearParticles() {
  for (int i = 0; i < MAX_PARTICLES; i++) particles[i].life = 0;
}

static void spawnParticle(int16_t x, int16_t y, int16_t vx, int16_t vy,
                          int8_t gravity, uint8_t life, CRGB color) {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (particles[i].life == 0) {
      particles[i] = {x, y, vx, vy, gravity, life, life, color};
      return;
    }
  }
}

static void updateAndDrawParticles() {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    Particle& p = particles[i];
    if (p.life == 0) continue;
    p.vy += p.gravity;
    p.x += p.vx;
    p.y += p.vy;
    p.life--;
    CRGB c = p.color;
    c.nscale8_video(p.life * 255 / p.maxLife);
    addPixel(p.x >> 8, p.y >> 8, c);
  }
}

// ============================================================
//  Scene 0: Christmas tree
// ============================================================
// G = tree, o = ornament, Y = star, B = trunk
static const char TREE[16][17] = {
  "       YY       ",
  "      YYYY      ",
  "       GG       ",
  "      GoGG      ",
  "     GGGGoG     ",
  "      GGGG      ",
  "     oGGGGG     ",
  "    GGGGoGGG    ",
  "   GGoGGGGGoG   ",
  "     GGGGGG     ",
  "    GGoGGGoG    ",
  "   GGGGGoGGGG   ",
  "  GoGGGGGGGGoG  ",
  " GGGGoGGGGGoGGG ",
  "      BBBB      ",
  "      BBBB      ",
};

static const int TREE_GROW_FRAMES = 32;   // 2 frames per row
static const int TREE_SCENE_FRAMES = 300; // 15 s

static CRGB treePixel(char c, int x, int y, unsigned long step) {
  switch (c) {
    case 'G': {
      // Light wave flowing down the tree
      uint8_t wave = sin8(x * 12 + y * 20 - step * 8);
      return CHSV(96, 255, 80 + scale8(wave, 175));
    }
    case 'o': {
      // Ornaments change color in turn and pulse
      int idx = (x * 7 + y * 3 + step / 6) % 4;
      CRGB col = ORNAMENT_COLORS[idx];
      col.nscale8_video(150 + scale8(sin8(step * 10 + x * 40), 105));
      return col;
    }
    case 'Y':
      return CHSV(40, 200, beatsin8(40, 150, 255));
    default:
      return basePalette(c, x, y);
  }
}

static bool sceneTree() {
  unsigned long step = animationStep;
  if (step == 0) initSnow();

  clearCanvas();
  updateAndDrawSnow(SNOW_TREE, MATRIX_H);

  // Grow from the bottom row upward
  int topRow = MATRIX_H - (int)(step / 2);
  if (topRow < 0) topRow = 0;

  for (int y = topRow; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      char c = TREE[y][x];
      if (c == ' ') continue;
      setPixel(x, y, treePixel(c, x, y, step));
    }
  }

  // Star lights up with a white flash when the tree is complete
  if (step >= TREE_GROW_FRAMES && step < TREE_GROW_FRAMES + 12) {
    uint8_t flash = 255 - (step - TREE_GROW_FRAMES) * 20;
    CRGB white(flash, flash, flash);
    setPixel(7, 0, white); setPixel(8, 0, white);
    for (int x = 6; x <= 9; x++) setPixel(x, 1, white);
    // Rays
    setPixel(5, 0, white); setPixel(10, 0, white);
    setPixel(4, 1, white); setPixel(11, 1, white);
  }

  // Sparkles around the star
  if (step > TREE_GROW_FRAMES && random8() < 50) {
    static const int8_t spots[6][2] = {{5, 0}, {6, 0}, {9, 0}, {10, 0}, {5, 1}, {10, 1}};
    int i = random8(6);
    setPixel(spots[i][0], spots[i][1], CRGB(200, 200, 150));
  }

  return step >= TREE_SCENE_FRAMES;
}

// ============================================================
//  Scene 1: Scrolling message
// ============================================================
// ---- Messages (UTF-8). After changing Japanese text, run:
//        python3 tools/gen_jp_font.py
//      to add the new characters to the font (src/jp_font.h).
static const char* MSG_FIRST     = "メリークリスマス";
static const char* MSG_DAYS_LEFT = "クリスマスまで あと%d日";   // %d = days
static const char* MSG_TOMORROW  = "あしたはクリスマス！";
static const char* MSG_TODAY     = "ホーホーホー！";            // Christmas day / unknown date
static const char* MSG_SEPARATOR = " ★ ";

static char message[160];
static int messageFirstBytes = 0;   // byte length of MSG_FIRST part
static const int SCROLL_FRAMES_PER_PIXEL = 1;  // larger = slower
static const int TEXT_Y = 2;                    // rows 2-13 (between the candy bands)

// Days until Dec 25 (0 = Christmas day, negative = after, -100 = unknown time)
static int daysUntilChristmas() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  int year = t.tm_year + 1900;
  if (year < 2024) return -100;  // time not synced
  bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  int xmasYday = 358 + (leap ? 1 : 0);  // Dec 25 (0-based day of year)
  return xmasYday - t.tm_yday;
}

static void buildMessage() {
  char second[96];
  int days = daysUntilChristmas();
  if (days > 1) {
    snprintf(second, sizeof(second), MSG_DAYS_LEFT, days);
  } else if (days == 1) {
    snprintf(second, sizeof(second), "%s", MSG_TOMORROW);
  } else {
    snprintf(second, sizeof(second), "%s", MSG_TODAY);
  }
  messageFirstBytes = strlen(MSG_FIRST);
  snprintf(message, sizeof(message), "%s%s%s", MSG_FIRST, MSG_SEPARATOR, second);
}

// Candy cane stripes on the top and bottom 2 rows
static void drawCandyBands(unsigned long step) {
  static const int rows[4] = {0, 1, MATRIX_H - 2, MATRIX_H - 1};
  for (int r = 0; r < 4; r++) {
    int y = rows[r];
    for (int x = 0; x < MATRIX_W; x++) {
      bool red = ((x + y + step / 3) / 2) % 2 == 0;
      setPixel(x, y, red ? CRGB(200, 0, 0) : CRGB(120, 120, 120));
    }
  }
}

static bool sceneMessage() {
  unsigned long step = animationStep;
  if (step == 0) {
    buildMessage();
    initSnow();
  }

  clearCanvas();
  updateAndDrawSnow(SNOW_MESSAGE, MATRIX_H - 2, 100);  // dim snow behind the text
  drawCandyBands(step);

  int x = MATRIX_W - (int)(step / SCROLL_FRAMES_PER_PIXEL);
  int cx = x;
  int letterIndex = 0;
  const char* p = message;
  while (true) {
    bool inFirst = (p - message) < messageFirstBytes;
    uint32_t code = utf8Next(p);
    if (code == 0) break;
    int w = jpCharWidth(code);
    if (cx > -w && cx < MATRIX_W) {
      CRGB color;
      if (code == 0x2605) {          // ★
        color = CHSV(40, 200, beatsin8(60, 120, 255));  // twinkling gold
      } else if (inFirst) {
        color = (letterIndex % 2 == 0) ? CRGB(255, 0, 0) : CRGB(0, 200, 0);
      } else {
        color = CRGB(255, 200, 120);  // warm white
      }
      drawJpChar(code, cx, TEXT_Y, color);
    }
    if (code != ' ') letterIndex++;
    cx += w;
  }

  return cx < 0;   // finished when the whole message has scrolled out
}

// ============================================================
//  Scene 2: Santa's sleigh
// ============================================================
// Reindeer (8) + reins (3) + sleigh with Santa (11), facing left
static const int SLEIGH_W = 22;
static const int SLEIGH_H = 7;
static const char SLEIGH[SLEIGH_H][SLEIGH_W + 1] = {
  ".B.B...." "..." "......W....",
  "..BB...." "..." ".....RR....",
  "RBBB...." "..." ".....FF.BB.",
  "..BBBBBB" "YYY" "....WRRRBBB",
  "..BBBBBB" "..." "Y...YYYYYYY",
  "........" "..." ".Y..YYYYYY.",
  "........" "..." "..YYYYYYYYY",
};

// Reindeer legs, 2 frames (rows 5-6 of the sprite)
static const char LEGS[2][2][9] = {
  {"..B...B.", ".B...B.."},
  {"..B...B.", "...B...B"},
};

static const char MOON[5][6] = {
  ".MMM.",
  "MM...",
  "M....",
  "MM...",
  ".MMM.",
};

#define NUM_STARS 14
static int8_t starX[NUM_STARS], starY[NUM_STARS];
static uint8_t starPhase[NUM_STARS];

static const int SLEIGH_PASS_FRAMES = (MATRIX_W + SLEIGH_W) * 2 + 16;  // 2 frames/pixel + pause
static const int SLEIGH_PASSES = 2;

static CRGB sleighPalette(char c, int x, int y) {
  if (c == 'R' && x == 0) return CRGB(255, 0, 0);  // Rudolph's red nose
  return basePalette(c, x, y);
}

static bool sceneSleigh() {
  unsigned long step = animationStep;
  if (step == 0) {
    clearParticles();
    for (int i = 0; i < NUM_STARS; i++) {
      starX[i] = random8(MATRIX_W);
      starY[i] = random8(MATRIX_H);
      starPhase[i] = random8();
    }
  }

  clearCanvas();

  // Twinkling stars and the moon
  for (int i = 0; i < NUM_STARS; i++) {
    uint8_t b = scale8(sin8(step * 6 + starPhase[i]), 140);
    setPixel(starX[i], starY[i], CRGB(b * 3 / 4, b * 3 / 4, b));  // slightly bluish
  }
  drawSprite(&MOON[0][0], 5, 5, 10, 1, basePalette);

  // Sleigh position
  int pass = step / SLEIGH_PASS_FRAMES;
  int t = step % SLEIGH_PASS_FRAMES;
  int x = MATRIX_W - t / 2;
  int baseY = (pass == 0) ? 3 : 7;
  int y = baseY + (sin8(t * 10) > 128 ? 0 : 1);  // gentle bobbing

  if (x > -SLEIGH_W) {
    // Gold sparkle trail behind the sleigh
    spawnParticle((x + SLEIGH_W - 1) * 256, (y + 4 + random8(3)) * 256,
                  random8(20, 60), (int)random8(40) - 20, 1, random8(10, 20),
                  random8(3) == 0 ? CRGB(200, 200, 255) : CRGB(255, 160, 0));
  }
  updateAndDrawParticles();

  if (x > -SLEIGH_W) {
    drawSprite(&SLEIGH[0][0], SLEIGH_W, SLEIGH_H, x, y, sleighPalette);
    int legFrame = (t / 4) % 2;
    drawSprite(&LEGS[legFrame][0][0], 8, 2, x, y + 5, basePalette);
  }

  return step >= (unsigned long)(SLEIGH_PASS_FRAMES * SLEIGH_PASSES);
}

// ============================================================
//  Scene 3: Snowman
// ============================================================
// S = snowman body (slightly dim white so the colored parts stand out)
// E = eyes (blue), b = buttons (red), O = carrot nose, G = scarf, R = hat
static const char SNOWMAN[16][17] = {
  "       WW       ",
  "      RRRR      ",
  "     RRRRRR     ",
  "    SSSSSSSS    ",
  "    SSESSESS    ",
  "    SSSOOSSS    ",
  "     SSSSSS     ",
  "    GGGGGGGG    ",
  "   SSSSSGSSSS   ",
  "  SSSSSbbSSSSS  ",
  "  SSSSSSSSSSSS  ",
  "  SSSSSbbSSSSS  ",
  "   SSSSSSSSSS   ",
  "    SSSSSSSS    ",
  "wwwwwwwwwwwwwwww",
  "wwwwwwwwwwwwwwww",
};

static const int SNOWMAN_SCENE_FRAMES = 300;  // 15 s

static CRGB snowmanPalette(char c, int x, int y) {
  switch (c) {
    case 'S': return CRGB(90, 90, 110);    // body
    case 'E': return CRGB(0, 60, 255);     // eyes
    case 'b': return CRGB(255, 0, 0);      // buttons
    default:  return basePalette(c, x, y);
  }
}

static bool sceneSnowman() {
  unsigned long step = animationStep;
  if (step == 0) initSnow();

  clearCanvas();
  updateAndDrawSnow(SNOW_SNOWMAN, 14);
  drawSprite(&SNOWMAN[0][0], 16, 16, 0, 0, snowmanPalette);

  // Blink every 3 seconds
  if (step % 60 < 3) {
    CRGB face = snowmanPalette('S', 0, 0);
    setPixel(6, 4, face);
    setPixel(9, 4, face);
  }

  // Arms: left arm fixed, right arm waves
  CRGB arm = basePalette('B', 0, 0);
  setPixel(2, 8, arm);
  setPixel(1, 7, arm);
  setPixel(0, 6, arm);
  if ((step / 8) % 2 == 0) {
    setPixel(13, 8, arm);   // up
    setPixel(14, 7, arm);
    setPixel(15, 6, arm);
  } else {
    setPixel(14, 9, arm);   // down
    setPixel(15, 10, arm);
  }

  return step >= SNOWMAN_SCENE_FRAMES;
}

// ============================================================
//  Scene 4: Present box
// ============================================================
static const char LID[4][13] = {
  "...YY..YY...",
  "....YYYY....",
  "RRRRRYYRRRRR",
  "RRRRRYYRRRRR",
};

static const char BOX[7][11] = {
  "DDDDYYDDDD",
  "DDDDYYDDDD",
  "DDDDYYDDDD",
  "YYYYYYYYYY",
  "DDDDYYDDDD",
  "DDDDYYDDDD",
  "DDDDYYDDDD",
};

static const int PRESENT_DROP_END = 20;
static const int PRESENT_OPEN = 70;
static const int PRESENT_SCENE_FRAMES = 160;

static bool scenePresent() {
  int t = animationStep;
  if (t == 0) {
    initSnow();
    clearParticles();
  }

  clearCanvas();
  updateAndDrawSnow(SNOW_PRESENT, MATRIX_H, 120);

  int boxDy = 0;
  int lidDy = 0;

  if (t < PRESENT_DROP_END) {
    // Fall from the top
    boxDy = -16 + (t * t) / 25;
  } else if (t < PRESENT_OPEN) {
    // Three hops
    static const int hopStart[3] = {25, 40, 55};
    for (int i = 0; i < 3; i++) {
      int u = t - hopStart[i];
      if (u >= 0 && u <= 10) {
        boxDy = -(u * (10 - u)) / 8;
        lidDy = -(u * (10 - u)) / 12;
      }
    }
  } else {
    // Lid flies away
    lidDy = -(t - PRESENT_OPEN) * 2;
  }

  if (t == PRESENT_OPEN) {
    // Burst of colorful sparkles
    for (int i = 0; i < 40; i++) {
      spawnParticle(7 * 256 + 128, 9 * 256,
                    (int)random16(400) - 200, -(int)random16(100, 380), 12,
                    random8(30, 55), CHSV(random8(), 200, 255));
    }
  }
  if (t > PRESENT_OPEN && t < PRESENT_OPEN + 50 && random8() < 120) {
    // Keep sparkling from the open box
    spawnParticle((4 + random8(8)) * 256, 9 * 256,
                  (int)random8(120) - 60, -(int)random16(150, 300), 10,
                  random8(15, 30), CHSV(random8(), 150, 255));
  }

  updateAndDrawParticles();
  drawSprite(&BOX[0][0], 10, 7, 3, 9 + boxDy, basePalette);
  drawSprite(&LID[0][0], 12, 4, 2, 5 + boxDy + lidDy, basePalette);

  return t >= PRESENT_SCENE_FRAMES;
}

// ============================================================
//  Helper: straight line
// ============================================================
static void drawLine(int x0, int y0, int x1, int y1, const CRGB& color) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  while (true) {
    setPixel(x0, y0, color);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

// ============================================================
//  Scene: Jingle bells
// ============================================================
// G = holly leaf, R = ribbon
static const char BOW[3][9] = {
  "GGRRRRGG",
  ".GRRRRG.",
  "...RR...",
};

// Y = gold, h = highlight
static const char BELL[6][7] = {
  "..YY..",
  ".hYYY.",
  ".hYYY.",
  ".YYYY.",
  "YYYYYY",
  "YYYYYY",
};

static const int BELLS_SCENE_FRAMES = 240;   // 12 s

static CRGB bellPalette(char c, int x, int y) {
  if (c == 'h') return CRGB(255, 230, 150);
  return basePalette(c, x, y);
}

static bool sceneBells() {
  unsigned long step = animationStep;
  if (step == 0) {
    initSnow();
    clearParticles();
  }

  clearCanvas();
  updateAndDrawSnow(SNOW_BELLS, MATRIX_H, 120);

  // Swing: -1 (left), 0, +1 (right). Bells swing in opposite directions.
  uint8_t phase = sin8(step * 6);
  int s = (phase > 200) ? 1 : (phase < 55 ? -1 : 0);
  int leftX = 1 + s;
  int rightX = 9 - s;

  // Ribbons from the bow to the bells
  CRGB ribbon = basePalette('R', 0, 0);
  drawLine(7, 2, leftX + 2, 4, ribbon);
  drawLine(8, 2, rightX + 3, 4, ribbon);
  drawSprite(&BOW[0][0], 8, 3, 4, 0, basePalette);

  // Bells and clappers (the clapper lags behind the swing)
  CRGB clapper(120, 60, 0);
  drawSprite(&BELL[0][0], 6, 6, leftX, 5, bellPalette);
  drawSprite(&BELL[0][0], 6, 6, rightX, 5, bellPalette);
  setPixel(leftX + 2 - s, 11, clapper);
  setPixel(leftX + 3 - s, 11, clapper);
  setPixel(rightX + 2 + s, 11, clapper);
  setPixel(rightX + 3 + s, 11, clapper);

  // "Ding!" sparkles fly out at the end of each swing
  if (s != 0 && random8() < 90) {
    CRGB c = random8(2) ? CRGB(255, 200, 60) : CRGB(200, 200, 255);
    // Left bell swings left when s = -1, right bell swings right at the same time
    int side = (s < 0) ? -1 : 1;
    int lx = (side < 0) ? leftX - 1 : leftX + 6;
    int rx = (side < 0) ? rightX + 6 : rightX - 1;
    int16_t vy = (int)random8(60) - 40;
    spawnParticle(lx * 256, (7 + random8(4)) * 256, side * random8(40, 90), vy, 0, random8(8, 14), c);
    spawnParticle(rx * 256, (7 + random8(4)) * 256, -side * random8(40, 90), vy, 0, random8(8, 14), c);
  }
  updateAndDrawParticles();

  return step >= BELLS_SCENE_FRAMES;
}

// ============================================================
//  Scene: Candles
// ============================================================
static const char HOLLY[3][17] = {
  ".GG.GRRG.GGRG.GG",
  "GGGGGRGGGGGGGRGG",
  "GG.GGGG.GGG.GGGG",
};

struct CandleState {
  int8_t x;        // left column (3 pixels wide)
  int8_t top;      // top row of the wax
  bool red;        // red or cream wax
  uint8_t flicker; // current flame strength
  int8_t sway;     // flame tip offset
};
static CandleState candles[3] = {
  {1, 7, true, 200, 0},
  {6, 4, false, 200, 0},
  {11, 8, true, 200, 0},
};

static const int CANDLES_SCENE_FRAMES = 300;  // 15 s

static bool sceneCandles() {
  unsigned long step = animationStep;
  clearCanvas();

  for (int i = 0; i < 3; i++) {
    CandleState& c = candles[i];

    // Flicker: random walk of the flame strength, occasional sway
    int f = c.flicker + (int)random8(61) - 30;
    c.flicker = constrain(f, 120, 255);
    if (random8() < 25) c.sway = (int)random8(3) - 1;

    int cx = c.x + 1;  // flame column

    // Warm glow around the flame
    for (int dy = -3; dy <= 3; dy++) {
      for (int dx = -3; dx <= 3; dx++) {
        int d2 = dx * dx + dy * dy;
        if (d2 == 0 || d2 > 9) continue;
        uint8_t g = scale8(c.flicker, 40 - d2 * 4);
        addPixel(cx + dx, c.top - 2 + dy, CRGB(g, g * 2 / 5, 0));
      }
    }

    // Wax body (left column slightly brighter as a highlight)
    for (int y = c.top; y <= 12; y++) {
      for (int x = c.x; x < c.x + 3; x++) {
        CRGB wax = c.red ? CRGB(180, 0, 0) : CRGB(170, 150, 110);
        if (x == c.x) wax = c.red ? CRGB(230, 40, 30) : CRGB(220, 200, 160);
        setPixel(x, y, wax);
      }
    }

    // Flame: bright core, orange middle, flickering tip
    uint8_t fl = c.flicker;
    setPixel(cx, c.top - 1, CRGB(fl, scale8(fl, 200), scale8(fl, 80)));  // core
    setPixel(cx, c.top - 2, CRGB(fl, scale8(fl, 120), 0));                // middle
    if (fl > 170) setPixel(cx + c.sway, c.top - 3, CRGB(scale8(fl, 200), scale8(fl, 50), 0));  // tip
  }

  drawSprite(&HOLLY[0][0], 16, 3, 0, 13, basePalette);

  return step >= CANDLES_SCENE_FRAMES;
}

// ============================================================
//  Scene: Rudolph the red-nosed reindeer
// ============================================================
// A = antler, B = head, l = light fur (ears / muzzle), E = eyes, N = nose
static const char REINDEER[16][17] = {
  " A  A      A  A ",
  " AA A      A AA ",
  "  AAA      AAA  ",
  "    A BBBB A    ",
  "  ll BBBBBB ll  ",
  "  lllBBBBBBlll  ",
  "     BBBBBB     ",
  "    BEBBBBEB    ",
  "    BBBBBBBB    ",
  "    BllllllB    ",
  "    lllNNlll    ",
  "    llNNNNll    ",
  "     llNNll     ",
  "      llll      ",
  "                ",
  "                ",
};

static const int REINDEER_SCENE_FRAMES = 240;  // 12 s

static uint8_t noseGlow = 0;

static CRGB reindeerPalette(char c, int x, int y) {
  switch (c) {
    case 'A': return CRGB(150, 90, 30);
    case 'B': return CRGB(100, 45, 8);
    case 'l': return CRGB(170, 100, 45);
    case 'E': return CRGB(220, 220, 220);
    case 'N': return CRGB(noseGlow, 0, 0);
    default:  return basePalette(c, x, y);
  }
}

static bool sceneReindeer() {
  unsigned long step = animationStep;
  if (step == 0) initSnow();

  clearCanvas();
  updateAndDrawSnow(SNOW_REINDEER, MATRIX_H, 120);

  // Nose pulses, and flashes brightly every 4 seconds
  int flashT = step % 80;
  bool flash = flashT < 12;
  noseGlow = flash ? 255 : beatsin8(40, 110, 220);

  drawSprite(&REINDEER[0][0], 16, 16, 0, 0, reindeerPalette);

  // Glow around the nose while flashing
  if (flash) {
    uint8_t g = 255 - flashT * 20;
    for (int y = 9; y <= 13; y++) {
      for (int x = 5; x <= 10; x++) {
        addPixel(x, y, CRGB(scale8(g, 90), 0, 0));
      }
    }
    addPixel(4, 11, CRGB(scale8(g, 60), 0, 0));
    addPixel(11, 11, CRGB(scale8(g, 60), 0, 0));
  }

  // Blink every 3 seconds
  if (step % 60 >= 57) {
    CRGB head = reindeerPalette('B', 0, 0);
    setPixel(5, 7, head);
    setPixel(10, 7, head);
  }

  return step >= REINDEER_SCENE_FRAMES;
}

// ============================================================
//  Scene: Snowflake crystal
// ============================================================
static const int CRYSTAL_CX = 7, CRYSTAL_CY = 7;
static const int CRYSTAL_LEN = 7;
static const int CRYSTAL_GROW_FRAMES = 56;   // 8 frames per pixel
static const int CRYSTAL_FADE_START = 200;
static const int CRYSTAL_SCENE_FRAMES = 240;

// Color of a crystal pixel at distance d from the center
static CRGB crystalColor(int d, unsigned long step, uint8_t fade) {
  uint8_t wave = sin8(d * 40 - step * 10);
  CRGB c = CHSV(150, 140 - scale8(wave, 100), 120 + scale8(wave, 135));
  c.nscale8_video(fade);
  return c;
}

static bool sceneCrystal() {
  unsigned long step = animationStep;
  if (step == 0) clearParticles();

  clearCanvas();

  int len = min((int)(step / 8) + 1, CRYSTAL_LEN);
  uint8_t fade = 255;
  if (step >= CRYSTAL_FADE_START) {
    fade = 255 - (step - CRYSTAL_FADE_START) * 255 / (CRYSTAL_SCENE_FRAMES - CRYSTAL_FADE_START);
  }

  // 8 arms: horizontal, vertical and diagonal
  static const int8_t dirs[8][2] = {
    {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1},
  };
  setPixel(CRYSTAL_CX, CRYSTAL_CY, crystalColor(0, step, fade));
  for (int a = 0; a < 8; a++) {
    int dx = dirs[a][0], dy = dirs[a][1];
    bool diagonal = dx != 0 && dy != 0;
    int armLen = diagonal ? len * 5 / 7 : len;  // diagonals look longer, so shorten
    for (int d = 1; d <= armLen; d++) {
      int x = CRYSTAL_CX + dx * d, y = CRYSTAL_CY + dy * d;
      setPixel(x, y, crystalColor(d, step, fade));

      // Small V-shaped branches pointing outward
      bool branch = diagonal ? (d == 3) : (d == 3 || d == 5);
      if (branch && d < armLen) {
        if (diagonal) {
          setPixel(x + dx, y, crystalColor(d + 1, step, fade));
          setPixel(x, y + dy, crystalColor(d + 1, step, fade));
        } else {
          // perpendicular offsets pointing outward
          int px = dy, py = dx;
          setPixel(x + dx + px, y + dy + py, crystalColor(d + 1, step, fade));
          setPixel(x + dx - px, y + dy - py, crystalColor(d + 1, step, fade));
        }
      }
    }
  }

  // Sparkles on the finished crystal
  if (step > CRYSTAL_GROW_FRAMES && step < CRYSTAL_FADE_START && random8() < 80) {
    int a = random8(8);
    int d = random8(1, CRYSTAL_LEN + 1);
    spawnParticle((CRYSTAL_CX + dirs[a][0] * d) * 256, (CRYSTAL_CY + dirs[a][1] * d) * 256,
                  0, 0, 0, random8(6, 12), CRGB(255, 255, 255));
  }
  // Burst into sparkles when it starts to fade
  if (step == CRYSTAL_FADE_START) {
    for (int i = 0; i < 40; i++) {
      int a = random8(8);
      int d = random8(0, CRYSTAL_LEN + 1);
      spawnParticle((CRYSTAL_CX + dirs[a][0] * d) * 256, (CRYSTAL_CY + dirs[a][1] * d) * 256,
                    dirs[a][0] * random8(20, 80), dirs[a][1] * random8(20, 80), 4,
                    random8(20, 40), CRGB(150, 200, 255));
    }
  }
  updateAndDrawParticles();

  return step >= CRYSTAL_SCENE_FRAMES;
}

// ============================================================
//  Theme interface
// ============================================================
typedef bool (*SceneFunc)();

// Scene order - add / remove / reorder scenes here
static const SceneFunc SCENES[] = {
  sceneTree,
  sceneMessage,
  sceneBells,
  sceneSleigh,
  sceneCandles,
  sceneSnowman,
  sceneReindeer,
  sceneCrystal,
  scenePresent,
};
static_assert(sizeof(SCENES) / sizeof(SCENES[0]) == CHRISTMAS_SCENE_COUNT,
              "Update CHRISTMAS_SCENE_COUNT in christmas_theme.h");

bool runChristmasAnimation(int mode) {
  if (mode < 0 || mode >= CHRISTMAS_SCENE_COUNT) return true;
  return SCENES[mode]();
}

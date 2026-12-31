#include "effects.h"
#include "display.h"

// ============================================================
//  Falling snow
// ============================================================
// ---- Snow settings (adjust here) ----
static const uint8_t SNOW_FALL_MIN  = 10;   // fall speed, 1/256 pixel per frame
static const uint8_t SNOW_FALL_MAX  = 24;   //   (20 = about 1.6 pixel/s)
static const uint8_t SNOW_SWAY_MIN  = 90;   // sway width, 1/256 pixel (256 = 1 pixel each side)
static const uint8_t SNOW_SWAY_MAX  = 220;
static const uint8_t SNOW_SWAY_SPEED_MIN = 2;  // sway speed (phase step per frame)
static const uint8_t SNOW_SWAY_SPEED_MAX = 5;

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

void initSnow() {
  for (int i = 0; i < MAX_FLAKES; i++) resetFlake(flakes[i], true);
}

void drawSoftPoint(int32_t x, int32_t y, const CRGB& color) {
  int px = x >> 8, py = y >> 8;
  uint8_t fx = x & 0xFF, fy = y & 0xFF;
  CRGB c;
  c = color; c.nscale8_video(scale8(255 - fx, 255 - fy)); addPixel(px,     py,     c);
  c = color; c.nscale8_video(scale8(fx, 255 - fy));       addPixel(px + 1, py,     c);
  c = color; c.nscale8_video(scale8(255 - fx, fy));       addPixel(px,     py + 1, c);
  c = color; c.nscale8_video(scale8(fx, fy));             addPixel(px + 1, py + 1, c);
}

void drawSoftPoint(int32_t x, int32_t y, uint8_t bright) {
  drawSoftPoint(x, y, CRGB(bright, bright, bright));
}

void updateAndDrawSnow(int count, int groundY, uint8_t brightScale) {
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
//  Particles
// ============================================================
struct Particle {
  int16_t x, y;     // 1/256 pixel
  int16_t vx, vy;   // 1/256 pixel per frame
  int8_t gravity;
  uint8_t life, maxLife;
  CRGB color;
};
static Particle particles[MAX_PARTICLES];

void clearParticles() {
  for (int i = 0; i < MAX_PARTICLES; i++) particles[i].life = 0;
}

void spawnParticle(int16_t x, int16_t y, int16_t vx, int16_t vy,
                   int8_t gravity, uint8_t life, CRGB color) {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (particles[i].life == 0) {
      particles[i] = {x, y, vx, vy, gravity, life, life, color};
      return;
    }
  }
}

void updateAndDrawParticles() {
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
//  Straight line (Bresenham)
// ============================================================
void drawLine(int x0, int y0, int x1, int y1, const CRGB& color) {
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

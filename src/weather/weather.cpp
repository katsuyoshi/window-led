#include "weather.h"
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <math.h>
#include "../display.h"

extern unsigned long animationStep;

// ============================================================
//  Data
// ============================================================
enum WeatherKind { W_CLEAR, W_PARTLY, W_CLOUDY, W_FOG, W_RAIN, W_SNOW, W_THUNDER, W_KIND_COUNT };

struct WeatherData {
  bool valid;
  float temp;        // current temperature
  float minTemp;     // lowest temperature in the next MIN_TEMP_HOURS hours
  int code;          // WMO weather code
  bool isDay;
};

static WeatherData weather = {false, 0, 0, 0, false};
static float latitude = 0, longitude = 0;
static bool demoMode = false;
static int demoIndex = 0;

void weatherInit(float lat, float lon) {
  latitude = lat;
  longitude = lon;
}

void weatherSetDemo(bool on) {
  demoMode = on;
}

bool weatherAvailable() {
  return demoMode || weather.valid;
}

bool weatherUpdate() {
  if (WiFi.status() != WL_CONNECTED) return false;

  char url[256];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,weather_code,is_day"
           "&hourly=temperature_2m&forecast_hours=%d&timezone=auto",
           latitude, longitude, MIN_TEMP_HOURS);

  WiFiClientSecure client;
  client.setInsecure();  // no certificate check (public weather data only)
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, url)) {
    Serial.println("Weather: connection failed");
    return false;
  }
  int status = http.GET();
  if (status != 200) {
    Serial.print("Weather: HTTP error ");
    Serial.println(status);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    Serial.print("Weather: JSON error ");
    Serial.println(err.c_str());
    return false;
  }

  JsonObject current = doc["current"];
  if (current.isNull()) {
    Serial.println("Weather: no current data");
    return false;
  }
  weather.temp = current["temperature_2m"] | 0.0f;
  weather.code = current["weather_code"] | 0;
  weather.isDay = (current["is_day"] | 0) == 1;

  float minTemp = weather.temp;
  for (JsonVariant v : doc["hourly"]["temperature_2m"].as<JsonArray>()) {
    if (!v.isNull()) minTemp = min(minTemp, v.as<float>());
  }
  weather.minTemp = minTemp;
  weather.valid = true;

  Serial.printf("Weather: code=%d temp=%.1f min=%.1f day=%d\n",
                weather.code, weather.temp, weather.minTemp, weather.isDay);
  return true;
}

// ============================================================
//  Weather code -> kind / Japanese name
// ============================================================
static WeatherKind kindOf(int code) {
  if (code <= 1) return W_CLEAR;
  if (code == 2) return W_PARTLY;
  if (code == 3) return W_CLOUDY;
  if (code == 45 || code == 48) return W_FOG;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return W_SNOW;
  if (code >= 95) return W_THUNDER;
  return W_RAIN;  // drizzle, rain, showers
}

static const char* nameOf(int code) {
  switch (code) {
    case 0: case 1:   return "晴れ";
    case 2:           return "晴れ時々くもり";
    case 3:           return "くもり";
    case 45: case 48: return "霧";
    case 51: case 53: case 55: return "霧雨";
    case 56: case 57: return "凍る霧雨";
    case 61: case 63: return "雨";
    case 65:          return "大雨";
    case 66: case 67: return "凍る雨";
    case 71: case 73: case 77: return "雪";
    case 75:          return "大雪";
    case 80: case 81: return "にわか雨";
    case 82:          return "激しいにわか雨";
    case 85:          return "にわか雪";
    case 86:          return "強いにわか雪";
    case 95:          return "雷雨";
    case 96: case 99: return "雷とひょう";
    default:          return "不明";
  }
}

static bool isFreezingPrecip(int code) {
  return code == 56 || code == 57 || code == 66 || code == 67;
}

// 0: none, 1: caution, 2: warning
static int freezeLevel(const WeatherData& w) {
  if (w.minTemp <= FREEZE_WARNING_TEMP || isFreezingPrecip(w.code)) return 2;
  if (w.minTemp <= FREEZE_CAUTION_TEMP) return 1;
  return 0;
}

static CRGB tempColor(float t) {
  if (t <= 0)  return CRGB(80, 160, 255);   // ice blue
  if (t <= 10) return CRGB(0, 200, 200);    // cyan
  if (t <= 20) return CRGB(80, 220, 80);    // green
  if (t <= 28) return CRGB(255, 140, 0);    // orange
  return CRGB(255, 30, 0);                  // red
}

// Demo data: every weather type, day / night and all freezing levels
struct DemoCase {
  int code;
  float temp, minTemp;
  bool isDay;
  const char* note;   // printed to Serial
};
static const DemoCase DEMO_CASES[] = {
  {0,  12, 7,  false, "Clear (night)          freeze: none"},
  {0,  30, 24, true,  "Clear (day), hot       freeze: none"},
  {2,  8,  3,  false, "Partly cloudy (night)  freeze: none"},
  {2,  10, 5,  true,  "Partly cloudy (day)    freeze: none"},
  {3,  5,  1,  false, "Cloudy                 freeze: caution"},
  {45, 3,  2,  false, "Fog                    freeze: caution"},
  {63, 6,  4,  false, "Rain                   freeze: none"},
  {73, -1, -4, false, "Snow                   freeze: WARNING"},
  {95, 15, 11, false, "Thunderstorm           freeze: none"},
  {66, 0,  -1, false, "Freezing rain          freeze: WARNING (freezing rain)"},
};
static const int DEMO_COUNT = sizeof(DEMO_CASES) / sizeof(DEMO_CASES[0]);

static WeatherData demoData(int i) {
  const DemoCase& d = DEMO_CASES[i % DEMO_COUNT];
  Serial.printf("Weather demo %d/%d: %s\n", i % DEMO_COUNT + 1, DEMO_COUNT, d.note);
  return {true, d.temp, d.minTemp, d.code, d.isDay};
}

// ============================================================
//  Icons
// ============================================================
static const char CLOUD[6][15] = {
  "....WWW.......",
  "..WWWWWWW.WW..",
  ".WWWWWWWWWWWW.",
  "WWWWWWWWWWWWWW",
  "WWWWWWWWWWWWWW",
  ".WWWWWWWWWWWW.",
};

static const char MOON_BIG[9][10] = {
  "..MMMM...",
  ".MMMM....",
  "MMMM.....",
  "MMM......",
  "MMM......",
  "MMM......",
  "MMMM.....",
  ".MMMM....",
  "..MMMM...",
};

static const char BOLT[7][6] = {
  "..YY.",
  ".YY..",
  "YYYY.",
  "..YY.",
  ".YY..",
  ".Y...",
  "Y....",
};

// Y = triangle, X = exclamation mark
static const char WARN_TRIANGLE[13][16] = {
  ".......Y.......",
  "......Y.Y......",
  ".....Y...Y.....",
  ".....Y.X.Y.....",
  "....Y..X..Y....",
  "....Y..X..Y....",
  "...Y...X...Y...",
  "...Y...X...Y...",
  "..Y.........Y..",
  "..Y....X....Y..",
  ".Y...........Y.",
  ".Y...........Y.",
  "YYYYYYYYYYYYYYY",
};

static CRGB cloudColor;
static CRGB warnColor;

static CRGB iconPalette(char c, int x, int y) {
  switch (c) {
    case 'W': return cloudColor;
    case 'M': return CRGB(220, 200, 90);
    case 'Y': return CRGB(255, 220, 0);
    default:  return CRGB::White;
  }
}

static CRGB warnPalette(char c, int x, int y) {
  return c == 'X' ? CRGB(255, 255, 255) : warnColor;
}

// Particles for rain / snow
#define NUM_DROPS 10
static int16_t dropX[NUM_DROPS], dropY[NUM_DROPS];
static uint8_t dropPhase[NUM_DROPS];

static void initDrops() {
  for (int i = 0; i < NUM_DROPS; i++) {
    dropX[i] = random8(1, 14);
    dropY[i] = random16(8 * 256);
    dropPhase[i] = random8();
  }
}

static void drawSun(int cx, int cy, int r, unsigned long step) {
  CRGB sun(255, 170, 0);
  for (int y = -r; y <= r; y++)
    for (int x = -r; x <= r; x++)
      if (x * x + y * y <= r * r + 1) setPixel(cx + x, cy + y, sun);
  // Rotating rays: 8 directions, every other one lit, alternating
  static const int8_t dirs[8][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
  int phase = (step / 8) % 2;
  for (int i = 0; i < 8; i++) {
    int d = r + 2;
    CRGB ray = ((i + phase) % 2 == 0) ? CRGB(255, 200, 0) : CRGB(120, 70, 0);
    setPixel(cx + dirs[i][0] * d, cy + dirs[i][1] * d, ray);
  }
}

static void drawNightSky(unsigned long step) {
  static const int8_t stars[6][2] = {{13, 1}, {11, 5}, {14, 9}, {1, 13}, {9, 13}, {13, 14}};
  for (int i = 0; i < 6; i++) {
    uint8_t b = scale8(sin8(step * 5 + i * 40), 150);
    setPixel(stars[i][0], stars[i][1], CRGB(b * 3 / 4, b * 3 / 4, b));
  }
}

static void drawIcon(WeatherKind kind, bool isDay, unsigned long step) {
  switch (kind) {
    case W_CLEAR:
      if (isDay) {
        drawSun(7, 7, 3, step);
      } else {
        drawNightSky(step);
        drawSprite(&MOON_BIG[0][0], 9, 9, 3, 3, iconPalette);
      }
      break;

    case W_PARTLY:
      if (isDay) drawSun(10, 5, 2, step);
      else drawSprite(&MOON_BIG[0][0], 9, 9, 7, 0, iconPalette);
      cloudColor = CRGB(150, 150, 160);
      drawSprite(&CLOUD[0][0], 14, 6, 0 + (sin8(step * 2) > 128 ? 1 : 0), 8, iconPalette);
      break;

    case W_CLOUDY: {
      cloudColor = CRGB(70, 70, 80);
      int drift = (sin8(step * 2) > 128) ? 1 : 0;
      drawSprite(&CLOUD[0][0], 14, 6, 2 - drift, 2, iconPalette);
      cloudColor = CRGB(150, 150, 160);
      drawSprite(&CLOUD[0][0], 14, 6, 0 + drift, 8, iconPalette);
      break;
    }

    case W_FOG:
      for (int row = 0; row < 5; row++) {
        int y = 2 + row * 3;
        for (int x = 0; x < MATRIX_W; x++) {
          uint8_t b = 40 + scale8(sin8(x * 20 + row * 50 + step * 4), 100);
          setPixel(x, y, CRGB(b, b, b));
        }
      }
      break;

    case W_RAIN:
    case W_THUNDER:
      // Falling rain drops (2-pixel streaks)
      for (int i = 0; i < NUM_DROPS; i++) {
        dropY[i] += 150;
        if ((dropY[i] >> 8) >= 8) {
          dropY[i] = 0;
          dropX[i] = random8(1, 14);
        }
        int y = 8 + (dropY[i] >> 8);
        setPixel(dropX[i], y, CRGB(40, 110, 255));
        setPixel(dropX[i], y - 1, CRGB(10, 30, 90));
      }
      if (kind == W_THUNDER) {
        cloudColor = CRGB(60, 60, 75);
        int t = step % 50;
        if (t < 3 || (t >= 6 && t < 8)) {
          // Lightning flash
          for (int i = 0; i < NUM_LEDS; i++) canvas[i] += CRGB(40, 40, 50);
          drawSprite(&BOLT[0][0], 5, 7, 6, 8, iconPalette);
        }
      } else {
        cloudColor = CRGB(100, 100, 115);
      }
      drawSprite(&CLOUD[0][0], 14, 6, 1, 2, iconPalette);
      break;

    case W_SNOW:
      for (int i = 0; i < NUM_DROPS; i++) {
        dropY[i] += 30;
        dropPhase[i] += 4;
        if ((dropY[i] >> 8) >= 8) {
          dropY[i] = 0;
          dropX[i] = random8(1, 14);
        }
        int x = dropX[i] + (sin8(dropPhase[i]) > 128 ? 1 : 0);
        setPixel(x, 8 + (dropY[i] >> 8), CRGB(200, 200, 220));
      }
      cloudColor = CRGB(110, 110, 125);
      drawSprite(&CLOUD[0][0], 14, 6, 1, 2, iconPalette);
      break;

    default:
      break;
  }
}

// ============================================================
//  Scene
// ============================================================
static const int ICON_FRAMES = 70;            // 3.5 s
static const int WARN_FRAMES = 60;            // 3 s
static const int TEXT_Y = 2;

#define MAX_SEGMENTS 6
struct Segment {
  char text[48];
  CRGB color;
  bool blink;
};
static Segment segments[MAX_SEGMENTS];
static int segmentCount = 0;
static WeatherData shown;
static int shownFreeze = 0;
static int textWidthPx = 0;
static int scrollEnd = 0;

static void formatTemp(char* buf, size_t size, float t) {
  int v = (int)lroundf(t);
  snprintf(buf, size, "%d℃", v == 0 ? 0 : v);
}

static void addSegment(const char* text, CRGB color, bool blink = false) {
  if (segmentCount >= MAX_SEGMENTS) return;
  Segment& s = segments[segmentCount++];
  snprintf(s.text, sizeof(s.text), "%s", text);
  s.color = color;
  s.blink = blink;
}

static void buildSegments() {
  char buf[32];
  segmentCount = 0;

  addSegment(nameOf(shown.code), CRGB(255, 255, 255));
  addSegment(" ", CRGB::Black);
  formatTemp(buf, sizeof(buf), shown.temp);
  addSegment(buf, tempColor(shown.temp));
  addSegment("  朝までの最低 ", CRGB(200, 200, 200));
  formatTemp(buf, sizeof(buf), shown.minTemp);
  addSegment(buf, tempColor(shown.minTemp));

  if (shownFreeze == 2) {
    addSegment("  凍結警戒！", CRGB(255, 0, 0), true);
  } else if (shownFreeze == 1) {
    addSegment("  凍結注意", CRGB(255, 200, 0));
  }

  textWidthPx = 0;
  for (int i = 0; i < segmentCount; i++) textWidthPx += jpTextWidth(segments[i].text);
}

bool runWeatherScene() {
  unsigned long step = animationStep;

  if (step == 0) {
    shown = demoMode ? demoData(demoIndex++) : weather;
    shownFreeze = freezeLevel(shown);
    buildSegments();
    initDrops();
    scrollEnd = ICON_FRAMES + MATRIX_W + textWidthPx;  // 1 pixel per frame
  }

  WeatherKind kind = kindOf(shown.code);
  clearCanvas();

  if (step < (unsigned long)ICON_FRAMES) {
    // Phase 1: weather icon
    drawIcon(kind, shown.isDay, step);
    return false;
  }

  if (step < (unsigned long)scrollEnd) {
    // Phase 2: scrolling text over a dimmed icon
    drawIcon(kind, shown.isDay, step);
    for (int i = 0; i < NUM_LEDS; i++) canvas[i].nscale8_video(50);

    int x = MATRIX_W - (int)(step - ICON_FRAMES);
    for (int i = 0; i < segmentCount; i++) {
      const Segment& s = segments[i];
      bool visible = !s.blink || (step / 6) % 2 == 0;
      const char* p = s.text;
      uint32_t code;
      while ((code = utf8Next(p)) != 0) {
        int w = jpCharWidth(code);
        if (visible && x > -w && x < MATRIX_W) drawJpChar(code, x, TEXT_Y, s.color);
        x += w;
      }
    }
    return false;
  }

  if (shownFreeze == 0) return true;

  // Phase 3: freezing warning sign (blinking)
  unsigned long t = step - scrollEnd;
  warnColor = (shownFreeze == 2) ? CRGB(255, 0, 0) : CRGB(255, 200, 0);
  if ((t / 8) % 3 != 2) {
    drawSprite(&WARN_TRIANGLE[0][0], 15, 13, 0, 1, warnPalette);
  }
  return t >= (unsigned long)WARN_FRAMES;
}

// Current data for the web preview. Returns false when there is no data.
bool weatherGetCurrent(float& temp, float& minTemp, int& code, int& freeze) {
  if (!weather.valid) return false;
  temp = weather.temp;
  minTemp = weather.minTemp;
  code = weather.code;
  freeze = freezeLevel(weather);
  return true;
}

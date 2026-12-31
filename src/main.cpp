#include <Arduino.h>
#include <FastLED.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <time.h>
#include <driver/gpio.h>
#include "config.h"
#include "display.h"
#include "sunrise_sunset.h"
#include "themes/theme_interface.h"
#include "themes/christmas/christmas_theme.h"
#include "themes/newyear/newyear_theme.h"
#include "weather/weather.h"
#include "web/web_preview.h"

#define LED_PIN     2
#define BRIGHTNESS  80
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

// ---- Test setting ----
// 1: Always display (skip daytime deep sleep) for checking
// 0: Normal operation (sleep between sunrise and sunset)
#define ALWAYS_ON   0

// 1: Panel check mode - show numbers 1-4 from top-left
//    (1: top-left, 2: top-right, 3: bottom-left, 4: bottom-right)
// 0: Normal theme animation
#define PANEL_TEST  0

// ---- Weather ----
// 1: Show the weather scene / 0: Off
#define WEATHER_ENABLED        1
// Show the weather after every N theme scenes
#define WEATHER_EVERY_N_SCENES 3
// Fetch new weather data every N minutes
#define WEATHER_UPDATE_MINUTES 30
// 1: Demo - weather scenes use sample data instead of real data
#define WEATHER_DEMO           0
// 1: Weather check mode - show ONLY the weather scene, cycling through all
//    weather types / freezing levels with sample data. Never sleeps.
#define WEATHER_TEST           0

// Theme selection
// -1: Automatic by date (Nov 1 - Dec 25: Christmas, Dec 26 - : New Year)
//  0: Always Christmas
//  1: Always New Year
#define FORCE_THEME -1

// New Year check mode (shows the New Year theme only, never sleeps, no weather)
//  0: Off (normal)
//  1: New Year's Eve scenes (Dec 31, including the bell from 22:00)
//  2: New Year scenes (Jan 1 - 7)
//  3: Countdown (as if it were Dec 31 23:59, repeats every minute)
//  4: Celebration fireworks (as if it were Jan 1 00:00)
//  5: Winter scenes (Dec 26-30, and from Jan 8)
//  6: Run-through as on the real night: the clock starts at Dec 31 23:58:50,
//     then countdown -> fireworks at 0:00 -> New Year scenes from 0:03
//     (press reset to watch it again)
#define NEWYEAR_TEST 0

// ---- Web preview ----
// Open http://xmas-led.local/ in the same WiFi to watch the display.
// Preview modes started from the page return to normal after this many minutes.
#define PREVIEW_MINUTES 10

// ---- Panel layout ----
// 4 x 8x8 panels in a 2x2 arrangement (size defined in display.h). Positions:
//   [0: top-left   ] [1: top-right   ]
//   [2: bottom-left] [3: bottom-right]

// Panel orientation
// 0: Mounted correctly (LED #0 = top-left of each panel)
// 1: Mounted upside down (LED #0 = bottom-right of each panel)
#define PANEL_ROTATE_180 1

// Wiring order of the chain: position (0-3, see above) of the
// 1st, 2nd, 3rd and 4th panel counted from the microcontroller
const int PANEL_CHAIN_ORDER[NUM_PANELS] = {3, 2, 1, 0};  // BR -> BL -> TR -> TL

// How an 8x8 (low-res) theme image is shown on the 16x16 display
// 0: Scale 2x (one big image across all 4 panels)
// 1: Tile (same 8x8 image on each panel)
#define DISPLAY_MODE 0

// Virtual 8x8 frame buffer for low-res themes (none at the moment).
// High-res themes (Christmas, New Year) draw directly into canvas[] (display.h).
#define VIRTUAL_W   8
#define VIRTUAL_H   8
#define NUM_VIRTUAL (VIRTUAL_W * VIRTUAL_H)
CRGB leds[NUM_VIRTUAL];

// Physical LED buffer sent to the panels
CRGB physLeds[NUM_LEDS];

// Convert virtual 8x8 coordinates to index in leds[] (used by themes)
int XY(int x, int y) {
  return y * VIRTUAL_W + x;
}

// Clear the virtual frame buffer (themes call this instead of FastLED.clear())
void clearMatrix() {
  fill_solid(leds, NUM_VIRTUAL, CRGB::Black);
}

// Convert 16x16 physical coordinates to LED index in the chain
// Each panel: linear row-major (no zigzag), same as the single-panel version
int physicalXY(int x, int y) {
  int position = (y / PANEL_SIZE) * PANELS_X + (x / PANEL_SIZE);
  int panel = 0;  // index in the chain
  for (int i = 0; i < NUM_PANELS; i++) {
    if (PANEL_CHAIN_ORDER[i] == position) {
      panel = i;
      break;
    }
  }
  int lx = x % PANEL_SIZE;
  int ly = y % PANEL_SIZE;
#if PANEL_ROTATE_180
  // Panels mounted upside down: rotate each panel's image 180 degrees
  lx = PANEL_SIZE - 1 - lx;
  ly = PANEL_SIZE - 1 - ly;
#endif
  return panel * PANEL_SIZE * PANEL_SIZE + ly * PANEL_SIZE + lx;
}

// Expand the virtual 8x8 image onto the 16x16 canvas
void scaleLowResToCanvas() {
  for (int y = 0; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
#if DISPLAY_MODE == 0
      int vx = x * VIRTUAL_W / MATRIX_W;
      int vy = y * VIRTUAL_H / MATRIX_H;
#else
      int vx = x % VIRTUAL_W;
      int vy = y % VIRTUAL_H;
#endif
      canvas[y * MATRIX_W + x] = leds[XY(vx, vy)];
    }
  }
}

// Copy the 16x16 canvas to the physical LED chain
void renderToPanels() {
  for (int y = 0; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      physLeds[physicalXY(x, y)] = canvas[y * MATRIX_W + x];
    }
  }
}

// 5x7 font for digits 1-4 (each row: 5 bits, MSB = left)
const uint8_t DIGIT_FONT[4][7] = {
  {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},  // 1
  {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111},  // 2
  {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110},  // 3
  {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010},  // 4
};

// Panel check: draw number 1-4 on each panel, numbered from top-left.
// If wiring settings are correct, the numbers appear upright in order:
//   1 2
//   3 4
// The top-left LED of each panel is also lit (white) as an orientation marker.
void drawPanelTest() {
  const CRGB colors[4] = {CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Yellow};
  fill_solid(physLeds, NUM_LEDS, CRGB::Black);
  for (int py = 0; py < PANELS_Y; py++) {
    for (int px = 0; px < PANELS_X; px++) {
      int number = py * PANELS_X + px;  // 0-3
      int ox = px * PANEL_SIZE;
      int oy = py * PANEL_SIZE;
      // Digit at offset (2,1) inside the panel
      for (int row = 0; row < 7; row++) {
        for (int col = 0; col < 5; col++) {
          if (DIGIT_FONT[number][row] & (0b10000 >> col)) {
            physLeds[physicalXY(ox + 2 + col, oy + 1 + row)] = colors[number];
          }
        }
      }
      // Orientation marker: top-left corner of the panel
      physLeds[physicalXY(ox, oy)] = CRGB::White;
    }
  }
}

unsigned long animationStep = 0;
int currentMode = 0;
unsigned long lastTimeCheck = 0;
bool showingWeather = false;
int scenesSinceWeather = 0;
unsigned long lastWeatherUpdate = 0;
const unsigned long TIME_CHECK_INTERVAL = 60000; // Check time every 1 minute
unsigned long bootTime = 0;
bool timeSynced = false;          // true once NTP has set the clock
unsigned long lastSyncRetry = 0;
const unsigned long SYNC_RETRY_INTERVAL = 5 * 60 * 1000; // retry WiFi/NTP every 5 minutes
const unsigned long SLEEP_GRACE_PERIOD = 5 * 60 * 1000; // 5 minutes after boot

// Theme table - add new themes here
const Theme themes[] = {
  {"Christmas", runChristmasAnimation, CHRISTMAS_SCENE_COUNT, true},
  {"New Year",  runNewYearAnimation,   NEWYEAR_SCENE_COUNT,   true}
};
const int themeCount = sizeof(themes) / sizeof(Theme);

// Current theme selection (will be set by NTP time)
int currentTheme = (FORCE_THEME >= 0) ? FORCE_THEME : 0;  // 0=Christmas, 1=NewYear

// Sunrise/sunset times (in decimal hours)
float sunriseTime = 7.0;  // Default 7:00 AM
float sunsetTime = 17.0;  // Default 5:00 PM

// Preview mode started from the web page (0 = normal)
//   1 winter, 2 New Year's Eve, 3 countdown, 4 celebration, 5 New Year,
//   6 New Year's Eve run-through, 7 Christmas, 8 weather
int previewMode = 0;
unsigned long previewStart = 0;
const int PREVIEW_MODE_COUNT = 9;
// New Year check mode (newYearSetTest) used by preview modes 1-6
const int PREVIEW_NEWYEAR_TEST[7] = {0, 5, 1, 3, 4, 2, 6};

// Theme for today's date (or the fixed theme from the settings)
int themeForToday() {
#if NEWYEAR_TEST
  return 1;
#elif FORCE_THEME >= 0
  return FORCE_THEME;
#else
  struct tm t;
  if (!timeSynced || !getLocalTime(&t, 100)) return currentTheme;
  int month = t.tm_mon + 1, day = t.tm_mday;
  // Christmas: Nov 1 - Dec 25 / New Year: Dec 26 - and other months
  return (month == 11 || (month == 12 && day <= 25)) ? 0 : 1;
#endif
}

// WiFi networks from config.h. With WIFI_NETWORKS, the strongest one is used.
struct WifiNetwork { const char* ssid; const char* password; };
#ifdef WIFI_NETWORKS
const WifiNetwork wifiNetworks[] = WIFI_NETWORKS;
#else
const WifiNetwork wifiNetworks[] = {{WIFI_SSID, WIFI_PASSWORD}};
#endif
WiFiMulti wifiMulti;
unsigned long lastWifiRetry = 0;
const unsigned long WIFI_RETRY_INTERVAL = 60 * 1000;   // reconnect check every minute

void connectWiFi() {
  static bool networksAdded = false;
  if (!networksAdded) {
    WiFi.mode(WIFI_STA);
    for (const WifiNetwork& n : wifiNetworks) wifiMulti.addAP(n.ssid, n.password);
    networksAdded = true;
  }

  // Scans, then connects to the known network with the strongest signal
  Serial.println("Connecting to WiFi (strongest known network)...");
  if (wifiMulti.run(15000) == WL_CONNECTED) {
    Serial.print("WiFi connected: ");
    Serial.print(WiFi.SSID());
    Serial.print("  signal ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi connection failed");
  }
}

// Turn off all LEDs reliably before deep sleep.
// On ESP32, FastLED.show() returns before the data has finished sending.
// Entering deep sleep right away can cut the transmission, leaving the
// LEDs lit, so send "all off" several times and wait for it to finish.
void turnOffAllLeds() {
  fill_solid(physLeds, NUM_LEDS, CRGB::Black);
  for (int i = 0; i < 3; i++) {
    FastLED.show();   // also waits for the previous transmission to finish
    delay(20);        // 256 LEDs take about 8 ms to send
  }
  // Keep the data line LOW so no noise reaches the LEDs
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  delay(5);
  // Also keep it LOW during deep sleep (otherwise the pin floats)
  gpio_hold_en((gpio_num_t)LED_PIN);
  gpio_deep_sleep_hold_en();
}

void checkAndSleepIfDaytime() {
#if ALWAYS_ON || WEATHER_TEST || NEWYEAR_TEST
  // Test mode: never sleep
  return;
#endif

  // Keep the display on while a preview is running
  if (previewMode != 0) {
    Serial.println("Preview running, skipping sleep check");
    return;
  }

  // Skip sleep check if within grace period after boot
  unsigned long timeSinceBoot = millis() - bootTime;
  if (timeSinceBoot < SLEEP_GRACE_PERIOD) {
    Serial.print("Within grace period (");
    Serial.print((SLEEP_GRACE_PERIOD - timeSinceBoot) / 1000);
    Serial.println(" seconds remaining), skipping sleep check");
    return;
  }

  struct tm timeinfo;
  if (!timeSynced || !getLocalTime(&timeinfo, 100)) {
    Serial.println("Time is not set yet, skipping sleep check");
    return;
  }

  // Recalculate sunrise/sunset for current day (in case date changed)
  SunriseSunset sunCalc(LATITUDE, LONGITUDE);
  int year = timeinfo.tm_year + 1900;
  int month = timeinfo.tm_mon + 1;
  int day = timeinfo.tm_mday;

  sunriseTime = sunCalc.getSunrise(year, month, day);
  sunsetTime = sunCalc.getSunset(year, month, day);

  // Current time in decimal hours
  float currentTime = timeinfo.tm_hour + (timeinfo.tm_min / 60.0);

  Serial.println("--- Time Check ---");
  Serial.print("Current time: ");
  Serial.print(timeinfo.tm_hour);
  Serial.print(":");
  Serial.print(timeinfo.tm_min);
  Serial.print(" (");
  Serial.print(currentTime);
  Serial.println(" hours)");

  Serial.print("Sunrise: ");
  Serial.print(sunriseTime);
  Serial.print(" hours, Sunset: ");
  Serial.print(sunsetTime);
  Serial.println(" hours");

  // Check if current time is between sunrise and sunset
  if (currentTime >= sunriseTime && currentTime < sunsetTime) {
    // Calculate sleep duration until sunset
    float hoursUntilSunset = sunsetTime - currentTime;
    uint64_t sleepMicroseconds = (uint64_t)(hoursUntilSunset * 3600.0 * 1000000.0);

    Serial.print(">>> DAYTIME DETECTED. Sleeping until sunset (");
    Serial.print(hoursUntilSunset);
    Serial.println(" hours)");

    // Turn off all LEDs (wait until the data has actually been sent)
    turnOffAllLeds();

    // Enter deep sleep
    esp_sleep_enable_timer_wakeup(sleepMicroseconds);
    Serial.println("Entering deep sleep...");
    Serial.flush();
    esp_deep_sleep_start();
  } else {
    Serial.println(">>> Nighttime - display active");
  }
}

void syncNTP() {
  Serial.println("Syncing time with NTP server...");
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);

  // Wait for time to be set (up to 10 seconds)
  struct tm timeinfo;
  int attempts = 0;
  while (!getLocalTime(&timeinfo) && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (attempts > 0) {
    Serial.println(); // Add newline after dots
  }

  if (getLocalTime(&timeinfo)) {
    timeSynced = true;
    Serial.println("NTP sync successful!");
    Serial.println(&timeinfo, "Current time: %Y-%m-%d %H:%M:%S");

    // Calculate sunrise and sunset times
    SunriseSunset sunCalc(LATITUDE, LONGITUDE);
    int year = timeinfo.tm_year + 1900;
    int month = timeinfo.tm_mon + 1;
    int day = timeinfo.tm_mday;

    sunriseTime = sunCalc.getSunrise(year, month, day);
    sunsetTime = sunCalc.getSunset(year, month, day);

    char sunriseStr[6];
    char sunsetStr[6];
    sunCalc.timeToString(sunriseTime, sunriseStr, sizeof(sunriseStr));
    sunCalc.timeToString(sunsetTime, sunsetStr, sizeof(sunsetStr));

    Serial.print("Sunrise: ");
    Serial.println(sunriseStr);
    Serial.print("Sunset: ");
    Serial.println(sunsetStr);

#if FORCE_THEME < 0 && !NEWYEAR_TEST
    // Set theme based on date
    if (previewMode == 0) currentTheme = themeForToday();

    Serial.print("Auto-selected theme based on date: ");
    Serial.println(themes[currentTheme].name);
#endif
  } else {
    Serial.println("Failed to get time from NTP");
  }
}

// ---- Web preview ----
// Switch to a preview mode (called from the web page). Returns false for an unknown mode.
bool applyPreview(int mode) {
  if (mode < 0 || mode >= PREVIEW_MODE_COUNT) return false;
  previewMode = mode;
  previewStart = millis();

  // Start the new content from the beginning
  animationStep = 0;
  currentMode = 0;
  showingWeather = false;
  scenesSinceWeather = 0;
  weatherSetDemo(WEATHER_DEMO || WEATHER_TEST);
  newYearSetTest(NEWYEAR_TEST);

  if (mode == 0) {
    currentTheme = themeForToday();
  } else if (mode <= 6) {
    currentTheme = 1;
    newYearSetTest(PREVIEW_NEWYEAR_TEST[mode]);
  } else if (mode == 7) {
    currentTheme = 0;
  } else if (mode == 8) {
    weatherSetDemo(true);   // all weather types with sample data
  }
  Serial.print("Preview mode: ");
  Serial.println(mode);
  return true;
}

static void hoursToText(float hours, char* buf, size_t size) {
  int minutes = (int)(hours * 60 + 0.5f);
  snprintf(buf, size, "%02d:%02d", minutes / 60 % 24, minutes % 60);
}

// Current state for the web page
void buildStatus(JsonDocument& doc) {
  struct tm t;
  if (timeSynced && getLocalTime(&t, 50)) {
    char buf[24];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
    doc["time"] = buf;
  }
  doc["theme"] = (currentTheme == 0) ? "christmas" : "newyear";
  if (currentTheme == 1) doc["period"] = newYearPeriodId();
  if (showingWeather) doc["scene"] = "weather";
  else doc["scene"] = (currentTheme == 0) ? christmasSceneId(currentMode) : newYearSceneId();

  doc["preview"] = previewMode;
  if (previewMode != 0) {
    long left = (long)PREVIEW_MINUTES * 60 - (long)((millis() - previewStart) / 1000);
    doc["previewLeft"] = left > 0 ? left : 0;
  }

  char sunrise[6], sunset[6];
  hoursToText(sunriseTime, sunrise, sizeof(sunrise));
  hoursToText(sunsetTime, sunset, sizeof(sunset));
  doc["sunrise"] = sunrise;
  doc["sunset"] = sunset;

  if (WiFi.status() == WL_CONNECTED) {
    doc["wifi"] = WiFi.SSID();
    doc["rssi"] = WiFi.RSSI();
  }

  float temp, minTemp;
  int code, freeze;
  if (weatherGetCurrent(temp, minTemp, code, freeze)) {
    JsonObject w = doc["weather"].to<JsonObject>();
    w["temp"] = temp;
    w["min"] = minTemp;
    w["code"] = code;
    w["freeze"] = freeze;
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);  // Wait for serial monitor to be ready

  bootTime = millis();  // Record boot time

  Serial.println("\n\n========================================");
  Serial.println("ESP32-C3 WS2812B 16x16 (4x 8x8) Matrix Starting...");
  Serial.println("========================================");
#if ALWAYS_ON
  Serial.println("ALWAYS_ON enabled: daytime sleep disabled");
#endif
  Serial.print("Sleep grace period: ");
  Serial.print(SLEEP_GRACE_PERIOD / 1000);
  Serial.println(" seconds");

  // Release the LED pin that was held LOW during deep sleep
  gpio_hold_dis((gpio_num_t)LED_PIN);
  gpio_deep_sleep_hold_dis();

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(physLeds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);

  Serial.println("LED Matrix initialized");

#if WEATHER_DEMO || WEATHER_TEST
  weatherSetDemo(true);
#endif
#if NEWYEAR_TEST
  currentTheme = 1;
  newYearSetTest(NEWYEAR_TEST);
  Serial.print("NEWYEAR_TEST mode ");
  Serial.println(NEWYEAR_TEST);
#endif

  // Connect to WiFi and sync time
  connectWiFi();
  if (WiFi.status() == WL_CONNECTED) {
    syncNTP();
#if WEATHER_ENABLED
    weatherInit(LATITUDE, LONGITUDE);
    weatherUpdate();
    lastWeatherUpdate = millis();
#endif
  } else {
    Serial.println("Using default theme (no WiFi)");
  }

  Serial.print("Using Theme: ");
  Serial.println(themes[currentTheme].name);

  if (WiFi.status() == WL_CONNECTED) {
    webInit(buildStatus, applyPreview);
  }

  // Check if we should sleep (daytime)
  checkAndSleepIfDaytime();

}

void loop() {
#if PANEL_TEST
  drawPanelTest();
  FastLED.show();
  delay(100);
  return;
#endif

  // Check time every minute to see if we should sleep
  // (the clock keeps running after NTP sync, so WiFi is not needed here)
  // Also check right when the grace period ends (not up to 1 minute later)
  static bool graceEndChecked = false;
  bool graceJustEnded = !graceEndChecked && millis() - bootTime >= SLEEP_GRACE_PERIOD;
  if (graceJustEnded || millis() - lastTimeCheck > TIME_CHECK_INTERVAL) {
    graceEndChecked = graceEndChecked || graceJustEnded;
    lastTimeCheck = millis();
    Serial.print("WiFi: ");
    Serial.println(WiFi.status() == WL_CONNECTED ? "connected" : "disconnected");
    checkAndSleepIfDaytime();
  }

  // WiFi lost: reconnect, choosing the strongest network again
  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiRetry > WIFI_RETRY_INTERVAL) {
    lastWifiRetry = millis();
    connectWiFi();
  }

  // Web preview: answer requests, start the server after a late WiFi connection
  if (!webStarted() && WiFi.status() == WL_CONNECTED) {
    webInit(buildStatus, applyPreview);
  }
  webLoop();

  // Return to normal after the preview time
  if (previewMode != 0 && millis() - previewStart > (unsigned long)PREVIEW_MINUTES * 60000UL) {
    applyPreview(0);
  }

  // If the clock was never set (WiFi failed at boot), keep retrying
  if (!timeSynced && millis() - lastSyncRetry > SYNC_RETRY_INTERVAL) {
    lastSyncRetry = millis();
    if (WiFi.status() != WL_CONNECTED) {
      connectWiFi();
    }
    if (WiFi.status() == WL_CONNECTED) {
      syncNTP();
#if WEATHER_ENABLED
      weatherInit(LATITUDE, LONGITUDE);
      weatherUpdate();
      lastWeatherUpdate = millis();
#endif
    }
  }

#if WEATHER_ENABLED
  // Refresh weather data periodically (takes 1-2 s; the animation pauses briefly)
  if (WiFi.status() == WL_CONNECTED &&
      millis() - lastWeatherUpdate > (unsigned long)WEATHER_UPDATE_MINUTES * 60000UL) {
    lastWeatherUpdate = millis();
    weatherUpdate();
  }
#endif

#if WEATHER_TEST
  // Weather check mode: only the weather scene, with sample data
  showingWeather = true;
#endif
  if (previewMode == 8) showingWeather = true;   // weather preview

  // New Year's Eve countdown / celebration: never hide it behind the weather
  if (currentTheme == 1 && newYearSpecialActive()) {
    showingWeather = false;
  }

  // Draw one frame of the current scene
  const Theme& theme = themes[currentTheme];
  bool sceneDone;
  if (showingWeather) {
    sceneDone = runWeatherScene();
  } else {
    sceneDone = theme.runAnimation(currentMode);
    if (!theme.hiRes) {
      scaleLowResToCanvas();
    }
  }

  renderToPanels();
  FastLED.show();
  animationStep++;

  // Move to the next scene when the current one has finished
  if (sceneDone) {
    animationStep = 0;
    if (showingWeather) {
      showingWeather = false;
    } else {
      currentMode = (currentMode + 1) % theme.modeCount;
      scenesSinceWeather++;
#if WEATHER_ENABLED
      if (scenesSinceWeather >= WEATHER_EVERY_N_SCENES && weatherAvailable() &&
          !NEWYEAR_TEST && previewMode == 0) {
        showingWeather = true;
        scenesSinceWeather = 0;
      }
#endif
    }
    Serial.print("Scene: ");
    Serial.println(showingWeather ? "Weather" : String(currentMode).c_str());
  }

  delay(50);
}

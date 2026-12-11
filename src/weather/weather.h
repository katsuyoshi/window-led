#ifndef WEATHER_H
#define WEATHER_H

// Weather information from Open-Meteo (https://open-meteo.com/, no API key needed)
//
// Shows current weather (animated icon), temperature, the lowest temperature
// until morning, and a freezing warning when it is likely to freeze.

// ---- Freezing thresholds (lowest temperature in the next hours, deg C) ----
// Road surfaces get colder than the air, so warn a little above 0 deg C.
#define FREEZE_CAUTION_TEMP   2.0f   // 凍結注意 (yellow)
#define FREEZE_WARNING_TEMP  -2.0f   // 凍結警戒 (red)
#define MIN_TEMP_HOURS        15     // hours ahead used for the lowest temperature

// Set the location (call once before weatherUpdate)
void weatherInit(float latitude, float longitude);

// Fetch weather now (blocking, about 1-2 s). Returns true on success.
bool weatherUpdate();

// true when weather data is available (or demo mode is on)
bool weatherAvailable();

// Demo mode: cycle through all weather types with sample data (for checking)
void weatherSetDemo(bool on);

// Draw one frame of the weather scene into canvas[].
// Uses the global animationStep; returns true when the scene has finished.
bool runWeatherScene();

#endif

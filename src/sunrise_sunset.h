#ifndef SUNRISE_SUNSET_H
#define SUNRISE_SUNSET_H

#include <math.h>
#include "config.h"

// Sunrise/Sunset calculation based on simplified algorithm
// Returns time in decimal hours (e.g., 6.5 = 6:30 AM)

class SunriseSunset {
private:
  float latitude;
  float longitude;

  // Convert degrees to radians
  float degToRad(float degrees) {
    return degrees * PI / 180.0;
  }

  // Convert radians to degrees
  float radToDeg(float radians) {
    return radians * 180.0 / PI;
  }

  // Calculate day of year (1-365/366)
  int dayOfYear(int year, int month, int day) {
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    // Check for leap year
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
      daysInMonth[1] = 29;
    }

    int dayNum = day;
    for (int i = 0; i < month - 1; i++) {
      dayNum += daysInMonth[i];
    }
    return dayNum;
  }

  // Calculate sunrise or sunset time
  float calculateTime(int year, int month, int day, bool isSunrise) {
    int N = dayOfYear(year, month, day);

    // Approximate time
    float lngHour = longitude / 15.0;
    float t = N + ((isSunrise ? 6.0 : 18.0) - lngHour) / 24.0;

    // Sun's mean anomaly
    float M = (0.9856 * t) - 3.289;

    // Sun's true longitude
    float L = fmod(M + (1.916 * sin(degToRad(M))) + (0.020 * sin(degToRad(2 * M))) + 282.634, 360.0);

    // Sun's right ascension
    float RA = fmod(radToDeg(atan(0.91764 * tan(degToRad(L)))), 360.0);

    // Adjust RA to be in same quadrant as L
    float Lquadrant = floor(L / 90.0) * 90.0;
    float RAquadrant = floor(RA / 90.0) * 90.0;
    RA = RA + (Lquadrant - RAquadrant);
    RA = RA / 15.0;

    // Sun's declination
    float sinDec = 0.39782 * sin(degToRad(L));
    float cosDec = cos(asin(sinDec));

    // Sun's local hour angle
    float cosH = (cos(degToRad(90.833)) - (sinDec * sin(degToRad(latitude)))) / (cosDec * cos(degToRad(latitude)));

    // Check if sun never rises or sets
    if (cosH > 1.0) {
      return -1; // Sun never rises
    }
    if (cosH < -1.0) {
      return -1; // Sun never sets
    }

    float H = isSunrise ? (360.0 - radToDeg(acos(cosH))) : radToDeg(acos(cosH));
    H = H / 15.0;

    // Local mean time
    float T = H + RA - (0.06571 * t) - 6.622;

    // Convert to UTC
    float UT = fmod(T - lngHour, 24.0);
    if (UT < 0) UT += 24.0;

    // Convert to local time (add timezone offset)
    float localTime = UT + (GMT_OFFSET_SEC / 3600.0);
    if (localTime >= 24.0) localTime -= 24.0;
    if (localTime < 0) localTime += 24.0;

    return localTime;
  }

public:
  SunriseSunset(float lat, float lon) : latitude(lat), longitude(lon) {}

  // Get sunrise time in hours (e.g., 6.5 = 6:30 AM)
  float getSunrise(int year, int month, int day) {
    return calculateTime(year, month, day, true);
  }

  // Get sunset time in hours (e.g., 18.5 = 6:30 PM)
  float getSunset(int year, int month, int day) {
    return calculateTime(year, month, day, false);
  }

  // Convert decimal hours to HH:MM string
  void timeToString(float timeHours, char* buffer, size_t bufferSize) {
    int hours = (int)timeHours;
    int minutes = (int)((timeHours - hours) * 60.0);
    snprintf(buffer, bufferSize, "%02d:%02d", hours, minutes);
  }
};

#endif

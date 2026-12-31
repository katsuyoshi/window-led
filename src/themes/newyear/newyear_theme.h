#ifndef NEWYEAR_THEME_H
#define NEWYEAR_THEME_H

#include <FastLED.h>

// New Year theme (16x16, draws into canvas[])
//
// The scenes change with the date (scene lists at the end of newyear_theme.cpp):
//
//   Dec 26 - 30 (winter)   : winter message, kamakura, snowman, snowy village,
//                            snowflake crystal
//   Dec 31 (New Year's Eve): message, kadomatsu, toshikoshi soba, kagami mochi
//     from 22:00           : + joya no kane (temple bell)  (JOYA_START_HOUR)
//   Jan 1 - 7 (New Year)   : first sunrise, akemashite omedetou, fireworks,
//                            kadomatsu, kagami mochi, kite, eto, daruma
//                            (until MATSUNOUCHI_LAST_DAY)
//   Jan 8 -                : winter scenes again
//
// Special (overrides the scenes):
//   Dec 31 23:59:00-59  countdown (seconds left, border shows the seconds)
//   Jan  1 00:00-00:03  fireworks + "akemashite omedetou"

// Number of modes reported to main (the theme picks scenes by date itself)
#define NEWYEAR_SCENE_COUNT 8

// Theme interface - draw one frame; returns true when the scene is finished
bool runNewYearAnimation(int mode);

// Check mode: 0 off, 1 New Year's Eve (with bell), 2 New Year, 3 countdown,
//             4 celebration, 5 winter (Dec 26-30),
//             6 New Year's Eve run-through (simulated clock from Dec 31 23:58:50)
void newYearSetTest(int mode);

// Current scene / period ids (for the web preview)
const char* newYearSceneId();
const char* newYearPeriodId();   // "winter", "eve", "joya", "newyear"

// true during the countdown / celebration (main skips the weather scene)
bool newYearSpecialActive();

#endif

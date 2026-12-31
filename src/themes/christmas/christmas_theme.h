#ifndef CHRISTMAS_THEME_H
#define CHRISTMAS_THEME_H

#include <FastLED.h>

// Christmas theme (16x16, draws into canvas[])
//
// Scenes (order is defined by SCENES[] in christmas_theme.cpp):
//   Tree      : grows from the bottom, then twinkles
//   Message   : scrolling Japanese message + days left until Christmas
//   Bells     : two jingle bells swing and ring
//   Sleigh    : Santa's sleigh flies across the night sky
//   Candles   : three flickering candles with holly
//   Snowman   : waving in the falling snow
//   Reindeer  : Rudolph's red nose glows
//   Crystal   : a snowflake crystal grows, sparkles and bursts
//   Present   : a present box hops and bursts open
#define CHRISTMAS_SCENE_COUNT 9

// Theme interface - draw one frame; returns true when the scene is finished
bool runChristmasAnimation(int mode);

// Scene id for the web preview
const char* christmasSceneId(int mode);

// Winter scenes (not Christmas-specific), also used by the New Year theme
bool christmasSceneSnowman();
bool christmasSceneCrystal();

#endif

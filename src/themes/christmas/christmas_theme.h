#ifndef CHRISTMAS_THEME_H
#define CHRISTMAS_THEME_H

#include <FastLED.h>

// Christmas theme (16x16, draws into canvas[])
//
// Scenes (in order):
//   0: Christmas tree grows from the bottom, then twinkles
//   1: Scrolling "MERRY CHRISTMAS" + days left until Christmas
//   2: Santa's sleigh flies across the night sky
//   3: Snowman waving in the falling snow
//   4: Present box hops and bursts open
#define CHRISTMAS_SCENE_COUNT 5

// Theme interface - draw one frame; returns true when the scene is finished
bool runChristmasAnimation(int mode);

#endif

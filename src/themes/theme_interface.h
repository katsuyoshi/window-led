#ifndef THEME_INTERFACE_H
#define THEME_INTERFACE_H

// Theme function: draw one frame of the given scene (mode).
// Called every frame (50 ms). The global animationStep counts frames
// since the scene started (0 = first frame, use it for initialization).
// Return true when the scene has finished, to move on to the next scene.
typedef bool (*ThemeAnimationFunc)(int mode);

// Theme structure
struct Theme {
  const char* name;
  ThemeAnimationFunc runAnimation;
  int modeCount;   // number of scenes
  bool hiRes;      // true: draws 16x16 into canvas[] / false: draws 8x8 into leds[]
};

#endif

#ifndef WEB_PREVIEW_H
#define WEB_PREVIEW_H

// Web preview: open http://window-led.local/ (or the IP address shown on the
// serial monitor) on a phone or PC in the same WiFi to see exactly what the
// LED display is showing, the current scene, time and weather, and to switch
// to a preview of other scenes for a while.
//
// Endpoints:
//   GET  /         the viewer page (web_page.h)
//   GET  /frame    current 16x16 image: 768 bytes, R G B per pixel, row by row
//   GET  /status   JSON with the current state (built by main.cpp)
//   POST /preview  mode=N  switch to a preview mode (0 = back to normal)

#include <ArduinoJson.h>

#define WEB_HOSTNAME "window-led"   // -> http://window-led.local/

typedef void (*WebStatusFunc)(JsonDocument& doc);
typedef bool (*WebPreviewFunc)(int mode);

// Start the server (call once WiFi is connected)
void webInit(WebStatusFunc statusFunc, WebPreviewFunc previewFunc);

// true after webInit() succeeded
bool webStarted();

// Handle requests (call every loop)
void webLoop();

#endif

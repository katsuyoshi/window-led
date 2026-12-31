#include "web_preview.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "../display.h"
#include "web_page.h"

static WebServer server(80);
static WebStatusFunc getStatus = nullptr;
static WebPreviewFunc setPreview = nullptr;
static bool started = false;

static void handleRoot() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send(200, "text/html; charset=utf-8", WEB_PAGE);
}

static void handleFrame() {
  // Copy the canvas (the image of the last frame) as raw RGB bytes
  static uint8_t buf[NUM_LEDS * 3];
  for (int i = 0; i < NUM_LEDS; i++) {
    buf[i * 3]     = canvas[i].r;
    buf[i * 3 + 1] = canvas[i].g;
    buf[i * 3 + 2] = canvas[i].b;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(sizeof(buf));
  server.send(200, "application/octet-stream", "");
  server.sendContent((const char*)buf, sizeof(buf));
}

static void handleStatus() {
  JsonDocument doc;
  if (getStatus) getStatus(doc);
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

static void handlePreview() {
  if (!server.hasArg("mode")) {
    server.send(400, "text/plain", "mode is required");
    return;
  }
  int mode = server.arg("mode").toInt();
  if (!setPreview || !setPreview(mode)) {
    server.send(400, "text/plain", "unknown mode");
    return;
  }
  handleStatus();
}

void webInit(WebStatusFunc statusFunc, WebPreviewFunc previewFunc) {
  if (started) return;
  getStatus = statusFunc;
  setPreview = previewFunc;

  // Answer quickly (WiFi power saving adds a delay of up to a few hundred ms)
  WiFi.setSleep(false);

  if (MDNS.begin(WEB_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
  }
  server.on("/", HTTP_GET, handleRoot);
  server.on("/frame", HTTP_GET, handleFrame);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/preview", HTTP_POST, handlePreview);
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  server.begin();
  started = true;

  Serial.print("Web preview: http://" WEB_HOSTNAME ".local/  or  http://");
  Serial.print(WiFi.localIP());
  Serial.println("/");
}

bool webStarted() {
  return started;
}

void webLoop() {
  if (started) server.handleClient();
}

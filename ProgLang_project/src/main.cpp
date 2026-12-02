#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include <wifi_credentials.h>
#include <stdlib.h>

namespace {
constexpr int LED_PIN = 18;
constexpr int NUM_LEDS = 30;

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
WebServer server(80);

int speedPercent = 50;
int brightnessPercent = 100;
uint8_t red = 0;
uint8_t green = 128;
uint8_t blue = 255;
int currentLedIndex = 0;
uint32_t lastAnimationUpdate = 0;
bool wifiConnectedMessagePrinted = false;

void showLedFrame() {
  strip.clear();
  strip.setPixelColor(currentLedIndex, strip.Color(red, green, blue));
  strip.show();
}

bool parseInteger(const String &text, int minValue, int maxValue, int &value) {
  if (text.length() == 0) {
    return false;
  }

  char *end = nullptr;
  const long parsed = strtol(text.c_str(), &end, 10);
  if (end == text.c_str() || *end != '\0' || parsed < minValue || parsed > maxValue) {
    return false;
  }

  value = static_cast<int>(parsed);
  return true;
}

void handleStatus() {
  server.send(200, "text/plain", "OK");
}

void handleSettings() {
  char settings[96];
  snprintf(settings, sizeof(settings),
           "{\"speed\":%d,\"brightness\":%d,\"color\":\"%02X%02X%02X\"}",
           speedPercent, brightnessPercent, red, green, blue);
  server.send(200, "application/json", settings);
}

void handleSet() {
  int newSpeed = 0;
  int newBrightness = 0;
  String color = server.arg("color");

  if (!parseInteger(server.arg("speed"), 1, 100, newSpeed) ||
      !parseInteger(server.arg("brightness"), 0, 100, newBrightness) ||
      color.length() != 6) {
    server.send(400, "text/plain", "ERR,invalid settings");
    return;
  }

  char *end = nullptr;
  const long colorValue = strtol(color.c_str(), &end, 16);
  if (end == color.c_str() || *end != '\0' || colorValue < 0 || colorValue > 0xFFFFFF) {
    server.send(400, "text/plain", "ERR,invalid color");
    return;
  }

  speedPercent = newSpeed;
  brightnessPercent = newBrightness;
  red = static_cast<uint8_t>((colorValue >> 16) & 0xFF);
  green = static_cast<uint8_t>((colorValue >> 8) & 0xFF);
  blue = static_cast<uint8_t>(colorValue & 0xFF);
  strip.setBrightness(map(brightnessPercent, 0, 100, 0, 255));
  showLedFrame();
  server.send(200, "text/plain", "OK");
}

void updateAnimation(uint32_t now) {
  const uint32_t animationInterval = static_cast<uint32_t>(
      map(speedPercent, 1, 100, 300, 10));

  if (now - lastAnimationUpdate < animationInterval) {
    return;
  }

  lastAnimationUpdate = now;
  currentLedIndex = (currentLedIndex + 1) % NUM_LEDS;
  showLedFrame();
}

}  // namespace

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(WIFI_SSID);

  const uint32_t wifiStartTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStartTime < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("ESP32 address: ");
    Serial.println(WiFi.localIP());
    wifiConnectedMessagePrinted = true;
  } else {
    Serial.println("Wi-Fi connection timed out; check credentials and 2.4 GHz network.");
  }

  server.on("/status", HTTP_GET, handleStatus);
  server.on("/settings", HTTP_GET, handleSettings);
  server.on("/set", HTTP_POST, handleSet);
  server.begin();

  strip.begin();
  strip.setBrightness(255);
  strip.show();

  showLedFrame();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED && !wifiConnectedMessagePrinted) {
    Serial.print("ESP32 address: ");
    Serial.println(WiFi.localIP());
    wifiConnectedMessagePrinted = true;
  }

  server.handleClient();

  const uint32_t now = millis();
  updateAnimation(now);
}

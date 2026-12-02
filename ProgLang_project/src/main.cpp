#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>
#include <wifi_credentials.h>
#include <stdlib.h>

namespace {
constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr int LED_PIN = 18;
constexpr int NUM_LEDS = 30;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
WebServer server(80);

int speedPercent = 50;
int brightnessPercent = 100;
uint8_t red = 0;
uint8_t green = 128;
uint8_t blue = 255;
int currentLedIndex = 0;
uint32_t lastAnimationUpdate = 0;
uint32_t lastDisplayUpdate = 0;
bool displayReady = false;
bool wifiConnectedMessagePrinted = false;

const char CONTROL_PAGE[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>LED Strip Controls</title>
  <style>
    body{font:16px system-ui,sans-serif;max-width:480px;margin:2rem auto;padding:0 1rem;background:#171923;color:#f7fafc}
    main{background:#252a3a;padding:1.5rem;border-radius:16px}
    h1{font-size:1.5rem;margin-top:0}
    label{display:block;margin:1.25rem 0 .4rem}
    input[type=range]{width:100%;accent-color:#4299e1}
    input[type=color]{width:100%;height:3rem;border:0;background:none}
    output,#status{color:#a0aec0}
  </style>
</head>
<body>
  <main>
    <h1>LED Strip Controls</h1>
    <label for="speed">Speed: <output id="speedValue">50%</output></label>
    <input id="speed" type="range" min="1" max="100" value="50">
    <label for="brightness">Brightness: <output id="brightnessValue">100%</output></label>
    <input id="brightness" type="range" min="0" max="100" value="100">
    <label for="color">Color</label>
    <input id="color" type="color" value="#0080ff">
    <p id="status">Loading settings...</p>
  </main>
  <script>
    const speed = document.querySelector('#speed');
    const brightness = document.querySelector('#brightness');
    const color = document.querySelector('#color');
    const status = document.querySelector('#status');
    let sendTimer;
    function updateLabels() {
      document.querySelector('#speedValue').value = speed.value + '%';
      document.querySelector('#brightnessValue').value = brightness.value + '%';
    }
    function sendSettings() {
      clearTimeout(sendTimer);
      sendTimer = setTimeout(async () => {
        status.textContent = 'Applying...';
        try {
          const response = await fetch('/set', {
            method: 'POST',
            headers: {'Content-Type': 'application/x-www-form-urlencoded'},
            body: new URLSearchParams({
              speed: speed.value,
              brightness: brightness.value,
              color: color.value.slice(1)
            })
          });
          if (!response.ok) throw new Error(await response.text());
          status.textContent = 'Settings applied';
        } catch (error) {
          status.textContent = 'Could not apply settings: ' + error.message;
        }
      }, 150);
    }
    for (const control of [speed, brightness, color]) {
      control.addEventListener('input', () => {
        updateLabels();
        sendSettings();
      });
    }
    fetch('/settings').then(response => {
      if (!response.ok) throw new Error('ESP32 did not return its settings');
      return response.json();
    }).then(settings => {
      speed.value = settings.speed;
      brightness.value = settings.brightness;
      color.value = '#' + settings.color;
      updateLabels();
      status.textContent = 'Connected';
    }).catch(error => {
      status.textContent = 'Could not load settings: ' + error.message;
    });
  </script>
</body>
</html>
)rawliteral";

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

void handleRoot() {
  server.send_P(200, "text/html", CONTROL_PAGE);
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

void updateDisplay(uint32_t now) {
  if (!displayReady || now - lastDisplayUpdate < 100) {
    return;
  }

  lastDisplayUpdate = now;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 2);
  display.print(F("Speed "));
  display.print(speedPercent);
  display.print(F("%"));
  display.drawRect(0, 13, 100, 9, SSD1306_WHITE);
  display.fillRect(1, 14, map(speedPercent, 0, 100, 0, 98), 7, SSD1306_WHITE);

  display.setCursor(0, 27);
  display.print(F("Brightness "));
  display.print(brightnessPercent);
  display.print(F("%"));
  display.drawRect(0, 38, 100, 9, SSD1306_WHITE);
  display.fillRect(1, 39, map(brightnessPercent, 0, 100, 0, 98), 7, SSD1306_WHITE);

  display.setCursor(0, 47);
  display.print(F("Color #"));
  if (red < 16) display.print('0');
  display.print(red, HEX);
  if (green < 16) display.print('0');
  display.print(green, HEX);
  if (blue < 16) display.print('0');
  display.print(blue, HEX);

  display.setCursor(0, 56);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(F("IP: "));
    display.print(WiFi.localIP());
  } else {
    display.print(F("Wi-Fi not connected"));
  }
  display.display();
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

  server.on("/", HTTP_GET, handleRoot);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/settings", HTTP_GET, handleSettings);
  server.on("/set", HTTP_POST, handleSet);
  server.begin();

  strip.begin();
  strip.setBrightness(255);
  strip.show();

  Wire.begin(21, 22);
  displayReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (displayReady) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(12, 20);
    display.print(F("ESP32 Ready"));
    display.display();
  }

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
  updateDisplay(now);
}

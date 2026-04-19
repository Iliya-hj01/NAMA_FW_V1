#include <Arduino.h>
#include <FastLED.h>
#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);

#define WIFI_SSID "Julia"
#define WIFI_PASS "0544271402"

#define NUM_LEDS_1   98
#define NUM_LEDS_2   1
#define DATA_PIN_1   4
#define DATA_PIN_2   5
#define BRIGHTNESS   50
#define BUTTON_PIN   6
#define ALS_PIN      7

CRGB leds1[NUM_LEDS_1];
CRGB leds2[NUM_LEDS_2];

uint8_t currentBrightness = BRIGHTNESS;
bool lastState = HIGH;

void colorWipe(CRGB *leds, int numLeds, CRGB color, int delayMs) {
  for (int i = 0; i < numLeds; i++) {
    leds[i] = color;
    FastLED.show();
    delay(delayMs);
  }
}

void clearAll() {
  fill_solid(leds1, NUM_LEDS_1, CRGB::Black);
  fill_solid(leds2, NUM_LEDS_2, CRGB::Black);
  FastLED.show();
}

void checkButton() {
  bool currentState = digitalRead(BUTTON_PIN);
  if (currentState != lastState) {
    if (currentState == LOW) {
      Serial.println("Button PRESSED");
    } else {
      Serial.println("Button RELEASED");
    }
    lastState = currentState;
    delay(50); // debounce
  }
}

void readALS() {
  int raw = analogRead(ALS_PIN);
  float voltage = raw * (3.3 / 4095.0);
  Serial.printf("ALS raw: %d  voltage: %.2f V\n", raw, voltage);
}

void checkWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WiFi CONNECTED - IP: %s  RSSI: %d dBm\n",
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    Serial.println("WiFi DISCONNECTED");
  }
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head>"
    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
    "<title>LED Brightness</title>"
    "<style>"
    "body{font-family:sans-serif;text-align:center;margin-top:50px;background:#1a1a2e;color:#eee;}"
    "h1{color:#e94560;}"
    ".slider{width:80%;max-width:400px;margin:20px auto;}"
    "input[type=range]{width:100%;height:30px;}"
    ".val{font-size:48px;margin:20px;color:#0f3460;}"
    "</style></head><body>"
    "<h1>LED Brightness Control</h1>"
    "<div class='val' id='v'>" + String(currentBrightness) + "</div>"
    "<div class='slider'>"
    "<input type='range' min='0' max='255' value='" + String(currentBrightness) + "' "
    "oninput=\"document.getElementById('v').innerText=this.value;fetch('/brightness?val='+this.value)\">"
    "</div>"
    "</body></html>";
  server.send(200, "text/html", html);
}

void handleBrightness() {
  if (server.hasArg("val")) {
    int val = server.arg("val").toInt();
    if (val < 0) val = 0;
    if (val > 255) val = 255;
    currentBrightness = (uint8_t)val;
    FastLED.setBrightness(currentBrightness);
    FastLED.show();
    Serial.printf("Brightness set to %d\n", currentBrightness);
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Missing val");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(ALS_PIN, INPUT);
  analogReadResolution(12);
  Serial.println("LED + Button + ALS + WiFi test");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    server.on("/", handleRoot);
    server.on("/brightness", handleBrightness);
    server.begin();
    Serial.println("Web server started");
  } else {
    Serial.println("WiFi connection FAILED");
  }

  FastLED.addLeds<WS2812B, DATA_PIN_1, GRB>(leds1, NUM_LEDS_1);
  FastLED.addLeds<WS2812B, DATA_PIN_2, GRB>(leds2, NUM_LEDS_2);
  FastLED.setBrightness(BRIGHTNESS);
  clearAll();
}

void loop() {
  server.handleClient();
  checkButton();
  readALS();
  checkWiFi();

  // Test 1: Red wipe on strip 1
  Serial.println("Strip 1 (GPIO4) - Red");
  colorWipe(leds1, NUM_LEDS_1, CRGB::Red, 50);
  delay(500);
  clearAll();

  checkButton();

  // Test 2: Green wipe on strip 2
  Serial.println("Strip 2 (GPIO5) - Green");
  colorWipe(leds2, NUM_LEDS_2, CRGB::Green, 50);
  delay(500);
  clearAll();

  checkButton();

  // Test 3: Blue on both strips
  Serial.println("Both strips - Blue");
  colorWipe(leds1, NUM_LEDS_1, CRGB::Blue, 50);
  colorWipe(leds2, NUM_LEDS_2, CRGB::Blue, 50);
  delay(500);
  clearAll();

  checkButton();

  // Test 4: Rainbow chase on both strips
  Serial.println("Both strips - Rainbow");
  for (int j = 0; j < 256; j++) {
    for (int i = 0; i < NUM_LEDS_1; i++)
      leds1[i] = CHSV((i * 256 / NUM_LEDS_1 + j) & 255, 255, 255);
    for (int i = 0; i < NUM_LEDS_2; i++)
      leds2[i] = CHSV((i * 256 / NUM_LEDS_2 + j) & 255, 255, 255);
    FastLED.show();
    delay(10);
    checkButton();
  }
  clearAll();
  delay(500);
}
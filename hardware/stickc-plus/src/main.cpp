#include <M5StickCPlus.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "credentials.h"

// By defining DEBUG, detailed logs will be printed to the LCD.
#define DEBUG

#ifdef RED
#undef RED
#endif
#ifdef BLACK
#undef BLACK
#endif

#define FASTLED_INTERNAL
#include <FastLED.h>

#ifndef RED
#define RED 0xF800
#endif
#ifndef BLACK
#define BLACK 0x0000
#endif

// Screen dimensions for M5StickC Plus in landscape (rotation 3: 240x135)
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 135
#define STATUS_BAR_HEIGHT 24

// LED Configuration (Grove Port GPIO 32)
#define NUM_LEDS 30
#define DATA_PIN 32
#define MAX_COLORS 4
CRGB leds[NUM_LEDS];

// --- State Management ---
struct LedPatternState
{
  String name = "flow";
  CRGB colors[MAX_COLORS];
  int numColors = 1;
  int speed = 1000;
  uint8_t step = 0;
  unsigned long lastUpdate = 0;
};
LedPatternState currentState;
volatile bool patternChanged = false; // Flag to indicate pattern change
unsigned long ledTurnOffTime = 0;     // Global variable to store when to turn off LEDs

// WiFi and MQTT Clients
WiFiClient espClient;
PubSubClient client(espClient);
char mqtt_full_topic[128];

// --- Helper Functions ---
CRGB hexToCRGB(const char *hexColor)
{
  if (!hexColor || hexColor[0] != '#' || strlen(hexColor) != 7)
    return CRGB::White;
  long number = strtol(&hexColor[1], NULL, 16);
  return CRGB((number >> 16) & 0xFF, (number >> 8) & 0xFF, number & 0xFF);
}

// --- Pattern Handlers ---
void handleBlinkPattern()
{
  if (millis() - currentState.lastUpdate >= currentState.speed)
  {
    currentState.lastUpdate = millis();
    currentState.step = !currentState.step;
    if (currentState.step)
    {
      for (int i = 0; i < NUM_LEDS; i++)
      {
        leds[i] = currentState.colors[i % currentState.numColors];
      }
    }
    else
    {
      fill_solid(leds, NUM_LEDS, CRGB::Black);
    }
    FastLED.show();
  }
}

void handleFlowPattern()
{
  if (millis() - currentState.lastUpdate >= currentState.speed)
  {
    currentState.lastUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++)
    {
      leds[i] = currentState.colors[(i + currentState.step) % currentState.numColors];
    }
    FastLED.show();
    currentState.step++;
  }
}

// 待機状態用：黄色の明るさグラデーション
void handleWaitingPattern()
{
  if (millis() - currentState.lastUpdate >= 25)
  {
    currentState.lastUpdate = millis();
    currentState.step = (currentState.step + 1) % 256;

    // 明るさを三角波で変化させる（0-255-0）
    uint8_t brightness;
    if (currentState.step < 128)
    {
      brightness = currentState.step * 2; // 0-255
    }
    else
    {
      brightness = (255 - currentState.step) * 2; // 255-0
    }

    CRGB yellowColor = CRGB(brightness, brightness / 2, 0); // 黄色（明るさ変動）
    fill_solid(leds, NUM_LEDS, yellowColor);
    FastLED.show();
  }
}

// --- Helper Functions ---
uint16_t crgbTo565(CRGB c)
{
  return ((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3);
}

// --- Display Functions (240x135 Landscape) ---
void drawStatusBar()
{
  M5.Lcd.fillRect(0, 0, SCREEN_WIDTH, STATUS_BAR_HEIGHT, 0x001F); // Blue background
  M5.Lcd.setTextColor(WHITE, 0x001F);
  M5.Lcd.setTextSize(2);
  M5.Lcd.setCursor(8, 4);
  M5.Lcd.print("illumi-me");
}

void drawWaitingScreen()
{
  M5.Lcd.fillRect(0, STATUS_BAR_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT - STATUS_BAR_HEIGHT, BLACK);
  M5.Lcd.setTextColor(WHITE, BLACK);
  M5.Lcd.setTextSize(2);
  M5.Lcd.setTextDatum(MC_DATUM);
  M5.Lcd.drawString("Waiting...", SCREEN_WIDTH / 2, 65);
  M5.Lcd.setTextSize(1);
  M5.Lcd.drawString("Ready for Beacon", SCREEN_WIDTH / 2, 95);
}

void drawCountdown()
{
  if (ledTurnOffTime == 0) return;

  long remaining = (long)(ledTurnOffTime - millis()) / 1000;
  if (remaining < 0) remaining = 0;

  char buf[32];
  snprintf(buf, sizeof(buf), "Remaining: %lds", remaining);

  M5.Lcd.fillRect(20, 100, 200, 22, BLACK); // Clear specific area
  M5.Lcd.setTextColor(WHITE, BLACK);
  M5.Lcd.setTextSize(2);
  M5.Lcd.setTextDatum(BC_DATUM);
  M5.Lcd.drawString(buf, SCREEN_WIDTH / 2, 120);
}

void drawActiveScreen()
{
  M5.Lcd.fillRect(0, STATUS_BAR_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT - STATUS_BAR_HEIGHT, BLACK);

  // Pattern Name
  M5.Lcd.setTextColor(CYAN, BLACK);
  M5.Lcd.setTextSize(2);
  M5.Lcd.setTextDatum(TC_DATUM);
  M5.Lcd.drawString(currentState.name, SCREEN_WIDTH / 2, 32);

  // Color Palette
  if (currentState.numColors > 0)
  {
    int spacing = 34;
    int startX = (SCREEN_WIDTH / 2) - ((currentState.numColors * spacing) / 2);
    for (int i = 0; i < currentState.numColors; i++)
    {
      uint16_t color565 = crgbTo565(currentState.colors[i]);
      int x = startX + i * spacing + (spacing / 2);
      M5.Lcd.fillCircle(x, 72, 11, color565);
      M5.Lcd.drawCircle(x, 72, 11, WHITE);
    }
  }

  drawCountdown();
}

void updateLedPattern()
{
  if (currentState.name == "blink")
  {
    handleBlinkPattern();
  }
  else if (currentState.name == "flow")
  {
    handleFlowPattern();
  }
  else if (currentState.name == "waiting")
  {
    handleWaitingPattern();
  }
}

// --- WiFi and MQTT Functions ---
void setup_wifi()
{
  delay(10);
  Serial.print("Connecting to WiFi...");
  M5.Lcd.setTextSize(1);
  M5.Lcd.fillRect(0, 122, SCREEN_WIDTH, 13, BLACK);
  M5.Lcd.setCursor(6, 124);
  M5.Lcd.print("Connecting to WiFi...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  M5.Lcd.fillRect(0, 122, SCREEN_WIDTH, 13, BLACK);
  M5.Lcd.setCursor(6, 124);
  M5.Lcd.print("WiFi connected");
  delay(500);
}

void reconnect()
{
  while (!client.connected())
  {
    Serial.print("Attempting MQTT...");
    M5.Lcd.setTextSize(1);
    M5.Lcd.fillRect(0, 122, SCREEN_WIDTH, 13, BLACK);
    M5.Lcd.setCursor(6, 124);
    M5.Lcd.print("Attempting MQTT...");

    char mqtt_user[128];
    snprintf(mqtt_user, sizeof(mqtt_user), "token:%s", BEEBOTTE_MQTT_TOKEN);
    if (client.connect("M5StickCPlusClient", mqtt_user, NULL))
    {
      Serial.println("\nMQTT connected");
      client.subscribe(mqtt_full_topic);
      Serial.printf("Subscribed to: %s\n", mqtt_full_topic);

      M5.Lcd.fillRect(0, 122, SCREEN_WIDTH, 13, BLACK);
      M5.Lcd.setCursor(6, 124);
      M5.Lcd.print("MQTT connected");

      // Connection restored, refresh UI
      drawStatusBar();
      drawWaitingScreen();

      delay(1000);
    }
    else
    {
      Serial.printf("\nfailed, rc=%d try again in 5s", client.state());
      M5.Lcd.fillRect(0, 122, SCREEN_WIDTH, 13, BLACK);
      M5.Lcd.setCursor(6, 124);
      M5.Lcd.printf("MQTT failed, retry...");
      delay(5000);
    }
  }
}

void callback(char *topic, byte *payload, unsigned int length)
{
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, payload, length);
  if (error)
  {
    Serial.printf("Json failed: %s\n", error.c_str());
    return;
  }

  JsonObject data = doc["data"];
  if (data.isNull())
  {
    Serial.println("'data' field missing!");
    return;
  }

  // Reset state and update from payload
  currentState.step = 0;
  currentState.lastUpdate = 0;
  const char *pat = data["pattern"] | "flow";
  currentState.name = (strcmp(pat, "blink") == 0 || strcmp(pat, "flow") == 0) ? pat : "flow";
  int speed = data["speed"] | 500;
  currentState.speed = (speed >= 50) ? speed : 50;

  JsonArray colors = data["colors"];
  int validColorCount = 0;
  if (!colors.isNull())
  {
    for (JsonVariant v : colors)
    {
      if (validColorCount < MAX_COLORS)
      {
        currentState.colors[validColorCount++] = hexToCRGB(v.as<const char *>());
      }
    }
  }

  if (validColorCount > 0)
  {
    currentState.numColors = validColorCount;
  }
  else
  {
    currentState.numColors = 1;
    currentState.colors[0] = CRGB::White;
  }

  patternChanged = true;
  ledTurnOffTime = millis() + 60000; // 60秒（1分）後に消灯タイマーセット
}

// --- Arduino Setup and Loop ---

void setup()
{
  M5.begin();
  M5.Lcd.setRotation(3); // Landscape (240x135)
  M5.Lcd.setTextSize(2);

  // Draw Initial UI immediately
  drawStatusBar();
  drawWaitingScreen();

  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(32);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.show();

  setup_wifi();

  client.setServer(BEEBOTTE_MQTT_BROKER, BEEBOTTE_MQTT_PORT);
  client.setCallback(callback);

  snprintf(mqtt_full_topic, sizeof(mqtt_full_topic), "%s/%s", BEEBOTTE_CHANNEL, BEEBOTTE_RESOURCE);

  // 初期状態は待機パターン
  currentState.name = "waiting";
  currentState.step = 0;
  currentState.lastUpdate = 0;

  Serial.println("DEBUG: Setup complete, starting waiting pattern");
}

void loop()
{
  M5.update();

  if (!client.connected())
  {
    reconnect();
  }

  client.loop();

  // パターンが変更されたとき（MQTT受信直後）のLCD更新
  if (patternChanged)
  {
    drawStatusBar();    // Refresh status bar
    drawActiveScreen(); // Draw active pattern info
#ifdef DEBUG
    M5.Lcd.fillRect(0, 122, SCREEN_WIDTH, 13, BLACK);
    M5.Lcd.setCursor(6, 124);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setTextColor(WHITE, BLACK);
    M5.Lcd.printf("Pat: %s Spd: %d", currentState.name.c_str(), currentState.speed);
#endif

    // blinkパターンの初期化
    if (currentState.name == "blink")
    {
      fill_solid(leds, NUM_LEDS, CRGB::Black);
      FastLED.show();
    }
    patternChanged = false;
  }

  // タイマーがセットされている場合のみ処理する（ledTurnOffTime > 0）
  if (ledTurnOffTime > 0)
  {
    // 指定時間を過ぎたかチェック
    if (millis() >= ledTurnOffTime)
    {
      fill_solid(leds, NUM_LEDS, CRGB::Black);
      FastLED.show();

      ledTurnOffTime = 0;

      drawStatusBar();
      drawWaitingScreen();

      Serial.println("DEBUG: LEDs turned off!");

      currentState.name = "waiting";
      currentState.step = 0;
      currentState.lastUpdate = 0;
    }
    else
    {
      // まだ時間内：LEDパターン更新処理を継続
      updateLedPattern();

      // カウントダウン表示の定期更新（1秒ごと）
      static unsigned long lastCountdownUpdate = 0;
      if (millis() - lastCountdownUpdate >= 1000)
      {
        drawCountdown();
        lastCountdownUpdate = millis();
      }
    }
  }
  // ledTurnOffTime が 0 のときは待機パターンを表示
  else
  {
    handleWaitingPattern();
  }

#ifdef DEBUG
  static unsigned long lastDebugPrint = 0;
  if (millis() - lastDebugPrint >= 1000)
  {
    long remaining = (ledTurnOffTime > 0) ? (long)ledTurnOffTime - (long)millis() : 0;
    Serial.printf("DEBUG: ledTurnOffTime=%lu, millis=%lu, remaining=%ld, pattern=%s\n",
                  ledTurnOffTime, millis(), remaining, currentState.name.c_str());
    lastDebugPrint = millis();
  }
#endif
}

#include <Arduino.h>
#include <U8x8lib.h>

// Heltec Wireless Stick v2.1 OLED pins
static const uint8_t OLED_SDA   = 4;
static const uint8_t OLED_SCL   = 15;
static const uint8_t OLED_RST   = 16;
static const uint8_t VEXT_CTRL  = 21;

// U8X8: SSD1306 64x32, Software I2C (works regardless of core I2C state)
static U8X8_SSD1306_64X32_1F_SW_I2C u8x8(/*clk=*/OLED_SCL, /*data=*/OLED_SDA, /*reset=*/OLED_RST);

static void vextOn() {
  pinMode(VEXT_CTRL, OUTPUT);
  // Many Heltec boards are active-LOW for Vext. “Try both” and settle ON.
  digitalWrite(VEXT_CTRL, LOW);  delay(60);
  digitalWrite(VEXT_CTRL, HIGH); delay(60);
  digitalWrite(VEXT_CTRL, LOW);  delay(100);
}

// returns how many rows were used (0..4 - startRow)
static uint8_t drawWrapped8(uint8_t startRow, const String& text) {
  uint8_t row = startRow;
  for (uint16_t i = 0; i < text.length() && row < 4; i += 8, row++) {
    u8x8.drawString(0, row, text.substring(i, i + 8).c_str());
  }
  return row - startRow;
}

static void show4(const String& a, const String& b = "", const String& c = "", const String& d = "") {
  u8x8.clearDisplay();
  u8x8.setFont(u8x8_font_chroma48medium8_r);   // 8x8 font: 8 cols × 4 rows

  uint8_t row = 0;
  if (a.length() && row < 4) row += drawWrapped8(row, a);
  if (b.length() && row < 4) row += drawWrapped8(row, b);
  if (c.length() && row < 4) row += drawWrapped8(row, c);
  if (d.length() && row < 4) row += drawWrapped8(row, d);
}

void displayInit() {
  vextOn();                      // power OLED
  pinMode(OLED_RST, OUTPUT);     // hard reset
  digitalWrite(OLED_RST, LOW); delay(30);
  digitalWrite(OLED_RST, HIGH);delay(60);

  u8x8.begin();
  u8x8.setPowerSave(0);
  show4("Booting...");
  delay(500);
}

void displayWiFiAttempt(const char* ssid) {
  show4("Wi-Fi:", ssid ? ssid : "");
}

void displayWiFiOK(const char* ip) {
  show4("Wi-Fi Connected");
}

void displayMQTTSent(unsigned int countA, unsigned int countB) {
  show4("MQTT OK", String("A: ") + countA, String("B: ") + countB);
}

void displayMQTTFail(int stateCode, const char* note) {
  show4("MQTT FAIL", String("rc=") + stateCode, note ? note : "");
}

void displayCounts(unsigned int countA, unsigned int countB) {
  show4("Counts:", String("A: ") + countA, String("B: ") + countB);
}

void displayLocationSent(float lat, float lon) {
  show4("Location sent", String(lat, 5), String(lon, 5));
}

void displayLoRaState(const char* state) {
  show4("LoRaWAN", state ? state : "");
}

void displaySleep() {
  show4("Sleeping...");
  delay(800);
}


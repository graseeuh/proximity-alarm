/*
 * PROXIMITY ALARM — ESP32 + HC-SR04 + ILI9341 TFT + Active Buzzer
 *
 * Measures distance and displays color-coded bar on TFT.
 * Buzzer activates when under 30cm.
 *
 * WIRING:
 *  HC-SR04:
 *   VCC  → 5V
 *   GND  → GND
 *   TRIG → GPIO 13
 *   ECHO → GPIO 12  (NOTE: HC-SR04 ECHO is 5V — add 1kΩ+2kΩ divider or use direct at own risk)
 *
 *  ILI9341 TFT:
 *   VCC  → 3.3V
 *   GND  → GND
 *   CS   → GPIO 15
 *   DC   → GPIO 32
 *   RST  → GPIO 4
 *   MOSI → GPIO 23
 *   SCK  → GPIO 18
 *   MISO → GPIO 19
 *   LED  → 3.3V
 *
 *  Buzzer (TMB12A05 via NPN transistor):
 *   GPIO 14 → 1kΩ → NPN Base
 *   NPN Collector → Buzzer(−)
 *   Buzzer(+) → 5V
 *   NPN Emitter → GND
 *
 * LIBRARY: TFT_eSPI — configure User_Setup.h:
 *   #define ILI9341_DRIVER
 *   #define TFT_CS   15
 *   #define TFT_DC    2
 *   #define TFT_RST   4
 *   #define TFT_MOSI 23
 *   #define TFT_SCLK 18
 *   #define TFT_MISO 19
 *   #define SPI_FREQUENCY 40000000
 */

#include <TFT_eSPI.h>
#include <SPI.h>

// ── Pins ──────────────────────────────────────────────────────────────────────
#define TRIG_PIN    13
#define ECHO_PIN    12
#define BUZZER_PIN  14

// ── Distance thresholds (cm) ──────────────────────────────────────────────────
#define ALARM_DIST    30
#define CAUTION_DIST  100
#define MAX_DIST      200

TFT_eSPI tft = TFT_eSPI();

// ── State ─────────────────────────────────────────────────────────────────────
int      lastDist    = -1;
int      lastZone    = -1;
uint32_t lastBuzzer  = 0;
bool     buzzerOn    = false;

// ── Measure distance ──────────────────────────────────────────────────────────
int measureCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long dur = pulseIn(ECHO_PIN, HIGH, 30000);
  if (dur == 0) return MAX_DIST;
  return (int)(dur * 0.034 / 2);
}

// ── Zone: 0=clear, 1=caution, 2=alarm ─────────────────────────────────────────
int getZone(int d) {
  if (d < ALARM_DIST)   return 2;
  if (d < CAUTION_DIST) return 1;
  return 0;
}

uint16_t zoneColor(int zone) {
  if (zone == 2) return TFT_RED;
  if (zone == 1) return TFT_YELLOW;
  return TFT_GREEN;
}

const char* zoneLabel(int zone) {
  if (zone == 2) return "   ALARM   ";
  if (zone == 1) return "  CAUTION  ";
  return "   CLEAR   ";
}

// ── Static UI ─────────────────────────────────────────────────────────────────
void drawUI() {
  tft.fillScreen(TFT_BLACK);

  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(16, 10);
  tft.print("PROXIMITY ALARM");

  tft.drawFastHLine(0, 34, 240, TFT_DARKGREY);
  tft.drawRect(10, 220, 220, 40, TFT_DARKGREY);

  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.setTextSize(1);
  tft.setCursor(10, 265);
  tft.print("FAR");
  tft.setCursor(208, 265);
  tft.print("NEAR");
}

// ── Update dynamic elements ───────────────────────────────────────────────────
void updateDisplay(int dist, int zone) {
  uint16_t col = zoneColor(zone);
  int d = constrain(dist, 0, MAX_DIST);

  // Distance number
  tft.fillRect(0, 45, 240, 120, TFT_BLACK);
  tft.setTextColor(col, TFT_BLACK);
  tft.setTextSize(8);
  char buf[5];
  snprintf(buf, sizeof(buf), "%3d", d);
  tft.setCursor(10, 55);
  tft.print(buf);

  // Unit
  tft.setTextSize(3);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(90, 160);
  tft.print("cm");

  // Status badge
  tft.fillRect(20, 188, 200, 28, col);
  tft.setTextColor(TFT_BLACK, col);
  tft.setTextSize(2);
  tft.setCursor(30, 194);
  tft.print(zoneLabel(zone));

  // Danger bar — fills as object gets closer
  int barW = map(d, MAX_DIST, 0, 0, 218);
  tft.fillRect(11, 221, barW, 38, col);
  tft.fillRect(11 + barW, 221, 218 - barW, 38, TFT_BLACK);
}

// ── Non-blocking buzzer ───────────────────────────────────────────────────────
void handleBuzzer(int zone) {
  if (zone == 0) {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerOn = false;
    return;
  }

  uint32_t interval = (zone == 2) ? 120 : 500;
  uint32_t now = millis();

  if (now - lastBuzzer >= interval) {
    buzzerOn = !buzzerOn;
    digitalWrite(BUZZER_PIN, buzzerOn ? HIGH : LOW);
    lastBuzzer = now;
  }
}

// ── Setup ─────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN,   OUTPUT);
  pinMode(ECHO_PIN,   INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  tft.init();
  tft.setRotation(2);
  drawUI();

  Serial.println("[SYS] Ready");
}

// ── Loop ──────────────────────────────────────────────────────────────────────
void loop() {
  int dist = measureCm();
  int zone = getZone(dist);

  if (dist != lastDist || zone != lastZone) {
    updateDisplay(dist, zone);
    Serial.printf("[DST] %d cm  zone=%d\n", dist, zone);
    lastDist = dist;
    lastZone = zone;
  }

  handleBuzzer(zone);
  delay(100);
}

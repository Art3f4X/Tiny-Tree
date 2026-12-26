// Real sensors on a real plant. They steer the real-time tree, so you can see how your own plant is doing.
// Soil and light: any sensor with an analog output (0 to 3.3 V, never more!). Temperature: M5 ENV unit or hat.
#pragma once
#include "hw.h"
#include "tree.h"

static const int8_t PINS[5] = {-1, 33, 32, 26, 36};
static const char* PIN_NAME[5] = {"off", "G33", "G32", "G26", "G36"};
static const char* TEMP_NAME[3] = {"off", "cable port", "top hat"};
struct Sensors { uint8_t soilPin, lightPin, tempAt; int16_t dryMv, wetMv, darkMv, sunMv; } SE = {0, 0, 0, 2600, 1200, 100, 2500};
static int soilMv = 0, lightMv = 0; static float realTemp = -99; static int fakeMv = -1;   // fakeMv: only for tests

static void sensorsSave() { prefs.putBytes("sensors", &SE, sizeof(SE)); }
static void sensorsApply() {
  Wire1.end(); realTemp = -99; soilMv = lightMv = 0;
  if (PINS[SE.soilPin] >= 0) { pinMode(PINS[SE.soilPin], INPUT); if (PINS[SE.soilPin] == 36) pinMode(25, INPUT); }
  if (PINS[SE.lightPin] >= 0) { pinMode(PINS[SE.lightPin], INPUT); if (PINS[SE.lightPin] == 36) pinMode(25, INPUT); }
  if (SE.tempAt == 1) Wire1.begin(32, 33, 100000); else if (SE.tempAt == 2) Wire1.begin(0, 26, 100000);
  Wire1.setTimeOut(30);
}
static bool radioOn = false, airBusy = false;   // the radio and G26 use the same part of the chip
static bool pinBusy(int p) {  // two sensors never share a pin
  if (p <= 0) return false; int g = PINS[p]; if (g == 26 && (radioOn || airBusy)) return true;
  return (SE.tempAt == 1 && (g == 32 || g == 33)) || (SE.tempAt == 2 && g == 26);
}
static void nextSoil() { do SE.soilPin = (SE.soilPin + 1) % 5; while (SE.soilPin && (SE.soilPin == SE.lightPin || pinBusy(SE.soilPin))); }
static void nextLight() { do SE.lightPin = (SE.lightPin + 1) % 5; while (SE.lightPin && (SE.lightPin == SE.soilPin || pinBusy(SE.lightPin))); }
static void nextTemp() { do SE.tempAt = (SE.tempAt + 1) % 3; while (SE.tempAt && (pinBusy(SE.soilPin) || pinBusy(SE.lightPin))); }
static void sensorsLoad() { Sensors t; if (prefs.getBytesLength("sensors") == sizeof(t)) { prefs.getBytes("sensors", &t, sizeof(t)); if (t.soilPin < 5 && t.lightPin < 5 && t.tempAt < 3) SE = t; } sensorsApply(); }

static float soilPct() {  // your "dry" mark is 10, your "wet" mark is 80: above that the pot is swimming
  if (abs(SE.wetMv - SE.dryMv) < 50) return 50;
  return constrain(10 + 70.0f * (soilMv - SE.dryMv) / (SE.wetMv - SE.dryMv), 0, 100);
}
static float lightPct() { return constrain(100.0f * (lightMv - SE.darkMv) / max(50, SE.sunMv - SE.darkMv), 0, 100); }

static uint8_t crc8(const uint8_t* d) { uint8_t c = 0xFF; for (int i = 0; i < 2; i++) { c ^= d[i]; for (int b = 0; b < 8; b++) c = c & 0x80 ? c << 1 ^ 0x31 : c << 1; } return c; }
static bool shtRead(float& t) {
  static uint8_t kind = 0; uint8_t b[6];   // SHT30 and SHT40 live at the same address but want other commands
  for (int q = 0; q < 2; q++, kind ^= 1) {
    Wire1.beginTransmission(0x44); if (kind) Wire1.write(0xFD); else { Wire1.write(0x24); Wire1.write(0x16); }
    if (Wire1.endTransmission()) continue; delay(12);
    if (Wire1.requestFrom(0x44, 6) != 6) continue;
    for (int i = 0; i < 6; i++) b[i] = Wire1.read();
    if (crc8(b) == b[2]) { t = -45 + 175.0f * (b[0] << 8 | b[1]) / 65535; return true; }
  }
  return false;
}
static bool dhtRead(float& t) {
  uint8_t b[5]; Wire1.beginTransmission(0x5C); Wire1.write(0); if (Wire1.endTransmission()) return false;
  if (Wire1.requestFrom(0x5C, 5) != 5) return false; for (int i = 0; i < 5; i++) b[i] = Wire1.read();
  if ((uint8_t)(b[0] + b[1] + b[2] + b[3]) != b[4]) return false; t = b[2] + (b[3] & 127) * .1f; if (b[3] & 128) t = -t; return true;
}
static int readMv(int pin, int old) { int32_t s = 0; for (int i = 0; i < 8; i++) s += analogReadMilliVolts(pin); s /= 8; return old ? old + ((int)s - old) / 4 : s; }
static void sensorsRead() {  // twice a second is plenty
  static uint32_t at = 0, tAt = 0; if (millis() - at < 500) return; at = millis();
  if (SE.soilPin) soilMv = fakeMv >= 0 ? fakeMv : readMv(PINS[SE.soilPin], soilMv);
  if (SE.lightPin) lightMv = readMv(PINS[SE.lightPin], lightMv);
  if (SE.tempAt && (millis() - tAt > 5000 || !tAt)) { tAt = millis(); float t; realTemp = shtRead(t) || dhtRead(t) ? t : -99; }
  LIVE.soil = SE.soilPin ? soilPct() : -1; LIVE.light = SE.lightPin ? lightPct() / 100 : -1; LIVE.temp = realTemp;
}

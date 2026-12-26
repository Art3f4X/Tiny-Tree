// The M5StickC Plus itself: power chip, screen, buttons, motion, clock, buzzer. No extra libraries.
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Preferences.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#define W 135
#define H 240
#define PIN_A 37
#define PIN_B 39
#define PIN_LED 10
#define PIN_BUZZ 2
#define AXP 0x34
#define IMU 0x68
#define RTC_CHIP 0x51

static uint16_t* fb = nullptr;      // the picture, 64 KB, made in setup
#define FB_BYTES (W * H * 2)  // big-endian 565, ready for the screen
static Preferences prefs;
static bool swapRB = false;
static bool soundOn = true;
static uint8_t bright = 2;

static void wr(uint8_t dev, uint8_t reg, uint8_t v) {
  Wire.beginTransmission(dev); Wire.write(reg); Wire.write(v); Wire.endTransmission();
}
static bool rdN(uint8_t dev, uint8_t reg, uint8_t* out, int n) {
  Wire.beginTransmission(dev); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)dev, n) != n) return false;
  for (int i = 0; i < n; i++) out[i] = Wire.read();
  return true;
}
static uint8_t rd(uint8_t dev, uint8_t reg) { uint8_t v = 0; rdN(dev, reg, &v, 1); return v; }

// ---- power
static void backlight(uint8_t level) {  // 0..12, the panel is black below 7
  wr(AXP, 0x28, (level << 4) | (rd(AXP, 0x28) & 0x0F));
}
static void setBright() { const uint8_t L[3] = {8, 10, 12}; backlight(L[bright % 3]); }
static void powerInit() {
  wr(AXP, 0x28, 0xCC);                       // screen and backlight at 3.0 V
  wr(AXP, 0x82, 0xFF);                       // measure battery
  wr(AXP, 0x33, 0xC0);                       // charge to 4.2 V, 100 mA
  wr(AXP, 0x12, (rd(AXP, 0x12) & 0xEF) | 0x4D);
  wr(AXP, 0x36, 0x0C);                       // hold the power button 4 s = off
  wr(AXP, 0x91, 0xF0);
  wr(AXP, 0x90, 0x02);
  wr(AXP, 0x30, 0x80);
  wr(AXP, 0x39, 0xFC);
  wr(AXP, 0x35, 0xA2);                       // keep the clock battery charged
  wr(AXP, 0x32, 0x46);
  wr(AXP, 0x46, 0x03);
}
static float batteryV() { uint8_t b[2] = {0, 0}; rdN(AXP, 0x78, b, 2); return ((b[0] << 4) | (b[1] & 15)) * 0.0011f; }
static int batteryPct() { return constrain((int)((batteryV() - 3.3f) / 0.8f * 100), 0, 100); }
static bool onUsb() { return rd(AXP, 0x00) & 0x20; }
static bool powerPressed() { if (rd(AXP, 0x46) & 0x02) { wr(AXP, 0x46, 0x03); return true; } return false; }

// ---- screen (ST7789, 135 x 240)
#define DC 23
#define RST 18
#define CS 5
static void cmd(uint8_t c, std::initializer_list<uint8_t> d = {}) {
  digitalWrite(DC, LOW); SPI.write(c); digitalWrite(DC, HIGH);
  for (uint8_t v : d) SPI.write(v);
}
static void setOrder() { cmd(0x36, {(uint8_t)(swapRB ? 0x08 : 0x00)}); }
static void screenInit() {
  pinMode(DC, OUTPUT); pinMode(RST, OUTPUT); pinMode(CS, OUTPUT);
  digitalWrite(CS, HIGH);
  digitalWrite(RST, LOW); delay(20); digitalWrite(RST, HIGH); delay(120);
  SPI.begin(13, -1, 15, -1);
  SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
  digitalWrite(CS, LOW);
  cmd(0x11); delay(120);
  cmd(0x3A, {0x55}); setOrder();
  cmd(0x21); cmd(0x13); cmd(0x29);
}
static void push() {
  const int x0 = 52, y0 = 40;
  cmd(0x2A, {0, (uint8_t)x0, 0, (uint8_t)(x0 + W - 1)});
  cmd(0x2B, {0, (uint8_t)y0, (uint8_t)((y0 + H - 1) >> 8), (uint8_t)((y0 + H - 1) & 255)});
  cmd(0x2C);
  SPI.writeBytes((uint8_t*)fb, FB_BYTES);
}

// ---- motion
static float accX = 0, accY = 0, accZ = 1, jolt = 0, gyro = 0;   // gyro: how fast it turns now, degrees a second
static bool imuOk = false;
static void imuInit() {
  wr(IMU, 0x6B, 0x80); delay(10); wr(IMU, 0x6B, 0x01); delay(10); wr(IMU, 0x1C, 0x10); wr(IMU, 0x1B, 0x18);   // turning: up to 2000 degrees a second
  uint8_t id = rd(IMU, 0x75); imuOk = id == 0x19 || id == 0x71 || id == 0x68;
}
static void imuRead() {
  uint8_t b[6];
  if (!imuOk) return;
  if (rdN(IMU, 0x43, b, 6)) { float x = (int16_t)(b[0] << 8 | b[1]) / 16.4f, y = (int16_t)(b[2] << 8 | b[3]) / 16.4f, z = (int16_t)(b[4] << 8 | b[5]) / 16.4f; gyro = sqrtf(x * x + y * y + z * z); }
  if (!rdN(IMU, 0x3B, b, 6)) return;
  float x = (int16_t)(b[0] << 8 | b[1]) / 4096.0f, y = (int16_t)(b[2] << 8 | b[3]) / 4096.0f, z = (int16_t)(b[4] << 8 | b[5]) / 4096.0f;
  float g = fabsf(sqrtf(x * x + y * y + z * z) - 1.0f);
  jolt = jolt * 0.85f + g * 0.15f;
  accX += (x - accX) * 0.15f; accY += (y - accY) * 0.15f; accZ += (z - accZ) * 0.15f;
}

// ---- clock: seconds since 1 Jan 2000, kept by a chip that runs while the stick is off
static uint8_t bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t tob(uint8_t v) { return (v / 10) << 4 | (v % 10); }
struct Cal { int y, m, d, hh, mm, ss; };
static int32_t daysOf(int y, int m, int d) {  // days since 1970 (civil calendar)
  y -= m <= 2; int era = y / 400; unsigned yoe = y - era * 400;
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int)doe - 719468;
}
static Cal calOf(uint32_t t) {
  int32_t z = t / 86400 + 10957 + 719468; int era = z / 146097; unsigned doe = z - era * 146097;
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  Cal c; c.d = doy - (153 * mp + 2) / 5 + 1; c.m = mp < 10 ? mp + 3 : mp - 9; c.y = yoe + era * 400 + (c.m <= 2);
  uint32_t s = t % 86400; c.hh = s / 3600; c.mm = s / 60 % 60; c.ss = s % 60; return c;
}
static void clockSet(uint32_t t) {
  Cal c = calOf(t);
  Wire.beginTransmission(RTC_CHIP); Wire.write(0x02);
  Wire.write(tob(c.ss)); Wire.write(tob(c.mm)); Wire.write(tob(c.hh)); Wire.write(tob(c.d));
  Wire.write(0); Wire.write(tob(c.m)); Wire.write(tob(c.y % 100)); Wire.endTransmission();
}
static bool clockRead(uint32_t& t) {  // false: the clock lost its power or was never set
  uint8_t b[7];
  if (!rdN(RTC_CHIP, 0x02, b, 7) || (b[0] & 0x80)) return false;
  int y = 2000 + bcd(b[6]), m = bcd(b[5] & 0x1F), d = bcd(b[3] & 0x3F);
  if (m < 1 || m > 12 || d < 1 || d > 31 || y < 2024) return false;
  t = (uint32_t)(daysOf(y, m, d) - 10957) * 86400UL + bcd(b[2] & 0x3F) * 3600UL + bcd(b[1] & 0x7F) * 60 + bcd(b[0] & 0x7F);
  return true;
}

// ---- buzzer: short tunes that play while the game runs on
static const uint16_t* tune = nullptr; static uint32_t tuneAt = 0;
static void soundInit() { ledcAttach(PIN_BUZZ, 2000, 10); ledcWrite(PIN_BUZZ, 0); }
static void play(const uint16_t* t) { if (soundOn) { tune = t; tuneAt = 0; } }
static void soundTick() {  // pairs of frequency, milliseconds; ends with 0, 0
  if (!tune || (tuneAt && millis() < tuneAt)) return;
  if (tune[1] == 0) { ledcWrite(PIN_BUZZ, 0); tune = nullptr; return; }
  if (tune[0]) { ledcChangeFrequency(PIN_BUZZ, tune[0], 10); ledcWrite(PIN_BUZZ, 90); } else ledcWrite(PIN_BUZZ, 0);
  tuneAt = millis() + tune[1]; tune += 2;
}
// Every action has its own sound: frequency, milliseconds, ... 0, 0
#define TUNE(name, ...) static const uint16_t name[] = {__VA_ARGS__, 0, 0}
TUNE(T_TICK, 1800, 12);  TUNE(T_OK, 1200, 35, 1800, 45);  TUNE(T_BACK, 1500, 35, 1000, 45);  TUNE(T_NO, 300, 70, 0, 25, 260, 90);
TUNE(T_MENU, 800, 30, 1200, 30, 1600, 40);  TUNE(T_STOP, 1600, 50, 1200, 50, 800, 80);
TUNE(T_START, 523, 80, 659, 80, 784, 80, 1047, 160);  TUNE(T_WAKE, 784, 60, 1047, 100);  TUNE(T_SLEEP, 1047, 80, 784, 80, 523, 160);
TUNE(T_WATER, 900, 25, 1300, 25, 1000, 25, 1500, 25, 1100, 25, 1700, 35);  TUNE(T_MIST, 3200, 8, 0, 10, 3600, 8, 0, 10, 3300, 8, 0, 10, 3800, 8);
TUNE(T_FEED, 500, 30, 0, 20, 600, 30, 0, 20, 500, 30, 0, 20, 750, 60);  TUNE(T_AIM, 1400, 20, 0, 25, 1400, 20);
TUNE(T_GROW, 660, 45, 880, 45, 1100, 45, 1320, 80);  TUNE(T_SNIP, 2600, 14, 0, 28, 2000, 20);
TUNE(T_SUN, 1047, 45, 1319, 45, 1568, 45, 2093, 90);  TUNE(T_SHADE, 1047, 45, 880, 45, 698, 45, 523, 90);
TUNE(T_OPEN, 700, 18, 850, 18, 1030, 18, 1250, 18, 1500, 40);  TUNE(T_SHUT, 1500, 18, 1250, 18, 1030, 18, 850, 18, 700, 40);
TUNE(T_BAL, 784, 40, 988, 40, 784, 60);  TUNE(T_ROOTS, 330, 60, 294, 60, 262, 90);  TUNE(T_LEAVES, 1568, 30, 1760, 30, 1976, 30, 1760, 50);  TUNE(T_WOOD, 420, 25, 0, 45, 420, 25, 0, 45, 420, 35);
TUNE(T_PAUSED, 700, 60, 500, 90);  TUNE(T_X1, 1000, 30);  TUNE(T_X2, 1000, 25, 0, 20, 1300, 25);  TUNE(T_X4, 1000, 20, 0, 15, 1300, 20, 0, 15, 1700, 25);
TUNE(T_COLD, 2400, 30, 2000, 30, 1700, 30, 2400, 60);  TUNE(T_WARM, 600, 50, 750, 50, 900, 90);  TUNE(T_ROOT, 1200, 40, 1500, 40, 1200, 40, 1900, 80);
TUNE(T_PLANT, 392, 80, 523, 80, 659, 80, 784, 80, 1047, 180);  TUNE(T_SHAKE, 2200, 14, 1500, 14, 2400, 14, 1400, 14, 2600, 14, 1300, 30);
TUNE(T_PIN, 1900, 15, 0, 15, 2300, 25);  TUNE(T_DRY, 500, 40, 420, 40, 350, 80);  TUNE(T_WET, 900, 25, 1200, 25, 1600, 25, 1200, 50);  TUNE(T_LAMP, 1700, 20, 2100, 30);  TUNE(T_SWAP, 1000, 30, 1500, 30, 1000, 30);
TUNE(T_FIGHT, 392, 90, 0, 30, 392, 90, 0, 30, 523, 90, 784, 220);  TUNE(T_SWISH, 2600, 20, 2200, 20, 1800, 20, 1400, 20, 1000, 30, 0, 260, 300, 60);  TUNE(T_CRIT, 2600, 20, 2000, 20, 1400, 20, 0, 260, 500, 40, 250, 40, 500, 40, 200, 90);
TUNE(T_SHIELD, 500, 40, 700, 40, 900, 80);  TUNE(T_BOOM, 400, 60, 600, 60, 900, 60, 1300, 60, 1900, 90, 0, 120, 250, 60, 180, 120);  TUNE(T_CALL, 1568, 90, 0, 60, 1568, 90, 0, 60, 2093, 180);
TUNE(T_RADIO, 1000, 30, 0, 40, 1500, 30, 0, 40, 2000, 30, 0, 40, 2500, 60);  TUNE(T_BAD, 600, 100, 450, 100, 300, 160);  TUNE(T_APHID, 1500, 30, 1600, 30, 1500, 30, 1600, 30, 1500, 30, 1600, 60);  TUNE(T_HEAT, 900, 90, 1000, 90, 1100, 90, 1200, 160);  TUNE(T_GONE, 1300, 50, 1700, 80);
TUNE(T_THIRST, 700, 80, 0, 60, 700, 80, 0, 60, 500, 180);  TUNE(T_STAGE, 659, 70, 784, 70, 988, 70, 1319, 160);
TUNE(T_DIE, 440, 200, 370, 200, 311, 200, 220, 500);  TUNE(T_WIN, 784, 120, 988, 120, 1175, 120, 1568, 300, 0, 60, 1175, 120, 1568, 450);
TUNE(S_SPRING, 1047, 60, 1319, 60, 1568, 60, 2093, 120);  TUNE(S_SUMMER, 1319, 90, 1568, 90, 1319, 120);  TUNE(S_AUTUMN, 1175, 90, 988, 90, 784, 140);  TUNE(S_WINTER, 2093, 70, 0, 50, 1976, 70, 0, 50, 1568, 160);
TUNE(K_ZELKOVA, 784, 50, 988, 80);  TUNE(K_ACER, 1175, 40, 1397, 40, 1760, 80);  TUNE(K_OAK, 262, 80, 330, 120);  TUNE(K_PINE, 523, 100, 494, 120);  TUNE(K_BIRCH, 1319, 25, 1568, 25, 1760, 25, 2093, 40);  TUNE(K_CHERRY, 1568, 60, 1480, 60, 1760, 100);
static const uint16_t* const T_ENERGY[4] = {T_BAL, T_ROOTS, T_LEAVES, T_WOOD};
static const uint16_t* const T_SPEED[4] = {T_PAUSED, T_X1, T_X2, T_X4};
static const uint16_t* const T_SEASON[4] = {S_SPRING, S_SUMMER, S_AUTUMN, S_WINTER};
static const uint16_t* const T_TREE[6] = {K_ZELKOVA, K_ACER, K_OAK, K_PINE, K_BIRCH, K_CHERRY};
static void playOut() { while (tune) { soundTick(); delay(2); } }   // wait for the last note

static uint32_t wakeEvery = 0;   // seconds; with the plant radio on, the stick wakes up to send
static void deepSleep(bool quiet = false) {
  if (!quiet) { play(T_SLEEP); playOut(); }
  ledcWrite(PIN_BUZZ, 0); digitalWrite(PIN_LED, HIGH);
  if (!quiet) { cmd(0x28); cmd(0x10); delay(5); }
  wr(IMU, 0x6B, 0x40);                               // motion chip asleep too
  wr(AXP, 0x12, rd(AXP, 0x12) & ~0x4C);              // screen, backlight and sensor power off
  while (digitalRead(PIN_A) == LOW) delay(10);
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_37, 0);
  if (wakeEvery) esp_sleep_enable_timer_wakeup(wakeEvery * 1000000ULL);
  esp_deep_sleep_start();
}

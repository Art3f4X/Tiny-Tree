// The plant board's hardware: Cardputer and Cardputer ADV (it finds out which one it is).
// It can also run on an M5StickC Plus, turned on its side; handy for testing.
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Preferences.h>
#define W 240
#define H 135
#if CONFIG_IDF_TARGET_ESP32
#define ON_STICK 1
#else
#define ON_STICK 0
#include <ESP_I2S.h>
#endif

static uint16_t fb[W * H];
static Preferences prefs;
static bool swapRB = false, soundOn = true;
static const char* model = "?";

#if ON_STICK
#define DC 23
#define RST 18
#define CS 5
static void axp(uint8_t r, uint8_t v) { Wire.beginTransmission(0x34); Wire.write(r); Wire.write(v); Wire.endTransmission(); }
#else
#define DC 34
#define RST 33
#define CS 37
#define BL 38
#endif
static void cmd(uint8_t c, std::initializer_list<uint8_t> d = {}) { digitalWrite(DC, LOW); SPI.write(c); digitalWrite(DC, HIGH); for (uint8_t v : d) SPI.write(v); }
static void setOrder() { cmd(0x36, {(uint8_t)(0x60 | (swapRB ? 8 : 0))}); }
static void screenInit() {
#if ON_STICK
  Wire.begin(21, 22, 400000); axp(0x28, 0xCC); axp(0x12, 0x4D); axp(0x82, 0xFF);
#endif
  pinMode(DC, OUTPUT); pinMode(RST, OUTPUT); pinMode(CS, OUTPUT); digitalWrite(CS, HIGH);
  digitalWrite(RST, LOW); delay(20); digitalWrite(RST, HIGH); delay(120);
#if ON_STICK
  SPI.begin(13, -1, 15, -1);
#else
  SPI.begin(36, -1, 35, -1);
#endif
  SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0)); digitalWrite(CS, LOW);
  cmd(0x11); delay(120); cmd(0x3A, {0x55}); setOrder(); cmd(0x21); cmd(0x13); cmd(0x29);
}
static void light(uint8_t v) {
#if !ON_STICK
  static bool on = false; if (!on) { ledcAttach(BL, 256, 8); on = true; } static int was = -1; if (v != was) { ledcWrite(BL, v); was = v; }   // this light only dims with slow blinking
#endif
}
static void push() {
  const int x0 = 40, y0 = 53;
  cmd(0x2A, {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)((x0 + W - 1) >> 8), (uint8_t)((x0 + W - 1) & 255)});
  cmd(0x2B, {0, (uint8_t)y0, 0, (uint8_t)(y0 + H - 1)}); cmd(0x2C); SPI.writeBytes((uint8_t*)fb, sizeof(fb));
}

// ---- keys. Special ones: 8 = delete, 13 = enter, 27 = esc
static QueueHandle_t keys;
static const char KEYMAP[4][15] = {"\x1b" "1234567890-=\x08", "\tqwertyuiop[]\\", "\x01\x02" "asdfghjkl;'\r", "\x03\x04\x05zxcvbnm,./ "};
static void sendKey(int row, int col) { if (row < 0 || row > 3 || col < 0 || col > 13) return; char c = KEYMAP[row][col]; if (c > 5 || c == 8) xQueueSend(keys, &c, 0); }
#if !ON_STICK
static bool adv = false;
static void tca(uint8_t r, uint8_t v) { Wire.beginTransmission(0x34); Wire.write(r); Wire.write(v); Wire.endTransmission(); }
static uint8_t tcaRead(uint8_t r) { Wire.beginTransmission(0x34); Wire.write(r); if (Wire.endTransmission(false)) return 0; if (Wire.requestFrom(0x34, 1) != 1) return 0; return Wire.read(); }
static const uint8_t KOUT[3] = {8, 9, 11}, KIN[7] = {13, 15, 3, 4, 5, 6, 7};
static void matrixTask(void*) {   // the first Cardputer: the chip scans the keys itself
  static uint8_t was[8] = {0}, prev[8] = {0};
  for (;; vTaskDelay(pdMS_TO_TICKS(8))) for (int i = 0; i < 8; i++) {
    for (int b = 0; b < 3; b++) digitalWrite(KOUT[b], i >> b & 1); delayMicroseconds(20);
    uint8_t m = 0; for (int j = 0; j < 7; j++) if (!digitalRead(KIN[j])) m |= 1 << j;
    uint8_t fresh = m & prev[i] & ~was[i]; if (m == prev[i]) was[i] = m; prev[i] = m;   // seen twice = really pressed
    for (int j = 0; j < 7; j++) if (fresh >> j & 1) sendKey(3 - (i & 3), j * 2 + (i > 3 ? 0 : 1));
  }
}
static void advTask(void*) { for (;; vTaskDelay(pdMS_TO_TICKS(12))) while (tcaRead(0x03) & 0x0F) { uint8_t e = tcaRead(0x04); if (!(e & 0x80)) continue; int k = (e & 0x7F) - 1, r = k / 10, c = k % 10; sendKey(c % 4, r * 2 + (c > 3)); } }
#endif
static void keysInit() {
  keys = xQueueCreate(16, 1);
#if !ON_STICK
  Wire.begin(8, 9, 400000); Wire.beginTransmission(0x34); adv = Wire.endTransmission() == 0;
  if (adv) { model = "Cardputer ADV"; tca(0x1D, 0x7F); tca(0x1E, 0xFF); tca(0x1F, 0); while (tcaRead(0x03) & 0x0F) tcaRead(0x04); tca(0x02, 0x1F); xTaskCreatePinnedToCore(advTask, "keys", 3072, nullptr, 2, nullptr, 0); }
  else { model = "Cardputer"; Wire.end(); for (int p : KOUT) pinMode(p, OUTPUT); for (int p : KIN) pinMode(p, INPUT_PULLUP); xTaskCreatePinnedToCore(matrixTask, "keys", 3072, nullptr, 2, nullptr, 0); }
#else
  model = "Stick"; pinMode(37, INPUT); pinMode(39, INPUT);
  xTaskCreatePinnedToCore([](void*) { bool a = false, b = false; for (;; vTaskDelay(pdMS_TO_TICKS(15))) { bool x = !digitalRead(37), y = !digitalRead(39); char c; if (x && !a) { c = 13; xQueueSend(keys, &c, 0); } if (y && !b) { c = '/'; xQueueSend(keys, &c, 0); } a = x; b = y; } }, "keys", 2048, nullptr, 2, nullptr, 0);
#endif
}

// ---- sound: a task plays the notes, so the picture never waits
static QueueHandle_t notes_;
struct Beep { uint16_t hz, ms; };
static void beep(std::initializer_list<Beep> l) { if (soundOn && notes_) for (const Beep& b : l) xQueueSend(notes_, &b, 0); }
#if !ON_STICK
static I2SClass i2s;
static void codec(uint8_t r, uint8_t v) { Wire.beginTransmission(0x18); Wire.write(r); Wire.write(v); Wire.endTransmission(); }
#endif
static void soundTask(void*) {
  Beep b; static int16_t buf[256];
  for (;;) { if (!xQueueReceive(notes_, &b, portMAX_DELAY)) continue;
#if ON_STICK
    if (b.hz) { ledcChangeFrequency(2, b.hz, 10); ledcWrite(2, 90); } vTaskDelay(pdMS_TO_TICKS(b.ms)); ledcWrite(2, 0);
#else
    int total = 48 * b.ms, done = 0; static float ph = 0;
    while (done < total) { for (int i = 0; i < 128; i++, done++) { float env = min(1.0f, min(done / 200.0f, max(0, total - done) / 400.0f)); ph += b.hz / 48000.0f; if (ph >= 1) ph -= 1; int16_t v = b.hz ? (int16_t)(sinf(ph * 6.2832f) * 9000 * env) : 0; buf[i * 2] = buf[i * 2 + 1] = v; } i2s.write((uint8_t*)buf, 512); }
    if (!uxQueueMessagesWaiting(notes_)) { memset(buf, 0, 512); for (int i = 0; i < 12; i++) i2s.write((uint8_t*)buf, 512); }
#endif
  }
}
static void soundInit() {
  notes_ = xQueueCreate(32, sizeof(Beep));
#if ON_STICK
  ledcAttach(2, 2000, 10); ledcWrite(2, 0);
#else
  i2s.setPins(41, 43, 42); i2s.begin(I2S_MODE_STD, 48000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  if (adv) { const uint8_t s[][2] = {{0x00, 0x80}, {0x01, 0xB5}, {0x02, 0x18}, {0x0D, 0x01}, {0x12, 0x00}, {0x13, 0x10}, {0x32, 0xBF}, {0x37, 0x08}}; for (auto& r : s) codec(r[0], r[1]); }
#endif
  xTaskCreatePinnedToCore(soundTask, "sound", 3072, nullptr, 1, nullptr, 0);
}
static int batteryPct() {
#if ON_STICK
  return -1;
#else
  int mv = 0; for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(10); mv = mv / 8 * 2; return constrain((mv - 3300) * 100 / 800, 0, 100);
#endif
}

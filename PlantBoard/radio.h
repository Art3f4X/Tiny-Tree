// The plant radio: what a stick tells the plant board. Same file in both programs, keep them equal.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "tree.h"
#define RADIO_CHANNEL 1
#define RADIO_MAGIC 0x31525454   // "TTR1"
enum { F_SOIL = 1, F_LIGHT = 2, F_TEMP = 4, F_USB = 8, F_TREE = 16, F_DEAD = 32 };
struct __attribute__((packed)) Packet {
  uint32_t magic; uint16_t seq; uint16_t every;       // every: seconds until the next one
  uint8_t flags, soil, light, health, water, battery, species, season;
  int16_t temp10; uint16_t day; uint8_t leaves5, wood10, n;
  int8_t seg[MAXSEG][4];                              // parent, then the direction of each branch
};
static_assert(sizeof(Packet) <= 250, "too big for one radio message");
static const uint8_t EVERYONE[6] = {255, 255, 255, 255, 255, 255};
static bool radioUp = false; static volatile uint32_t radioSent = 0, radioFailed = 0;

static void radioDone(const esp_now_send_info_t*, esp_now_send_status_t s) { if (s == ESP_NOW_SEND_SUCCESS) radioSent = radioSent + 1; else radioFailed = radioFailed + 1; }
static bool radioStart(esp_now_recv_cb_t got = nullptr) {
  if (radioUp) return true;
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.disconnect();
  esp_wifi_set_channel(RADIO_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) { WiFi.mode(WIFI_OFF); return false; }
  esp_now_peer_info_t p = {}; memcpy(p.peer_addr, EVERYONE, 6); p.channel = RADIO_CHANNEL; p.ifidx = WIFI_IF_STA;
  esp_now_add_peer(&p); esp_now_register_send_cb(radioDone); if (got) esp_now_register_recv_cb(got);
  return radioUp = true;
}
static void radioStop() { if (!radioUp) return; esp_now_deinit(); WiFi.mode(WIFI_OFF); radioUp = false; }

static void packTree(Packet& p, const Game& g) {
  int8_t at[MAXSEG]; int k = 0; for (int i = 0; i < g.n; i++) at[i] = g.seg[i].alive ? k++ : -1;
  p.n = k; p.flags |= F_TREE | (g.dead ? F_DEAD : 0); p.species = g.species; p.season = g.season; p.day = (uint16_t)g.day; p.health = (uint8_t)g.health; p.water = (uint8_t)g.water;
  p.leaves5 = (uint8_t)min(255.0f, g.leaves * 5); p.wood10 = (uint8_t)min(255.0f, g.wood * 10);
  for (int i = 0; i < g.n; i++) if (at[i] >= 0) { const Seg& s = g.seg[i]; int8_t* o = p.seg[at[i]]; o[0] = s.parent < 0 ? -1 : at[s.parent];
    const float f = 127 / .25f * s.grown; o[1] = (int8_t)constrain(s.dx * f, -127, 127); o[2] = (int8_t)constrain(s.dy * f, -127, 127); o[3] = (int8_t)constrain(s.dz * f, -127, 127); }
}
static bool packetOk(const uint8_t* d, int len) {  // anything can fly through the air: trust nothing
  if (len != sizeof(Packet)) return false; Packet p; memcpy(&p, d, sizeof(p));
  if (p.magic != RADIO_MAGIC || p.n > MAXSEG || p.species > 5 || p.season > 3 || p.soil > 100 || p.light > 100 || p.health > 100 || p.water > 100 || p.every == 0) return false;
  for (int i = 0; i < p.n; i++) if (p.seg[i][0] < -1 || p.seg[i][0] >= p.n) return false;   // first all of them, then follow the branches
  for (int i = 0; i < p.n; i++) { int q = i, hops = 0; while (q >= 0) { if (++hops > MAXSEG) return false; q = p.seg[q][0]; } }
  return true;
}
static void unpackTree(const Packet& p, Game& g) {
  memset(&g, 0, sizeof(g)); g.rng.s = 7; g.mode = 2; g.phase = TREE; g.sun = g.pores = true; g.species = p.species; g.season = p.season; g.day = p.day; g.health = p.health; g.water = p.water; g.soil = p.soil;
  g.leaves = p.leaves5 / 5.0f; g.wood = p.wood10 / 10.0f; g.dead = p.flags & F_DEAD; g.n = p.n;
  for (int i = 0; i < p.n; i++) { Seg& s = g.seg[i]; const float f = .25f / 127; s.parent = p.seg[i][0]; s.dx = p.seg[i][1] * f; s.dy = p.seg[i][2] * f; s.dz = p.seg[i][3] * f; s.grown = 1; s.alive = true; }
  for (int i = 0; i < p.n; i++) { if (g.seg[i].parent >= 0) g.seg[g.seg[i].parent].kids++; int d = 0; for (int q = g.seg[i].parent; q >= 0; q = g.seg[q].parent) d++; g.seg[i].depth = d; }
}

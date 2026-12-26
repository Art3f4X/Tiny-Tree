// Games: eight small ones, for everybody from 6 to 16. They use the tilt sensor, the microphone, the buzzer, the red light, the radio and the cable port.
// Included at the end of the game itself, after battle.h.
#pragma once
#include <ESP_I2S.h>
enum { GA_MARBLE, GA_SPACE, GA_COPY, GA_BALLOON, GA_FAST, GA_WIRE, GA_FRUIT, GA_HIDE, GA_N };
static const char* GA_NAME[GA_N] = {"Marble", "Space", "Copycat", "Balloon", "Fast finger", "Buzz wire", "Fruit piano", "Hide and seek"};
static const char* GA_HOW[GA_N] = {"Tilt. Roll to the star, mind the holes!", "Tilt to fly. It shoots by itself. M5: big bomb.", "Watch the moves. Then do them all again!", "Blow on the hole at the side, or press M5.", "2 players. Green light? Press! One has M5, one has B.",
  "Wire 1 in G33, wire 2 in GND. They may not touch!", "Wires from G32 and G33 into fruit. Touch the fruit!", "2 sticks. One hides, one seeks."};
static const uint8_t GA_AGE[GA_N] = {6, 7, 6, 6, 6, 8, 6, 6};
enum GState : uint8_t { GS_READY, GS_RUN, GS_OVER };
static GState gs = GS_READY; static int ga = 0, points = 0, lives = 0, level_ = 0; static uint32_t gsAt = 0, gRnd = 1; static uint16_t best[GA_N]; static bool record_ = false, lampOn = false;
static float tiltX = 0, tiltY = 0, flatY = 0; static int fakeY = -999, fakeLoud = -1, fakeWire = -1, fakeTouch = -1, fakeRssi = 0; static float gt = 0;   // gt: seconds in this game
static volatile uint32_t downAt[2] = {0, 0};   // the moment a button went down, from the other half of the chip: fair to 5 thousandths of a second
static float gr(float a, float b) { gRnd ^= gRnd << 13; gRnd ^= gRnd >> 17; gRnd ^= gRnd << 5; return a + (b - a) * ((gRnd >> 8) / 16777216.0f); }
static void tone_(int hz, int ms) { static uint16_t t[4]; t[0] = hz; t[1] = ms; t[2] = t[3] = 0; play(t); }
TUNE(T_COIN, 1568, 40, 2093, 90);  TUNE(T_FALL, 900, 50, 700, 50, 500, 50, 300, 90);  TUNE(T_PEW, 2600, 10, 2000, 10, 1500, 12);  TUNE(T_POP, 300, 25, 180, 40);  TUNE(T_BUZZ, 140, 260);  TUNE(T_GO, 1760, 140);
TUNE(T_FOUND, 1047, 90, 1319, 90, 1568, 90, 2093, 200, 0, 60, 1568, 90, 2093, 300);
static const uint16_t MOVE_HZ[5] = {523, 784, 392, 659, 1047};

static void gameEnd() { gs = GS_OVER; gsAt = millis(); record_ = points > best[ga]; if (record_) { best[ga] = points; if (!testing) prefs.putBytes("best", best, sizeof(best)); } play(record_ ? T_WIN : T_DIE); }
static void star(int x, int y, uint16_t c) { box(x - 1, y - 4, 3, 9, c); box(x - 4, y - 1, 9, 3, c); box(x - 2, y - 2, 5, 5, c); }
static void night(uint32_t ms) { for (int y = 0; y < H; y++) box(0, y, W, 1, C(8 + y / 16, 10 + y / 14, 34 + y / 6)); for (int i = 0; i < 40; i++) { int v = 90 + (hash(i * 5) + ms / 8) % 120; px(hash(i) % W, (hash(i * 7) + (int)(ms / (30 + i % 3 * 25))) % H, C(v, v, v + 30)); } }
static void topLine(const char* l, const char* r) { dim(0, 0, W, 13); text(3, 3, l, INK); text(W - 3 - (int)strlen(r) * 6, 3, r, C(255, 226, 120)); }
static void heart(int x, int y, bool on) { uint16_t c = on ? C(255, 96, 110) : C(60, 50, 56); box(x, y + 1, 7, 2, c); box(x, y, 3, 1, c); box(x + 4, y, 3, 1, c); box(x + 1, y + 3, 5, 1, c); box(x + 2, y + 4, 3, 1, c); px(x + 3, y + 5, c); }
static void hearts() { for (int i = 0; i < 3; i++) heart(52 + i * 10, 4, i < lives); }

// ---- marble: a new maze every time. Holes only in dead ends, so there is always a safe way
#define MC 7
#define MR 11
static uint8_t wallE[MR][MC], wallS[MR][MC], hole_[MR][MC]; static int mc = 4, mr = 6; static float bx, by, vx, vy, left_ = 0; static uint32_t fellAt = 0;
static float cw() { return 131.0f / mc; } static float ch() { return 222.0f / mr; }
static void maze() {
  mc = min(4 + level_ / 2, MC); mr = min(6 + level_, MR); memset(wallE, 1, sizeof(wallE)); memset(wallS, 1, sizeof(wallS)); memset(hole_, 0, sizeof(hole_)); bool seen[MR][MC] = {}; uint8_t st[MR * MC]; int n = 0; st[n++] = 0; seen[0][0] = true;
  while (n) { int r = st[n - 1] / MC, c = st[n - 1] % MC, o[4], k = 0; if (c + 1 < mc && !seen[r][c + 1]) o[k++] = 0; if (r + 1 < mr && !seen[r + 1][c]) o[k++] = 1; if (c && !seen[r][c - 1]) o[k++] = 2; if (r && !seen[r - 1][c]) o[k++] = 3;
    if (!k) { n--; continue; } int d = o[min(k - 1, (int)gr(0, k))]; if (d == 0) { wallE[r][c] = 0; c++; } else if (d == 1) { wallS[r][c] = 0; r++; } else if (d == 2) { c--; wallE[r][c] = 0; } else { r--; wallS[r][c] = 0; } seen[r][c] = true; st[n++] = r * MC + c; }
  int holes = 0; for (int r = 0; r < mr; r++) for (int c = 0; c < mc; c++) { int open = (c + 1 < mc && !wallE[r][c]) + (r + 1 < mr && !wallS[r][c]) + (c && !wallE[r][c - 1]) + (r && !wallS[r - 1][c]); if (open == 1 && r + c > 1 && !(r == mr - 1 && c == mc - 1) && holes < 1 + level_ * 2) { hole_[r][c] = 1; holes++; } }
  bx = cw() / 2; by = ch() / 2; vx = vy = 0;
}
static bool blocked(float x, float y) {   // the ball, against the walls around it
  const float R = min(cw(), ch()) * .24f; if (x < R || y < R || x > 131 - R || y > 222 - R) return true; int c = x / cw(), r = y / ch(); float fx = x - c * cw(), fy = y - r * ch(); bool e = cw() - fx < R, w = fx < R, s = ch() - fy < R, n = fy < R;
  if (c + 1 < mc && e && wallE[r][c]) return true; if (c && w && wallE[r][c - 1]) return true; if (r + 1 < mr && s && wallS[r][c]) return true; if (r && n && wallS[r - 1][c]) return true;
  int c2 = e ? c + 1 : w ? c - 1 : c, r2 = s ? r + 1 : n ? r - 1 : r; if (c2 != c && r2 != r && c2 >= 0 && c2 < mc && r2 >= 0 && r2 < mr) { int a = min(c, c2), b = min(r, r2); if (wallE[r2][a] || wallS[b][c2]) { float dx = e ? cw() - fx : fx, dy = s ? ch() - fy : fy; if (dx * dx + dy * dy < R * R) return true; } }   // the end of a wall
  return false;
}
static void marbleTick(uint32_t ms, float dt) {
  left_ -= dt; if (left_ <= 0) { gameEnd(); return; } if (fellAt) { if (ms - fellAt > 500) { fellAt = 0; bx = cw() / 2; by = ch() / 2; vx = vy = 0; } return; }
  for (int k = 0; k < 6; k++) { float h = dt / 6; vx += tiltX * 420 * h; vy += tiltY * 420 * h; vx *= 1 - 1.1f * h; vy *= 1 - 1.1f * h; vx = constrain(vx, -170, 170); vy = constrain(vy, -170, 170);
    if (blocked(bx + vx * h, by)) { if (fabsf(vx) > 60) tone_(420, 8); vx *= -.3f; } else bx += vx * h; if (blocked(bx, by + vy * h)) { if (fabsf(vy) > 60) tone_(420, 8); vy *= -.3f; } else by += vy * h; }
  int c = bx / cw(), r = by / ch(); float dx = bx - (c + .5f) * cw(), dy = by - (r + .5f) * ch(), q = min(cw(), ch()) * .24f; if (dx * dx + dy * dy < q * q) { if (hole_[r][c]) { fellAt = ms; play(T_FALL); } else if (r == mr - 1 && c == mc - 1) { points++; level_++; left_ = min(99.0f, left_ + 15); play(T_COIN); maze(); } }
}
static void marbleDraw(uint32_t ms) {
  for (int y = 13; y < H; y++) box(0, y, W, 1, C(150 + (hash(y * 3) & 7), 104 + (hash(y * 3) & 7), 62)); const int X = 2, Y = 15; float a = cw(), b = ch(), q = min(a, b) * .24f;
  for (int r = 0; r < mr; r++) for (int c = 0; c < mc; c++) { int x = X + (c + .5f) * a, y = Y + (r + .5f) * b; if (hole_[r][c]) { ell(x, y, q + 2, q + 2, 60, 38, 22, 0); ell(x, y + 1, q, q, 14, 8, 6, 0); } }
  star(X + (mc - .5f) * a, Y + (mr - .5f) * b, ms / 250 % 2 ? C(255, 240, 140) : C(255, 206, 50));
  auto wall = [](int x, int y, int w, int h) { box(x, y, w, h, C(74, 44, 24)); box(x, y, w, 1, C(206, 156, 98)); }; wall(0, 13, W, 2); wall(0, H - 2, W, 2); wall(0, 13, 2, H); wall(W - 2, 13, 2, H);
  for (int r = 0; r < mr; r++) for (int c = 0; c < mc; c++) { if (c + 1 < mc && wallE[r][c]) wall(X + (c + 1) * a - 1, Y + r * b - 1, 3, b + 2); if (r + 1 < mr && wallS[r][c]) wall(X + c * a - 1, Y + (r + 1) * b - 1, a + 2, 3); }
  float s = fellAt ? max(0.0f, 1 - (ms - fellAt) / 400.0f) : 1; if (s > 0) { ell(X + bx + 2, Y + by + 2, q * s, q * s, 70, 46, 28, 0); ell(X + bx, Y + by, q * s, q * s, 90, 160, 235, .7f); box(X + bx - q * .4f, Y + by - q * .5f, 2, 2, C(240, 250, 255)); }
  char l[24], t[12]; snprintf(l, 24, L_("Level %d"), level_ + 1); snprintf(t, 12, "%d", (int)ceilf(left_)); topLine(l, t);
}

// ---- space
struct Rock { float x, y, v, r; uint8_t kind, hp; bool on; }; struct Shot { float x, y; bool on; };
static Rock rk[14]; static Shot sh[10]; static float shipX = 67, nextRock = 0, nextShot = 0, safe = 0, flash_ = 0; static int bombs = 0; struct Bit { float x, y, vx, vy, t; uint16_t c; }; static Bit bits[40];
static void burst(float x, float y, uint16_t c, int n) { for (auto& b : bits) if (b.t <= 0 && n-- > 0) b = {x, y, gr(-60, 60), gr(-60, 60), gr(.2f, .6f), c}; }
static void spaceA() { if (!bombs) { play(T_NO); return; } bombs--; flash_ = .25f; for (auto& r : rk) if (r.on) { r.on = false; points += r.kind == 2 ? 0 : 1; burst(r.x, r.y, C(255, 180, 80), 5); } play(T_BOOM); }
static void spaceTick(float dt) {
  shipX = constrain(shipX + constrain(tiltX, -.6f, .6f) * 330 * dt, 8, W - 8); safe -= dt; flash_ -= dt; float hard = min(1 + gt / 45, 3.2f);
  if ((nextRock -= dt) < 0) { nextRock = gr(.55f, 1.0f) / hard; for (auto& r : rk) if (!r.on) { int k = gr(0, 1) < .07f ? 2 : gr(0, 1) < .2f && gt > 12 ? 1 : 0; r = {gr(10, W - 10), 4, gr(32, 55) * (.8f + hard * .3f), k == 2 ? 5 : k == 1 ? 7 : gr(5, 10), (uint8_t)k, (uint8_t)(k == 1 ? 2 : r.r > 8 ? 2 : 1), true}; break; } }
  if ((nextShot -= dt) < 0) { nextShot = points > 60 ? .2f : .32f; int n = points > 25 ? 2 : 1; for (int i = 0; i < n; i++) for (auto& s : sh) if (!s.on) { s = {shipX + (n == 2 ? i * 10 - 5 : 0), 208, true}; break; } if (!tune) play(T_PEW); }
  for (auto& s : sh) if (s.on) { s.y -= 230 * dt; if (s.y < 12) s.on = false; }
  for (auto& r : rk) if (r.on) { r.y += r.v * dt; if (r.kind == 1) r.x = constrain(r.x + sinf(gt * 3 + r.v) * 40 * dt, 8, W - 8); if (r.y > H + 10) { r.on = false; continue; }
    float dx = r.x - shipX, dy = r.y - 217; if (dx * dx + dy * dy < (r.r + 6) * (r.r + 6)) { r.on = false; if (r.kind == 2) { bombs = min(5, bombs + 1); play(T_COIN); } else if (safe <= 0) { lives--; safe = 1.6f; burst(shipX, 215, C(255, 120, 70), 14); play(T_BOOM); if (!lives) { gameEnd(); return; } } continue; }
    if (r.kind != 2) for (auto& s : sh) if (s.on && fabsf(s.x - r.x) < r.r + 1 && fabsf(s.y - r.y) < r.r + 3) { s.on = false; if (!--r.hp) { r.on = false; points += r.kind == 1 ? 3 : 1; burst(r.x, r.y, r.kind ? C(140, 255, 120) : C(210, 180, 140), 8); play(T_POP); } break; } }
  for (auto& b : bits) if (b.t > 0) { b.t -= dt; b.x += b.vx * dt; b.y += b.vy * dt; }
}
static void spaceDraw(uint32_t ms) {
  night(ms); for (auto& s : sh) if (s.on) box(s.x - 1, s.y - 4, 2, 7, C(255, 240, 120));
  for (int i = 0; i < 14; i++) { const Rock& r = rk[i]; if (!r.on) continue; if (r.kind == 0) { ell(r.x, r.y, r.r, r.r * .9f, 150, 124, 104, .8f); ell(r.x - r.r * .3f, r.y + 1, r.r * .25f, r.r * .25f, 96, 76, 66, 0); ell(r.x + r.r * .35f, r.y - r.r * .3f, r.r * .2f, r.r * .2f, 104, 84, 70, 0); }
    else if (r.kind == 1) { ell(r.x, r.y - 3, 4, 4, 160, 230, 255, .6f); ell(r.x, r.y, 9, 3.5f, 100, 220, 110, .7f); box(r.x - 6 + ms / 120 % 3 * 5, r.y, 2, 2, C(255, 250, 120)); } else { ell(r.x, r.y, 5, 5, 255, 90, 90, .7f); text(r.x - 2, r.y - 3, "B", C(255, 255, 255)); } }
  for (auto& b : bits) if (b.t > 0) box(b.x, b.y, 2, 2, b.c);
  if (safe <= 0 || ms / 80 % 2) { int x = shipX, y = 214; box(x - 1, y - 9, 3, 5, C(240, 244, 250)); box(x - 3, y - 4, 7, 9, C(210, 220, 235)); box(x - 1, y - 3, 3, 4, C(84, 168, 255)); for (int i = 0; i < 5; i++) { box(x - 4 - i, y + i, 1, 6 - i / 2, C(240, 80, 70)); box(x + 4 + i, y + i, 1, 6 - i / 2, C(240, 80, 70)); } box(x - 1, y + 5, 3, 3 + ms / 60 % 4, C(255, 170, 60)); }
  if (flash_ > 0) for (int y = 0; y < H; y += 2) box(0, y, W, 1, C(255, 250, 220)); char l[12], r[12]; snprintf(l, 12, "%d", points); snprintf(r, 12, "M5:%d", bombs); topLine(l, r); hearts();
}

// ---- copycat: 0 = A, 1 = B, 2 = tilt left, 3 = tilt right, 4 = shake
static uint8_t seq_[64]; static int seqN = 0, seqAt = 0, shown = -1; static bool watching = true, neutral = true; static float moveT = 0; static uint32_t showAt = 0;
static const char* MOVE_NAME[5] = {"M5", "B", "LEFT", "RIGHT", "SHAKE"};
static void copyMore() { int kinds = seqN < 3 ? 2 : seqN < 5 ? 4 : 5; if (seqN < 64) seq_[seqN++] = min(kinds - 1, (int)gr(0, kinds)); seqAt = 0; watching = true; shown = -1; showAt = millis() + 700; }
static void copyMove(int m) {
  if (watching || gs != GS_RUN) return; shown = m; showAt = millis(); if (seq_[seqAt] != m) { play(T_BUZZ); gameEnd(); return; }
  tone_(MOVE_HZ[m], 160); moveT = 0; if (++seqAt == seqN) { points = seqN; copyMore(); showAt = millis() + 900; }
}
static void copyTick(uint32_t ms, float dt) {
  if (watching) { if (ms < showAt) return; uint32_t beat_ = max(330, 620 - seqN * 25), t = ms - showAt; int i = t / beat_; if (i >= seqN) { watching = false; seqAt = 0; moveT = 0; shown = -1; neutral = false; return; } if (i != seqAt || shown < 0) { seqAt = i; shown = seq_[i]; tone_(MOVE_HZ[shown], beat_ * 6 / 10); } return; }
  if (shown >= 0 && ms - showAt > 220) shown = -1; if ((moveT += dt) > 6) { play(T_BUZZ); gameEnd(); return; }
  static float held = 0; if (fabsf(tiltX) < .18f) { neutral = true; held = 0; } else if (neutral && fabsf(tiltX) > .42f && jolt < .25f) { if ((held += dt) > .16f) { neutral = false; held = 0; copyMove(tiltX < 0 ? 2 : 3); } }
}
static void copyDraw(uint32_t ms) {
  for (int y = 0; y < H; y++) box(0, y, W, 1, C(24 + y / 12, 18, 44 + y / 8)); int m = watching && ms < showAt ? -1 : shown; if (watching && m >= 0 && (ms - showAt) % (uint32_t)max(330, 620 - seqN * 25) > (uint32_t)max(330, 620 - seqN * 25) * 7 / 10) m = -1;
  auto pad = [&](int i, int x, int y, int w, int h, int r, int g, int b) { bool on = m == i; float k = on ? 1 : .34f; box(x, y, w, h, C(r * k, g * k, b * k)); frame(x, y, w, h, on ? C(255, 255, 255) : C(r * .6f, g * .6f, b * .6f)); const char* n = L_(MOVE_NAME[i]); text(x + (w - (int)strlen(n) * 6 + 1) / 2, y + h / 2 - 3, n, on ? C(20, 16, 24) : INK); };
  pad(2, 6, 74, 40, 52, 84, 168, 255); pad(3, 89, 74, 40, 52, 255, 206, 60); pad(4, 50, 74, 35, 52, 230, 120, 255); pad(0, 30, 134, 75, 44, 120, 230, 90); pad(1, 89, 32, 40, 34, 255, 110, 90);
  center(192, watching ? L_("Watch!") : L_("Your turn!"), watching ? C(255, 226, 120) : LIME, 2); for (int i = 0; i < min(seqN, 20); i++) box(67 - min(seqN, 20) * 3 + i * 6, 214, 4, 4, !watching && i < seqAt ? LIME : C(90, 80, 110)); char l[24], r[12]; snprintf(l, 24, L_("Round %d"), seqN); snprintf(r, 12, "%d", points); topLine(l, r);
}

// ---- balloon: the microphone hears you blow
static I2SClass mic; static bool micOn = false; static float loud = 0, quiet = 200, balY = 100, balV = 0, puff = 0; struct Gate { float x, y; bool passed; }; static Gate gate[3];
static void micStart() { if (micOn) return; mic.setPinsPdmRx(0, 34); micOn = mic.begin(I2S_MODE_PDM_RX, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO); mic.setTimeout(5); loud = 0; quiet = 200; }
static void micStop() { if (micOn) { mic.end(); micOn = false; } }
static void micTick(float dt) {   // how loud it is now, compared with a quiet room
  if (fakeLoud >= 0) { loud = fakeLoud / 100.0f; return; } if (!micOn) { loud = 0; return; } static int16_t s[256]; int n = 0; float v = 0, sum = 0; int got = min(mic.available(), 2048); while (got >= (int)sizeof(s)) { int k = mic.readBytes((char*)s, sizeof(s)) / 2; got -= sizeof(s); if (k <= 0) break; for (int i = 0; i < k; i++) sum += s[i]; float m = sum / k; sum = 0; for (int i = 0; i < k; i++) v += (s[i] - m) * (s[i] - m); n += k; }
  if (!n) return; float rms = sqrtf(v / n); if (tune) return;   // not our own buzzer
  quiet += (rms - quiet) * (rms < quiet ? .2f : .002f); loud += (constrain((rms - quiet * 1.8f - 150) / 2600, 0, 1) - loud) * .5f;
}
static void balloonTick(float dt) {
  puff = max(0.0f, puff - dt * 2.5f); float up = max(loud, puff); balV += (95 - up * 330) * dt; balV *= 1 - 1.2f * dt; balV = constrain(balV, -95, 95); balY += balV * dt; if (balY < 24) { balY = 24; balV = 0; }
  float sp = min(34 + points * 1.6f, 80.0f), hole = max(40.0f, 78 - points * 1.5f); bool hit = balY > 214;
  for (auto& g : gate) { g.x -= sp * dt; if (g.x < -14) { g.x += 3 * 74; g.y = gr(60, 180); g.passed = false; } if (!g.passed && g.x < 34 - 10) { g.passed = true; points++; play(T_COIN); } if (g.x < 34 + 9 && g.x + 14 > 34 - 9 && fabsf(balY - g.y) > hole / 2 - 8) hit = true; }
  if (hit && safe <= 0) { lives--; safe = 2; play(T_POP); balY = 100; balV = 0; if (!lives) gameEnd(); } safe -= dt;
}
static void balloonDraw(uint32_t ms) {
  for (int y = 0; y < H; y++) box(0, y, W, 1, C(110 + y / 3, 180 + y / 5, 240)); for (int i = 0; i < 4; i++) { int x = (int)(hash(i * 9) % 200 - ms / 60) % 200; if (x < 0) x += 200; int y = 30 + i * 44; ell(x - 30, y, 14, 5, 245, 250, 255, .1f); ell(x - 24, y - 4, 8, 5, 250, 252, 255, .1f); } box(0, 222, W, 18, C(96, 168, 74)); box(0, 222, W, 2, C(140, 206, 96));
  float hole = max(40.0f, 78 - points * 1.5f); for (auto& g : gate) { int x = g.x, a = g.y - hole / 2, b = g.y + hole / 2; for (int k = 0; k < 14; k++) { uint16_t c = C(70 + k * 4, 130 - abs(k - 5) * 6, 60); box(x + k, 13, 1, a - 13, c); box(x + k, b, 1, 222 - b, c); } box(x - 2, a - 5, 18, 5, C(60, 110, 50)); box(x - 2, b, 18, 5, C(60, 110, 50)); }
  if (safe <= 0 || ms / 90 % 2) { int y = balY; ell(34, y, 9, 11, 240, 70, 80, .8f); box(30, y - 6, 2, 4, C(255, 210, 210)); box(33, y + 10, 3, 2, C(180, 40, 50)); for (int i = 0; i < 9; i++) px(34 + sinf(i * .8f + ms * .006f) * 1.5f, y + 12 + i, C(250, 250, 250)); }
  float up = max(loud, puff); frame(4, 226, 80, 9, C(40, 70, 40)); box(5, 227, 78 * up, 7, C(255, 255, 255)); text(88, 227, micOn || fakeLoud >= 0 ? L_("Blow!") : L_("Press M5"), C(20, 50, 20)); char l[12]; snprintf(l, 12, "%d", points); topLine("", l); hearts();
}

// ---- fast finger: two players on one stick
static int won_[2] = {0, 0}, lastWin = -1, cheat = -1, took = 0; static uint32_t goAt = 0, seenAt[2]; static bool roundOver = false;
static void fastRound() { goAt = millis() + 1800 + (uint32_t)gr(0, 3200); roundOver = false; cheat = lastWin = -1; seenAt[0] = downAt[0]; seenAt[1] = downAt[1]; lampOn = false; }
static void fastTick(uint32_t ms) {
  if (roundOver) { if (ms - gsAt > 2200) { if (max(won_[0], won_[1]) >= 3) { gs = GS_OVER; gsAt = ms; play(T_WIN); } else fastRound(); } return; }
  static bool rang_ = false; if ((int32_t)(ms - goAt) >= 0) { if (!rang_) { rang_ = true; goAt = ms; lampOn = true; play(T_GO); } } else rang_ = false;
  bool p[2]; uint32_t at[2]; for (int i = 0; i < 2; i++) { at[i] = downAt[i]; p[i] = at[i] != seenAt[i]; } if (!p[0] && !p[1]) return;
  int f = p[0] && (!p[1] || (int32_t)(at[0] - at[1]) < 0 || (at[0] == at[1] && gr(0, 1) < .5f)) ? 0 : 1; bool early = !rang_ || (int32_t)(at[f] - goAt) < 0; lastWin = early ? 1 - f : f; cheat = early ? f : -1; took = at[f] - goAt; won_[lastWin]++; roundOver = true; gsAt = ms; lampOn = false; play(early ? T_BUZZ : T_COIN);
}
static void fastDraw(uint32_t ms) {
  bool go_ = !roundOver && lampOn; for (int s = 0; s < 2; s++) { bool w = roundOver && lastWin == s; int y = s ? 0 : 120; uint16_t c = go_ ? C(60, 200, 80) : w ? C(255, 206, 60) : s ? C(60, 80, 150) : C(150, 60, 70); box(0, y, W, 120, c); }
  box(0, 118, W, 4, C(20, 20, 30)); char b[16]; snprintf(b, 16, "B  %d", won_[1]); center(20, b, C(255, 255, 255), 3); snprintf(b, 16, "M5  %d", won_[0]); center(198, b, C(255, 255, 255), 3);
  dim(0, 88, W, 64); if (!roundOver) center(112, go_ ? L_("PRESS!") : L_("Wait..."), go_ ? C(255, 255, 255) : INK, 2); else { snprintf(b, 16, L_("%s wins!"), lastWin ? "B" : "M5"); center(98, b, C(255, 226, 120), 2); char t[32]; if (cheat >= 0) snprintf(t, 32, L_("%s was too early!"), cheat ? "B" : "M5"); else snprintf(t, 32, L_("in %d ms"), took); center(126, t, INK); }
}

// ---- buzz wire: two loose wires, a home-made nerve spiral. Only the stick's own 3.3 volt through its built-in resistor: safe to touch
static bool wireNow = false, wireReady = false; static int touches = 0; static float wireOff = 0;
static bool wireTouch() { return fakeWire >= 0 ? fakeWire : digitalRead(33) == LOW; }
static void wireTick(float dt) { bool t = wireTouch(); if (!wireReady) { static float apart = 0; apart = t ? 0 : apart + dt; gt = 0; if (apart > .4f) { wireReady = true; apart = 0; play(T_GO); } wireNow = t; return; } wireOff -= dt; if (t && wireOff <= 0) { wireOff = .7f; touches++; lives--; play(T_BUZZ); if (lives <= 0) { points = (int)gt; gs = GS_OVER; gsAt = millis(); record_ = false; } } wireNow = t; lampOn = wireOff > .3f; }
static void wireDraw(uint32_t ms) {
  bool z = wireOff > .3f; box(0, 0, W, H, z ? C(150, 24, 24) : C(20, 30, 44)); float px0 = 0, py0 = 150; for (int x = 0; x < W; x++) { float y = 130 + sinf(x * .06f) * 34 + sinf(x * .13f + 1) * 12; for (int k = 0; k < 3; k++) box(x, min(y, py0) + k, 1, fabsf(y - py0) + 1, C(214 - k * 40, 140 - k * 30, 70)); py0 = y; } (void)px0;
  float x = fmodf(gt * 14, W + 20) - 10, y = 130 + sinf(x * .06f) * 34 + sinf(x * .13f + 1) * 12 + (z ? (int)(ms / 30 % 3) * 3 - 3 : 0); for (int a = 0; a < 64; a++) { float q = a * .0982f; box(x + 11 * cosf(q), y + 14 * sinf(q), 2, 2, C(230, 236, 244)); } box(x, y + 14, 3, 26, C(230, 236, 244)); if (z) for (int i = 0; i < 12; i++) box(x + gr(-16, 16), y + gr(-16, 16), 2, 2, C(255, 240, 120));
  char b[24]; snprintf(b, 24, "%d.%d", (int)gt, (int)(gt * 10) % 10); center(34, b, C(255, 255, 255), 3); center(62, !wireReady ? L_("Keep wires apart") : z ? L_("BZZZT!") : L_("Steady..."), z || !wireReady ? C(255, 240, 120) : INK); center(212, L_("At the end? Press M5"), LIME); topLine("", ""); hearts();
}

// ---- fruit piano: the port feels your finger, right through a banana
static float touchBase[2] = {0, 0}; static bool key_[4]; static float keyT[4]; static int octave = 1;
static const uint16_t FRUIT_HZ[3][4] = {{262, 330, 392, 523}, {523, 659, 784, 1047}, {1047, 1319, 1568, 2093}};
static int feel(int i) {   // empty the pin, let its weak built-in resistor fill it again, and count how long that takes: a finger holds more, so it takes longer
  if (fakeTouch >= 0) return fakeTouch >> i & 1 ? 900 : 200; const gpio_num_t p = i ? GPIO_NUM_32 : GPIO_NUM_33; static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED; uint32_t sum = 0;
  for (int k = 0; k < 8; k++) { gpio_set_level(p, 0); gpio_set_direction(p, GPIO_MODE_OUTPUT); delayMicroseconds(4); portENTER_CRITICAL(&lock); gpio_set_direction(p, GPIO_MODE_INPUT); uint32_t t = ESP.getCycleCount(), d = 0; while (!gpio_get_level(p) && (d = ESP.getCycleCount() - t) < 12000) {} portEXIT_CRITICAL(&lock); sum += d; } return sum / 8;
}
static void fruitStart() { pinMode(32, INPUT_PULLUP); pinMode(33, INPUT_PULLUP); for (int i = 0; i < 2; i++) { float s = 0; for (int k = 0; k < 8; k++) { s += feel(i); delay(2); } touchBase[i] = s / 8; } memset(key_, 0, sizeof(key_)); }
static void fruitTick(float dt) {
  octave = tiltX < -.3f ? 0 : tiltX > .3f ? 2 : 1; static uint32_t was[2] = {0, 0}; for (int i = 0; i < 4; i++) { bool on; keyT[i] = max(0.0f, keyT[i] - dt * 3); if (i < 2) { int v = feel(i); on = v > touchBase[i] * (key_[i] ? 1.25f : 1.4f) + 40; if (!on) touchBase[i] += (v - touchBase[i]) * .02f; } else { on = digitalRead(i == 2 ? PIN_A : PIN_B) == LOW || downAt[i - 2] != was[i - 2]; was[i - 2] = downAt[i - 2]; }
    if (on && !key_[i]) { tone_(FRUIT_HZ[octave][i], 260); keyT[i] = 1; lastInput = millis(); points++; } key_[i] = on; }
}
static void fruitDraw(uint32_t ms) {
  for (int y = 0; y < H; y++) box(0, y, W, 1, C(40 + y / 6, 30 + y / 10, 60 + y / 5)); static const uint8_t K[4][3] = {{255, 220, 70}, {250, 90, 90}, {120, 230, 90}, {84, 168, 255}}; static const char* N[4] = {"G33", "G32", "M5", "B"};
  for (int i = 0; i < 4; i++) { float k = key_[i] ? 1 : .45f + keyT[i] * .5f; int x = 4 + i * 32; box(x, 96, 30, 104, C(K[i][0] * k, K[i][1] * k, K[i][2] * k)); frame(x, 96, 30, 104, key_[i] ? C(255, 255, 255) : C(20, 16, 24)); text(x + 15 - (int)strlen(N[i]) * 3, 186, N[i], C(20, 16, 24)); if (keyT[i] > 0) { int y = 40 + keyT[i] * 46, u = x + 14 + sinf(keyT[i] * 9) * 5; ell(u, y, 4, 3, 255, 255, 255, .2f); box(u + 3, y - 12, 2, 12, C(255, 255, 255)); } }
  for (int i = 0; i < 9; i++) ell(9 + i * 2.4f, 132 + (i - 4) * (i - 4) * .55f * -1 + 8, 4, 4, 255, 236, 120, .5f); ell(51, 136, 9, 9, 220, 50, 60, .7f); box(51, 124, 2, 5, C(90, 60, 30)); box(53, 124, 5, 2, C(90, 190, 70));
  center(208, octave == 0 ? L_("Low") : octave == 2 ? L_("High") : L_("Middle"), INK); center(220, L_("Tilt: low or high"), SOFT); topLine(L_(GA_NAME[GA_FRUIT]), "");
}

// ---- hide and seek: the seeker measures how strong the radio of the hidden stick is
#define HIDE_MAGIC 0x31485454   // "TTH1"
struct __attribute__((packed)) HideMsg { uint32_t magic; uint8_t kind; };   // 0 = here I am, 1 = found you
static volatile int hideRssi = -100; static volatile uint32_t hideAt = 0, foundAt = 0; static bool hider = false, asked_ = true; static float near_ = 0;
static void hideGot(const esp_now_recv_info_t* i, const uint8_t* d, int len) { HideMsg m; if (len != sizeof(m)) return; memcpy(&m, d, sizeof(m)); if (m.magic != HIDE_MAGIC) return; if (m.kind == 1) foundAt = millis(); else if (m.kind == 0) { hideRssi = i->rx_ctrl->rssi; hideAt = millis(); } }
static void hideOpen() { hideRssi = -100; hideAt = foundAt = 0; near_ = 0; if (radioStart()) { esp_now_register_recv_cb(hideGot); esp_wifi_set_ps(WIFI_PS_NONE); } else say(L_("The radio did not start."), true); }
static void hideSend(uint8_t k) { HideMsg m = {HIDE_MAGIC, k}; if (radioUp) esp_now_send(EVERYONE, (uint8_t*)&m, sizeof(m)); }
static void hideTick(uint32_t ms, float dt) {
  static uint32_t sent = 0, beep = 0; static uint32_t rung = 0; if (asked_) return; lastInput = ms;
  if (hider) { if (ms - sent > 150) { sent = ms; hideSend(0); } if (foundAt && foundAt != rung) { rung = foundAt; play(T_FOUND); } lampOn = foundAt && ms - foundAt < 3000 && ms / 120 % 2; return; }
  if (fakeRssi) { hideRssi = fakeRssi; hideAt = ms; } bool there = hideAt && ms - hideAt < 3000; float v = there ? constrain((hideRssi + 88) / 50.0f, 0, 1) : 0; near_ += (v - near_) * min(1.0f, dt * 2.5f); if (there && ms - beep > 1300 - near_ * 1180) { beep = ms; tone_(600 + near_ * 1500, 30); } lampOn = there && ms - beep < 60;
}
static void hideDraw(uint32_t ms) {
  if (asked_) { night(ms); center(40, L_(GA_NAME[GA_HIDE]), LIME); center(80, L_("Who are you?"), INK); const char* it[2] = {L_("I hide this one"), L_("I am the seeker")}; menu(110, it, 2); foot(L_("M5: ok"), L_("B: next")); return; }
  if (hider) { bool f = foundAt && ms - foundAt < 4000; box(0, 0, W, H, f ? C(40, 130, 50) : C(8, 10, 14)); center(90, f ? L_("FOUND!") : L_("Shhh..."), f ? C(255, 226, 120) : INK, 2); center(120, L_("Put me somewhere!"), SOFT); foot(L_("Hold B: back"), ""); return; }
  bool there = hideAt && ms - hideAt < 3000; int r = 30 + near_ * 190, b = 170 - near_ * 150; for (int y = 0; y < H; y++) box(0, y, W, 1, C(r * (.5f + y / 480.0f), 40, b * (.5f + y / 480.0f))); box(56, 40, 24, 130, C(236, 240, 246)); ell(68, 176, 20, 20, 236, 240, 246, 0); ell(68, 176, 16, 16, r, 50, b, .5f); int h = 120 * near_; box(61, 165 - h, 14, h + 8, C(r, 50, b));
  center(18, !there ? L_("No signal yet") : near_ > .8f ? L_("BURNING HOT!") : near_ > .6f ? L_("Hot!") : near_ > .4f ? L_("Warm") : near_ > .2f ? L_("Cold") : L_("Ice cold"), C(255, 255, 255)); center(208, L_("Found it? Press M5"), C(255, 226, 120)); foot(L_("Hold B: back"), "");
}

// ---- all games together
static void arcadeQuit() { micStop(); lampOn = false; if (radioUp && ga == GA_HIDE) { esp_now_unregister_recv_cb(); if (radioOn) esp_wifi_set_ps(WIFI_PS_MIN_MODEM); else radioStop(); } if (ga == GA_WIRE || ga == GA_FRUIT) { pinMode(33, INPUT); pinMode(32, INPUT); sensorsApply(); } }
static void arcadeOpen() { back_ = TITLE; go(GAMES); sel = ga; prefs.getBytesLength("best") == sizeof(best) ? prefs.getBytes("best", best, sizeof(best)) : 0; }
static void arcadeStart() {
  gRnd = esp_random() | 1; points = level_ = touches = 0; lives = 3; gt = 0; safe = 0; record_ = false; lampOn = false; flatY = constrain(accY, -.6f, .6f); gs = GS_RUN; gsAt = millis(); play(T_GO);
  switch (ga) {
    case GA_MARBLE: left_ = 60; fellAt = 0; maze(); break; case GA_SPACE: memset(rk, 0, sizeof(rk)); memset(sh, 0, sizeof(sh)); memset(bits, 0, sizeof(bits)); shipX = 67; bombs = 2; nextRock = 1; nextShot = .5f; flash_ = 0; break;
    case GA_COPY: seqN = 0; copyMore(); break; case GA_BALLOON: micStart(); balY = 90; balV = puff = 0; for (int i = 0; i < 3; i++) gate[i] = {130.0f + i * 74, gr(70, 170), false}; break;
    case GA_FAST: won_[0] = won_[1] = 0; fastRound(); break; case GA_WIRE: Wire1.end(); pinMode(33, INPUT_PULLUP); wireOff = 0; wireReady = false; break; case GA_FRUIT: Wire1.end(); fruitStart(); break; case GA_HIDE: asked_ = true; sel = 0; hideOpen(); break;
  }
}
static void arcadeA() {
  if (scr == GAMES) { play(T_OK); ga = sel; go(ARCADE); gs = GS_READY; gsAt = millis(); return; } if (gs == GS_READY) { arcadeStart(); return; } if (gs == GS_OVER) { if (millis() - gsAt > 900) arcadeStart(); return; }
  switch (ga) { case GA_SPACE: spaceA(); break; case GA_COPY: copyMove(0); break; case GA_BALLOON: puff = min(1.0f, puff + .75f); break; case GA_WIRE: points = (int)gt; gs = GS_OVER; gsAt = millis(); record_ = true; play(T_WIN); break; case GA_HIDE: if (asked_) { hider = sel == 0; asked_ = false; play(T_OK); } else if (!hider) { for (int i = 0; i < 4; i++) { hideSend(1); delay(8); } play(T_FOUND); } break; }
}
static void arcadeLeave() { arcadeQuit(); play(T_BACK); if (scr == GAMES) go(TITLE); else { go(GAMES); sel = ga; } note[0] = 0; }
static void arcadeB() { if (scr == GAMES) { sel = (sel + 1) % GA_N; play(T_TICK); return; } if (gs == GS_READY || (gs == GS_OVER && millis() - gsAt > 900)) { arcadeLeave(); return; } if (gs != GS_RUN) return; if (ga == GA_COPY) copyMove(1); else if (ga == GA_HIDE && asked_) { sel = 1 - sel; play(T_TICK); } }
static void arcadeShake() { if (scr == ARCADE && gs == GS_RUN && ga == GA_COPY) { neutral = false; copyMove(4); } }
static void arcadeTick(uint32_t ms, float dt) {
  tiltX = fakeTilt != -999 ? fakeTilt / 100.0f : -accX; tiltY = fakeY != -999 ? fakeY / 100.0f : accY - flatY; if (gs != GS_RUN) { lampOn = false; return; } gt += dt; if (ga <= GA_BALLOON && gt < 600) lastInput = ms; if (ga == GA_WIRE && gt < 300) lastInput = ms;
  switch (ga) { case GA_MARBLE: marbleTick(ms, dt); break; case GA_SPACE: spaceTick(dt); break; case GA_COPY: copyTick(ms, dt); break; case GA_BALLOON: micTick(dt); balloonTick(dt); break; case GA_FAST: fastTick(ms); break; case GA_WIRE: wireTick(dt); break; case GA_FRUIT: fruitTick(dt); break; case GA_HIDE: hideTick(ms, dt); break; }
}
static void gamePic(int i, uint32_t ms) {   // a little moving picture for the list
  int x = 67, y = 82; float s = sinf(ms * .003f); switch (i) {
    case GA_MARBLE: box(27, 122, 80, 5, C(150, 104, 62)); ell(x + s * 30, 112, 10, 10, 90, 160, 235, .7f); box(x + s * 30 - 4, 106, 3, 3, C(240, 250, 255)); star(x, 76, C(255, 206, 50)); break;
    case GA_SPACE: { ell(40, 66, 11, 10, 150, 124, 104, .8f); ell(94, 56, 8, 7, 150, 124, 104, .8f); x += s * 18; box(x - 2, 104, 5, 8, C(240, 244, 250)); box(x - 5, 112, 11, 14, C(210, 220, 235)); box(x - 2, 113, 5, 6, C(84, 168, 255)); for (int k = 0; k < 8; k++) { box(x - 6 - k, 116 + k, 1, 10 - k / 2, C(240, 80, 70)); box(x + 6 + k, 116 + k, 1, 10 - k / 2, C(240, 80, 70)); } box(x - 1, 126, 3, 5 + ms / 60 % 5, C(255, 170, 60)); box(x, 98 - ms / 8 % 40, 2, 7, C(255, 240, 120)); break; }
    case GA_COPY: { static const uint8_t K[4][3] = {{120, 230, 90}, {255, 110, 90}, {84, 168, 255}, {255, 206, 60}}; for (int k = 0; k < 4; k++) { float q = (int)(ms / 450 % 4) == k ? 1 : .35f; box(35 + k % 2 * 34, 54 + k / 2 * 34, 31, 31, C(K[k][0] * q, K[k][1] * q, K[k][2] * q)); } break; }
    case GA_BALLOON: y += s * 14; ell(x, y, 17, 21, 240, 70, 80, .8f); box(x - 8, y - 11, 4, 7, C(255, 210, 210)); box(x - 2, y + 20, 5, 3, C(180, 40, 50)); for (int k = 0; k < 20; k++) px(x + sinf(k * .5f + ms * .006f) * 2, y + 23 + k, INK); break;
    case GA_FAST: ell(x, y, 26, 26, 60, 60, 70, .4f); if (ms / 700 % 3 == 2) ell(x, y, 21, 21, 80, 230, 100, .5f); else ell(x, y, 21, 21, 200, 50, 50, .5f); text(8, 78, "M5", INK, 2); text(107, 78, "B", INK, 2); break;
    case GA_WIRE: { for (int k = 20; k < 115; k++) box(k, 86 + sinf(k * .09f) * 16, 2, 3, C(214, 140, 70)); int u = x + s * 34, v = 86 + sinf(u * .09f) * 16; for (int a = 0; a < 50; a++) box(u + 11 * cosf(a * .126f), v + 13 * sinf(a * .126f), 2, 2, C(230, 236, 244)); box(u, v + 13, 3, 24, C(230, 236, 244)); break; }
    case GA_FRUIT: for (int k = 0; k < 15; k++) ell(28 + k * 2.4f, 92 - (k - 7) * (k - 7) * .4f + 8, 6, 6, 255, 224, 80, .5f); ell(94, 90, 16, 16, 220, 50, 60, .7f); box(94, 68, 3, 8, C(90, 60, 30)); box(97, 68, 9, 4, C(90, 190, 70)); for (int k = 0; k < 2; k++) { int u = 45 + k * 44, v = 62 - (ms / 30 + k * 13) % 26; ell(u, v, 4, 3, 255, 255, 255, .2f); box(u + 3, v - 12, 2, 12, INK); } break;
    case GA_HIDE: { for (int k = 0; k < 3; k++) { float r = fmodf(ms * .02f + k * 14, 42); for (int a = 0; a < 60; a++) px(x + r * cosf(a * .105f), y + r * sinf(a * .105f), C(255 - r * 4, 200 - r * 3, 90)); } box(x - 6, y - 11, 13, 23, C(250, 130, 40)); box(x - 4, y - 8, 9, 13, C(30, 40, 60)); break; }
  }
}
static void drawArcade(uint32_t ms) {
  char b[48]; if (scr == GAMES || gs == GS_READY) {
    int i = scr == GAMES ? sel : ga; night(ms); dim(0, 0, W, 14); snprintf(b, 48, "%s %d/%d", L_("Games"), i + 1, GA_N); center(4, b, LIME); gamePic(i, ms); box(0, 146, W, 94, PANEL); box(0, 145, W, 1, C(70, 100, 60)); const char* n = L_(GA_NAME[i]); center(152, n, LIME, strlen(n) <= 11 ? 2 : 1); wrap(5, 173, 21, L_(GA_HOW[i]), INK);
    if (best[i]) snprintf(b, 48, L_("Best: %d"), best[i]); else snprintf(b, 48, L_("From age %d"), GA_AGE[i]); center(217, b, C(255, 226, 120)); foot(scr == GAMES ? L_("M5: pick") : L_("M5: play"), scr == GAMES ? L_("B: next") : L_("B: stop")); if (scr == ARCADE && ms / 400 % 2) text(4, 230, L_("M5: play"), C(255, 255, 255)); return; }
  switch (ga) { case GA_MARBLE: marbleDraw(ms); break; case GA_SPACE: spaceDraw(ms); break; case GA_COPY: copyDraw(ms); break; case GA_BALLOON: balloonDraw(ms); break; case GA_FAST: fastDraw(ms); break; case GA_WIRE: wireDraw(ms); break; case GA_FRUIT: fruitDraw(ms); break; case GA_HIDE: hideDraw(ms); break; }
  if (note[0] && ms - noteAt < 3000) { dim(0, 14, W, 26); wrap(5, 17, 21, note, RED); }
  if (gs == GS_OVER) { dim(0, 66, W, 108); dim(0, 66, W, 108); if (ga == GA_FAST) { snprintf(b, 48, L_("%s wins!"), won_[1] > won_[0] ? "B" : "M5"); center(84, b, C(255, 226, 120), 2); snprintf(b, 48, "M5 %d - %d B", won_[0], won_[1]); center(112, b, INK); }
    else if (ga == GA_WIRE) { center(80, record_ ? L_("You made it!") : L_("Too many buzzes"), record_ ? LIME : RED); snprintf(b, 48, L_("%d seconds"), points); center(98, b, C(255, 255, 255)); snprintf(b, 48, L_("Touched: %d"), touches); center(114, b, INK); }
    else { center(76, record_ ? L_("New record!") : L_("Game over"), record_ ? C(255, 226, 120) : INK); snprintf(b, 48, "%d", points); center(92, b, C(255, 255, 255), 4); snprintf(b, 48, L_("Best: %d"), best[ga]); center(130, b, SOFT); }
    text(4, 160, L_("M5: again"), LIME); const char* q = L_("B: stop"); text(W - 4 - (int)strlen(q) * 6, 160, q, SOFT); }
}
// tests: every maze must have a way out that misses the holes, and a careful marble must be able to roll it
static void arcadeTest() {
  int bad = 0, holes = 0; for (int k = 0; k < 2000; k++) { gRnd = k * 7919 + 1; level_ = k % 12; maze(); bool seen[MR][MC] = {}; uint8_t q[MR * MC]; int a = 0, n = 0; q[n++] = 0; seen[0][0] = true; while (a < n) { int r = q[a] / MC, c = q[a++] % MC; auto to = [&](int r2, int c2) { if (!seen[r2][c2] && !hole_[r2][c2]) { seen[r2][c2] = true; q[n++] = r2 * MC + c2; } }; if (c + 1 < mc && !wallE[r][c]) to(r, c + 1); if (r + 1 < mr && !wallS[r][c]) to(r + 1, c); if (c && !wallE[r][c - 1]) to(r, c - 1); if (r && !wallS[r - 1][c]) to(r - 1, c); } if (!seen[mr - 1][mc - 1]) bad++; for (int r = 0; r < mr; r++) for (int c = 0; c < mc; c++) holes += hole_[r][c]; if (blocked(bx, by)) bad++; }
  int rolled = 0, fell = 0; float worst = 0; for (int k = 0; k < 240; k++) {   // a computer player tilts from cell to cell
    gRnd = k * 104729 + 3; level_ = k % 12; points = 0; left_ = 99; fellAt = 0; gs = GS_RUN; maze(); int from[MR * MC]; for (int& v : from) v = -1; uint8_t q[MR * MC]; int a = 0, n = 0; int goal = (mr - 1) * MC + mc - 1; q[n++] = goal; from[goal] = goal;
    while (a < n) { int e = q[a++], r = e / MC, c = e % MC; auto to = [&](int r2, int c2) { int z = r2 * MC + c2; if (from[z] < 0 && !hole_[r2][c2]) { from[z] = e; q[n++] = z; } }; if (c + 1 < mc && !wallE[r][c]) to(r, c + 1); if (r + 1 < mr && !wallS[r][c]) to(r + 1, c); if (c && !wallE[r][c - 1]) to(r, c - 1); if (r && !wallS[r - 1][c]) to(r - 1, c); }
    int at = 0; float t = 0; uint32_t ms = 1000; for (; t < 60 && !points && !fellAt; t += .03f, ms += 30) { float x = (at % MC + .5f) * cw(), y = (at / MC + .5f) * ch(); if (fabsf(x - bx) < 2.5f && fabsf(y - by) < 2.5f) at = from[at]; tiltX = constrain((x - bx) * .03f - vx * .006f, -.4f, .4f); tiltY = constrain((y - by) * .03f - vy * .006f, -.4f, .4f); left_ = 50; marbleTick(ms, .03f); }
    if (points) { rolled++; worst = max(worst, t); } else if (fellAt) fell++; if (k % 20 == 0) delay(1); } tune = nullptr; ledcWrite(PIN_BUZZ, 0); gs = GS_READY; Serial.printf("ROLL %d of 240 mazes rolled to the star, %d fell, slowest %.1f s\n", rolled, fell, worst);
  Serial.printf("MAZE 2000 tried, %d without a way out, %.1f holes each\nARCDONE\n", bad, holes / 2000.0f);
}

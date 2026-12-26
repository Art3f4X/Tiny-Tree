// Everything you see: text, bars, and the 3D tree in its pot.
#pragma once
#pragma GCC optimize("O2")
#include "hw.h"
#include "tree.h"
#include "font.h"

static inline uint16_t rgb(int r, int g, int b) {
  r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b;
  uint16_t c = (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; return c >> 8 | c << 8;
}
static inline void px(int x, int y, uint16_t c) { if ((unsigned)x < W && (unsigned)y < H) fb[y * W + x] = c; }
static void box(int x, int y, int w, int h, uint16_t c) { for (int j = max(0, y); j < min(H, y + h); j++) for (int i = max(0, x); i < min(W, x + w); i++) fb[j * W + i] = c; }
static void dim(int x, int y, int w, int h) {  // darken what is there
  for (int j = max(0, y); j < min(H, y + h); j++) for (int i = max(0, x); i < min(W, x + w); i++) {
    uint16_t c = fb[j * W + i]; c = c >> 8 | c << 8; c = (c >> 2) & 0x39E7; fb[j * W + i] = c >> 8 | c << 8; }
}
static void frame(int x, int y, int w, int h, uint16_t c) { box(x, y, w, 1, c); box(x, y + h - 1, w, 1, c); box(x, y, 1, h, c); box(x + w - 1, y, 1, h, c); }
static char tooWide[48] = "";   // tests: the last text that did not fit
static int text(int x, int y, const char* s, uint16_t c, int k = 1) {
  if (x < 0 || x + (int)strlen(s) * 6 * k - k > W) strlcpy(tooWide, s, sizeof(tooWide));
  for (; *s; s++, x += 6 * k) {
    if (*s < 32 || *s > 126) continue;
    const uint8_t* g = FONT[*s - 32];
    for (int j = 0; j < FONT_H; j++) for (int i = 0; i < 5; i++) if (g[j] >> i & 1) { if (k == 1) px(x + i, y + j, c); else box(x + i * k, y + j * k, k, k, c); }
  }
  return x;
}
static void center(int y, const char* s, uint16_t c, int k = 1) { text((W - (int)strlen(s) * 6 * k + k) / 2, y, s, c, k); }
static void wrap(int x, int y, int cols, const char* s, uint16_t c) {
  char line[24];
  while (*s) {
    int n = strlen(s); if (n > cols) { n = cols; while (n > 1 && s[n] != ' ') n--; if (n <= 1) n = cols; }
    memcpy(line, s, n); line[n] = 0; text(x, y, line, c); y += 11; s += n; while (*s == ' ') s++;
  }
}
static uint32_t hash(uint32_t v) { v ^= v >> 16; v *= 0x7feb352d; v ^= v >> 15; v *= 0x846ca68b; return v ^ v >> 16; }
static float hf(uint32_t v) { return (hash(v) >> 8) / 16777216.0f; }

static int CX = W / 2, SOIL = 139;   // middle of the soil on screen
static float fit = 1;                // smaller than 1 on the plant board
static float yaw = .6f, cy_ = 1, sy_ = 0, zoom = 1;
static void proj(float x, float y, float z, float& sx, float& sy, float& d) {
  float u = x * cy_ + z * sy_; d = -x * sy_ + z * cy_;
  sx = CX + u * 150 * zoom; sy = SOIL - y * 150 * zoom + d * 45 * zoom;
}

struct Look { float night, heat; bool sun; };
static void paintBack(const Game& g, const Look& L, uint32_t ms) {
  static const uint8_t T[4][6] = {{150,196,214, 214,226,190}, {112,182,226, 210,232,200}, {184,178,170, 236,206,160}, {150,164,186, 214,220,228}};
  const uint8_t* t = T[g.phase == JAR ? 0 : g.season]; float k = (L.sun ? 1 : .68f) * (1 - L.night * .82f), kb = k + L.night * .12f;
  for (int y = 0; y < 150; y++) {
    float a = y / 150.0f; int r = (t[0] + (t[3] - t[0]) * a) * k + L.heat * 30, gg = (t[1] + (t[4] - t[1]) * a) * k, b = (t[2] + (t[5] - t[2]) * a) * kb - L.heat * 40;
    uint16_t c0 = rgb(r, gg, b), c1 = rgb(r + 6, gg + 5, b + 6);
    for (int x = 0; x < W; x++) fb[y * W + x] = (x + y) & 1 ? c0 : c1;
  }
  if (L.night > .5f) for (int i = 0; i < 26; i++) { int b = 150 + (int)(60 * sinf(ms * .002f + i)); px(hash(i * 7) % W, 26 + hash(i * 13) % 70, rgb(b, b, b)); }
  // soft hills, far away
  static const uint8_t Hc[4][3] = {{122,158,96}, {92,142,78}, {176,132,78}, {168,178,184}};
  const uint8_t* h = Hc[g.phase == JAR ? 0 : g.season];
  for (int x = 0; x < W; x++) {
    int a = 104 + 9 * sinf(x * .045f + 1) + 4 * sinf(x * .11f), b = 116 + 7 * sinf(x * .06f + 4);
    for (int y = a; y < b; y++) px(x, y, rgb((h[0] + 40) * k, (h[1] + 36) * k, (h[2] + 44) * kb));
    for (int y = b; y < 134; y++) px(x, y, rgb(h[0] * k, h[1] * k, h[2] * kb));
  }
  // wooden table
  for (int y = 128; y < 178; y++) {
    int plank = (y - 128) * (y - 100) / 420; bool gap = (y - 127) * (y - 99) / 420 != plank;
    for (int x = 0; x < W; x++) {
      float n = hf(plank * 977 + (x >> 3) + (y / 2) * 31) * 14 + hf(y * 131 + (x >> 4)) * 12, f = gap ? .55f : 1;
      px(x, y, rgb((106 + n) * k * f, (68 + n * .7f) * k * f, (44 + n * .5f) * kb * f));
    }
  }
}
static void pot(const Game& g, float k);
static void backdrop(const Game& g, const Look& L, uint32_t ms, float k) {  // the far view changes slowly: paint it now and then, copy it the rest of the time
  static uint16_t* keep = nullptr; static uint32_t at = 0; static int was = -1; const size_t n = W * 178 * 2;
  if (!keep) keep = (uint16_t*)malloc(n);
  int key = (g.phase == JAR ? 9 : g.season) * 1000 + (int)(L.night * 40) * 4 + (L.sun ? 2 : 0) + (L.heat > 0 ? 1 : 0) + (g.phase == TREE ? (int)(zoom * 400) * 20000 : 0);
  if (keep && key == was && ms - at < 1000) { memcpy(fb, keep, n); return; }
  paintBack(g, L, ms); if (g.phase == TREE) pot(g, k); if (keep) memcpy(keep, fb, n); was = key; at = ms;
}
static void ell(int cx, int cy, float rx, float ry, int r, int g, int b, float shade) {
  for (int j = -(int)ry; j <= (int)ry; j++) { int w = rx * sqrtf(max(0.0f, 1 - j * j / (ry * ry)));
    for (int i = -w; i <= w; i++) { float s = 1 - shade * (i / rx * .5f + .2f); px(cx + i, cy + j, rgb(r * s, g * s, b * s)); } }
}
static void pot(const Game& g, float k) {
  const float R = 46 * zoom, Q = 14 * zoom; const int deep = 25 * fit; int by = SOIL + deep;
  if (fit == 1) for (int j = 0; j < 9; j++) for (int i = -46; i < 62; i++) if ((i * i) / 3200.0f + (j - 3) * (j - 3) / 30.0f < 1 && (i + j) & 1) px(CX + i + 6, by + 6 + j, rgb(30 * k, 18 * k, 10 * k));
  for (int d = deep; d >= 0; d--) {  // glazed blue, from the foot up
    float rx = R - d * .34f, ry = Q - d * .06f; if (d == deep) rx -= 4 * fit;
    bool rim = d < 4 * fit; if (rim) { rx += 2 * fit; ry += .5f * fit; }
    for (int j = 0; j <= (int)ry; j++) { int w = rx * sqrtf(max(0.0f, 1 - j * j / (ry * ry)));
      for (int i = -w; i <= w; i++) { if (d && d < deep - 1 && fit == 1 && (i * i) / ((rx - 3) * (rx - 3)) + ((j + 3) * (j + 3)) / (ry * ry) < .8f) continue;
        float u = i / rx, s = (rim ? 1.08f : .92f) - .42f * max(0.0f, u) - .18f * max(0.0f, -u - .5f) + (u > -.52f && u < -.36f ? .22f : 0); s *= k;
        px(CX + i, SOIL + d + j, rgb(128 * s, 176 * s, 196 * s)); } }
  }
  for (int a = 0; a < 420; a++) { float t = a * .01496f; int x = CX + (R + 1) * cosf(t), y = SOIL + (Q + .5f) * sinf(t); px(x, y, rgb(176 * k, 212 * k, 224 * k)); px(x, y + 1, rgb(150 * k, 194 * k, 210 * k)); }
}
static void moss(const Game& g, float k) {  // five kinds in patches that turn with the tree
  static const uint8_t M[5][3] = {{96,146,50}, {58,112,52}, {44,92,48}, {136,168,62}, {150,176,132}};
  float R = 44 * zoom, Q = 12.6f * zoom, dry = constrain((32 - g.soil) / 30, 0, 1);
  float px_[8], pz_[8]; for (int i = 0; i < 8; i++) { float a = hf(g.rng.s ? 11 + i * 5 : i) * 6.28f, r = sqrtf(hf(i * 9 + 77)) * .95f; px_[i] = cosf(a) * r; pz_[i] = sinf(a) * r; }
  for (int j = -(int)Q; j <= (int)Q; j++) { int w = R * sqrtf(max(0.0f, 1 - j * j / (Q * Q)));
    for (int i = -w; i <= w; i++) {
      float u = i / R, v = j / Q, x = u * cy_ - v * sy_, z = u * sy_ + v * cy_; int best = 0; float bd = 9;
      for (int q = 0; q < 8; q++) { float dx = x - px_[q], dz = z - pz_[q], dd = dx * dx + dz * dz; if (dd < bd) { bd = dd; best = q; } }
      uint32_t h = hash((int)(x * 40 + 99) * 131 + (int)(z * 40 + 99)); float s = (.78f + (h & 255) / 255.0f * .42f) * (1 - .25f * max(0.0f, u)) * k;
      const uint8_t* m = M[best % 5]; if (g.soil > 88) s *= .7f;
      int r = m[0] + (132 - m[0]) * dry, gg = m[1] + (104 - m[1]) * dry, b = m[2] + (60 - m[2]) * dry;
      if (u * u + v * v > .93f) { r = 70; gg = 48; b = 32; }
      px(CX + i, SOIL + j, rgb(r * s, gg * s, b * s)); } }
}
static void rock(float x, float z, float w, float h, bool pointy, uint32_t id, float k) {
  float sx, sy, d; proj(x, 0, z, sx, sy, d); w *= zoom; h *= zoom;
  for (int j = 0; j < (int)h; j++) {
    float t = j / h, hw = w * (pointy ? (1 - t * t * .55f - t * .4f) : sqrtf(max(0.0f, 1 - t * t))); hw += (hf(id * 31 + j / 3) - .5f) * 2; float lean = pointy ? t * 3 : 0;
    for (int i = -hw; i <= hw; i++) { float u = i / max(1.0f, hw), s = (.95f - .42f * u + t * .25f + (hf(id * 977 + (j / 2) * 61 + (i + 64) / 2) - .5f) * .3f) * k;
      px(sx + i + lean, sy - j + 1, rgb((pointy ? 84 : 122) * s, (pointy ? 88 : 120) * s, (pointy ? 98 : 114) * s)); } }
}
static void limb(float x0, float y0, float x1, float y1, float r0, float r1, const uint8_t* c, bool white, uint32_t id, float k) {
  float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); int n = max(1, (int)(l * 1.5f));
  for (int s = 0; s <= n; s++) { float t = (float)s / n, r = r0 + (r1 - r0) * t, x = x0 + dx * t, y = y0 + dy * t; int q = (int)ceilf(r);
    for (int j = -q; j <= q; j++) for (int i = -q; i <= q; i++) { if (i * i + j * j > r * r + .3f) continue;
      float u = r > .8f ? (i * .8f + j * .3f) / r : 0, sh = (1.02f - .42f * u) * k; uint32_t h = hash((int)(y + j) * 57 + (int)(x + i) / 2 + id * 991);
      sh *= .86f + (h & 63) / 210.0f; if (white && (h >> 8) % 9 == 0) sh *= .3f;
      px(x + i, y + j, rgb(c[0] * sh, c[1] * sh, c[2] * sh)); } }
}
static float drink(const Game& g) { return g.mode == 2 && g.phase == TREE && LIVE.soil >= 0 ? min(g.water, LIVE.soil) : g.water; }   // a real dry pot shows at once
static float yearPos(const Game& g) { return g.mode == 2 ? .5f : (g.day - (int)(g.day / 30) * 30) / 30.0f; }
static void leafCol(const Game& g, uint32_t h, float s, float k, uint8_t* o) {
  const Species& p = g.sp(); float q = yearPos(g), f = (h >> 8 & 255) / 255.0f; const uint8_t *a = p.spring, *b = p.summer; float m;
  if (g.season == 0) m = q * .7f + f * .2f; else if (g.season == 1) m = .8f + f * .2f;
  else { m = constrain((g.season == 3 ? 1 : q * 1.7f) * p.autumn + f * .5f - .25f, 0, 1); a = p.summer; b = h & 1 ? p.fallA : p.fallB; if (p.autumn == 0) m = 0; }
  float dry = constrain((25 - drink(g)) / 25, 0, 1) * .7f; if (g.dead) dry = 1;
  static const uint8_t br[3] = {142, 108, 58};
  for (int i = 0; i < 3; i++) { float v = a[i] + (b[i] - a[i]) * m; v += (br[i] - v) * dry; o[i] = constrain(v * s * k, 0, 255); }
}
static int budSel = -1;
static bool showBuds = false;
struct Item { float d; int8_t kind; int8_t i; };
static float headX = CX, headY = 60;   // top of the tree, for drops and dust

static void tree(const Game& g, float k, uint32_t ms, float drop) {
  cy_ = cosf(yaw); sy_ = sinf(yaw);
  static float X0[MAXSEG], Y0[MAXSEG], X1[MAXSEG], Y1[MAXSEG], D1[MAXSEG]; Item it[MAXSEG * 2 + 6]; int c = 0;
  float girth = (1.3f + g.wood * .62f) * g.sp().girth * fit, droop = constrain((25 - drink(g)) / 25, 0, 1) * 5; if (g.dead) droop = 6;
  float ext = .3f, top = .3f;   // step back when the tree gets big
  for (int i = 0; i < g.n; i++) if (g.seg[i].alive) { float x, y, z; g.base(i, x, y, z); const Seg& s = g.seg[i]; x += s.dx; z += s.dz; ext = max(ext, sqrtf(x * x + z * z) + .06f); top = max(top, y + s.dy + .07f); }
  float want = constrain(min(58 / (ext * 150), 108 / (top * 150)), .62f, 1); want *= fit; if (fit < 1) zoom = want; zoom = fabsf(want - zoom) < .004f ? want : zoom + (want - zoom) * .2f;
  headY = SOIL;
  for (int i = 0; i < g.n; i++) { if (!g.seg[i].alive) continue;
    float x, y, z, d0; g.base(i, x, y, z); const Seg& s = g.seg[i]; proj(x, y, z, X0[i], Y0[i], d0);
    float sway = sinf(ms * .0011f + s.depth) * .004f * s.depth;
    proj(x + s.dx * s.grown + sway, y + s.dy * s.grown, z + s.dz * s.grown, X1[i], Y1[i], D1[i]);
    if (Y1[i] < headY) { headY = Y1[i]; headX = X1[i]; }
    it[c++] = {(d0 + D1[i]) / 2, 0, (int8_t)i};
    if (!s.kids || s.depth >= 2) it[c++] = {D1[i] + .03f, 1, (int8_t)i};
  }
  static const float RK[4][5] = {{-.17f, -.12f, 13, 38, 1}, {.16f, .1f, 9, 9, 0}, {-.1f, .17f, 5, 5, 0}, {.21f, -.09f, 4, 4, 0}};
  for (int i = 0; i < 4; i++) it[c++] = {-RK[i][0] * sy_ + RK[i][1] * cy_, 2, (int8_t)i};
  for (int a = 1; a < c; a++) { Item v = it[a]; int b = a; while (b && it[b - 1].d > v.d) { it[b] = it[b - 1]; b--; } it[b] = v; }
  int tips = max(1, g.tips()), pads = 0; for (int i = 0; i < c; i++) pads += it[i].kind == 1;
  float bare = g.season == 3 && g.sp().leaf != 2 ? .3f : g.season == 2 && g.sp().leaf != 2 ? 1 - yearPos(g) * .45f : 1;
  int per = constrain((int)(g.leaves * 100 * bare / max(1, pads)) + 4, 0, 90) * (fit < .5f ? .3f : 1); if (g.leaves < .1f) per = 0;
  for (int a = 0; a < c; a++) { int i = it[a].i; float lit = k * (1 + it[a].d * .5f);
    if (it[a].kind == 2) { const float* r = RK[i]; rock(r[0] * .95f, r[1] * .95f, r[2], r[3], r[4], i + 3, k); continue; }
    const Seg& s = g.seg[i];
    if (it[a].kind == 0) { float r0 = max(.8f, girth * powf(.76f, s.depth)), r1 = max(.6f, girth * powf(.76f, s.depth + 1)); if (!s.depth) r0 *= 1.35f;
      limb(X0[i], Y0[i], X1[i], Y1[i], r0, r1, g.sp().bark, g.sp().white, i, lit); continue; }
    float rx = (s.kids ? .06f : .09f) + g.leaves * .0022f, ry = rx * (g.sp().leaf == 2 ? .42f : .5f); int cnt = s.kids ? per / 2 : per; cnt *= s.grown;
    for (int q = 0; q < cnt; q++) { uint32_t h = hash(i * 4099 + q * 17 + 5); float an = (h & 1023) / 1023.0f * 6.283f, rr = sqrtf((h >> 10 & 1023) / 1023.0f), v = (h >> 20 & 1023) / 1023.0f * 2 - 1;
      float x = cosf(an) * rr * rx, z = sinf(an) * rr * rx, y = v * ry * sqrtf(1 - rr * rr * .8f) + ry * .5f;
      float u = x * cy_ + z * sy_, d = -x * sy_ + z * cy_; int lx = X1[i] + u * 150 * zoom, ly = Y1[i] - y * 150 * zoom + d * 45 * zoom + droop * rr;
      float sh = (.72f + .42f * (y / ry) * .7f - u / rx * .16f + hf(h) * .22f); uint8_t o[3];
      leafCol(g, h, sh, lit, o); if (g.sp().blossom && g.season == 0 && !g.dead && h % 100 < 62) { o[0] = min(255.0f, 250 * lit * (sh + .22f)); o[1] = min(255.0f, 176 * lit * (sh + .22f)); o[2] = min(255.0f, 200 * lit * (sh + .22f)); }
      uint16_t col = rgb(o[0], o[1], o[2]), dk = rgb(o[0] * .72f, o[1] * .72f, o[2] * .72f);
      switch (g.sp().leaf) {
        case 1: px(lx, ly, col); px(lx - 1, ly - 1, col); px(lx + 1, ly - 1, col); px(lx, ly - 1, col); px(lx, ly + 1, dk); px(lx + (h & 1 ? 2 : -2), ly, col); break;
        case 2: px(lx, ly, col); px(lx, ly - 1, col); px(lx + (h & 1 ? 1 : -1), ly - 2, col); px(lx, ly + 1, dk); break;
        default: px(lx, ly, col); px(lx - 1, ly, col); px(lx + 1, ly, col); px(lx, ly - 1, col); px(lx + 1, ly + 1, dk);
      } }
    if (g.pests) for (int q = 0; q < 3; q++) { uint32_t h = hash(i * 77 + q + ms / 400); px(X1[i] + (int)(h % 13) - 6, Y1[i] - (int)(h >> 8) % 9 + 2, rgb(220, 255, 90)); px(X1[i] + (int)(h % 13) - 5, Y1[i] - (int)(h >> 8) % 9 + 2, rgb(20, 40, 10)); }
  }
  if (!g.dead && g.season != 3) for (int i = 0; i < g.n; i++) if (g.isBud(i) && g.seg[i].grown >= 1 && (showBuds || (!g.cantGrow(i) && ms / 500 % 2))) {
    bool on = i == budSel; uint16_t col = on ? rgb(255, 255, 255) : rgb(170, 255, 90); int x = X1[i], y = Y1[i]; box(x - 1, y - 1, 3, 3, col); px(x, y - 2, col);
    if (on) { int r = 5 + (ms / 150) % 3; for (int t = 0; t < 24; t++) px(x + r * cosf(t * .262f), y + r * sinf(t * .262f), rgb(255, 230, 90)); } }
}
static void highlight(const Game& g, int i, uint32_t ms) {  // the branch that would be cut
  if (i < 0 || !(ms / 200 % 2)) return;
  for (int j = 0; j < g.n; j++) { if (!g.seg[j].alive) continue; bool in = false; for (int p = j; p >= 0; p = g.seg[p].parent) if (p == i) in = true; if (!in) continue;
    float x, y, z, a, b, c, d, e; g.base(j, x, y, z); const Seg& s = g.seg[j]; proj(x, y, z, a, b, e); proj(x + s.dx * s.grown, y + s.dy * s.grown, z + s.dz * s.grown, c, d, e);
    for (int t = 0; t <= 16; t++) box(a + (c - a) * t / 16, b + (d - b) * t / 16, 2, 2, rgb(255, 60, 40)); }
}
static int barAt = 31;   // room for the word before the bar
static void bar(int x, int y, const char* n, float v, uint16_t c, bool bad, uint32_t ms) {
  text(x, y, n, bad && ms / 300 % 2 ? rgb(255, 80, 60) : rgb(214, 226, 200)); int bx = x + barAt, w = 62 - barAt; frame(bx, y, w + 2, 8, rgb(92, 112, 84)); box(bx + 1, y + 1, w, 6, rgb(14, 24, 14));
  box(bx + 1, y + 1, constrain((int)(v * w), 0, w), 6, c);
}
// ---- the seed in its jar
static void jar(const Game& g, float k, uint32_t ms) {
  int x0 = 26, x1 = 109, y0 = 62, y1 = 160;
  box(x0 + 2, y0, x1 - x0 - 4, y1 - y0, rgb(170 * k, 196 * k, 190 * k));
  float wet = g.cloth / 100;
  for (int y = 118; y < y1 - 3; y++) for (int x = x0 + 3; x < x1 - 3; x++) { int f = y - 118 - 5 * sinf(x * .17f); if (f < 0) continue; bool chk = ((x + y) / 7 + (x - y + 200) / 7) & 1;
    float s = (chk ? 1 : .86f) * (1 - wet * .3f) * k; px(x, y, rgb(236 * s, 226 * s, (206 + wet * 26) * s)); }
  for (int i = 0; i < 5; i++) { int sx = 42 + i * 13, sy = 124 + (i & 1) * 9; bool ok = i < g.seeds;
    if (ok && g.rootMm > 0) for (int r = 0; r < min(20, (int)(g.rootMm * .8f * (.8f + i * .08f))); r++) box(sx + 1 + 2 * sinf(r * .3f + i), sy + 4 + r, 2, 1, rgb(255 * k, 252 * k, 236 * k));
    ell(sx + 1, sy, 5, 4, ok ? 150 : 84, ok ? 92 : 90, ok ? 48 : 78, .9f); if (ok) px(sx - 1, sy - 2, rgb(230, 190, 140)); }
  if (wet > .6f) for (int i = 0; i < 14; i++) px(x0 + 6 + hash(i) % 70, y0 + 8 + (hash(i * 3) + ms / 60) % 46, rgb(230, 246, 255));
  frame(x0, y0, x1 - x0, y1 - y0, rgb(220 * k, 236 * k, 236 * k)); box(x0 + 5, y0 + 6, 2, 78, rgb(246 * k, 252 * k, 252 * k));
  box(x0 - 2, y0 - 9, x1 - x0 + 4, 9, rgb(196 * k, 150 * k, 86 * k)); box(x0 - 2, y0 - 2, x1 - x0 + 4, 2, rgb(140 * k, 100 * k, 54 * k));
}

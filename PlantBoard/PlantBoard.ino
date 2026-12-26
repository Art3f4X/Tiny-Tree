// Plant board for the M5Stack Cardputer: every plant in the house on one screen.
// Sticks with "Plant radio: on" show up by themselves. No Wi-Fi network needed.
#include "hw.h"
#include "tree.h"
#include "draw.h"
#include "radio.h"
#define MAXP 24
#define HIST 48                       // soil, one point every half hour: a full day

struct Plant { uint8_t mac[6]; char name[13]; bool seen, thirsty; uint32_t heard, histAt; Packet p; uint8_t hist[HIST], hn; Game g; };
static Plant* pl; static int count = 0;
struct Mail { uint8_t mac[6]; Packet p; };
static QueueHandle_t mail; static volatile uint32_t got = 0, junk = 0;
enum Page { BOARD, ONE, RENAME, FORGET, HELP }; static Page page = BOARD;
static int cur = 0; static char typed[13] = ""; static uint32_t lastKey = 0; static bool testing = false; static uint32_t skew = 0;

static uint32_t clk() { return millis() / 1000 + skew; }
static uint16_t C(int r, int g, int b) { return rgb(r, g, b); }
#define INK C(226, 240, 214)
#define SOFT C(140, 164, 126)
#define LIME C(154, 255, 128)
#define RED C(255, 96, 72)
#define BLUE C(96, 176, 255)
#define PANEL C(16, 28, 16)
#define GREY C(120, 124, 120)

static void heardOne(const uint8_t* mac, const uint8_t* d, int len) {
  if (!packetOk(d, len)) { junk = junk + 1; return; }
  Mail m; memcpy(m.mac, mac, 6); memcpy(&m.p, d, sizeof(m.p)); if (xQueueSend(mail, &m, 0)) got = got + 1;
}
static void onRadio(const esp_now_recv_info_t* i, const uint8_t* d, int len) { heardOne(i->src_addr, d, len); }

struct Saved { uint8_t mac[6]; char name[13]; };
static void saveList() { if (testing) return; static Saved s[MAXP]; memset(s, 0, sizeof(s)); for (int i = 0; i < count; i++) { memcpy(s[i].mac, pl[i].mac, 6); strcpy(s[i].name, pl[i].name); } if (count) prefs.putBytes("plants", s, count * sizeof(Saved)); else prefs.remove("plants"); }
static void loadList() { static Saved s[MAXP]; size_t n = prefs.getBytesLength("plants"); if (n % sizeof(Saved) || n > sizeof(s) || !n) return; prefs.getBytes("plants", s, n); count = n / sizeof(Saved); for (int i = 0; i < count; i++) { memset(&pl[i], 0, sizeof(Plant)); memcpy(pl[i].mac, s[i].mac, 6); s[i].name[12] = 0; strcpy(pl[i].name, s[i].name); } }

static void defaultTree(Plant& q) {  // a stick without a tree of its own gets a young one
  Game& g = q.g; uint8_t s = q.mac[5] % 6; g.start(s, 1, 77 + q.mac[5]); g.plantIt(); g.mode = 2; g.season = q.p.season; g.wood = 3; g.leaves = 7; g.health = 100; g.water = 80;
  for (int k = 0; k < 200 && g.live() < 10; k++) { int i = g.rng.next() % g.n; g.sugar = 40; g.food = 90; if (g.seg[i].kids < 2 && g.seg[i].depth < 5) g.grow(i); } for (int i = 0; i < g.n; i++) g.seg[i].grown = 1;
}
static void take(const Mail& m) {
  int i = 0; while (i < count && memcmp(pl[i].mac, m.mac, 6)) i++;
  if (i == count) { if (count == MAXP) return; memset(&pl[i], 0, sizeof(Plant)); memcpy(pl[i].mac, m.mac, 6); snprintf(pl[i].name, 13, "Plant %d", ++count); saveList(); beep({{1000, 50}, {0, 40}, {1500, 50}, {0, 40}, {2000, 90}}); }
  Plant& q = pl[i]; q.p = m.p; q.heard = clk(); bool first = !q.seen; q.seen = true;
  if (m.p.flags & F_TREE) unpackTree(m.p, q.g); else { defaultTree(q); q.g.soil = m.p.soil; }
  if (first || clk() - q.histAt >= 1800) { q.histAt = clk(); if (q.hn == HIST) { memmove(q.hist, q.hist + 1, HIST - 1); q.hn--; } q.hist[q.hn++] = m.p.soil; } else q.hist[q.hn - 1] = m.p.soil;
  bool dry = m.p.soil < 20 && !(m.p.flags & F_DEAD);
  if (dry && !q.thirsty) beep({{700, 90}, {0, 60}, {700, 90}, {0, 60}, {500, 200}});
  q.thirsty = dry || (q.thirsty && m.p.soil < 25);     // no flip-flopping around the line
}
static bool lost(const Plant& q) { return !q.seen || clk() - q.heard > q.p.every * 3UL + 20; }
static int state(const Plant& q) { return lost(q) ? 0 : q.p.flags & F_DEAD ? 4 : q.thirsty ? 2 : q.p.soil > 92 ? 3 : 1; }   // 0 lost, 1 fine, 2 thirsty, 3 too wet, 4 dead
static uint16_t stateCol(int s) { return s == 0 ? GREY : s == 2 || s == 4 ? RED : s == 3 ? BLUE : LIME; }
static void ago(const Plant& q, char* b, int n) { if (!q.seen) { strlcpy(b, "not heard yet", n); return; } uint32_t a = clk() - q.heard; if (a < 60) snprintf(b, n, "%us ago", (unsigned)a); else if (a < 3600) snprintf(b, n, "%um ago", (unsigned)(a / 60)); else if (a < 172800) snprintf(b, n, "%uh ago", (unsigned)(a / 3600)); else snprintf(b, n, "%ud ago", (unsigned)(a / 86400)); }

static void plantAt(Plant& q, int x, int y, float size, uint32_t ms, bool turn) {
  if (!q.seen) { text(x - 3, y - 14, "?", GREY, size > .5f ? 3 : 1); return; }
  CX = x; SOIL = y; fit = size; zoom = size; yaw = turn ? ms * .0003f : .6f; cy_ = cosf(yaw); sy_ = sinf(yaw);
  LIVE.soil = q.p.flags & F_SOIL ? q.p.soil : -1; float k = lost(q) ? .45f : 1;
  // the pot first needs the right size, so ask the tree how far to step back
  float ext = .3f, top = .3f; for (int i = 0; i < q.g.n; i++) { float a, b, c; q.g.base(i, a, b, c); const Seg& s = q.g.seg[i]; a += s.dx; c += s.dz; ext = max(ext, sqrtf(a * a + c * c) + .06f); top = max(top, b + s.dy + .07f); }
  zoom = constrain(min(58 / (ext * 150), 108 / (top * 150)), .62f, 1) * fit;
  pot(q.g, k); moss(q.g, k); tree(q.g, k, turn ? ms : 0, 0);
}
static void sky(int x, int y, int w, int h, int s) {
  static const uint8_t T[5][6] = {{34, 38, 40, 50, 54, 54}, {104, 168, 206, 190, 222, 196}, {206, 140, 96, 236, 206, 150}, {84, 116, 160, 140, 170, 190}, {70, 50, 50, 100, 80, 70}}; const uint8_t* t = T[s];
  for (int j = 0; j < h; j++) { float a = (float)j / h; box(x, y + j, w, 1, C(t[0] + (t[3] - t[0]) * a, t[1] + (t[4] - t[1]) * a, t[2] + (t[5] - t[2]) * a)); }
}
static void soilBar(int x, int y, int w, int h, const Plant& q) { box(x, y, w, h, C(14, 24, 14)); int s = state(q); if (q.seen) box(x, y, w * q.p.soil / 100, h, s == 0 ? GREY : s == 2 ? RED : BLUE); }

static int fakeBat = -1;
static void battery(int x, int y) {  // a green battery with the number inside, red when almost empty
  static float v = -1; static uint32_t at = 0; if (v < 0 || millis() - at > 2000) { at = millis(); int b = batteryPct(); v = b < 0 ? -1 : v < 0 ? b : v + (b - v) * .2f; }
  int p = fakeBat >= 0 ? fakeBat : (int)(v + .5f); if (p < 0) return;
  bool low = p < 20; uint16_t edge = low ? RED : LIME; char b[8]; snprintf(b, 8, "%d", p);
  box(x, y, 27, 11, C(8, 16, 8)); box(x + 2, y + 2, max(1, 23 * p / 100), 7, low ? C(170, 40, 28) : C(36, 140, 44)); frame(x, y, 27, 11, edge); box(x + 27, y + 3, 2, 5, edge);
  text(x + 14 - (int)strlen(b) * 3, y + 2, b, C(255, 255, 255));
}
static void drawBoard(uint32_t ms) {
  char b[48]; int thirsty = 0, gone = 0; for (int i = 0; i < count; i++) { int s = state(pl[i]); thirsty += s == 2; gone += s == 0; }
  box(0, 0, W, 13, PANEL); battery(W - 30, 1);   // in the background: the rest is drawn over it
  snprintf(b, 48, "%d plant%s", count, count == 1 ? "" : "s"); int x = text(4, 3, b, LIME);
  if (thirsty) { snprintf(b, 48, "  %d thirsty!", thirsty); x = text(x, 3, b, RED); } else if (count && !gone) x = text(x, 3, "  all happy", INK); if (gone) { snprintf(b, 48, "  %d silent", gone); x = text(x, 3, b, GREY); }
  if (x < 158) text(162, 3, "H: help", SOFT);
  if (!count) { sky(0, 13, W, H - 13, 0); center(38, "Waiting for plants", LIME, 2); center(66, "On a stick: Options, Plant radio: on", INK); int n = ms / 400 % 4; for (int i = 0; i < 3; i++) box(108 + i * 10, 92, 4, 4, i < n ? LIME : GREY); return; }
  int first = cur / 8 * 8;
  for (int k = 0; k < 8; k++) { int i = first + k, x0 = k % 4 * 60, y0 = 13 + k / 4 * 61; if (i >= count) { box(x0, y0, 60, 61, C(10, 18, 10)); continue; }
    Plant& q = pl[i]; int s = state(q); sky(x0, y0, 60, 49, s); plantAt(q, x0 + 30, y0 + 35, .34f, ms, i == cur);
    box(x0, y0 + 49, 60, 12, PANEL); char nm[10]; strlcpy(nm, q.name, 10); text(x0 + (60 - (int)strlen(nm) * 6) / 2, y0 + 52, nm, s == 1 ? INK : stateCol(s)); soilBar(x0 + 4, y0 + 46, 52, 3, q);
    if (s == 2 && ms / 400 % 2) { text(x0 + 50, y0 + 4, "!", RED, 1); text(x0 + 51, y0 + 4, "!", RED, 1); }
    if (i == cur) { frame(x0, y0, 60, 61, LIME); frame(x0 + 1, y0 + 1, 58, 59, LIME); } }
  if (count > 8) { snprintf(b, 48, "%d/%d", first / 8 + 1, (count + 7) / 8); box(W / 2 - 12, H - 1, 24, 1, LIME); }
}
static void row(int y, const char* n, const char* v, uint16_t c) { text(128, y, n, SOFT); text(170, y, v, c); }
static void drawOne(uint32_t ms) {
  Plant& q = pl[cur]; int s = state(q); char b[48]; sky(0, 0, 122, H, s); box(122, 0, W - 122, H, PANEL); plantAt(q, 61, 100, .8f, ms, true);
  battery(W - 30, 2); text(128, 5, q.name, LIME); text(128, 17, s == 0 ? "No signal" : s == 1 ? "Happy" : s == 2 ? "Thirsty! Water me" : s == 3 ? "Too wet" : "This tree died", stateCol(s));
  if (q.seen) {
    snprintf(b, 48, "%d%%%s", q.p.soil, q.p.flags & F_SOIL ? "" : " game"); row(31, "Soil", b, s == 2 ? RED : BLUE);
    int y = 42; if (q.p.flags & F_LIGHT) { snprintf(b, 48, "%d%%", q.p.light); row(y, "Light", b, C(255, 220, 90)); y += 11; } if (q.p.flags & F_TEMP) { snprintf(b, 48, "%.1f C", q.p.temp10 / 10.0f); row(y, "Temp", b, C(255, 160, 110)); y += 11; }
    if (q.p.flags & F_TREE) { snprintf(b, 48, "day %d", q.p.day + 1); row(y, "Tree", b, INK); y += 11; }
    snprintf(b, 48, "%s%d%%", q.p.flags & F_USB ? "USB " : "", q.p.battery); row(y, "Power", b, !(q.p.flags & F_USB) && q.p.battery < 20 ? RED : INK);
    box(128, 88, 104, 24, C(10, 18, 10)); for (int i = 0; i < q.hn; i++) { int h = 1 + q.hist[i] * 22 / 100; box(130 + i * 100 / HIST, 111 - h, 2, h, q.hist[i] < 20 ? RED : BLUE); } }
  ago(q, b, 48); text(128, 116, b, SOFT); text(4, H - 10, "R name D forget Esc", page == ONE ? INK : SOFT);
  if (page == RENAME) { box(14, 42, 212, 50, PANEL); frame(14, 42, 212, 50, LIME); center(48, "Type a name, then Enter", INK); snprintf(b, 48, "%s%s", typed, ms / 400 % 2 ? "_" : " "); center(66, b, LIME, 2); }
  if (page == FORGET) { box(14, 42, 212, 44, PANEL); frame(14, 42, 212, 44, RED); center(50, "Forget this plant?", INK); center(66, "Enter: yes    Esc: no", RED); }
}
static void drawHelp() { box(0, 0, W, H, PANEL); center(6, "Plant board", LIME, 2); const char* t[8] = {"Arrow keys: pick a plant", "Enter: look at it", "R: give it a name", "D: forget it", "M: sound on or off", "C: swap red and blue", "Esc: back", ""}; for (int i = 0; i < 8; i++) text(20, 30 + i * 12, t[i], INK); text(20, 116, model, SOFT); char b[40]; snprintf(b, 40, "Heard %u  %s", (unsigned)got, soundOn ? "sound on" : "sound off"); text(118, 116, b, SOFT); }

static void key(char c) {
  lastKey = millis();
  if (page == RENAME) { int n = strlen(typed); if (c == 13) { if (n) { strcpy(pl[cur].name, typed); saveList(); } page = ONE; beep({{1200, 35}, {1800, 45}}); } else if (c == 27) page = ONE; else if (c == 8) { if (n) typed[n - 1] = 0; } else if (c >= 32 && c < 127 && n < 12) { if ((!n || typed[n - 1] == ' ') && c >= 'a' && c <= 'z') c -= 32; typed[n] = c; typed[n + 1] = 0; } return; }
  beep({{1800, 12}});
  if (page == FORGET) { if (c == 13) { for (int i = cur; i + 1 < count; i++) pl[i] = pl[i + 1]; count--; if (cur >= count) cur = max(0, count - 1); saveList(); page = BOARD; } else page = ONE; return; }
  if (c == 'm') { soundOn = !soundOn; if (!testing) prefs.putBool("sound", soundOn); beep({{1200, 35}, {1800, 45}}); return; }
  if (c == 'c') { swapRB = !swapRB; if (!testing) prefs.putBool("swap", swapRB); setOrder(); return; }
  if (c == 'h') { page = page == HELP ? BOARD : HELP; return; }
  if (page == HELP || c == 27 || c == 8) { page = BOARD; return; }
  if (!count) return;
  int d = c == ',' || c == 'a' ? -1 : c == '/' || (c == 'd' && page == BOARD) ? 1 : c == ';' || c == 'w' ? (page == BOARD ? -4 : -1) : c == '.' || c == 's' ? (page == BOARD ? 4 : 1) : 0;
  if (d) { int t = cur + d; if (d == 1 && t >= count) t = 0; if (d == -1 && t < 0) t = count - 1; if (t >= 0 && t < count) cur = t; return; }
  if (page == BOARD && c == 13) page = ONE; else if (page == ONE) { if (c == 'r') { typed[0] = 0; page = RENAME; } else if (c == 'd') page = FORGET; else if (c == 13) page = BOARD; }
}

// ---- cable commands for testing
static void dump() { static const char* X = "0123456789abcdef"; static char l[W * 4 + 1]; Serial.println("IMG"); for (int y = 0; y < H; y++) { for (int x = 0; x < W; x++) { uint16_t c = fb[y * W + x]; c = c >> 8 | c << 8; for (int q = 0; q < 4; q++) l[x * 4 + q] = X[c >> (12 - q * 4) & 15]; } l[W * 4] = 0; Serial.println(l); Serial.flush(); } Serial.println("END"); }
static void fake(int n) {  // pretend sticks, through the same door as real ones
  static Game t; static uint16_t sq = 0;
  for (int i = 0; i < n; i++) { uint8_t mac[6] = {2, 0, 0, 0, 0, (uint8_t)(i * 7 + 1)}; Packet p = {}; p.magic = RADIO_MAGIC; p.seq = ++sq; p.every = i % 3 == 2 ? 900 : 10; p.battery = 90 - i * 3; p.season = i % 4; p.health = 100; p.water = 80;
    if (i != 4) { t.start(i % 6, 2, 100 + i); t.season = 0; for (int d = 0; d < 25 + i * 14 && !t.dead; d++) { botDay(t); t.run(1, min(2, d / 60)); } t.season = i % 4; packTree(p, t); }
    p.flags |= F_SOIL | (i % 2 ? F_LIGHT : 0) | (i % 3 ? F_TEMP : F_USB); const uint8_t so[8] = {62, 12, 45, 97, 38, 71, 55, 8}; p.soil = so[i % 8]; p.light = 40 + i; p.temp10 = 205 + i * 3; heardOne(mac, (uint8_t*)&p, sizeof(p)); Mail m; while (xQueueReceive(mail, &m, 0)) take(m); }
}
static void badMail() {  // broken messages must never get in
  uint8_t mac[6] = {2, 9, 9, 9, 9, 9}; Packet p = {}; p.magic = RADIO_MAGIC; p.every = 10; uint32_t j0 = junk; int bad = 0;
  auto go = [&](Packet q, int len = sizeof(Packet)) { heardOne(mac, (uint8_t*)&q, len); bad++; };
  Packet q = p; q.magic = 1; go(q); q = p; q.n = 200; go(q); q = p; q.species = 9; go(q); q = p; q.soil = 180; go(q); q = p; q.every = 0; go(q); q = p; q.n = 2; q.seg[0][0] = 1; q.seg[1][0] = 0; go(q); q = p; q.n = 1; q.seg[0][0] = 5; go(q); q = p; q.n = 1; q.seg[0][0] = 0; go(q); go(p, 40); go(p, 0);
  uint32_t j1 = junk - j0, rs = esp_random() | 1, in = 0; uint8_t r[sizeof(Packet)]; for (int k = 0; k < 20000; k++) { for (auto& v : r) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; v = rs; } if (k & 1) { memcpy(r, &p, 8); if (k & 2) { Packet* h = (Packet*)r; h->soil %= 101; h->light %= 101; h->health %= 101; h->water %= 101; h->species %= 6; h->season %= 4; h->n %= 6; for (int i = 0; i < h->n; i++) h->seg[i][0] = (int8_t)(h->seg[i][0] % 7); } } heardOne(mac, r, sizeof(r)); Mail m; while (xQueueReceive(mail, &m, 0)) { static Game g; unpackTree(m.p, g); in++; } }
  Serial.printf("JUNK %u of %d broken ones refused; 20000 random ones: %u looked real, still alive\n", (unsigned)j1, bad, (unsigned)in);
}
static float fps = 0;
static void cable() {
  static char l[40]; static int n = 0;
  while (Serial.available()) { char c = Serial.read(); if (c != '\n') { if (n < 39 && c != '\r') l[n++] = c; continue; } l[n] = 0; n = 0;
    switch (l[0]) {
      case 's': dump(); break; case 'q': testing = l[1] == '1'; break; case 'f': fake(atoi(l + 1)); break; case 'x': badMail(); break; case 'j': skew += atoi(l + 1); break;
      case 'k': for (char* p = l + 1; *p; p++) key(*p == '^' ? 27 : *p == '$' ? 13 : *p == '<' ? 8 : *p == '_' ? ' ' : *p); break;
      case 'u': { uint32_t b = strtoul(l + 1, 0, 10); Serial.flush(); 
#if ON_STICK
        Serial.updateBaudRate(b); 
#endif
        delay(50); break; }
      case 'b': fakeBat = l[1] ? atoi(l + 1) : -1; break;
      case 'Z': count = 0; cur = 0; page = BOARD; break;
      case 'p': Serial.printf("BOARD %s plants %d page %d cur %d heard %u junk %u radio %d fps %.0f heap %u bat %d\n", model, count, page, cur, (unsigned)got, (unsigned)junk, radioUp, fps, (unsigned)ESP.getFreeHeap(), batteryPct());
        for (int i = 0; i < count; i++) Serial.printf("  %02x%02x %s soil %d state %d seq %u age %u branches %d\n", pl[i].mac[4], pl[i].mac[5], pl[i].name, pl[i].p.soil, state(pl[i]), pl[i].p.seq, (unsigned)(clk() - pl[i].heard), pl[i].p.n); break;
    } }
}
void setup() {
  Serial.begin(115200); pl = (Plant*)calloc(MAXP, sizeof(Plant)); mail = xQueueCreate(12, sizeof(Mail));
  prefs.begin("plantboard"); soundOn = prefs.getBool("sound", true); swapRB = prefs.getBool("swap", false);
  screenInit(); memset(fb, 0, sizeof(fb)); push(); light(255); keysInit(); soundInit(); loadList();
  bool ok = radioStart(onRadio); esp_wifi_set_ps(WIFI_PS_NONE);    // always listening
  Serial.printf("PLANTBOARD ready on %s, radio %d\n", model, ok); beep({{523, 80}, {659, 80}, {784, 80}, {1047, 160}}); lastKey = millis();
}
void loop() {
  static uint32_t prev = 0; uint32_t ms = millis(); float dt = (ms - prev) / 1000.0f; prev = ms; if (dt > 0) fps = fps * .9f + .1f / dt;
  char c; while (xQueueReceive(keys, &c, 0)) { static bool dark = false; key(c); }
  Mail m; while (xQueueReceive(mail, &m, 0)) take(m);
  cable();
  light(ms - lastKey > 60000 ? 120 : 255);    // dimmer when nobody looks
  if (page == BOARD || !count) { if (page != HELP) { page = BOARD; drawBoard(ms); } else drawHelp(); } else if (page == HELP) drawHelp(); else drawOne(ms);
  push(); delay(5);
}

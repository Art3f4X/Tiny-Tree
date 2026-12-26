// Tiny Tree, the pocket version, for the M5StickC Plus.
// A (big button) = do it.  B (side button) = next.  Hold B = menu.  Tilt = turn the tree.  Shake = aphids off.
#include <nvs.h>
#include "hw.h"
#include "tree.h"
#include "draw.h"
#include "sense.h"
#include "radio.h"
#include "duel.h"
#include "lang.h"
#include "judge.h"

enum Screen : uint8_t { TITLE, PICK, LEVEL, PLAY, BUDS, CUTS, PAUSE, END, OPTS, PLANT, BATTLE, SHELF, VIEW, GAMES, ARCADE };
static Screen scr = TITLE, back_ = TITLE;
static Game G, P;                     // the tree you play, and one to show off
static int sel = 0, act = 0, listN = 0, list_[MAXSEG];
static uint32_t lastInput = 0, lastSave = 0, noteAt = 0, dropAt = 0, frames = 0, jarFast = 0;
static char note[64] = "";
static bool noteBad = false, testing = false, sure = false, reals = false, quicks = false, clockOk = false;
static float fps = 0, spin = .6f, tilt0 = 0;
static uint32_t clockSkew = 0;        // only used by tests, to jump ahead

enum Act { A_WATER, A_FEED, A_GROW, A_CUT, A_SUN, A_ENERGY, A_PORES, A_SPEED, A_N };

static uint16_t C(int r, int g, int b) { return rgb(r, g, b); }
#define INK C(226, 240, 214)
#define SOFT C(140, 164, 126)
#define LIME C(154, 255, 128)
#define RED C(255, 96, 72)
#define PANEL C(16, 28, 16)

extern int lessonNow();
static uint32_t now() { uint32_t t = 0; if (clockRead(t)) { clockOk = true; return t + clockSkew; } clockOk = false; return G.clock; }
static int realSeason() { uint32_t t; if (!clockRead(t)) return G.season; return ((calOf(t + clockSkew).m + 9) % 12) / 3; }
static void say(const char* s, bool bad = false) { strlcpy(note, s, sizeof(note)); noteBad = bad; noteAt = millis(); }
struct Meta { uint32_t id; uint32_t used; }; static Meta M = {0, 0};   // beside the saved tree, whose own shape never changes: which tree it is and what was used on it
enum { U_SHADE = 1, U_CUT = 2, U_PORES = 4, U_TIPS = 8, U_OFF = 128 };
static const char* metaKey(int mode) { return mode == 2 ? "realM" : "quickM"; }
static void shelve();
static const char* key(int mode) { return mode == 2 ? "real" : "quick"; }
static void save() {
  if (scr == TITLE || scr == PICK || scr == LEVEL || (scr >= OPTS && back_ == TITLE) || G.magic != 0x54543031 || testing || lessonNow()) return;
  shelve(); if (G.dead) prefs.remove(key(G.mode)); else prefs.putBytes(key(G.mode), &G, sizeof(G));
  Meta t = {}; if (prefs.getBytesLength(metaKey(G.mode)) == sizeof(t)) prefs.getBytes(metaKey(G.mode), &t, sizeof(t)); if (memcmp(&t, &M, sizeof(t))) prefs.putBytes(metaKey(G.mode), &M, sizeof(M));
  lastSave = millis();
}
static bool load(int mode) {
  Game t; if (prefs.getBytesLength(key(mode)) != sizeof(Game)) return false;
  prefs.getBytes(key(mode), &t, sizeof(t)); if (t.magic != 0x54543031) return false; G = t; M = {esp_random() | 1, U_SHADE | U_CUT | U_PORES | U_TIPS};   // a tree from before the goals
  if (prefs.getBytesLength(metaKey(mode)) == sizeof(M)) prefs.getBytes(metaKey(mode), &M, sizeof(M)); return true;
}
static void showOff(int sp) {  // a grown tree, only for the picture
  P.start(sp, 1, 4242 + sp * 31); P.plantIt(); P.wood = 6.5f; P.leaves = 13; P.water = 90; P.day = 45; P.season = sp == 1 ? 2 : sp == 5 ? 0 : 1; if (sp == 1) P.day = 85; if (sp == 5) P.day = 5;
  for (int q = 0; q < 400 && P.live() < 19; q++) { int i = P.rng.next() % P.n; if (P.seg[i].kids < 2 && P.seg[i].depth < 6) { P.grow(i); } P.sugar = 40; P.food = 90; }
  for (int i = 0; i < P.n; i++) P.seg[i].grown = 1;
}
static void lessonOff();
static void go(Screen s) { scr = s; sure = false; if (s == TITLE || s == PICK) lessonOff(); sel = 0; budSel = -1; showBuds = false; lastInput = millis(); if (s == TITLE) { reals = prefs.getBytesLength("real") == sizeof(Game); quicks = prefs.getBytesLength("quick") == sizeof(Game); showOff(1); } if (s == PICK) showOff(0); }

// ---- plant radio: tell the plant board how it goes
static const uint16_t AWAKE_EVERY = 10, ASLEEP_EVERY = 900;
RTC_DATA_ATTR static uint16_t seq = 0, testEvery = 0;   // testEvery: only for tests, a shorter sleep
static bool sendPlant(uint16_t every) {
  static Game R; const Game* t = nullptr;
  if (G.magic == 0x54543031 && G.mode == 2 && G.phase == TREE) t = &G;
  else if (prefs.getBytesLength("real") == sizeof(Game)) { prefs.getBytes("real", &R, sizeof(R)); if (R.magic == 0x54543031) t = &R; }
  Packet p = {}; p.magic = RADIO_MAGIC; p.seq = ++seq; p.every = every; p.health = 100; p.water = 60; p.soil = 50; p.battery = batteryPct(); p.season = realSeason();
  if (onUsb()) p.flags |= F_USB;
  if (t) { packTree(p, *t); p.soil = (uint8_t)constrain(t->soil, 0, 100); }
  if (LIVE.soil >= 0) { p.flags |= F_SOIL; p.soil = (uint8_t)LIVE.soil; }
  if (LIVE.light >= 0) { p.flags |= F_LIGHT; p.light = (uint8_t)(LIVE.light * 100); }
  if (LIVE.temp > -90) { p.flags |= F_TEMP; p.temp10 = (int16_t)(LIVE.temp * 10); }
  return radioStart() && esp_now_send(EVERYONE, (uint8_t*)&p, sizeof(p)) == ESP_OK;
}
static void sendAsleep() {  // woken by the clock: measure, send, sleep on. The screen stays dark
  wr(AXP, 0x12, (rd(AXP, 0x12) & 0xEF) | 0x41); wr(AXP, 0x82, 0xFF); delay(500);
  sensorsLoad(); for (int i = 0; i < 6; i++) { delay(505); sensorsRead(); }
  if (load(2) && !G.dead) { uint32_t t = now(); if (t > G.clock) { G.run((t - G.clock) / 86400.0f, realSeason()); G.clock = t; } }
  for (int i = 0; i < 3; i++) { sendPlant(wakeEvery); delay(40 + esp_random() % 80); }
  Serial.printf("ASLEEP sent %u failed %u soil %.0f\n", (unsigned)radioSent, (unsigned)radioFailed, LIVE.soil); Serial.flush();
  radioStop(); deepSleep(true);
}

static void finish();
static void notes() {
  char b[64]; Note n = G.note; G.note = N_NONE;
  switch (n) {
    case N_APHIDS: say(L_("Aphids! Shake the stick!"), true); play(T_APHID); break;
    case N_GONE: say(L_("The aphids left.")); play(T_GONE); break;
    case N_HEAT: say(L_("Heatwave! Shade or close the pores."), true); play(T_HEAT); break;
    case N_SEASON: snprintf(b, 64, G.season == 3 ? L_("Winter. The tree sleeps.") : G.season == 1 ? L_("Summer. Mind the water.") : G.season == 2 ? L_("Autumn. Save some sugar.") : L_("Spring! Time to grow."), 0); say(b); play(T_SEASON[G.season]); break;
    case N_ROOT: say(L_("A root! Plant it at 10 mm.")); play(T_ROOT); break;
    case N_STAGE: snprintf(b, 64, L_("You are a %s!"), L_(STAGE[G.stage])); say(b); play(T_STAGE); break;
    case N_GARDENER: say(L_("The gardener waters you.")); play(T_WATER); break;
    case N_WIN: play(T_WIN); finish(); save(); go(END); break;
    case N_DIED: play(T_DIE); save(); go(END); break;
    default: break;
  }
}
static void candidates(bool cut) {
  listN = 0; for (int i = 0; i < G.n; i++) if (cut ? (i > 0 && G.seg[i].alive) : (G.isBud(i) && G.seg[i].grown >= 1)) list_[listN++] = i;
  if (sel >= listN) sel = 0;
}
static const char* actName(int a) {
  static char b[20];
  switch (a) {
    case A_WATER: return L_("Water"); case A_FEED: return L_("Feed"); case A_GROW: return L_("Grow"); case A_CUT: return L_("Cut");
    case A_SUN: return G.sun ? L_("In sun") : L_("In shade"); case A_ENERGY: return L_(ENERGY[G.energy]); case A_PORES: return G.pores ? L_("Pores open") : L_("Pores shut");
    case A_SPEED: snprintf(b, 20, G.speed ? L_("Speed %dx") : L_("Paused"), 1 << (G.speed - 1 < 0 ? 0 : G.speed - 1)); return b;
  }
  return "";
}
static bool twin() { return G.mode == 2 && G.phase == TREE; }
static int realWarn() { return !twin() || LIVE.soil < 0 ? 0 : LIVE.soil < 20 ? 1 : LIVE.soil > 92 ? 2 : 0; }
static const char* actHint(int a) {
  static char b[24];
  if (twin() && a == A_WATER && LIVE.soil >= 0) { snprintf(b, 24, L_("Real soil: %d%%"), (int)LIVE.soil); return b; }
  if (twin() && a == A_SUN && LIVE.light >= 0) { snprintf(b, 24, L_("Real light: %d%%"), (int)(LIVE.light * 100)); return b; }
  switch (a) {
    case A_WATER: return G.soil > 70 ? L_("Soil is wet enough") : G.soil < 35 ? L_("The soil is dry!") : L_("Soil is fine");
    case A_FEED: if (G.fertCd) { snprintf(b, 24, L_("Again in %d days"), G.fertCd); return b; } return G.soilFood < 40 ? L_("Soil needs food") : L_("Soil has food");
    case A_GROW: if (G.season == 3) return L_("Asleep till spring"); snprintf(b, 24, L_("Branches %d of %d"), G.live(), G.branchCap()); return b;
    case A_CUT: return L_("Shape your tree"); case A_SUN: return L_("M5: move the pot"); case A_ENERGY: return G.lean() > .2f ? L_("Needs more roots") : G.lean() < -.2f ? L_("Needs more leaves") : L_("In balance: grows fast");
    case A_PORES: return G.pores ? L_("Shut saves water") : L_("Open makes sugar"); case A_SPEED: return L_("M5: change speed");
  }
  return "";
}
static bool allowed(int a) { return !(G.mode == 0 && (a == A_WATER || a == A_FEED || a == A_SUN)) && !(G.mode == 2 && a == A_SPEED); }

#include "lesson.h"
int lessonNow() { return lesson; }
static void lessonOff() { lesson = 0; }
static void battery(int x, int y); static void menu(int y, const char** items, int n, int first = 0); static void foot(const char* a, const char* b);
#include "shelf.h"
// Tilt while you pick a bud: the branch grows that way. Held straight, the tree picks for itself
static int fakeTilt = -999; static bool aiming(float& u, float& v) { if (!imuOk && fakeTilt == -999) return false; float a = fakeTilt != -999 ? fakeTilt / 100.0f : -accX; if (fabsf(a) < .15f) return false; a = constrain(a * 2.4f, -2.2f, 2.2f); u = sinf(a); v = cosf(a); return true; }
static void arcadeOpen(); static void arcadeA(); static void arcadeB(); static void arcadeLeave(); static void arcadeShake(); static void drawArcade(uint32_t ms);
static void battleOpen(int f = -1); static void battleLeave(); static void battleA(); static void battleB();
static void pressA() {
  char b[64]; if (lesson && lessonA()) return;
  switch (scr) {
    case TITLE: {
      int k = sel; play(T_OK);
      if (quicks && k-- == 0) { if (load(1)) { go(PLAY); return; } }
      if (reals && k-- == 0) { if (load(2)) { go(PLAY); return; } }
      if (k == 0) { go(PICK); return; }
      if (k == 1) { lessonStart(); return; }
      if (k == 2) { battleOpen(); return; }
      if (k == 3) { shelfOpen(); return; }
      if (k == 4) { arcadeOpen(); return; }
      back_ = TITLE; go(OPTS); break; }
    case BATTLE: battleA(); break;
    case GAMES: case ARCADE: arcadeA(); break;
    case SHELF: if (shelfAt < shelfN) { play(T_TREE[P.species]); go(VIEW); } else play(T_NO); break;
    case VIEW: play(T_OK);
      if (sel == 0) battleOpen(shelfAt); else if (sel == 1) { shelf[shelfAt].name = freeName(shelf[shelfAt].name); shelfSave(); } else if (sel == 2) { if (!sure) { sure = true; play(T_NO); } else { play(T_SNIP); shelfRemove(); } } else { go(SHELF); play(T_BACK); } break;
    case PICK: if (!isOpen(sel)) { play(T_NO); break; } act = sel; note[0] = 0; go(LEVEL); play(T_TREE[act]); break;
    case LEVEL:
      if (sel == 3) { go(PICK); play(T_BACK); break; }
      if (sel == 2 && reals && !sure) { sure = true; say(L_("A real tree lives here. Press M5 again to replace it."), true); play(T_NO); break; }
      G.start(act, sel, esp_random()); M = {esp_random() | 1, 0}; G.clock = 0; G.clock = now(); G.season = sel == 2 ? realSeason() : 0; act = 0; if (!allowed(act)) act = A_GROW; note[0] = 0;
      go(PLAY); play(T_START); if (G.mode == 2) say(L_("One day here is one real day.")); if (G.phase == JAR) act = 1; save(); break;
    case PLAY:
      if (G.phase == JAR) {
        if (act == 0) { G.cloth = min(100.0f, G.cloth + 30); play(T_MIST); dropAt = millis(); }
        else if (act == 1) { G.fridge = !G.fridge; play(G.fridge ? T_COLD : T_WARM); say(G.fridge ? L_("In the fridge. Winter!") : L_("In a warm, dark cupboard.")); }
        else if (G.rootMm < 10) { play(T_NO); say(G.rootMm > 0 ? L_("Wait for 10 mm of root.") : L_("No root yet.")); }
        else { bool bad = G.rootMm > 50; G.plantIt(); act = A_GROW; play(T_PLANT); say(bad ? L_("Roots were tangled. Some broke.") : L_("Planted! Now make it a tree."), bad); save(); }
        break;
      }
      switch (act) {
        case A_WATER: if (twin() && LIVE.soil >= 0) { play(T_OK); say(LIVE.soil < 35 ? L_("Go water your real plant!") : L_("Your real plant has enough water.")); break; } G.addWater(); play(T_WATER); dropAt = millis(); if (G.soil > 88) say(L_("Too wet! Roots can rot."), true); break;
        case A_FEED: if (G.feed()) { play(T_FEED); say(L_("Plant food added.")); } else { play(T_NO); say(L_("Too soon. It would burn.")); } break;
        case A_GROW: if (G.season == 3) { play(T_NO); say(L_("Asleep till spring.")); break; } go(BUDS); showBuds = true; candidates(false); for (int i = 0; i < listN; i++) if (!G.cantGrow(list_[i])) { sel = i; break; } play(T_AIM); if (!listN) { go(PLAY); say(L_("Still growing...")); } break;
        case A_CUT: go(CUTS); candidates(true); play(T_AIM); if (!listN) { go(PLAY); say(L_("Nothing to cut yet.")); } break;
        case A_SUN: if (twin() && LIVE.light >= 0) { play(T_OK); say(L_("Move your real plant instead.")); break; } G.sun = !G.sun; if (!G.sun) M.used |= U_SHADE; play(G.sun ? T_SUN : T_SHADE); break;
        case A_ENERGY: G.energy = (G.energy + 1) % 4; play(T_ENERGY[G.energy]); break;
        case A_PORES: G.pores = !G.pores; if (!G.pores) M.used |= U_PORES; play(G.pores ? T_OPEN : T_SHUT); break;
        case A_SPEED: G.speed = (G.speed + 1) % 4; play(T_SPEED[G.speed]); break;
      } break;
    case BUDS: { candidates(false); if (!listN) { go(PLAY); break; } int i = list_[sel], w = G.cantGrow(i);
      if (!w) { float u, v; if (aiming(u, v)) G.growTo(i, u * cosf(yaw), v, u * sinf(yaw)); else G.grow(i); play(T_GROW); save(); break; }
      play(T_NO); snprintf(b, 64, w == 4 ? L_("Trunk too weak. Grow wood.") : w == 5 ? L_("Needs %d sugar.") : w == 6 ? L_("Needs plant food.") : w == 3 ? L_("Asleep till spring.") : L_("Still growing..."), (int)ceilf(G.cost(i))); say(b); break; }
    case CUTS: candidates(true); if (listN) { M.used |= U_CUT; G.cut(list_[sel]); play(T_SNIP); say(L_("Snip!")); save(); } candidates(true); if (!listN) go(PLAY); break;
    case PAUSE:
      play(T_OK);
      if (sel == 0) go(PLAY); else if (sel == 1) { back_ = PAUSE; go(OPTS); } else { save(); go(TITLE); play(T_STOP); } break;
    case OPTS:
      play(T_OK);
      if (sel == 0) go(PLANT); else if (sel == 1) { soundOn = !soundOn; prefs.putBool("sound", soundOn); play(T_OK); }
      else if (sel == 2) { play(T_LAMP); bright = (bright + 1) % 3; prefs.putUChar("bright", bright); setBright(); }
      else if (sel == 3) { play(T_SWAP); swapRB = !swapRB; prefs.putBool("swap", swapRB); setOrder(); }
      else if (sel == 4) {
        if (!radioOn && (PINS[SE.soilPin] == 26 || PINS[SE.lightPin] == 26)) { play(T_NO); say(L_("Not with a sensor on G26. Use another pin.")); break; }
        radioOn = !radioOn; if (!testing) prefs.putBool("radio", radioOn); wakeEvery = radioOn ? ASLEEP_EVERY : 0;
        if (radioOn) { play(T_RADIO); if (!sendPlant(AWAKE_EVERY)) { say(L_("The radio did not start."), true); play(T_NO); } } else { play(T_SHUT); radioStop(); }
      }
      else if (sel == 5) { tipsOn = !tipsOn; prefs.putBool("tips", tipsOn); }
      else if (sel == 6) { dutch = !dutch; prefs.putBool("dutch", dutch); }
      else { go(back_); play(T_BACK); } break;
    case PLANT:
      play(T_OK);
      if (sel < 3) play(T_PIN);
      if (sel == 0) nextSoil(); else if (sel == 3 || sel == 4) { if (!SE.soilPin) { play(T_NO); say(L_("Pick a soil pin first.")); break; } (sel == 3 ? SE.dryMv : SE.wetMv) = soilMv; play(sel == 3 ? T_DRY : T_WET); say(abs(SE.wetMv - SE.dryMv) < 50 ? L_("Dry and wet are the same!") : sel == 3 ? L_("This is dry. Saved.") : L_("This is wet. Saved.")); }
      else if (sel == 1) nextLight(); else if (sel == 2) nextTemp(); else { go(OPTS); play(T_BACK); break; }
      if (!testing) sensorsSave(); if (sel < 3) sensorsApply(); break;
    case END: if (G.dead) go(TITLE); else { go(PLAY); say(L_("Keep growing!")); } play(T_OK); break;
  }
}
static void pressB() {
  if (scr == BATTLE) { battleB(); return; } if (scr >= GAMES) { arcadeB(); return; }
  if (lesson && lessonB()) return;
  play(T_TICK);
  switch (scr) {
    case TITLE: sel = (sel + 1) % (6 + reals + quicks); break;
    case SHELF: shelfAt = (shelfAt + 1) % shelfPages(); shelfShow(); break; case VIEW: sel = (sel + 1) % 4; sure = false; break;
    case PICK: sel = (sel + 1) % 6; showOff(sel); play(T_TREE[sel]); break;
    case LEVEL: sel = (sel + 1) % 4; note[0] = 0; sure = false; break;
    case PLAY: if (G.phase == JAR) act = (act + 1) % 3; else do act = (act + 1) % A_N; while (!allowed(act)); break;
    case BUDS: case CUTS: if (listN) sel = (sel + 1) % listN; break;
    case PAUSE: sel = (sel + 1) % 3; break; case OPTS: sel = (sel + 1) % 8; note[0] = 0; break; case PLANT: sel = (sel + 1) % 6; note[0] = 0; break;
    case END: if (!G.dead) { save(); shelfOpen(); } break;
  }
}
static void holdB() { if (scr == BATTLE) { battleLeave(); return; } if (scr >= GAMES) { arcadeLeave(); return; } play(scr == PLAY ? T_MENU : T_BACK); if (scr == PLAY) go(PAUSE); else if (scr == BUDS || scr == CUTS || scr == PAUSE) go(PLAY); else if (scr == OPTS) go(back_); else if (scr == PLANT) go(OPTS); else if (scr == PICK) go(TITLE); else if (scr == LEVEL) go(PICK); else if (scr == SHELF) go(TITLE); else if (scr == VIEW) { go(SHELF); shelfShow(); } }
static void shaken() { if (scr == ARCADE) { arcadeShake(); return; } if (scr <= LEVEL || scr >= PAUSE || !G.pests) return; G.pests = 0; G.leaves *= .97f; play(T_SHAKE); say(L_("Shaken off!")); if (lesson == LS_APHIDS) lessonNext(); }

static void menu(int y, const char** items, int n, int first) {
  for (int i = 0; i < n; i++) { bool on = i + first == sel; box(12, y + i * 17, W - 24, 15, on ? C(56, 92, 44) : PANEL); frame(12, y + i * 17, W - 24, 15, on ? LIME : C(60, 84, 54)); center(y + 4 + i * 17, items[i + first], on ? C(255, 255, 255) : INK); }
}
static void foot(const char* a, const char* b) { if (*a && *b && strlen(a) + strlen(b) > 20) snprintf(tooWide, 48, "%s %s", a, b); text(4, 230, a, SOFT); text(W - 4 - strlen(b) * 6, 230, b, SOFT); }

static int fakeBat = -1, fakeGyro = -1;
static void battery(int x, int y) {  // a green battery with the number inside, red when almost empty
  static float v = -1; static uint32_t at = 0; if (v < 0 || millis() - at > 2000) { at = millis(); int b = batteryPct(); v = v < 0 ? b : v + (b - v) * .2f; }
  int p = fakeBat >= 0 ? fakeBat : (int)(v + .5f); bool low = p < 20; uint16_t edge = low ? RED : LIME; char b[8]; snprintf(b, 8, "%d", p);
  box(x, y, 27, 11, C(8, 16, 8)); box(x + 2, y + 2, max(1, 23 * p / 100), 7, low ? C(170, 40, 28) : C(36, 140, 44)); frame(x, y, 27, 11, edge); box(x + 27, y + 3, 2, 5, edge);
  text(x + 14 - (int)strlen(b) * 3, y + 2, b, C(255, 255, 255));
}
static void scales(int x, int y, const Game& g, uint32_t ms) {  // roots on the left, leaves on the right, the needle shows which has too much
  float l = constrain(g.lean() / .6f, -1, 1); bool off = !g.balanced(); box(x, y, 50, 11, C(8, 16, 8)); frame(x, y, 50, 11, off ? C(255, 200, 70) : LIME);
  for (int i = 0; i < 3; i++) { box(x + 3 + i * 2, y + 3 + (i & 1), 1, 5 - (i & 1), C(190, 130, 80)); } box(x + 2, y + 2, 7, 1, C(190, 130, 80)); box(x + 42, y + 3, 4, 4, C(90, 200, 70)); px(x + 41, y + 5, C(90, 200, 70)); px(x + 46, y + 3, C(90, 200, 70)); px(x + 41, y + 7, C(140, 160, 90));
  box(x + 11, y + 5, 28, 1, C(70, 90, 66)); box(x + 20, y + 4, 10, 3, C(36, 140, 44)); int m = x + 25 + (int)(l * 13); box(m - 1, y + 2, 3, 7, off && ms / 300 % 2 ? RED : C(255, 255, 255));
}
static void bar(int h) { dim(0, 15, W, h); battery(W - 31, 16); }   // the dark strip behind a message; the battery stays above it
static int cut_(const char* s, int cols) { int n = strlen(s); if (n > cols) { n = cols; while (n > 1 && s[n] != ' ') n--; if (n <= 1) n = cols; } return n; }
static void tell(const char* s, uint16_t c) {  // a message in the dark strip; the first line stays clear of the battery
  int k = 0; for (const char* p = s; *p; k++) { p += cut_(p, k ? 21 : 16); while (*p == ' ') p++; }
  bar(k * 11 + 4); char l[24]; int y = 18; for (const char* p = s; *p; y += 11) { int n = cut_(p, y > 18 ? 21 : 16); memcpy(l, p, n); l[n] = 0; text(5, y, l, c); p += n; while (*p == ' ') p++; }
}
static void drawBattle(uint32_t ms); static void drawShelf(uint32_t ms); static void drawJudge(int y, const Game& g, uint32_t ms); static void drawLock(int x, int y); static void drawAim(uint32_t ms); static uint16_t medalInk(int m); static const char* medalName(int m); static void medal(int x, int y, int m);
static void draw(uint32_t ms) {
  if (scr == BATTLE) { drawBattle(ms); return; } if (scr >= GAMES) { drawArcade(ms); return; }
  barAt = dutch ? 37 : 31; char b[48]; bool show = scr <= LEVEL || (scr >= OPTS && back_ == TITLE); const Game& g = show ? P : G; float night = 0;
  if (!show && G.mode == 2 && clockOk) { Cal c = calOf(now()); float h = c.hh + c.mm / 60.0f, up = 6.5f + 1.7f * cosf((c.m - .5f) / 12 * 6.283f), dn = 19 - 2.4f * cosf((c.m - .5f) / 12 * 6.283f); night = constrain(max(up - h, h - dn) + .5f, 0, 1); }
  Look L = {night, g.hot ? 1.0f : 0.0f, g.phase == JAR ? false : g.sun}; float k = (L.sun ? 1 : .78f) * (1 - night * .55f);
  backdrop(g, L, ms, k);
  if (scr != OPTS && scr != PLANT) battery(W - 31, scr == TITLE ? 41 : 16);   // over the sky, behind everything else
  if (g.phase == TREE && g.season == 3) for (int i = 0; i < 24; i++) { uint32_t t = ms / 40 + hash(i) % 150; int y = t % 128; if (y > 14) px((hash(i * 3) + t / 9) % W, y, C(240, 246, 255)); }
  if (g.phase == JAR) jar(g, g.fridge ? .8f : .62f, ms);
  else { cy_ = cosf(yaw); sy_ = sinf(yaw); moss(g, k); tree(g, k, ms, 0); if (scr == CUTS && listN) highlight(G, list_[sel], ms); if (scr == BUDS) drawAim(ms); }
  if (dropAt && ms - dropAt < 900) for (int i = 0; i < 22; i++) { int y = 40 + (hash(i * 5) % 60) + (ms - dropAt) * .11f; if (y < SOIL + 4) box(CX - 34 + hash(i) % 68, y, 1, 4, C(130, 200, 255)); }
  if (g.phase == TREE && g.season == 2 && g.sp().leaf != 2 && g.leaves > 1) for (int i = 0; i < 5; i++) { uint32_t t = ms / 24 + i * 997; int y = 50 + t % 110; const uint8_t* c = i & 1 ? g.sp().fallA : g.sp().fallB; box(CX - 45 + hash(i + t / 110 * 7) % 90 + 5 * sinf(t * .08f), y, 2, 2, C(c[0] * k, c[1] * k, c[2] * k)); }

  if (scr == OPTS || scr == PLANT) {
    dim(0, 0, W, H); dim(0, 0, W, H); battery(W - 31, 1);
    if (scr == OPTS) { center(14, L_("Options"), LIME, 2); const char* it[8] = {L_("My real plant"), soundOn ? L_("Sound: on") : L_("Sound: off"), bright == 0 ? L_("Light: low") : bright == 1 ? L_("Light: middle") : L_("Light: high"), L_("Swap red and blue"), radioOn ? L_("Plant radio: on") : L_("Plant radio: off"), tipsOn ? L_("Tips: on") : L_("Tips: off"), L_("Language: English"), L_("Back")}; menu(34, it, 8);
      if (note[0] && ms - noteAt < 3000) wrap(6, 176, 21, note, RED); else if (sel == 4) { wrap(6, 176, 21, L_("Sends your plant to the plant board on a Cardputer."), INK); if (radioOn) { snprintf(b, 48, L_("Sent %u"), (unsigned)radioSent); text(6, 212, b, LIME); } }
      else if (sel == 0) wrap(6, 176, 21, L_("Hook up a soil meter and your tree lives like your own plant."), INK); if (sel == 5) wrap(6, 176, 21, L_("Tells you what your tree needs."), INK); if (sel == 3) wrap(6, 176, 21, L_("Only if the pot is not blue."), INK); foot(L_("M5: ok"), L_("B: next")); return; }
    center(6, L_("My real plant"), LIME); char t[3][24]; snprintf(t[0], 24, L_("Soil: %s"), PIN_NAME[SE.soilPin]); snprintf(t[1], 24, L_("Light: %s"), PIN_NAME[SE.lightPin]); snprintf(t[2], 24, L_("Temp: %s"), L_(TEMP_NAME[SE.tempAt]));
    const char* it[6] = {t[0], t[1], t[2], L_("This is dry"), L_("This is wet"), L_("Back")}; menu(20, it, 6);
    int y = 126; if (SE.soilPin) { snprintf(b, 48, L_("Soil %d%%  %d mV"), (int)soilPct(), soilMv); text(6, y, b, C(120, 200, 240)); y += 11; } if (SE.lightPin) { snprintf(b, 48, L_("Light %d%%  %d mV"), (int)lightPct(), lightMv); text(6, y, b, C(255, 220, 90)); y += 11; }
    if (SE.tempAt) { if (realTemp > -90) snprintf(b, 48, L_("Temp %.1f C"), realTemp); else strcpy(b, L_("Temp: none found")); text(6, y, b, realTemp > -90 ? C(255, 160, 110) : RED); y += 11; }
    const char* h = note[0] && ms - noteAt < 2500 ? note : sel == 0 ? (SE.soilPin ? L_("Signal wire to this pin. Max 3.3 volt!") : L_("Press M5 to pick the soil meter's pin.")) : sel == 1 ? L_("Light sensor. Signal max 3.3 volt!") : sel == 2 ? L_("M5 ENV unit in the cable port, or ENV hat.") : sel == 3 ? L_("Put the meter in dry soil, wait, press M5.") : sel == 4 ? L_("Water the plant, wait, press M5.") : L_("Steers your Real time tree.");
    wrap(6, 176, 21, h, INK); foot(L_("M5: ok"), L_("B: next")); return; }
  box(0, 172, W, 68, PANEL); box(0, 171, W, 1, C(70, 100, 60));
  if (scr == SHELF || scr == VIEW) { drawShelf(ms); return; }
  if (scr == TITLE) {
    dim(0, 8, W, 30); center(12, L_("Tiny Tree"), LIME, 2); const char* it[8]; int n = 0;
    if (quicks) it[n++] = L_("Keep growing"); if (reals) it[n++] = L_("My real tree"); it[n++] = L_("New tree"); it[n++] = L_("Learn to play"); it[n++] = L_("Tree battle"); it[n++] = L_("Shelf and goals"); it[n++] = L_("Games"); it[n++] = L_("Options");
    int show_ = 3, first = constrain(sel - 2, 0, n - show_), y0 = 182;   /* three at a time, it scrolls */ if (y0 < 172) box(0, y0 - 3, W, 175 - y0, PANEL); menu(y0, it, show_, first); for (int i = 0; i < 4; i++) { if (first) box(67 - i, y0 - 6 + i, 1 + i * 2, 1, LIME); if (first + show_ < n) box(64 + i, 234 + i, 7 - i * 2, 1, LIME); } return; }
  if (scr == PICK) { dim(0, 0, W, 14); center(4, L_("Pick your tree"), INK); center(178, L_(SP[sel].name), LIME, 2); if (!isOpen(sel)) { dim(0, 14, W, 158); drawLock(W / 2 - 11, 74); center(200, L_("First make a bonsai"), INK); snprintf(b, 48, L_("of the %s"), L_(SP[sel - 2].name)); center(212, b, C(255, 226, 120)); foot(L_("Locked"), L_("B: next")); return; }
    center(200, L_(SP[sel].good), INK); center(212, L_(SP[sel].bad), SOFT); foot(L_("M5: this one"), L_("B: next")); return; }
  if (scr == LEVEL) { dim(0, 0, W, 14); center(4, L_("How hard?"), INK); const char* it[4] = {L_("Easy: with gardener"), L_("Normal: only you"), L_("Real time"), L_("Back")}; box(0, 148, W, 24, PANEL); menu(154, it, 4);
    if (note[0]) { dim(0, 60, W, 40); wrap(6, 64, 21, note, RED); } else if (sel == 0) { dim(0, 60, W, 15); center(64, L_("The gardener helps you"), INK); } else if (sel == 2) { dim(0, 60, W, 26); center(64, L_("One day = one real day"), INK); center(75, L_("Even while it's off"), INK); } foot(L_("M5: ok"), L_("B: next")); return; }

  // top line
  dim(0, 0, W, 13);
  if (G.phase == JAR) snprintf(b, 48, L_("Jar, day %d"), (int)G.day + 1);
  else if (G.mode == 2) { if (clockOk) { Cal c = calOf(now()); snprintf(b, 48, L_("Day %d  %02d:%02d"), (int)G.day + 1, c.hh, c.mm); } else snprintf(b, 48, L_("Day %d"), (int)G.day + 1); }
  else snprintf(b, 48, "%s %d", L_(SEASONS[G.season]), (int)G.day % 30 + 1);
  text(3, 3, b, INK);
  if (G.phase == TREE) { snprintf(b, 48, "%d%%", (int)ceilf(G.health)); int x = W - 3 - strlen(b) * 6; bool bad = G.cause && !G.dead; uint16_t c = bad && ms / 300 % 2 ? C(255, 255, 255) : G.health < 40 ? RED : C(255, 110, 120); text(x, 3, b, c); x -= 9; box(x, 4, 3, 3, c); box(x + 4, 4, 3, 3, c); box(x, 6, 7, 2, c); box(x + 1, 8, 5, 1, c); box(x + 2, 9, 3, 1, c); px(x + 3, 10, c); }
  else { snprintf(b, 48, L_("%d seeds"), G.seeds); text(W - 3 - strlen(b) * 6, 3, b, INK); }
  int tipAct = -1; const char* tip = tipsOn && !lesson && scr == PLAY ? tipFor(G, tipAct) : nullptr; int help = lesson ? (lessonRead() ? 1 : lesson == LS_APHIDS ? 0 : lesson == LS_B || act != lessonAct() ? 2 : 1) : tip ? (act == tipAct ? 1 : 2) : 0;   // which button to press now
  bool warn = G.cause && !G.dead && G.phase == TREE; int real = realWarn();
  if (scr != END && scr != PAUSE) {
    if (lesson) { tell(L_(LESSON[lesson]), C(255, 226, 120)); if (lesson == LS_SCALE) scales(4, 70, G, ms); }
    else if (note[0] && ms - noteAt < 4200) tell(note, noteBad ? RED : C(255, 226, 120));
    else if (G.phase == JAR) { const Species& s = G.sp(); bool cold = G.warmDays >= s.warm && G.coldDays < s.cold;
      const char* t = cold && !G.fridge ? (act == 1 ? L_("1. Needs winter first. Press M5 for the fridge!") : L_("1. Needs winter first. Press B: fridge.")) : cold ? L_("1. Winter in the fridge. Keep the cloth damp.") : G.fridge ? (act == 1 ? L_("2. Winter is over! Press M5 for warmth.") : L_("2. Winter is over! Press B: warmth.")) : G.rootMm > 50 ? L_("Too long! Plant it now.") : G.rootMm >= 10 ? (act == 2 ? L_("3. Ready! Press M5 to plant it.") : L_("3. Ready! Press B: Plant it.")) : G.rootMm > 0 ? L_("A root! Wait for 10 mm.") : L_("2. Warm and dark. Wait for a root.");
      bool todo = (cold != G.fridge) || G.rootMm >= 10; tell(t, todo && ms / 400 % 2 ? LIME : C(255, 226, 120)); }
    else if (real) { tell(real == 1 ? L_("Your real plant is thirsty!") : L_("Your real plant is too wet!"), RED); }
    else if (warn) { tell(G.cause == 3 ? L_("Too wet! Stop water.") : G.cause == 2 ? L_("Thirsty! Water me.") : G.cause == 1 ? L_("Starving! More light.") : L_("Hungry! Feed me."), RED); }
    else if (tip && ms / 1000 % 9 < 6) { snprintf(b, 48, act == tipAct ? L_("%s: press M5") : L_("%s: press B"), L_(tip)); tell(b, LIME); }
    else if (scr == BUDS && ms - lastInput > 1200 && ms / 1000 % 9 < 4) tell(L_("Tilt to aim the branch"), LIME);
    else if (scr == PLAY && G.phase == TREE && !G.dead && !tipsOn && fabsf(G.lean()) > .35f && ms / 1000 % 14 < 4) { tell(G.lean() > 0 ? L_("Too many leaves!") : L_("Too many roots!"), C(255, 226, 120)); }
    else if (G.phase == TREE && !G.dead) scales(4, 16, G, ms);   // only when there is nothing to read
  }
  if (scr == PAUSE) { const char* it[3] = {L_("Keep growing"), L_("Options"), L_("Save and stop")}; dim(0, 30, W, G.phase == TREE ? 106 : 100); center(42, L_("Paused"), LIME, 2); menu(70, it, 3);
    if (G.phase == TREE) { center(124, L_("Power button: sleep"), SOFT); center(177, L_("The judge looks:"), INK); drawJudge(189, G, ms); foot(L_("M5: ok"), L_("B: next")); return; }
    snprintf(b, 48, L_("Battery %d%%"), batteryPct()); center(180, b, INK); snprintf(b, 48, "%s, %s", L_(G.sp().name), L_(MODES[G.mode])); center(194, b, SOFT); center(208, L_("Power button: sleep"), SOFT); foot(L_("M5: ok"), L_("B: next")); return; }
  if (scr == END) { dim(0, 20, W, G.dead ? 58 : 74);
    if (G.dead) { center(26, L_("Your tree died"), RED); wrap(6, 42, 21, L_(CAUSE[G.cause]), INK); snprintf(b, 48, L_("It lived %d days."), (int)G.day); center(180, b, INK); }
    else { Judged q = judge(G); int m = medalOf(q.total); center(26, L_("BONSAI!"), LIME, 2); snprintf(b, 48, L_("The judge says %d"), q.total); center(50, b, INK); const char* n = medalName(m); center(63, n, medalInk(m)); if (m) { int x = (W - (int)strlen(n) * 6) / 2; medal(x - 12, 64, m); medal(W - x + 5, 64, m); }
      center(76, shelfFull ? L_("Your shelf is full") : L_("On your shelf now"), SOFT); int k = 0, all = !!freshTree; for (int i = 0; i < GO_N; i++) all += fresh >> i & 1; all = min(all, 6); if (all) dim(0, 94, W, all * 11 + 4); if (freshTree) { snprintf(b, 48, L_("New tree: %s"), L_(SP[freshTree].name)); center(97 + k++ * 11, b, C(255, 226, 120)); }
      for (int i = 0; i < GO_N && k < 6; i++) if (fresh >> i & 1) center(97 + k++ * 11, L_(GOAL[i]), LIME); drawJudge(178, G, ms); }
    foot(G.dead ? L_("M5: start again") : L_("M5: next"), G.dead ? "" : L_("B: shelf")); return; }

  if (G.phase == JAR) {
    bar(3, 176, L_("Cloth"), G.cloth / 100, C(90, 170, 255), G.cloth < SP[G.species].dry + 8, ms); const Species& s = G.sp();
    if (G.warmDays < s.warm) snprintf(b, 48, L_("Warm %d%%"), (int)(G.warmDays / s.warm * 100)); else if (G.coldDays < s.cold) snprintf(b, 48, L_("Cold %d%%"), (int)(G.coldDays / s.cold * 100)); else if (G.rootMm > 0) snprintf(b, 48, L_("Root %dmm"), (int)G.rootMm); else snprintf(b, 48, L_("Warmth %d%%"), (int)(G.heat / s.warmth * 100));
    text(71, 176, b, G.rootMm >= 10 ? LIME : INK);
    center(198, act == 0 ? L_("Mist") : act == 1 ? (G.fridge ? L_("To warmth") : L_("To fridge")) : L_("Plant it"), LIME, 2);
    center(217, act == 0 ? (G.cloth > 85 ? L_("Very wet: mold risk") : G.cloth < 35 ? L_("The cloth is dry") : L_("The cloth is damp")) : act == 1 ? (G.warmDays < s.warm ? L_("Wants warmth first") : G.coldDays < s.cold ? L_("Wants a cold winter") : L_("Wants warmth now")) : G.rootMm < 10 ? L_("Not ready") : L_("Ready!"), SOFT);
    foot(L_("M5: do"), L_("B: next")); return; }
  bar(3, 175, L_("Sugar"), G.sugar / G.sugarCap(), C(255, 206, 60), G.sugar < 3, ms); bar(70, 175, L_("Water"), G.water / 100, C(84, 168, 255), G.water < 18, ms);
  bar(3, 186, L_("Food"), G.food / 100, C(190, 120, 235), G.food < 6, ms); bar(70, 186, twin() && LIVE.soil >= 0 ? L_("Real") : L_("Soil"), G.soil / 100, G.soil > 85 ? RED : C(120, 190, 220), G.soil < 25 || G.soil > 86, ms);
  if (scr == BUDS) { int i = listN ? list_[sel] : 0, w = G.cantGrow(i); center(200, L_("New branch"), w ? SOFT : LIME, 2); snprintf(b, 48, L_("Costs %d sugar"), (int)ceilf(G.cost(i))); center(218, w == 4 ? L_("Trunk too weak") : w == 2 ? L_("Still growing") : w == 6 ? L_("Needs plant food") : b, w ? RED : INK); foot(L_("M5: grow"), L_("B: next/hold")); return; }
  if (scr == CUTS) { center(200, L_("Cut this?"), RED, 2); foot(L_("M5: snip"), L_("B: next/hold")); return; }
  center(200, actName(act), LIME, 2); center(218, actHint(act), INK);
  bool on = ms / 350 % 2; const char *fa = lesson && lessonRead() ? L_("M5: next") : L_("M5: do"), *fb = L_("B: next"); text(4, 230, fa, help == 1 && on ? C(255, 255, 255) : help == 1 ? LIME : SOFT); text(W - 4 - strlen(fb) * 6, 230, fb, help == 2 && on ? C(255, 255, 255) : help == 2 ? LIME : SOFT);
}

static void drawAim(uint32_t ms) {   // the new branch, as you would get it
  float u, v; if (!listN || G.cantGrow(list_[sel]) || !aiming(u, v)) return; int i = list_[sel]; const Seg& s = G.seg[i]; float x, y, z, sx, sy, d; G.base(i, x, y, z); proj(x + s.dx, y + s.dy, z + s.dz, sx, sy, d); float n = 150 * zoom * .15f * powf(.85f, s.depth + 1);
  for (int t = 0; t <= (int)n; t++) box(sx + u * t - 1, sy - v * t - 1, 3, 3, ms / 150 % 2 ? C(200, 255, 150) : C(150, 255, 80)); ell(sx + u * n, sy - v * n, 4, 3, 130, 230, 90, .5f); for (int t = n + 6; t < n + 18; t += 4) box(sx + u * t, sy - v * t, 2, 2, C(255, 255, 255));
}
#include "battle.h"
#include "arcade.h"

// ---- cable commands, used to test the game on the real thing
static void dump() { static const char* X = "0123456789abcdef"; char l[W * 4 + 1]; Serial.println("IMG"); for (int y = 0; y < H; y++) { for (int x = 0; x < W; x++) { uint16_t c = fb[y * W + x]; c = c >> 8 | c << 8; for (int q = 0; q < 4; q++) l[x * 4 + q] = X[c >> (12 - q * 4) & 15]; } l[W * 4] = 0; Serial.println(l); } Serial.println("END"); }
static void balance(int runs) {
  static Game t;
  for (int m = 0; m < 3; m++) for (int s = 0; s < 6; s++) { int won = 0, died = 0, lz = 0, first = 0, sc = 0; float dd = 0;
    for (int r = 0; r < runs; r++) { t.start(s, m, 991 + r * 7919 + s * 13); if (t.phase == JAR) t.plantIt(); int days = t.yearLen() + 40;
      for (int d = 0; d < days && !t.dead && !t.won; d++) { botDay(t); t.run(1, (int)(d / 91.3f) % 4); if (r == 0 && t.stage > first) first = t.stage; } won += t.won; died += t.dead; dd += t.day; sc += t.score();
      t.start(s, m, 991 + r * 7919 + s * 13); if (t.phase == JAR) t.plantIt(); for (int d = 0; d < 400 && !t.dead; d++) t.run(1, (int)(d / 91.3f) % 4); lz += (int)t.day; }
    Serial.printf("BAL %s %s: won %d/%d died %d, day %.0f, score %d; never touched: lives %d days\n", MODES[m], SP[s].name, won, runs, died, dd / runs, sc / runs, lz / runs); }
  static const char* PL[5] = {"watch the balance", "always balanced", "always roots", "always leaves", "always wood"};
  for (int p = -1; p < 4; p++) { int won = 0, died = 0, sc = 0, n = 0; float ro = 0, le = 0, wo = 0; for (int s = 0; s < 6; s++) for (int r = 0; r < runs; r++) { t.start(s, 1, 991 + r * 7919 + s * 13); t.plantIt(); for (int d = 0; d < 160 && !t.dead && !t.won; d++) { botDay(t, p); t.run(1, 0); } won += t.won; died += t.dead; sc += t.score(); ro += t.roots; le += t.leaves; wo += t.wood; n++; }
    Serial.printf("PLAN %s: won %d/%d died %d score %d roots %.1f leaves %.1f wood %.1f\n", PL[p + 1], won, n, died, sc / n, ro / n, le / n, wo / n); }
  Serial.println("BALDONE");
}
static void tipTest(int runs) {   // does a player who only follows the tips win?
  static Game t; for (int m = 0; m < 3; m++) for (int s = 0; s < 6; s++) { int won = 0, died = 0, sc = 0; float dd = 0; for (int r = 0; r < runs; r++) { t.start(s, m, 501 + r * 7919 + s * 13); if (t.phase == JAR) t.plantIt(); for (int d = 0; d < t.yearLen() + 80 && !t.dead && !t.won; d++) { followTips(t); if (t.pests > 1) t.pests = 1; t.run(1, (int)(d / 91.3f) % 4); } won += t.won; died += t.dead; sc += t.score(); dd += t.day; }
    Serial.printf("TIPS %s %s: won %d/%d died %d, day %.0f, score %d\n", MODES[m], SP[s].name, won, runs, died, dd / runs, sc / runs); }
  Serial.println("TIPDONE");
}
static void cable() {
  static char l[40]; static int n = 0;
  while (Serial.available()) { char c = Serial.read(); if (c != '\n') { if (n < 39 && c != '\r') l[n++] = c; continue; } l[n] = 0; n = 0; lastInput = millis();
    switch (l[0]) {
      case 'a': pressA(); break; case 'b': pressB(); break; case 'B': holdB(); break; case 'k': shaken(); break; case 's': dump(); break;
      case 'u': { uint32_t bd = strtoul(l + 1, 0, 10); Serial.flush(); Serial.updateBaudRate(bd); delay(50); break; }
      case 'q': testing = l[1] == '1'; break;     // tests never touch the saves
      case 'c': clockSet(strtoul(l + 1, 0, 10)); break;
      case 'j': clockSkew = strtoul(l + 1, 0, 10); break;
      case 'x': for (int d = atoi(l + 1); d > 0 && !G.dead && !G.won; d--) { if (G.phase == JAR) { G.cloth = 60; G.fridge = G.warmDays >= G.sp().warm && G.coldDays < G.sp().cold; G.jar(1); if (G.rootMm >= 12) { G.plantIt(); act = A_GROW; } } else { botDay(G); G.run(1, realSeason()); } notes(); } break;
      case 'n': for (int d = atoi(l + 1); d > 0 && !G.dead; d--) { G.run(1, realSeason()); notes(); } break;
      case 'm': fakeMv = atoi(l + 1); break;
      case 'g': { int g = PINS[SE.soilPin]; if (g == 32 || g == 33) { gpio_pullup_dis((gpio_num_t)g); gpio_pulldown_dis((gpio_num_t)g); if (l[1] == '1') gpio_pullup_en((gpio_num_t)g); else gpio_pulldown_en((gpio_num_t)g); } break; }
      case 'v': Serial.printf("SENS soil %s %d mV %.0f%% light %s %d mV temp %.1f live %.0f %.2f dry %d wet %d\n", PIN_NAME[SE.soilPin], soilMv, soilPct(), PIN_NAME[SE.lightPin], lightMv, realTemp, LIVE.soil, LIVE.light, SE.dryMv, SE.wetMv); break;
      case 'o': Serial.printf("SOUND %d Hz %s\n", tune ? (int)ledcReadFreq(PIN_BUZZ) : 0, tune ? "playing" : "quiet"); break;
      case 'i': fakeBat = l[1] ? atoi(l + 1) : -1; break;
      case 'W': battleTest(); break;
      case 'V': ghostOn = atoi(l + 1); break;
      case 'C': battleMove(M_SPECIAL); break;
      case 'h': fakeGyro = l[1] ? atoi(l + 1) : -1; break;
      case 'D': Serial.printf("DUEL step %d state %d round %d hp %d/%d vs %d/%d charge %d power %d gyro %.0f rivals %d air %d ghost %d/%d\n", step_, D.state, D.round, D.a.hp, D.a.maxhp, D.b.hp, D.b.maxhp, D.a.charge, power, gyro, rivalN, radioUp, ghost.a.hp, ghost.b.hp); break;
      case 'A': fakeTilt = l[1] ? atoi(l + 1) : -999; break;
      case 'E': fakeY = l[1] ? atoi(l + 1) : -999; break; case 'L': fakeLoud = l[1] ? atoi(l + 1) : -1; break; case 'P': fakeWire = l[1] ? atoi(l + 1) : -1; break; case 'F': fakeTouch = l[1] ? atoi(l + 1) : -1; break; case 'R': fakeRssi = atoi(l + 1); break; case 'H': downAt[l[1] == 'b'] = millis(); break;
      case 'K': arcadeTest(); break; case 'N': { int k = 0, m = 0; for (char* q = strtok(l + 1, " "); q; q = strtok(nullptr, " ")) (k++ ? m : ga) = atoi(q); arcadeOpen(); sel = ga; arcadeA(); if (m) arcadeA(); break; }
      case 'U': Serial.printf("GAME %d state %d points %d lives %d level %d t %.1f loud %.2f quiet %.0f mic %d touch %d %d base %.0f %.0f wire %d tilt %.2f %.2f seq %d/%d next %d watch %d ball %.0f %.0f bal %.0f gate %.0f %.0f near %.2f won %d-%d fps %.0f heap %u\n", ga, gs, points, lives, level_, gt, loud, quiet, micOn, ga == GA_FRUIT ? feel(0) : 0, ga == GA_FRUIT ? feel(1) : 0, touchBase[0], touchBase[1], wireNow, tiltX, tiltY, seqAt, seqN, seq_[seqAt & 63], watching, bx, by, balY, gate[0].x, gate[0].y, near_, won_[0], won_[1], fps, (unsigned)ESP.getFreeHeap()); break;
      case 'w': G.won = true; G.note = N_WIN; break;
      case 'Y': for (int i = 0; i < atoi(l + 1) && testing; i++) { makeTree(G, i % 6, i * 7 + 1, 7, 12, 6, 16); G.won = true; G.mode = 1; G.day = 120 + i; M = {1000u + i, 15}; shelve(); checkGoals(); } G.magic = 0; go(TITLE); break;
      case 'J': { static Game t; for (int i = 0; i < 12; i++) { makeTree(t, i % 6, i * 7 + 1, 7, 12, 6, 10 + i); Judged j = judge(t); Serial.printf("J %d %d %.3f %.3f %.3f %.3f %.3f\n", i, j.total, j.outline, j.balance, j.space, j.lean, j.low); } break; }
      case 'Z': { nvs_stats_t st = {}; nvs_get_stats(nullptr, &st); Serial.printf("STORE free %u of %u, shelf %d x %u, goals %x beat %x, saves q%d r%d, scr %d live %d at %d\n", (unsigned)st.free_entries, (unsigned)st.total_entries, shelfN, (unsigned)sizeof(Kept), goals, beat, quicks, reals, scr, G.live(), shelfAt); if (G.n) { int q = G.n - 1; const Seg& k = G.seg[q]; float a, b, c, d, e, f; proj(0, 0, 0, a, b, c); proj(k.dx, k.dy, k.dz, d, e, f); Serial.printf("LAST %.2f\n", atan2f(b - e, d - a)); } break; }
      case 'e': G.pests = 6; G.note = N_APHIDS; break;
      case 'l': dutch = l[1] != 'e'; break;
      case 'T': tipTest(max(1, atoi(l + 1))); break;
      case 'X': Serial.printf("WIDE %s\n", tooWide); tooWide[0] = 0; break;
      case 't': balance(max(1, atoi(l + 1))); break;
      case 'y': { save(); bool q = testing; testing = false; Game a = G; prefs.putBytes("test", &a, sizeof(a)); Game b2; prefs.getBytes("test", &b2, sizeof(b2)); prefs.remove("test"); Serial.printf("SAVE %s %u bytes\n", memcmp(&a, &b2, sizeof(a)) ? "BAD" : "ok", (unsigned)sizeof(a)); testing = q; break; }
      case 'z': testEvery = atoi(l + 1); if (testEvery) wakeEvery = testEvery; Serial.println("SLEEP"); Serial.flush(); save(); radioStop(); deepSleep(); break;
      case 'r': Serial.printf("RADIO on %d up %d sent %u failed %u seq %u size %u\n", radioOn, radioUp, (unsigned)radioSent, (unsigned)radioFailed, seq, (unsigned)sizeof(Packet)); break;
      case 'p': { uint32_t t = 0; bool ok = clockRead(t); Cal k = calOf(t); Serial.printf("scr %d act %d sel %d phase %d mode %d %s day %.2f season %d dead %d won %d cause %d | health %.0f sugar %.0f water %.0f food %.0f soil %.0f sfood %.0f | roots %.1f leaves %.1f wood %.1f branches %d/%d | fps %.0f heap %u | imu %d %.2f %.2f %.2f jolt %.2f | bat %.2fV usb %d | clock %d %d-%02d-%02d %02d:%02d:%02d | A %d B %d\n",
        scr, act, sel, G.phase, G.mode, G.sp().name, G.day, G.season, G.dead, G.won, G.cause, G.health, G.sugar, G.water, G.food, G.soil, G.soilFood, G.roots, G.leaves, G.wood, G.live(), G.branchCap(), fps, (unsigned)ESP.getFreeHeap(), imuOk, accX, accY, accZ, jolt, batteryV(), onUsb(), ok, k.y, k.m, k.d, k.hh, k.mm, k.ss, digitalRead(PIN_A), digitalRead(PIN_B)); break; }
    } }
}

// The buttons are watched by the other half of the chip, so a quick press is never missed.
static QueueHandle_t keys;
static void watch(void*) {
  int aLow = 0, bLow = 0; bool aOn = false, bOn = false, held = false; uint32_t bAt = 0; char ev;
  for (;; vTaskDelay(pdMS_TO_TICKS(5))) {
    aLow = digitalRead(PIN_A) ? 0 : aLow + 1; bLow = digitalRead(PIN_B) ? 0 : bLow + 1;
    if (aLow >= 3 && !aOn) { aOn = true; downAt[0] = millis(); ev = 'a'; xQueueSend(keys, &ev, 0); } if (!aLow) aOn = false;
    if (bLow >= 3 && !bOn) { bOn = true; held = false; bAt = millis(); downAt[1] = bAt; }
    if (bOn && !held && millis() - bAt > 550) { held = true; ev = 'B'; xQueueSend(keys, &ev, 0); }
    if (!bLow && bOn) { bOn = false; if (!held) { ev = 'b'; xQueueSend(keys, &ev, 0); } }
  }
}

void setup() {
  Serial.setRxBufferSize(512); Serial.setTxBufferSize(2048); Serial.begin(115200);
  pinMode(PIN_A, INPUT); pinMode(PIN_B, INPUT); pinMode(PIN_LED, OUTPUT); digitalWrite(PIN_LED, HIGH);
  Wire.begin(21, 22, 400000);
  prefs.begin("tinytree"); radioOn = prefs.getBool("radio", false); wakeEvery = radioOn ? ASLEEP_EVERY : 0; if (testEvery) { radioOn = true; wakeEvery = testEvery; }
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER && radioOn) sendAsleep();
  powerInit(); testEvery = 0;
  soundOn = prefs.getBool("sound", true); dutch = prefs.getBool("dutch", true); tipsOn = prefs.getBool("tips", true); bright = prefs.getUChar("bright", 2); swapRB = prefs.getBool("swap", false);
  fb = (uint16_t*)malloc(FB_BYTES); screenInit(); memset(fb, 0, FB_BYTES); push(); setBright(); imuInit(); soundInit(); sensorsLoad(); shelfLoad(); for (int m = 1; m <= 2; m++) if (load(m) && G.won) beaten(G.species, false); G.magic = 0;
  showOff(1); go(TITLE);
  int last = prefs.getInt("last", -1); if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0 && last > 0 && load(last)) go(PLAY);
  while (digitalRead(PIN_A) == LOW) delay(5);   // the press that woke it is not a move
  keys = xQueueCreate(8, 1); xTaskCreatePinnedToCore(watch, "keys", 2048, nullptr, 2, nullptr, 0);
  play(scr == PLAY ? T_WAKE : T_START);
  Serial.println("TINYTREE ready"); lastInput = millis();
}
static void toSleep() { if (scr == ARCADE) arcadeQuit(); save(); if (radioOn) { sendPlant(wakeEvery); delay(60); radioStop(); } prefs.putInt("last", scr >= PLAY && !(scr >= OPTS && back_ == TITLE) && !G.dead && !lesson ? (G.mode == 2 ? 2 : 1) : -1); deepSleep(); }

void loop() {
  static uint32_t prev = millis(), slow = 0; static bool shook = false;
  uint32_t ms = millis(); float dt = min(.2f, (ms - prev) / 1000.0f); prev = ms; fps = fps * .95f + (dt > 0 ? 1 / dt : 0) * .05f;
  char ev; while (xQueueReceive(keys, &ev, 0)) { lastInput = ms; if (ev == 'a') pressA(); else if (ev == 'b') pressB(); else holdB(); }
  airBusy = radioUp; cable(); imuRead(); if (fakeGyro >= 0) gyro = fakeGyro; soundTick(); if (!(scr == ARCADE && gs == GS_RUN && (ga == GA_WIRE || ga == GA_FRUIT))) sensorsRead();   // those games need the pins of the meters
  if (scr == BATTLE) { if (powerPressed()) { if (step_ == B_LOBBY || step_ == B_END) { airClose(); toSleep(); } else { lastInput = ms; battleMove(M_SPECIAL); } } battleTick(ms, dt); }
  if (scr == ARCADE) arcadeTick(ms, dt);
  if (jolt > .55f) { if (!shook) shaken(); shook = true; lastInput = ms; } else if (jolt < .2f) shook = false;

  if (scr >= PLAY && scr < PAUSE && !G.dead) {
    if (lesson) lessonTick(dt);
    else if (G.phase == JAR) G.jar(dt * 2.6f);
    else if (G.mode == 2) { if (ms - slow > 1000) { slow = ms; uint32_t t = now(); if (t > G.clock) { float away = (t - G.clock) / 86400.0f; LIVE.on = away < .01f; G.run(away, realSeason()); LIVE.on = false; G.clock = t; if (away > .2f && !G.dead) { char s[64]; snprintf(s, 64, away < 1.5f ? L_("You were away %d hours.") : L_("You were away %d days."), (int)(away < 1.5f ? away * 24 : away)); say(s); } } } }
    else if (scr == PLAY && G.speed) G.run(dt / 2.6f * (1 << (G.speed - 1)), 0);
    else if (scr == BUDS || scr == CUTS) G.run(dt / 5.2f, 0);
    notes();
  }
  if (tipsOn && scr == PLAY && !lesson && G.phase == TREE) M.used |= U_TIPS;
  static uint32_t goalAt = 0; if (G.won && !G.dead && scr == PLAY && !lesson && ms - goalAt > 2000) { goalAt = ms; fresh = 0; freshTree = 0; checkGoals(); for (int q = 0; q < GO_N; q++) if (fresh >> q & 1) { char b[64]; snprintf(b, 64, L_("Goal: %s"), L_(GOAL[q])); say(b); play(T_WIN); save(); break; } }
  static int wasReal = 0; if (scr == PLAY) { int w = realWarn(); if (w && w != wasReal) play(T_THIRST); wasReal = w; }   // your real plant calls you once
  static uint32_t sentAt = 0; if (radioOn && ms - sentAt > AWAKE_EVERY * 1000UL) { sentAt = ms; sendPlant(AWAKE_EVERY); }
  if (ms - lastSave > 45000 && scr >= PLAY && scr != BATTLE) save();
  spin += dt * .12f; if (imuOk) tilt0 += ((accX * 1.6f) - tilt0) * .15f; yaw = (scr == BUDS || scr == CUTS) ? yaw : spin + tilt0 * 1.4f;
  if (scr == BUDS) { candidates(false); budSel = listN ? list_[sel] : -1; }
  draw(ms); push(); frames++;
  if (scr == ARCADE) digitalWrite(PIN_LED, !lampOn); else digitalWrite(PIN_LED, !(scr >= PLAY && scr < PAUSE && (G.cause || G.pests || realWarn()) && ms / 120 % 8 == 0));

  if (frames % 20 == 0) {
    if (scr != BATTLE && powerPressed()) toSleep();
    uint32_t idle = max(0, (int)(ms - lastInput)); bool desk = scr == PLAY && G.mode == 2 && onUsb();   // on the cable, a real tree stays on your desk
    if (!desk && idle > (scr >= PLAY && G.mode != 2 ? 300000UL : 90000UL)) toSleep();
  }
}

// The shelf: finished trees with a name and a medal, that can go to battle. The goals. And which kinds of trees are open. Included by the game itself.
#pragma once
#define SHELF_MAX 12
static const char* NAMES[20] = {"Pip", "Mos", "Knoest", "Twig", "Bolle", "Spriet", "Kruin", "Fien", "Boris", "Saar", "Joep", "Lotte", "Guus", "Roos", "Bas", "Noor", "Teun", "Sien", "Droppie", "Kwast"};
struct __attribute__((packed)) Kept { uint32_t id; uint8_t name, pts, parts[4], mode, r10; uint16_t days; Packet t; };
static Kept shelf[SHELF_MAX]; static int shelfN = 0, shelfAt = 0, freshTree = 0; static uint16_t goals = 0, fresh = 0; static uint8_t beat = 0; static bool shelfFull = false;

enum { GO_FIRST, GO_GOLD, GO_LEAN, GO_EVEN, GO_LOW, GO_WIDE, GO_SUNNY, GO_WHOLE, GO_OPEN, GO_ALONE, GO_SIX, GO_FIGHT, GO_N };
static const char* GOAL[GO_N] = {"Grow a bonsai", "Win gold", "A leaning tree", "In perfect balance", "A branch down low", "Perfect outline", "Win without shade", "Win without cutting", "Win with pores open", "Win with tips off", "All 6 kinds", "Win a tree battle"};
static bool goalMet(int q, const Judged& j) {
  switch (q) {
    case GO_FIRST: return true; case GO_GOLD: return medalOf(j.total) == 3; case GO_LEAN: return j.lean > .3f; case GO_EVEN: return j.balance >= .9f; case GO_LOW: return j.low < .08f; case GO_WIDE: return j.outline >= .85f;
    case GO_SUNNY: return G.mode && !(M.used & U_SHADE); case GO_WHOLE: return !(M.used & U_CUT); case GO_OPEN: return !(M.used & U_PORES); case GO_ALONE: return G.mode && !(M.used & U_TIPS);
    case GO_SIX: { int k = 0; for (int i = 0; i < shelfN; i++) k |= 1 << shelf[i].t.species; return k == 63; }
  } return false;
}
static void goalDone(int q) { if (goals >> q & 1) return; goals |= 1 << q; fresh |= 1 << q; if (!testing) prefs.putUShort("goals", goals); }
static bool isOpen(int s) { return s < 2 || beat >> (s - 2) & 1; }   // 2 trees are open; beating tree 1-4, on any level, opens tree 3-6 for good
static void beaten(int s, bool tell) { if (beat >> s & 1) return; beat |= 1 << s; if (tell && s < 4) freshTree = s + 2; if (!testing) prefs.putUChar("beat", beat); }
static void checkGoals() { if (!G.won || G.dead || lesson) return; beaten(G.species, true); Judged j = judge(G); for (int q = 0; q < GO_N; q++) if (!(goals >> q & 1) && goalMet(q, j)) goalDone(q); }

static bool shelfSave() { return testing || !shelfN ? (testing || prefs.remove("shelf")) : prefs.putBytes("shelf", shelf, shelfN * sizeof(Kept)) > 0; }
static void shelfLoad() {
  goals = prefs.getUShort("goals", 0); beat = prefs.getUChar("beat", 0); size_t n = prefs.getBytesLength("shelf"); shelfN = 0;
  if (n && n <= sizeof(shelf) && n % sizeof(Kept) == 0) { prefs.getBytes("shelf", shelf, n); for (int i = 0; i < (int)(n / sizeof(Kept)); i++) if (shelf[i].name < 20 && shelf[i].mode < 3 && packetOk((uint8_t*)&shelf[i].t, sizeof(Packet))) { if (i != shelfN) shelf[shelfN] = shelf[i]; shelfN++; } }
  for (int i = 0; i < shelfN; i++) beaten(shelf[i].t.species, false);
}
static int freeName(int from) { for (int k = 1; k <= 20; k++) { int q = (from + k) % 20; bool taken = false; for (int i = 0; i < shelfN; i++) taken |= shelf[i].name == q; if (!taken) return q; } return from; }
static void shelve() {   // when the tree wins, and again at every save: the shelf keeps its best day
  if (!G.won || G.dead || lesson || M.used & U_OFF) return; Judged j = judge(G); int at = 0; while (at < shelfN && shelf[at].id != M.id) at++;
  if (at < shelfN && shelf[at].pts >= j.total) return; if (at == shelfN && shelfN >= SHELF_MAX) { shelfFull = true; return; }
  Kept k = {}; k.id = M.id; k.name = at < shelfN ? shelf[at].name : freeName(19); k.pts = j.total; const float v[4] = {j.outline, j.balance, j.space, j.care}; for (int i = 0; i < 4; i++) k.parts[i] = (uint8_t)lroundf(v[i] * 100);
  k.mode = G.mode; k.r10 = (uint8_t)constrain(G.roots * 10, 0, 100); k.days = (uint16_t)G.day; k.t.magic = RADIO_MAGIC; k.t.every = 1; packTree(k.t, G); k.t.soil = 70; k.t.water = 90;
  if (at == shelfN) shelfN++; shelf[at] = k; if (!shelfSave()) shelfFull = true;
}
static void finish() { fresh = 0; freshTree = 0; shelfFull = false; shelve(); checkGoals(); }
static void keptTree(int i, Game& g) { unpackTree(shelf[i].t, g); g.magic = 0x54543031; g.mode = 1; g.roots = shelf[i].r10 / 10.0f; }
static int shelfPages() { return max(1, shelfN) + 1; }   // the last page has the goals
static void shelfShow() { if (shelfAt < shelfN) keptTree(shelfAt, P); else showOff(1); }
static void shelfOpen() { back_ = TITLE; shelfAt = 0; go(SHELF); shelfShow(); }
static void shelfRemove() {
  uint32_t id = shelf[shelfAt].id; for (int i = shelfAt; i + 1 < shelfN; i++) shelf[i] = shelf[i + 1]; shelfN--; shelfSave();
  if (!testing) for (int m = 1; m <= 2; m++) { Meta t = {}; if (prefs.getBytesLength(metaKey(m)) == sizeof(t)) { prefs.getBytes(metaKey(m), &t, sizeof(t)); if (t.id == id) { t.used |= U_OFF; prefs.putBytes(metaKey(m), &t, sizeof(t)); } } }   // else its saved game would put it back
  shelfAt = min(shelfAt, max(0, shelfN - 1)); go(SHELF); shelfShow();
}

// ---- pictures
static const uint8_t MEDAL[4][3] = {{90, 100, 90}, {206, 134, 74}, {206, 216, 226}, {255, 210, 60}};
static uint16_t medalInk(int m) { return m ? C(MEDAL[m][0], MEDAL[m][1], MEDAL[m][2]) : C(200, 210, 190); }
static const char* medalName(int m) { return m == 3 ? L_("GOLD") : m == 2 ? L_("SILVER") : m ? L_("BRONZE") : L_("No medal yet"); }
static void medal(int x, int y, int m) { box(x + 1, y - 3, 2, 3, C(200, 60, 50)); box(x + 4, y - 3, 2, 3, C(60, 100, 200)); ell(x + 3, y + 3, 3.4f, 3.4f, MEDAL[m][0], MEDAL[m][1], MEDAL[m][2], .6f); }
static void marks(int y, const float* v, uint32_t ms) { static const char* N[4] = {"Shape", "Even", "Space", "Care"}; const uint16_t k[4] = {C(120, 210, 90), C(84, 168, 255), C(255, 206, 60), C(255, 110, 120)}; for (int i = 0; i < 4; i++) bar(i & 1 ? 70 : 3, y + i / 2 * 11, L_(N[i]), v[i], k[i], false, ms); }
static const char* better(const Judged& j, const Game& g) {
  const float v[4] = {j.outline, j.balance, j.space, j.care}; int i = 0; for (int k = 1; k < 4; k++) if (v[k] < v[i]) i = k;
  return L_(v[i] >= .9f ? "Perfect!" : i == 0 ? "Wide low, narrow top" : i == 1 ? "Fill the empty side" : i == 2 ? "Space out branches" : g.wood < 9 ? "a thicker trunk" : g.live() < 26 ? "more branches" : g.roots < 7 ? "more roots" : "more leaves");
}
static void drawJudge(int y, const Game& g, uint32_t ms) { Judged j = judge(g); const float v[4] = {j.outline, j.balance, j.space, j.care}; marks(y, v, ms); center(y + 26, better(j, g), LIME); }
static void drawLock(int x, int y) { const uint16_t w = C(226, 232, 224), k = C(255, 210, 60); box(x + 5, y, 12, 3, w); box(x + 3, y + 2, 4, 10, w); box(x + 15, y + 2, 4, 10, w); box(x, y + 11, 22, 16, k); box(x + 9, y + 16, 4, 6, C(80, 56, 10)); }
static void bar(int h);
static void drawShelf(uint32_t ms) {
  char b[48];
  if (scr == SHELF && shelfAt == shelfPages() - 1) {
    dim(0, 0, W, H); dim(0, 0, W, H); int k = 0; for (int q = 0; q < GO_N; q++) k += goals >> q & 1; snprintf(b, 48, "%s %d/%d", L_("Goals"), k, GO_N); center(4, b, LIME); battery(W - 31, 1);
    for (int q = 0; q < GO_N; q++) { int y = 17 + q * 17; bool ok = goals >> q & 1; box(3, y, W - 6, 15, ok ? C(30, 66, 28) : C(16, 26, 18)); frame(3, y, W - 6, 15, ok ? LIME : C(60, 78, 56)); if (ok) { for (int i = 0; i < 3; i++) box(6 + i, y + 7 + i, 1, 2, LIME); for (int i = 0; i < 5; i++) box(9 + i, y + 8 - i, 1, 2, LIME); } else frame(6, y + 4, 7, 7, SOFT); text(17, y + 4, L_(GOAL[q]), ok ? INK : SOFT); }
    foot("", L_("B: next")); return; }
  dim(0, 0, W, 14);
  if (!shelfN) { center(4, L_("Shelf"), LIME); dim(0, 40, W, 40); center(46, L_("Still empty."), INK); center(58, L_("Finished trees"), SOFT); center(68, L_("come to stand here"), SOFT); foot(L_("Hold B: back"), L_("B: next")); return; }
  const Kept& e = shelf[shelfAt]; snprintf(b, 48, "%s %d/%d", L_("Shelf"), shelfAt + 1, shelfN); center(4, scr == VIEW ? NAMES[e.name] : b, LIME); bar(25); snprintf(b, 48, "%s", L_(SP[e.t.species].name)); text(5, 18, b, INK); text(5, 29, L_(MODES[e.mode]), SOFT);
  if (scr == VIEW) { const char* it[4] = {L_("Tree battle"), L_("Other name"), sure ? L_("Sure?") : L_("Remove"), L_("Back")}; box(0, 169, W, 4, PANEL); menu(171, it, 4); return; }
  int w = strlen(NAMES[e.name]) * 12; text((W - w) / 2 + 6, 176, NAMES[e.name], LIME, 2); medal((W - w) / 2 - 8, 180, medalOf(e.pts)); float v[4]; for (int i = 0; i < 4; i++) v[i] = e.parts[i] / 100.0f; marks(196, v, ms);
  snprintf(b, 48, L_("%d points, day %d"), e.pts, e.days); center(219, b, C(255, 226, 120)); foot(L_("M5: pick"), L_("B: next"));
}

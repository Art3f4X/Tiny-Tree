// Tree battle: the screens, the buttons, the gyroscope and the radio. Included at the end of the game's own drawing code.
#pragma once
#include <esp_mac.h>
struct Rival { uint8_t mac[6]; DuelMsg m; uint32_t at; };
enum BStep : uint8_t { B_LOBBY, B_CHOOSE, B_MOVE, B_WAIT, B_SHOW, B_END };
static Duel D; static Rival rivals[6]; static int rivalN = 0; static QueueHandle_t duelMail = nullptr; static BStep step_ = B_LOBBY;
static uint32_t stepAt = 0; static uint8_t moveNow = 0; static float gPeak = 0, gSum = 0, gTurn = 0; static int gN = 0, power = 0; static bool practice = false, counted = false, rang = false;
static Game mineG, foeG; static float hpA = 0, hpB = 0; static int oldA = 0, oldB = 0, wins = 0, losses = 0; static int8_t dirt = 0;

static void duelGot(const esp_now_recv_info_t* i, const uint8_t* d, int len) { if (duelMail && Duel::ok(d, len)) { DuelMsg m; memcpy(&m, d, sizeof(m)); if (!memcmp(m.from, i->src_addr, 6)) xQueueSend(duelMail, &m, 0); } }
static uint32_t clock_ = 0;   // the time of this picture: a step may never start later than that
static void step(BStep s) { step_ = s; stepAt = clock_; }
static void makeTree(Game& g, int sp, uint32_t seed, float wood, float leaves, float roots, int parts) {
  g.start(sp, 1, seed); g.plantIt(); g.season = 1; g.day = 45; g.wood = wood; g.leaves = leaves; g.roots = roots; g.health = 100; g.water = 90;
  for (int q = 0; q < 400 && g.live() < parts; q++) { int i = g.rng.next() % g.n; if (g.seg[i].kids < 2 && g.seg[i].depth < 6) g.grow(i); g.sugar = 40; g.food = 90; }
  for (int i = 0; i < g.n; i++) g.seg[i].grown = 1;
}
static int strength(const Game& g) { return g.magic == 0x54543031 && g.phase == TREE && !g.dead ? 1 + (int)(g.wood * 2 + g.leaves + g.roots * 3) : 0; }
static void packFighter(const Game& g, Packet& p) { memset(&p, 0, sizeof(p)); p.magic = RADIO_MAGIC; p.every = 1; packTree(p, g); p.soil = 70; p.water = 90; }
static uint8_t roots10(const Game& g) { return (uint8_t)constrain(g.roots * 10, 0, 100); }
static bool airOpen() {
  if (!duelMail) duelMail = xQueueCreate(10, sizeof(DuelMsg)); if (!radioStart()) return false; xQueueReset(duelMail); esp_now_register_recv_cb(duelGot); esp_wifi_set_ps(WIFI_PS_NONE); return true;
}
static void airClose() { if (!radioUp) return; esp_now_unregister_recv_cb(); if (radioOn) esp_wifi_set_ps(WIFI_PS_MIN_MODEM); else radioStop(); }
static int fighter = -1; static bool fromShelf = false; static uint8_t fighterName = 0;
static void lobby() {  // your best tree fights; without one you get a young practice tree
  static Game t; int best = 0; practice = true;
  for (int m = 1; m <= 2; m++) if (prefs.getBytesLength(key(m)) == sizeof(Game)) { prefs.getBytes(key(m), &t, sizeof(t)); int s = strength(t); if (s > best) { best = s; mineG = t; practice = false; } }
  fromShelf = false; for (int i = 0; i < shelfN; i++) if (fighter < 0 || i == fighter) { keptTree(i, t); int s = strength(t); if (s > best || i == fighter) { best = s; mineG = t; practice = false; fromShelf = true; fighterName = shelf[i].name; } }
  if (practice) makeTree(mineG, esp_random() % 6, esp_random(), 3.5f, 8, 4, 11);
  Packet p; packFighter(mineG, p); uint8_t mac[6]; esp_read_mac(mac, ESP_MAC_WIFI_STA); D.begin(mac, p, roots10(mineG), esp_random()); unpackTree(p, mineG);
  wins = prefs.getInt("wins", 0); losses = prefs.getInt("losses", 0); rivalN = 0; sel = 0; counted = rang = false; step(B_LOBBY);
}
static void battleOpen(int f) { fighter = f; back_ = TITLE; go(BATTLE); if (!airOpen()) say(L_("The radio did not start."), true); lobby(); }
static void battleLeave() { airClose(); note[0] = 0; go(TITLE); play(T_BACK); }
static void startShow() { unpackTree(D.foeTree, foeG); hpA = oldA = D.a.hp; hpB = oldB = D.b.hp; D.fresh = false; play(T_FIGHT); step(B_CHOOSE); }
static void versusBot() {
  D.bot = D.want = true; memset(D.foe, 0, 6); float k = .85f + (esp_random() % 26) / 100.0f; static Game t; Fighter f = fighterOf(D.myTree, D.myRoots, 1); (void)f;
  makeTree(t, esp_random() % 6, esp_random(), max(1.5f, mineG.wood * k), max(3.0f, mineG.leaves * k), max(1.5f, D.myRoots / 10.0f * k), max(6, mineG.live())); t.season = esp_random() % 3;
  Packet p; packFighter(t, p); D.fight(p, roots10(t), esp_random() | 1, millis()); startShow();
}
static void battleMove(uint8_t m) {  // a button picks the move, the gyroscope makes it strong
  if (step_ != B_CHOOSE) return; if (m == M_SPECIAL && D.a.charge < 3) { play(T_NO); return; }
  moveNow = m; gPeak = gSum = gTurn = 0; gN = 0; power = 0; play(m == M_BARK ? T_SHIELD : T_AIM); step(B_MOVE);
}
static void battleA() {
  if (step_ == B_LOBBY) { play(T_OK); if (sel >= rivalN) versusBot(); else if (D.want && !memcmp(D.foe, rivals[sel].mac, 6)) { D.want = false; } else D.challenge(rivals[sel].mac); }
  else if (step_ == B_END) { if (millis() - stepAt > 1500) { play(T_OK); lobby(); } } else battleMove(M_LEAF);
}
static void battleB() { if (step_ == B_LOBBY) { D.want = false; sel = (sel + 1) % (rivalN + 1); play(T_TICK); } else if (step_ == B_END) { if (millis() - stepAt > 1500) battleLeave(); } else battleMove(M_BARK); }

static Duel ghost; static uint8_t ghostOn = 0;   // only for tests: a second stick inside this one, that talks with the same messages
static void ghostTick(uint32_t ms) {
  static uint32_t at = 0; if (!ghostOn || !duelMail || ms - at < 120) return; at = ms; DuelMsg m;
  if (ghostOn == 1) { static Game t; makeTree(t, 5, 77, 5, 11, 5, 14); Packet p; packFighter(t, p); uint8_t mac[6] = {2, 0, 0, 0, 0, 0x3F}; ghost.begin(mac, p, 50, esp_random()); ghostOn = 2; }
  if (ghostOn == 4) return;                        // it walked away
  if (ghostOn == 3 && !ghost.want) ghost.challenge(D.me);
  D.out(m); if (esp_random() % 4) ghost.in(m, ms); ghost.tick(ms, 0); if (ghost.state == D_FIGHT && !ghost.now.move && esp_random() % 12 == 0) ghost.choose({(uint8_t)(ghost.a.charge >= 3 ? M_SPECIAL : M_LEAF), 60});
  ghost.out(m); if (esp_random() % 4) xQueueSend(duelMail, &m, 0);
}
static void battleTick(uint32_t ms, float dt) {
  clock_ = ms; ghostTick(ms); static uint32_t sentAt = 0; DuelMsg m; if (step_ != B_LOBBY || rivalN) lastInput = max(lastInput, step_ == B_LOBBY ? lastInput : ms);
  while (duelMail && xQueueReceive(duelMail, &m, 0)) {
    if (step_ == B_LOBBY) {
      int i = 0; while (i < rivalN && memcmp(rivals[i].mac, m.from, 6)) i++;
      if (i == rivalN && rivalN < 6) { if (sel == rivalN) sel = 0; memcpy(rivals[rivalN++].mac, m.from, 6); play(T_RADIO); }
      if (i < 6) { rivals[i].m = m; rivals[i].at = ms; if (!memcmp(m.to, D.me, 6) && !m.fighting && !rang) { rang = true; play(T_CALL); lastInput = ms; } }
    }
    D.in(m, ms);
  }
  if (step_ == B_LOBBY) for (int i = 0; i < rivalN; i++) if (ms - rivals[i].at > 4000) { for (int j = i; j + 1 < rivalN; j++) rivals[j] = rivals[j + 1]; rivalN--; if (sel > i) sel--; D.want = rang = false; }
  if (radioUp && !D.bot && ms - sentAt > (D.state == D_LOBBY ? 350u : 110u)) { sentAt = ms; D.out(m); esp_now_send(EVERYONE, (uint8_t*)&m, sizeof(m)); }
  if (step_ == B_LOBBY && D.state == D_FIGHT) startShow();
  if (step_ == B_MOVE) {
    gPeak = max(gPeak, gyro); gSum += gyro; gTurn += gyro * dt; gN++; float still = gN ? gSum / gN : 0;
    float p = !imuOk ? 50 : moveNow == M_LEAF ? (gPeak - 100) / 6 : moveNow == M_BARK ? min((ms - stepAt) / 14.0f, 105 - still * 1.6f) : gTurn / 9; power = constrain((int)p, 0, 100);
    if (ms - stepAt > (moveNow == M_SPECIAL ? 2000 : 1500)) { D.choose({moveNow, (uint8_t)power}); step(B_WAIT); }
  }
  if (step_ == B_CHOOSE && !D.bot && ms - stepAt > 25000) { D.choose({M_BARK, 0}); step(B_WAIT); }   // nobody waits forever
  D.tick(ms, esp_random());
  if (D.fresh && step_ == B_WAIT) { D.fresh = false; step(B_SHOW); dirt = 0; }
  if (step_ == B_SHOW) {
    uint32_t t = ms - stepAt; auto snd = [](const Blow& o, int sp) { play(o.c.move == M_BARK ? T_SHIELD : o.c.move == M_SPECIAL ? T_BOOM : o.crit ? T_CRIT : T_SWISH); };
    if (dirt == 0) { dirt = 1; snd(D.oa, D.a.sp); } if (dirt == 1 && t > 1200) { dirt = 2; snd(D.ob, D.b.sp); }
    if (t > 700) hpB += (constrain(oldB - D.oa.dmg, 0, D.b.maxhp) - hpB) * min(1.0f, dt * 8); if (t > 1900) { hpA += (D.a.hp - hpA) * min(1.0f, dt * 8); hpB += (D.b.hp - hpB) * min(1.0f, dt * 8); }
    if (t > 2700) { hpA = oldA = D.a.hp; hpB = oldB = D.b.hp; step(D.state == D_FIGHT ? B_CHOOSE : B_END); }
  }
  if (D.state == D_GONE && step_ != B_END && step_ != B_SHOW) step(B_END);
  if (step_ == B_END && !counted) { counted = true; int r = D.state == D_GONE ? 0 : D.result(); if (r > 0) goalDone(GO_FIGHT); play(r > 0 ? T_WIN : r < 0 ? T_DIE : T_NO); if (!D.bot && r && !testing) { if (r > 0) prefs.putInt("wins", ++wins); else prefs.putInt("losses", ++losses); } }
}

static void smallTree(Game& g, int x, int y, float size, uint32_t ms, float turn, int shake) {
  int cx = CX, so = SOIL; float f = fit, z = zoom, yw = yaw, soil = LIVE.soil; LIVE.soil = -1; CX = x + (shake ? (int)(ms / 40 % 3) * 2 - 2 : 0); SOIL = y; fit = size; zoom = .75f * size; yaw = turn; cy_ = cosf(yaw); sy_ = sinf(yaw);
  float ext = .3f, top = .3f; for (int i = 0; i < g.n; i++) { float a, b, c; g.base(i, a, b, c); const Seg& s = g.seg[i]; a += s.dx; c += s.dz; ext = max(ext, sqrtf(a * a + c * c) + .06f); top = max(top, b + s.dy + .07f); }
  zoom = constrain(min(58 / (ext * 150), 108 / (top * 150)), .62f, 1) * fit; pot(g, 1); moss(g, 1); tree(g, 1, ms, 0);
  CX = cx; SOIL = so; fit = f; zoom = z; yaw = yw; LIVE.soil = soil;
}
static void hpBar(int x, int y, const char* n, float hp, int mx, int charge, int burn) {
  char b[16]; dim(x - 2, y - 2, 64, 30); text(x, y, n, INK); int w = constrain((int)(58 * hp / mx), 0, 58); if (hp > 0 && !w) w = 1; box(x, y + 10, 60, 6, C(10, 14, 10)); box(x + 1, y + 11, w, 4, hp * 4 < mx ? RED : hp * 2 < mx ? C(255, 200, 70) : LIME);
  snprintf(b, 16, "%d", (int)ceilf(hp)); text(x, y + 18, b, INK); for (int i = 0; i < 3; i++) box(x + 38 + i * 8, y + 20, 6, 4, i < charge ? C(255, 214, 80) : C(50, 56, 44)); if (burn) text(x + 24, y + 18, "*", C(255, 140, 40));
}
static void flying(int x0, int y0, int x1, int y1, const Blow& o, int sp, uint32_t t) {  // leaves, acorns, needles... on their way
  if (o.c.move == M_BARK) { int r = 20 + t / 90 % 4; for (int a = 0; a < 80; a++) { float q = a * .0785f; int x = x0 + r * 1.3f * cosf(q), y = y0 - 8 + r * sinf(q); box(x, y, 2, 2, C(150, 220, 255)); } return; }
  bool s = o.c.move == M_SPECIAL; int n = s ? 34 : 10 + o.c.power / 8; const Species& k = SP[sp];
  for (int i = 0; i < n; i++) { float a = (int)(t - hash(i * 3) % 350) / 520.0f; if (a < 0 || a > 1) continue; int x = x0 + (x1 - x0) * a + (int)(hash(i) % 26) - 13, y = y0 + (y1 - y0) * a - sinf(a * 3.14f) * 24 + (int)(hash(i + 9) % 26) - 13;
    uint16_t c = !s ? C(k.summer[0] + i % 3 * 20, k.summer[1] + i % 3 * 20, k.summer[2]) : sp == 0 ? C(150, 110, 70) : sp == 1 ? C(255, 90 + i % 4 * 40, 30) : sp == 2 ? C(150, 96, 40) : sp == 3 ? C(60, 150, 80) : sp == 4 ? C(240, 236, 220) : C(255, 170, 210);
    if (s && sp == 2) box(x, y, 4, 5, c); else if (s && sp == 3) box(x, y, 1, 5, c); else if (s && (sp == 4 || sp == 0)) box(x, y, 6, 2, c); else { box(x, y, 3, 2, c); px(x + 1, y - 1, c); } }
}
static void nameOf(char* b, uint8_t sp, uint8_t id) { snprintf(b, 16, "%s %02X", L_(SP[sp].name), id); }
static void line(char* b, int n, const Blow& o, int sp) { if (o.c.move == M_BARK) snprintf(b, n, L_("Bark shield, +%d"), o.heal); else snprintf(b, n, "%s -%d%s", o.c.move == M_SPECIAL ? L_(SPECIAL[sp]) : L_("Leaves"), o.dmg, o.crit ? "!!" : ""); }

static void drawBattle(uint32_t ms) {
  static Game bg; bg.phase = JAR; Look L = {0, 0, true}; char b[48]; backdrop(bg, L, ms, 1); battery(W - 31, 16); box(0, 172, W, 68, PANEL); box(0, 171, W, 1, C(70, 100, 60));
  if (step_ == B_LOBBY) {
    dim(0, 0, W, 14); center(4, L_("Tree battle"), LIME); if (fromShelf) { dim(0, 15, W, 13); text(5, 18, NAMES[fighterName], C(255, 226, 120)); battery(W - 31, 16); } smallTree(mineG, W / 2, 84, .62f, ms, ms * .0004f, 0);
    dim(0, 112, W, 60); snprintf(b, 48, L_("HP %d  Hit %d  Armor %d"), fighterOf(D.myTree, D.myRoots, 1).maxhp, fighterOf(D.myTree, D.myRoots, 1).dmg, fighterOf(D.myTree, D.myRoots, 1).armor); center(115, b, INK);
    snprintf(b, 48, L_("Special: %s"), L_(SPECIAL[mineG.species])); center(127, b, C(255, 214, 80)); center(138, L_(SPECIAL_WHAT[mineG.species]), SOFT); snprintf(b, 48, L_("Won %d  Lost %d"), wins, losses); center(150, practice ? L_("Practice tree. Grow") : b, practice ? C(255, 226, 120) : INK); center(161, practice ? L_("your own, it's better") : (inBalance(D.myTree, D.myRoots) ? L_("Balanced: faster C") : L_("Not in balance")), practice ? C(255, 226, 120) : LIME);
    int first = max(0, min(sel - 1, rivalN + 1 - 3)); for (int k = 0; k < 3 && first + k <= rivalN; k++) { int i = first + k, y = 175 + k * 17; bool on = i == sel; bool calls = i < rivalN && !memcmp(rivals[i].m.to, D.me, 6);
      box(6, y, W - 12, 15, on ? C(56, 92, 44) : PANEL); frame(6, y, W - 12, 15, calls && ms / 250 % 2 ? RED : on ? LIME : C(60, 84, 54));
      if (i == rivalN) strcpy(b, L_("The computer")); else { char n[16]; nameOf(n, rivals[i].m.tree.species, rivals[i].mac[5]); bool asked = D.want && !memcmp(D.foe, rivals[i].mac, 6); snprintf(b, 48, "%s%s", n, asked ? L_(" asked") : calls ? L_(" calls!") : ""); } center(y + 4, b, on ? C(255, 255, 255) : INK); }
    text(4, 230, L_("M5: fight"), SOFT); foot("", L_("B: next")); if (note[0] && ms - noteAt < 4000) { dim(0, 20, W, 26); wrap(5, 22, 21, note, RED); } return;
  }
  uint32_t t = ms - stepAt; bool show = step_ == B_SHOW; const int fx = 98, fy = 88, mx = 36, my = 150;
  bool hurtB = show && t > 550 && t < 950 && D.oa.dmg, hurtA = show && t > 1750 && t < 2150 && D.ob.dmg;
  box(58, fy + 12, W - 58, 5, C(150, 104, 62)); box(58, fy + 17, W - 58, 2, C(84, 54, 32)); box(66, fy + 19, 4, 7, C(84, 54, 32)); box(W - 10, fy + 19, 4, 7, C(84, 54, 32));   // their shelf
  if (!(step_ == B_END && D.state == D_OVER && D.result() > 0 && ms / 90 % 2)) smallTree(foeG, fx, fy, .5f, ms, 2.4f, hurtB);
  smallTree(mineG, mx, my, .55f, ms, .6f, hurtA);
  if (show && t < 1000) flying(mx, my - 30, fx, fy - 24, D.oa, D.a.sp, t); if (show && t >= 1200 && t < 2200) flying(fx, fy - 24, mx, my - 30, D.ob, D.b.sp, t - 1200);
  dim(0, 0, W, 14); snprintf(b, 48, L_("Round %d"), min((int)D.round, 40) - (show || step_ == B_END)); text(3, 4, b, INK); char n[16]; if (D.bot) strcpy(n, L_("Computer")); else nameOf(n, D.b.sp, D.foe[5]);
  hpBar(5, 19, D.bot ? L_(SP[D.b.sp].name) : n, hpB, D.b.maxhp, D.b.charge, D.b.burn); hpBar(72, 142, L_("You"), hpA, D.a.maxhp, D.a.charge, D.a.burn);
  if (hurtB) { snprintf(b, 48, "-%d", D.oa.dmg); text(fx - 10, fy - 40 - (t - 550) / 40, b, D.oa.crit ? C(255, 220, 60) : C(255, 255, 255), 2); } if (hurtA) { snprintf(b, 48, "-%d", D.ob.dmg); text(mx - 10, my - 44 - (t - 1750) / 40, b, RED, 2); }

  if (step_ == B_CHOOSE) {
    bool ready = D.a.charge >= 3; box(4, 175, W - 8, 15, C(30, 60, 28)); text(8, 179, L_("M5 Leaves: swing"), INK); box(4, 192, W - 8, 15, C(56, 42, 28)); text(8, 196, L_("B  Bark: hold still"), INK);
    box(4, 209, W - 8, 15, ready ? C(110, 80, 16) : C(24, 28, 24)); snprintf(b, 48, "C  %s", L_(SPECIAL[D.a.sp])); text(8, 213, b, ready ? C(255, 224, 110) : SOFT); if (ready && ms / 300 % 2) frame(4, 209, W - 8, 15, C(255, 214, 80));
    center(229, ready ? L_("C = power button") : L_("C charges up"), SOFT);
  } else if (step_ == B_MOVE) {
    center(178, moveNow == M_LEAF ? L_("SWING!") : moveNow == M_BARK ? L_("STILL...") : L_("SHAKE!"), moveNow == M_SPECIAL ? C(255, 214, 80) : LIME, 2); box(8, 202, W - 16, 12, C(8, 12, 8)); box(9, 203, (W - 18) * power / 100, 10, power > 75 ? C(255, 214, 80) : LIME); snprintf(b, 48, L_("Power %d"), power); center(220, b, INK);
  } else if (step_ == B_WAIT) { center(190, L_("Waiting for"), INK); center(203, n, LIME); }
  else if (show) {
    text(5, 177, L_("You:"), LIME); line(b, 48, D.oa, D.a.sp); text(5, 188, b, INK); if (t > 1200) { snprintf(b, 48, "%s:", n); text(5, 203, b, RED); line(b, 48, D.ob, D.b.sp); text(5, 214, b, INK); }
    if (t > 1900 && D.oa.thorns) { snprintf(b, 48, L_("Their bark hurts: -%d"), D.oa.thorns); text(5, 228, b, SOFT); } else if (t > 1900 && D.ob.thorns) { snprintf(b, 48, L_("Your bark hurts: -%d"), D.ob.thorns); text(5, 228, b, SOFT); } else if (t > 1900 && D.oa.burned) text(5, 228, L_("You burn: -4"), C(255, 140, 40)); else if (t > 1900 && D.ob.burned) text(5, 228, L_("They burn: -4"), C(255, 140, 40));
  } else if (step_ == B_END) {
    int r = D.state == D_GONE ? -9 : D.result(); center(177, r == -9 ? L_("They left") : r > 0 ? L_("YOU WIN!") : r < 0 ? L_("You lost") : L_("A draw!"), r > 0 ? C(255, 214, 80) : r == -9 || r < 0 ? RED : INK, 2);
    if (D.bot) center(200, L_("Now try a friend!"), INK); else { snprintf(b, 48, L_("Won %d  Lost %d"), wins, losses); center(200, b, INK); } center(212, L_("Your tree is fine"), SOFT); text(4, 230, L_("M5: again"), SOFT); foot("", L_("B: stop"));
  }
}

// ---- tests over the cable: are the kinds fair, and do two sticks always agree, even when messages get lost?
static void battleTest() {
  static Duel x, y; static Game g; static Packet tr[6]; uint32_t rs = 12345; auto rnd = [&]() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; };
  for (int s = 0; s < 6; s++) { makeTree(g, s, 99 + s, 7, 15, 7, 18); packFighter(g, tr[s]); }
  auto brain = [&](const Fighter& me, const Fighter& foe) { Choice c; c.power = 25 + rnd() % 60; int d = rnd() % 128; c.move = me.charge >= 3 && d < 75 ? M_SPECIAL : foe.charge >= 3 ? (d < 90 ? M_LEAF : M_BARK) : d < 82 ? M_LEAF : M_BARK; return c; };
  for (int s = 0; s < 6; s++) { int w = 0, n = 0, rounds = 0; for (int o = 0; o < 6; o++) if (o != s) for (int k = 0; k < 400; k++) { Fighter a = fighterOf(tr[s], 70, rnd()), b = fighterOf(tr[o], 70, rnd()); Blow p, q; int r = 1; for (; r <= 40 && a.hp && b.hp; r++) { Choice c = brain(a, b), d = brain(b, a); fightRound(a, b, c, d, r, p, q); } n++; w += a.left > b.left; rounds += r - 1; }
    Serial.printf("KIND %s wins %d%% in %.1f rounds\n", SP[s].name, w * 100 / n, rounds / (float)n); }
  static const char* P[4] = {"only leaves", "leaves+special", "only bark", "mixed"}; for (int s = 0; s < 3; s++) { int w = 0; for (int k = 0; k < 1500; k++) { Fighter a = fighterOf(tr[k % 6], 70, rnd()), b = fighterOf(tr[k / 6 % 6], 70, rnd()); Blow p, q; for (int r = 1; r <= 40 && a.hp && b.hp; r++) { Choice c = brain(a, b), d = brain(b, a); if (s < 2) c.move = s && a.charge >= 3 ? M_SPECIAL : M_LEAF; else c.move = M_BARK; fightRound(a, b, c, d, r, p, q); } w += a.left > b.left; } Serial.printf("PLAN %s wins %d%% against %s\n", P[s], w * 100 / 1500, P[3]); }
  for (int loss = 0; loss <= 60; loss += 30) { int same = 0, done = 0, gone = 0; uint32_t longest = 0; for (int k = 0; k < 150; k++) {
      uint8_t mx[6] = {2, 0, 0, 0, 0, 1}, my[6] = {2, 0, 0, 0, 0, 2}; x.begin(mx, tr[k % 6], 70, rnd()); y.begin(my, tr[k / 6 % 6], 40 + k % 40, rnd()); x.challenge(my); y.challenge(mx); uint32_t t = 0; DuelMsg m, old = {}; bool haveOld = false;
      for (; t < 300000 && !((x.state >= D_OVER) && (y.state >= D_OVER)); t += 110) {
        if (rnd() % 100 >= (uint32_t)loss) { x.out(m); if (Duel::ok((uint8_t*)&m, sizeof(m))) y.in(m, t); } if (rnd() % 100 >= (uint32_t)loss) { y.out(m); if (Duel::ok((uint8_t*)&m, sizeof(m))) { x.in(m, t); if (!haveOld) { old = m; haveOld = true; } } } if (rnd() % 20 == 0 && haveOld) x.in(old, t);   // an old message drifts by
        if (x.state == D_FIGHT && !x.now.move && rnd() % 9 == 0) x.choose(brain(x.a, x.b)); if (y.state == D_FIGHT && !y.now.move && rnd() % 14 == 0) y.choose(brain(y.a, y.b)); x.tick(t, 0); y.tick(t, 0); }
      gone += x.state == D_GONE || y.state == D_GONE; if (x.state == D_OVER && y.state == D_OVER) { done++; same += x.a.hp == y.b.hp && x.b.hp == y.a.hp && x.round == y.round && x.result() == -y.result(); } longest = max(longest, t); }
    Serial.printf("LINK %d%% lost: %d of 150 finished, %d the same on both, %d gave up, longest %us\n", loss, done, same, gone, (unsigned)(longest / 1000)); }
  int in = 0; for (int k = 0; k < 20000; k++) { uint8_t r[sizeof(DuelMsg)]; for (auto& v : r) v = rnd(); uint32_t mg = DUEL_MAGIC; memcpy(r, &mg, 4); DuelMsg* f = (DuelMsg*)r; if (k & 2) { f->fighting &= 1; f->now.move &= 3; f->before.move &= 3; f->now.power %= 101; f->before.power %= 101; } if (k & 1) memcpy(r + offsetof(DuelMsg, tree), &tr[k % 6], sizeof(Packet)); if (Duel::ok(r, sizeof(r))) { in++; DuelMsg m; memcpy(&m, r, sizeof(m)); fighterOf(m.tree, m.roots10, m.nonce); x.in(m, 0); } }
  Serial.printf("JUNK 20000 random messages, %d looked real, still alive\nBATDONE\n", in);
}

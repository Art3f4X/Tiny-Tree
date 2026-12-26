// Help for new players: tips that say what the tree needs now, and a lesson you play. Included by the game itself.
#pragma once
static bool tipsOn = true;
static int lesson = 0, lessonLive = 0; static uint32_t lessonAt = 0;

// ---- tips: the one most useful thing to do now. want = the action, -1 = nothing
static const char* tipFor(const Game& g, int& want) {
  want = -1; if (g.phase != TREE || g.dead) return nullptr;
  bool own = g.mode != 0, meter = g.mode == 2 && LIVE.soil >= 0, eye = g.mode == 2 && LIVE.light >= 0;
  if (own && !meter && g.soil < 38) { want = A_WATER; return "Give it water"; }
  if (own && !eye && g.sun && (g.hot || (g.season == 1 && g.water < 45))) { want = A_SUN; return "Move it to the shade"; }
  if (g.pores && g.water < 20) { want = A_PORES; return "Close the pores"; }
  if (!g.pores && (g.water > 45 || g.sugar < 5)) { want = A_PORES; return "Open the pores"; }
  if (own && g.soilFood < 40 && !g.fertCd) { want = A_FEED; return "Give plant food"; }
  if (own && !eye && !g.sun && !g.hot && (g.season != 1 || g.water > 75)) { want = A_SUN; return "Move it to the sun"; }
  if (g.season == 3) return nullptr;                      // it sleeps
  want = A_ENERGY; bool small = g.live() < g.branchCap();
  if (g.lean() > .15f && g.roots < 7.9f && g.energy != 1) return "Sugar to Roots";
  if (g.lean() < -.15f && g.leaves < g.leafCap() - .3f && g.energy != 2) return "Sugar to Leaves";
  if (g.sugar > 12 && small && g.live() < 24) for (int i = 0; i < g.n; i++) if (!g.cantGrow(i)) { want = A_GROW; return "Grow a branch"; }
  if ((g.balanced() || g.leaves >= g.leafCap() - .3f) && !small && g.energy != 3 && fabsf(g.lean()) < .12f) return "Sugar to Wood";
  if (g.lean() < -.15f && g.leaves >= g.leafCap() - .3f && !small && g.energy != 3) return "Sugar to Wood";   // no room for leaves: a thicker trunk carries more branches
  want = -1; return nullptr;
}
static void followTips(Game& g) {   // a player who only does what the tips say, to test them
  for (int k = 0; k < 8; k++) { int w; const char* t = tipFor(g, w); if (!t) return;
    switch (w) { case A_WATER: g.addWater(); break; case A_FEED: g.feed(); break; case A_SUN: g.sun = !g.sun; break; case A_PORES: g.pores = !g.pores; break;
      case A_ENERGY: g.energy = t[9] == 'R' ? 1 : t[9] == 'L' ? 2 : 3; break;
      case A_GROW: for (int i = 0; i < g.n; i++) if (!g.cantGrow(i)) { g.grow(i); break; } return; } }
}

// ---- the lesson: a little tree that can't die. Your own trees are not touched
enum { LS_HI = 1, LS_B, LS_WATER, LS_GROW, LS_BUDS, LS_SUGAR, LS_WOOD, LS_WHY, LS_SCALE, LS_APHIDS, LS_GOAL, LS_DONE };
static const char* LESSON[13] = {"",
  "Hi! You are a little tree. Press M5, the big button.",
  "B is on the side. B picks what you do. Press B.",
  "The soil is dry! Press B until you see Water. Then M5.",
  "Good! Now press B until you see Grow. Then M5.",
  "Green dots are buds. B: pick one. M5: grow it. Make 2!",
  "Leaves make sugar from sun, water and air. Branches cost sugar. Press M5.",
  "You share the sugar. Press B until Balanced. Then M5 until Wood.",
  "More wood = more branches. More roots = more water. Press M5.",
  "Keep the white bit in the green: as many roots as leaves. Press M5.",
  "Aphids eat your leaves! Shake the stick!",
  "Your goal: 15 branches, 5 wood, 10 leaves and 1 year old. Press M5.",
  "Well done! Hold B for the menu. Now your own tree: press M5."};
static bool lessonRead() { return lesson == LS_HI || lesson == LS_SUGAR || lesson == LS_WHY || lesson == LS_SCALE || lesson >= LS_GOAL; }
static int lessonAct() { return lesson == LS_WATER ? A_WATER : lesson == LS_GROW || lesson == LS_BUDS ? A_GROW : lesson == LS_WOOD ? A_ENERGY : -1; }
static void lessonNext() {
  lesson++; lessonAt = millis(); play(lesson == LS_DONE ? T_WIN : T_STAGE); note[0] = 0; G.pests = lesson == LS_APHIDS ? 9 : 0;
  if (lesson == LS_WOOD) G.energy = 0; if (lesson > LS_DONE) { go(PICK); play(T_OK); }
}
static void lessonStart() {
  G.start(0, 1, 777); G.plantIt(); G.energy = 0; G.wood = 2.6f; G.leaves = 4.2f; G.roots = 2; G.water = 60; G.sugar = 40; G.food = 80; G.soil = 16; G.day = 2; G.lastDay = 2;
  for (int q = 0; q < 60 && G.live() < 4; q++) { int i = G.rng.next() % G.n; if (G.seg[i].kids < 2) G.grow(i); } for (int i = 0; i < G.n; i++) G.seg[i].grown = 1;
  go(PLAY); act = A_PORES; note[0] = 0; dropAt = 0; lesson = LS_HI; lessonAt = millis(); play(T_START);
}
static void lessonTick(float dt) {   // time runs, but nothing goes wrong
  G.run(dt / 2.6f, 0); G.note = N_NONE; G.dead = G.won = false; G.health = 100; G.cause = 0; G.hot = 0; G.season = 0; G.speed = 1; G.sun = G.pores = true; G.water = max(55.0f, G.water); G.sugar = constrain(G.sugar, 38.0f, 50.0f); G.food = max(70.0f, G.food); G.soilFood = 70;
  G.soil = lesson <= LS_WATER && G.soil < 38 ? 16 : max(45.0f, min(75.0f, G.soil)); if (lesson != LS_APHIDS) G.pests = 0; else { G.pests = 9; G.leaves = max(3.0f, G.leaves); } if (G.day > 20) { G.day = 2; G.lastDay = 2; }
  for (int i = 0; i < G.n; i++) if (G.seg[i].grown < 1) G.seg[i].grown = min(1.0f, G.seg[i].grown + dt * .5f);
  if (lesson == LS_WATER && G.soil > 38 && millis() - dropAt > 900) lessonNext();
  if (lesson == LS_BUDS && G.live() >= lessonLive + 2) { bool done = true; for (int i = 0; i < G.n; i++) done &= G.seg[i].grown >= 1; if (done) { go(PLAY); lessonNext(); } }
  if (lesson == LS_WOOD && G.energy == 3) lessonNext();
}
static bool lessonA() {  // true: this press was for the lesson
  if (scr != PLAY) return false;
  if (lessonRead() || (lesson == LS_APHIDS && millis() - lessonAt > 12000)) { if (millis() - lessonAt > 400) lessonNext(); return true; }   // no luck with shaking? A helps
  if (act != lessonAct()) { play(T_NO); return true; }
  if (lesson == LS_GROW) { lessonLive = G.live(); lessonNext(); }
  return false;
}
static bool lessonB() {
  if (scr != PLAY) return false; if (lessonRead() || lesson == LS_APHIDS) { play(T_TICK); return true; }
  if (lesson == LS_B) lessonNext(); return false;
}

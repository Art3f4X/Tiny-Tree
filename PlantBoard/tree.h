// The living part, shrunk from the big game (scripts/plant.gd and main.gd). Numbers are the same where they can be.
#pragma once
#include <Arduino.h>
#define MAXSEG 30
#define MAXDEPTH 7
#define ROOT_CAP 8.0f
#define YEAR 120

struct Species {
  const char *name, *good, *bad;
  float photo, thirst, growth, cost, heat, frost, pests, tough, hunger, girth, lift, spread, autumn;
  uint8_t spring[3], summer[3], fallA[3], fallB[3], bark[3];
  uint8_t leaf;                       // 0 oval, 1 maple, 2 needle
  bool blossom, white;
  float warm, cold, warmth, dry;      // what the seed wants
};
static const Species SP[6] = {
  {"Zelkova", "The easy one", "No special powers", 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, .15f, 1, .3f, {118,168,62}, {84,140,52}, {214,128,56}, {222,182,70}, {128,98,74}, 0, false, false, 0, 45, 120, 15},
  {"Acer", "Fiery, more sugar", "Thirsty, hates heat", 1.15f, 1.2f, 1, 1, 1.4f, 1, 1, 1, 1, .9f, .1f, 1.15f, 1.3f, {206,70,62}, {110,150,58}, {226,58,34}, {240,132,44}, {118,100,82}, 1, false, false, 0, 100, 90, 18},
  {"Oak", "Tough as nails", "Slow and hungry", 1, 1, .75f, 1.15f, .8f, .7f, 1, .65f, 1.5f, 1.3f, .08f, 1.2f, 1.1f, {136,166,56}, {76,126,46}, {170,100,44}, {200,142,58}, {96,80,64}, 0, false, false, 0, 0, 150, 40},
  {"Pine", "Drinks little", "Very slow", .8f, .7f, .7f, 1.1f, .6f, .2f, .6f, 1, 1, 1.2f, -.02f, 1.3f, 0, {84,142,72}, {58,116,64}, {58,116,64}, {58,116,64}, {146,92,62}, 2, false, false, 0, 30, 150, 15},
  {"Birch", "Fast, cheap branches", "Shows its thirst", 1, 1.05f, 1.4f, .8f, 1, .6f, 1, 1, 1, .95f, .3f, .85f, 1.2f, {150,190,70}, {108,162,58}, {232,170,46}, {246,206,76}, {232,230,220}, 0, false, true, 0, 21, 90, 15},
  {"Cherry", "Pink in spring", "Aphids love it", 1, 1, 1, .7f, 1, 1.4f, 2, 1, 1, 1, .12f, 1, .75f, {132,158,62}, {78,132,50}, {224,96, 44}, {236,158,58}, {112,76,72}, 0, true, false, 14, 90, 80, 18},
};
static const char* SEASONS[4] = {"Spring", "Summer", "Autumn", "Winter"};
static const char* ENERGY[4] = {"Balanced", "Roots", "Leaves", "Wood"};
static const char* MODES[3] = {"Easy", "Normal", "Real time"};

// What real sensors say about a real plant. Below zero (temperature: -99) = no sensor. Only the real-time tree listens.
struct Live { float soil, light, temp; bool on; };
static Live LIVE = {-1, -1, -99, false};

struct Rng {  // small and repeatable
  uint32_t s;
  uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  float f() { return (next() >> 8) / 16777216.0f; }
  float r(float a, float b) { return a + (b - a) * f(); }
};
struct Seg { float x, y, z, dx, dy, dz, grown; int8_t parent, depth, kids; bool alive; };
enum Phase : uint8_t { JAR, TREE };
enum Note : uint8_t { N_NONE, N_APHIDS, N_GONE, N_HEAT, N_SEASON, N_WIN, N_DIED, N_ROOT, N_STAGE, N_GARDENER };

struct Game {
  uint32_t magic;
  uint8_t species, mode; Phase phase; bool dead, won, sun, pores; uint8_t energy, speed;
  Rng rng;
  float day; uint32_t clock;          // clock: last moment (seconds) a real-time tree was looked at
  int lastDay;
  // jar
  float cloth, coldDays, warmDays, heat, rootMm, dryT, wetT; uint8_t seeds; bool fridge;
  // plant
  float sugar, water, food, health, roots, leaves, wood, soil, soilFood;
  int fertCd, pests, hot, season;
  uint8_t cause, stage;
  int n; Seg seg[MAXSEG];
  // not used by the rules, only shown
  float rPhoto, rCost, rDrink;
  Note note;

  const Species& sp() const { return SP[species]; }
  int yearLen() const { return mode == 2 ? 365 : YEAR; }
  int live() const { int k = 0; for (int i = 0; i < n; i++) k += seg[i].alive; return k; }
  int tips() const { int k = 0; for (int i = 0; i < n; i++) k += seg[i].alive && !seg[i].kids; return k; }
  int branchCap() const { return min(3 + (int)(wood * 2.5f), MAXSEG); }
  float leafCap() const { return 1.0f + tips() * 2.5f; }
  float sugarCap() const { return 30 + roots * 15; }
  // Roots against leaves: -1 = only roots, 0 = in balance, 1 = only leaves. One root feeds 2.2 leaves.
  float lean() const { float r = roots * 2.2f; return leaves + r < .1f ? 0 : (leaves - r) / (leaves + r); }
  float leafy() const { return constrain((lean() - .2f) / .4f, 0, 1); }      // how much too many leaves, 0..1
  float rooty() const { return constrain((-lean() - .2f) / .4f, 0, 1); }     // how much too many roots, 0..1
  bool balanced() const { return fabsf(lean()) <= .2f; }
  float cost(int i) const { return (5 + seg[i].depth * 1.5f) * sp().cost; }

  void start(int s, int m, uint32_t seed) {
    memset(this, 0, sizeof(*this));
    magic = 0x54543031; species = s; mode = m; rng.s = seed | 1; sun = pores = true; speed = 1;
    cloth = 70; seeds = 5; fridge = false; lastDay = 0; soil = 55; soilFood = 70; phase = JAR; season = 0;
    if (m == 2) plantIt();            // real time starts with a sprouted seed
  }
  void plantIt() {
    bool tangled = rootMm > 50;
    phase = TREE; day = 0; lastDay = 0; health = tangled ? 60 : 100;
    sugar = 16; water = 50; food = 40; roots = tangled ? .3f : .6f; leaves = 1.2f; wood = 0; n = 0;
    addSeg(-1, 0, 1, 0, .17f, 0);
  }
  void addSeg(int p, float dx, float dy, float dz, float len, int depth) {
    int k = -1;
    for (int i = 0; i < n; i++) if (!seg[i].alive) { k = i; break; }
    if (k < 0) { if (n >= MAXSEG) return; k = n++; }
    float l = sqrtf(dx * dx + dy * dy + dz * dz);
    Seg& s = seg[k]; s.dx = dx / l * len; s.dy = dy / l * len; s.dz = dz / l * len;
    s.parent = p; s.depth = depth; s.kids = 0; s.grown = 0; s.alive = true; s.x = s.y = s.z = 0;
    if (p >= 0) seg[p].kids++;
  }
  void base(int i, float& x, float& y, float& z) const {
    x = y = z = 0;
    for (int p = seg[i].parent, g = 0; p >= 0 && g < 12; p = seg[p].parent, g++) { x += seg[p].dx * seg[p].grown; y += seg[p].dy * seg[p].grown; z += seg[p].dz * seg[p].grown; }
  }
  // 0 = yes, else why not
  int cantGrow(int i) const {
    const Seg& s = seg[i];
    if (!s.alive || s.kids >= 2 || s.depth >= MAXDEPTH) return 1;
    if (s.grown < 1) return 2;
    if (season == 3) return 3;
    if (live() >= branchCap()) return 4;
    if (sugar < cost(i)) return 5;
    if (food < 3) return 6;
    return 0;
  }
  bool isBud(int i) const { return seg[i].alive && seg[i].kids < 2 && seg[i].depth < MAXDEPTH; }
  void grow(int i) {
    sugar -= cost(i); food -= 3;
    Seg& p = seg[i]; float l = sqrtf(p.dx * p.dx + p.dy * p.dy + p.dz * p.dz);
    float ux = p.dx / l, uy = p.dy / l, uz = p.dz / l;
    // a sideways direction: random for the first child, away from the sister for the second
    float ax = rng.r(-1, 1), ay = rng.r(-.2f, .2f), az = rng.r(-1, 1), k;
    if (p.kids) for (int j = 0; j < n; j++) if (seg[j].alive && seg[j].parent == i) { ax = -seg[j].dx; ay = -seg[j].dy; az = -seg[j].dz; }
    k = ax * ux + ay * uy + az * uz; ax -= k * ux; ay -= k * uy; az -= k * uz;
    float al = sqrtf(ax * ax + ay * ay + az * az);
    if (al < .001f) { ax = 1; ay = 0; az = 0; al = 1; }
    float a = (p.kids ? rng.r(.7f, 1.1f) : rng.r(.2f, .5f)) * sp().spread, sn = sinf(a) / al, cs = cosf(a);
    float mx = 0, mz = 0; int m = 0;   // lean a little towards the empty side, for a balanced crown
    for (int j = 0; j < n; j++) if (seg[j].alive) { float x, y, z; base(j, x, y, z); mx += x + seg[j].dx; mz += z + seg[j].dz; m++; }
    mx *= 1.6f / m; mz *= 1.6f / m;
    addSeg(i, ux * cs + ax * sn - mx, uy * cs + ay * sn + sp().lift, uz * cs + az * sn - mz, .15f * powf(.85f, p.depth + 1) * rng.r(.85f, 1.15f), p.depth + 1);
  }
  void growTo(int i, float dx, float dy, float dz) {   // the player chose the way. Never into the soil
    sugar -= cost(i); food -= 3; const Seg& p = seg[i]; float x, y, z, len = .15f * powf(.85f, p.depth + 1) * rng.r(.95f, 1.15f); base(i, x, y, z);
    addSeg(i, dx, max(dy, (.02f - y - p.dy) / len), dz, len, p.depth + 1);
  }
  int kill(int i) {
    int k = 1; seg[i].alive = false;
    if (seg[i].parent >= 0) seg[seg[i].parent].kids--;
    for (int j = 0; j < n; j++) if (seg[j].alive && seg[j].parent == i) k += kill(j);
    return k;
  }
  void cut(int i) { int b = live(); int k = kill(i); leaves *= 1.0f - .8f * k / b; roots = max(.3f, roots * (1.0f - .3f * k / b)); health = max(1.0f, health - 1.5f); }

  void addWater() { soil = min(100.0f, soil + 30); }
  bool feed() { if (fertCd > 0) return false; soilFood = min(100.0f, soilFood + 35); fertCd = 15; return true; }

  void jar(float dt) {  // dt in jar days
    if (dead) return;
    const Species& s = sp(); day += dt;
    cloth = max(0.0f, cloth - (fridge ? .9f : 2.6f) * dt);
    if (mode == 0) cloth = constrain(cloth, 55, 80);   // easy: the gardener keeps the cloth damp
    if (warmDays < s.warm) { if (!fridge) warmDays += dt; }
    else if (coldDays < s.cold) { if (fridge) coldDays += dt; }
    else if (!fridge) { heat += 15 * dt; if (heat > s.warmth) { bool was = rootMm > 0; rootMm += 3.2f * dt; if (!was) note = N_ROOT; } }
    else if (rootMm > 0) rootMm += .3f * dt;
    dryT = cloth < s.dry ? dryT + dt : 0;
    wetT = !fridge && cloth > 85 ? wetT + dt : 0;
    if (dryT > 3 || wetT > 4) { cause = dryT > 3 ? 6 : 7; dryT = wetT = 0; if (seeds) seeds--; }
    if (!seeds) { dead = true; note = N_DIED; }
  }

  void newDay() {
    if (fertCd) fertCd--;
    if (hot) hot--;
    if (pests && !--pests) note = N_GONE;
    if (mode == 0) {  // the gardener
      if (soil < 35 && rng.f() < .85f) { addWater(); note = N_GARDENER; }
      if (soilFood < 35 && !fertCd && rng.f() < .3f) feed();
      sun = season != 1;
    }
    const float P[3] = {.008f, .015f, .010f};
    if (!pests && season != 3 && leaves > 1.5f && day > 8 && rng.f() < P[mode] * sp().pests) { pests = 5 + rng.next() % 5; note = N_APHIDS; }
    if (mode && !hot && season == 1 && rng.f() < (mode == 2 ? .02f : .05f)) { hot = 3 + rng.next() % 3; note = N_HEAT; }
  }

  void step(float dt, int realSeason) {
    if (dead) return;
    const Species& s = sp(); day += dt;
    int ns = mode == 2 ? realSeason : (int)(day / 30) % 4;
    if (ns != season) { season = ns; note = N_SEASON; }
    if ((int)day != lastDay) { lastDay = (int)day; newDay(); }
    bool winter = season == 3; float dorm = winter ? .35f : 1;
    const float SL[4] = {.7f, 1, .6f, .3f}, TP[4] = {14, 26, 12, 1};
    float light = SL[season] * (sun ? .9f : .54f) * (hot ? 1.1f : 1);
    float temp = (TP[season] + (hot ? 13 : 0)) * .4f + 12 + (sun ? 2 : 0) + (hot ? 4 : 0);
    if (LIVE.on && mode == 2) {
      if (LIVE.light >= 0) light = LIVE.light * 1.6f;     // a real day is half dark, so real sun counts double
      if (LIVE.temp > -90) temp = LIVE.temp;
      if (LIVE.soil >= 0) soil = LIVE.soil;
    }
    float heatf = 1 + max(0.0f, temp - 22) * .08f * s.heat;
    soil -= (1 + max(0.0f, temp - 12) * .12f) * (sun ? 1.2f : .85f) * .85f * dt;
    if (soil > 80) soil -= (soil - 80) * .35f * dt;
    soil = constrain(soil, 0, 100);
    for (int i = 0; i < n; i++) if (seg[i].grown < 1) seg[i].grown = min(1.0f, seg[i].grown + dt * .5f);
    // roots drink, leaves sweat and cook
    float up = constrain(roots * 10 * soil / 100 * dt, 0, max(0.0f, 100 - water)); water += up; soil = max(0.0f, soil - up * .2f);
    float nu = constrain(roots * 1.6f * soilFood / 100 * dt, 0, max(0.0f, 100 - food)); food += nu; soilFood = max(0.0f, soilFood - nu * .25f);
    float st = pores ? 1 : .2f; const float tl_ = leafy(), tr_ = rooty();
    water = max(0.0f, water - leaves * 1.6f * s.thirst * (.3f + light) * heatf * st * dorm * (1 + .5f * tl_ - .3f * tr_) * dt);
    if (tl_ > 0 && water < 40 && !winter) leaves = max(0.0f, leaves - .5f * tl_ * dt);   // the roots cannot keep up: it drops leaves
    float wf = constrain(water / 45, 0, 1), nf = .35f + .65f * constrain(food / 35, 0, 1);
    float photo = leaves * 3 * s.photo * light * wf * nf * st * dt;
    float pay = (roots * .35f * (1 + .6f * tr_) + leaves * .3f + wood * .12f + live() * .04f) * dorm * dt;
    sugar += photo - pay; rPhoto = photo / dt; rCost = pay / dt; rDrink = up / dt;
    if (pests) leaves = max(0.0f, leaves - .35f * s.pests * dt);
    if (sugar > 8 && !winter) {  // the rest is spent on growing
      float spend = min(sugar - 8, (.4f + (roots + leaves + wood) * .06f) * s.growth * (balanced() ? 1.2f : 1 - .35f * tr_ - .2f * tl_) * dt);
      if (food < 3) spend *= .2f;
      const float EW[4][3] = {{.34f, .33f, .33f}, {.7f, .15f, .15f}, {.15f, .7f, .15f}, {.15f, .15f, .7f}};
      float tr = spend * EW[energy][0], tl = spend * EW[energy][1], tw = spend * EW[energy][2];
      tl = min(tl, max(0.0f, leafCap() - leaves) * 2); tr = min(tr, (ROOT_CAP - roots) * 2);
      // spare roots push new leaves out fast
      roots += tr * .5f; leaves += tl * .5f * (1 + .6f * tr_); wood += tw * .15f;
      sugar -= tr + tl + tw; food = max(0.0f, food - (tr + tl + tw) * .6f * s.hunger);
    }
    sugar = min(sugar, sugarCap());
    float dmg = 0, worst = 0;
    auto hurt = [&](float d, int c) { dmg += d; if (d > worst) { worst = d; cause = c; } };
    if (sugar < 0) { sugar = 0; leaves = max(0.0f, leaves - .15f * dt); hurt(4, 1); }
    if (water < 15) hurt((15 - water) * .4f, 2);
    if (soil > 88) { roots = max(.1f, roots - .03f * dt); hurt(2.5f, 3); }
    if (food < 3) hurt(1, 4);
    if (dmg > 0) health -= dmg * s.tough * (mode ? 1 : .5f) * dt; else { health = min(100.0f, health + (balanced() ? 3 : 2) * dt); cause = 0; }
    if (health <= 0) { health = 0; dead = true; note = N_DIED; return; }
    int b = live(), g = b >= 15 && wood >= 5 ? 3 : b >= 8 && wood >= 2.5f ? 2 : b >= 3 ? 1 : 0;
    if (g > stage) { stage = g; note = N_STAGE; }
    if (!won && b >= 15 && wood >= 5 && leaves >= 10 && day >= yearLen()) { won = true; note = N_WIN; }
  }
  void run(float days, int rs) { while (days > 0 && !dead) { float d = min(days, .05f); step(d, rs); days -= d; } }

  int score() const {  // what the judge says, 0..100
    float a = min(1.0f, wood / 11) * 25 + min(1.0f, roots / 7) * 20 + min(1.0f, live() / 28.0f) * 25 + min(1.0f, leaves / max(8.0f, leafCap() * .6f)) * 15 + health * .15f;
    return (int)a;
  }
};
static const char* CAUSE[8] = {"", "No sugar left.", "It dried out.", "The roots rotted. Too wet!", "No plant food left.", "", "The cloth dried out.", "Mold. Too wet and warm."};
static const char* STAGE[4] = {"Seedling", "Sapling", "Young tree", "Pre-bonsai"};

// A careful player, for testing how hard the game is.
static void botDay(Game& g, int plan = -1) {   // plan: always put the sugar there; -1 = watch the balance
  if (g.mode && g.soil < 38) g.addWater();
  if (g.mode && g.soilFood < 45) g.feed();
  if (g.mode) g.sun = !(g.season == 1 && g.water < 60);
  g.pores = g.water > 22 || g.sugar < 6;
  g.energy = plan >= 0 ? plan : g.lean() > .1f ? 1 : g.lean() < -.1f && g.leaves < g.leafCap() ? 2 : g.wood < 5.5f ? 3 : 0;
  if (g.sugar > 14) for (int k = 0; k < g.n; k++) { int i = (k * 7 + (int)g.day) % g.n; if (!g.cantGrow(i) && g.live() < 18) { g.grow(i); break; } }
}

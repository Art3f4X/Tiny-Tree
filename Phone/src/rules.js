// The rules, line by line the same as TinyTreeStick/tree.h, lesson.h and duel.h. data.js (made by build.py) holds the stick's own numbers.
const MAXSEG = 30, MAXDEPTH = 7, ROOT_CAP = 8, YEAR = 120, JAR = 0, TREE = 1;
const [N_NONE, N_APHIDS, N_GONE, N_HEAT, N_SEASON, N_WIN, N_DIED, N_ROOT, N_STAGE, N_GARDENER] = Array(10).keys();
const min = Math.min, max = Math.max, int = Math.trunc, clamp = (v, a, b) => v < a ? a : v > b ? b : v;
const dice32 = () => Math.random() * 4294967296 >>> 0;
const SEASONS = ["Spring", "Summer", "Autumn", "Winter"], ENERGY = ["Balanced", "Roots", "Leaves", "Wood"], MODES = ["Easy", "Normal", "Real time"];
const CAUSE = ["", "No sugar left.", "It dried out.", "The roots rotted. Too wet!", "No plant food left.", "", "The cloth dried out.", "Mold. Too wet and warm."];
const STAGE = ["Seedling", "Sapling", "Young tree", "Pre-bonsai"];
const P_PEST = [.008, .015, .010], SL = [.7, 1, .6, .3], TP = [14, 26, 12, 1], EW = [[.34, .33, .33], [.7, .15, .15], [.15, .7, .15], [.15, .15, .7]];

class Game {
  constructor() { this.clear(); }
  clear() { Object.assign(this, { magic: 0, species: 0, mode: 0, phase: JAR, dead: false, won: false, sun: false, pores: false, energy: 0, speed: 0, rs: 0, day: 0, clock: 0, lastDay: 0, cloth: 0, coldDays: 0, warmDays: 0, heat: 0, rootMm: 0, dryT: 0, wetT: 0, seeds: 0, fridge: false,
    sugar: 0, water: 0, food: 0, health: 0, roots: 0, leaves: 0, wood: 0, soil: 0, soilFood: 0, fertCd: 0, pests: 0, hot: 0, season: 0, cause: 0, stage: 0, seg: [], note: 0, used: 0, id: 0, off: false }); }
  get n() { return this.seg.length; }
  next() { let s = this.rs; s ^= s << 13; s ^= s >>> 17; s ^= s << 5; return this.rs = s >>> 0; }
  f() { return (this.next() >>> 8) / 16777216; }
  r(a, b) { return a + (b - a) * this.f(); }
  sp() { return SP[this.species]; }
  yearLen() { return this.mode == 2 ? 365 : YEAR; }
  live() { let k = 0; for (const s of this.seg) k += s.alive ? 1 : 0; return k; }
  tips() { let k = 0; for (const s of this.seg) k += s.alive && !s.kids ? 1 : 0; return k; }
  branchCap() { return min(3 + int(this.wood * 2.5), MAXSEG); }
  leafCap() { return 1 + this.tips() * 2.5; }
  sugarCap() { return 30 + this.roots * 15; }
  lean() { const r = this.roots * 2.2; return this.leaves + r < .1 ? 0 : (this.leaves - r) / (this.leaves + r); }
  leafy() { return clamp((this.lean() - .2) / .4, 0, 1); }
  rooty() { return clamp((-this.lean() - .2) / .4, 0, 1); }
  balanced() { return Math.abs(this.lean()) <= .2; }
  cost(i) { return (5 + this.seg[i].depth * 1.5) * this.sp().cost; }
  start(s, m, seed) {
    this.clear(); Object.assign(this, { magic: 0x54543031, species: s, mode: m, rs: (seed | 1) >>> 0, sun: true, pores: true, speed: 1, cloth: 70, seeds: 5, soil: 55, soilFood: 70 });
    if (m == 2) this.plantIt();
  }
  plantIt() {
    const tangled = this.rootMm > 50;
    Object.assign(this, { phase: TREE, day: 0, lastDay: 0, health: tangled ? 60 : 100, sugar: 16, water: 50, food: 40, roots: tangled ? .3 : .6, leaves: 1.2, wood: 0, seg: [] });
    this.addSeg(-1, 0, 1, 0, .17, 0);
  }
  addSeg(p, dx, dy, dz, len, depth) {
    let k = this.seg.findIndex(s => !s.alive);
    if (k < 0) { if (this.n >= MAXSEG) return; k = this.n; }
    const l = Math.sqrt(dx * dx + dy * dy + dz * dz);
    this.seg[k] = { dx: dx / l * len, dy: dy / l * len, dz: dz / l * len, parent: p, depth, kids: 0, grown: 0, alive: true };
    if (p >= 0) this.seg[p].kids++;
  }
  base(i) { let x = 0, y = 0, z = 0; for (let p = this.seg[i].parent, g = 0; p >= 0 && g < 12; p = this.seg[p].parent, g++) { const s = this.seg[p]; x += s.dx * s.grown; y += s.dy * s.grown; z += s.dz * s.grown; } return [x, y, z]; }
  cantGrow(i) {
    const s = this.seg[i];
    if (!s.alive || s.kids >= 2 || s.depth >= MAXDEPTH) return 1;
    if (s.grown < 1) return 2; if (this.season == 3) return 3; if (this.live() >= this.branchCap()) return 4;
    if (this.sugar < this.cost(i)) return 5; if (this.food < 3) return 6; return 0;
  }
  isBud(i) { const s = this.seg[i]; return s.alive && s.kids < 2 && s.depth < MAXDEPTH; }
  grow(i, way = null) {   // way: the direction a finger chose (phone only)
    this.sugar -= this.cost(i); this.food -= 3;
    if (way) { const b = this.base(i), g = this.seg[i], len = .15 * Math.pow(.85, g.depth + 1) * this.r(.95, 1.15); this.addSeg(i, way[0], max(way[1], (.02 - b[1] - g.dy) / len), way[2], len, g.depth + 1); return; }   // never into the soil
    const p = this.seg[i], l = Math.sqrt(p.dx * p.dx + p.dy * p.dy + p.dz * p.dz), ux = p.dx / l, uy = p.dy / l, uz = p.dz / l;
    let ax = this.r(-1, 1), ay = this.r(-.2, .2), az = this.r(-1, 1), k;
    if (p.kids) for (const s of this.seg) if (s.alive && s.parent == i) { ax = -s.dx; ay = -s.dy; az = -s.dz; }
    k = ax * ux + ay * uy + az * uz; ax -= k * ux; ay -= k * uy; az -= k * uz;
    let al = Math.sqrt(ax * ax + ay * ay + az * az); if (al < .001) { ax = 1; ay = 0; az = 0; al = 1; }
    const a = (p.kids ? this.r(.7, 1.1) : this.r(.2, .5)) * this.sp().spread, sn = Math.sin(a) / al, cs = Math.cos(a);
    let mx = 0, mz = 0, m = 0;
    for (let j = 0; j < this.n; j++) if (this.seg[j].alive) { const [x, , z] = this.base(j); mx += x + this.seg[j].dx; mz += z + this.seg[j].dz; m++; }
    mx *= 1.6 / m; mz *= 1.6 / m;
    this.addSeg(i, ux * cs + ax * sn - mx, uy * cs + ay * sn + this.sp().lift, uz * cs + az * sn - mz, .15 * Math.pow(.85, p.depth + 1) * this.r(.85, 1.15), p.depth + 1);
  }
  kill(i) { let k = 1; const s = this.seg[i]; s.alive = false; if (s.parent >= 0) this.seg[s.parent].kids--; for (let j = 0; j < this.n; j++) if (this.seg[j].alive && this.seg[j].parent == i) k += this.kill(j); return k; }
  cut(i) { const b = this.live(), k = this.kill(i); this.leaves *= 1 - .8 * k / b; this.roots = max(.3, this.roots * (1 - .3 * k / b)); this.health = max(1, this.health - 1.5); }
  addWater() { this.soil = min(100, this.soil + 30); }
  feed() { if (this.fertCd > 0) return false; this.soilFood = min(100, this.soilFood + 35); this.fertCd = 15; return true; }
  jar(dt) {
    if (this.dead) return; const s = this.sp(); this.day += dt;
    this.cloth = max(0, this.cloth - (this.fridge ? .9 : 2.6) * dt);
    if (this.mode == 0) this.cloth = clamp(this.cloth, 55, 80);
    if (this.warmDays < s.warm) { if (!this.fridge) this.warmDays += dt; }
    else if (this.coldDays < s.cold) { if (this.fridge) this.coldDays += dt; }
    else if (!this.fridge) { this.heat += 15 * dt; if (this.heat > s.warmth) { const was = this.rootMm > 0; this.rootMm += 3.2 * dt; if (!was) this.note = N_ROOT; } }
    else if (this.rootMm > 0) this.rootMm += .3 * dt;
    this.dryT = this.cloth < s.dry ? this.dryT + dt : 0; this.wetT = !this.fridge && this.cloth > 85 ? this.wetT + dt : 0;
    if (this.dryT > 3 || this.wetT > 4) { this.cause = this.dryT > 3 ? 6 : 7; this.dryT = this.wetT = 0; if (this.seeds) this.seeds--; }
    if (!this.seeds) { this.dead = true; this.note = N_DIED; }
  }
  newDay() {
    if (this.fertCd) this.fertCd--; if (this.hot) this.hot--; if (this.pests && !--this.pests) this.note = N_GONE;
    if (this.mode == 0) {
      if (this.soil < 35 && this.f() < .85) { this.addWater(); this.note = N_GARDENER; }
      if (this.soilFood < 35 && !this.fertCd && this.f() < .3) this.feed();
      this.sun = this.season != 1;
    }
    if (!this.pests && this.season != 3 && this.leaves > 1.5 && this.day > 8 && this.f() < P_PEST[this.mode] * this.sp().pests) { this.pests = 5 + this.next() % 5; this.note = N_APHIDS; }
    if (this.mode && !this.hot && this.season == 1 && this.f() < (this.mode == 2 ? .02 : .05)) { this.hot = 3 + this.next() % 3; this.note = N_HEAT; }
  }
  step(dt, real) {
    if (this.dead) return; const s = this.sp(); this.day += dt;
    const ns = this.mode == 2 ? real : int(this.day / 30) % 4; if (ns != this.season) { this.season = ns; this.note = N_SEASON; }
    if (int(this.day) != this.lastDay) { this.lastDay = int(this.day); this.newDay(); }
    const winter = this.season == 3, dorm = winter ? .35 : 1, sun = this.sun, hot = this.hot;
    const light = SL[this.season] * (sun ? .9 : .54) * (hot ? 1.1 : 1), temp = (TP[this.season] + (hot ? 13 : 0)) * .4 + 12 + (sun ? 2 : 0) + (hot ? 4 : 0);
    const heatf = 1 + max(0, temp - 22) * .08 * s.heat;
    this.soil -= (1 + max(0, temp - 12) * .12) * (sun ? 1.2 : .85) * .85 * dt; if (this.soil > 80) this.soil -= (this.soil - 80) * .35 * dt; this.soil = clamp(this.soil, 0, 100);
    for (const g of this.seg) if (g.grown < 1) g.grown = min(1, g.grown + dt * .5);
    const up = clamp(this.roots * 10 * this.soil / 100 * dt, 0, max(0, 100 - this.water)); this.water += up; this.soil = max(0, this.soil - up * .2);
    const nu = clamp(this.roots * 1.6 * this.soilFood / 100 * dt, 0, max(0, 100 - this.food)); this.food += nu; this.soilFood = max(0, this.soilFood - nu * .25);
    const st = this.pores ? 1 : .2, tl_ = this.leafy(), tr_ = this.rooty();
    this.water = max(0, this.water - this.leaves * 1.6 * s.thirst * (.3 + light) * heatf * st * dorm * (1 + .5 * tl_ - .3 * tr_) * dt);
    if (tl_ > 0 && this.water < 40 && !winter) this.leaves = max(0, this.leaves - .5 * tl_ * dt);
    const wf = clamp(this.water / 45, 0, 1), nf = .35 + .65 * clamp(this.food / 35, 0, 1);
    const photo = this.leaves * 3 * s.photo * light * wf * nf * st * dt, pay = (this.roots * .35 * (1 + .6 * tr_) + this.leaves * .3 + this.wood * .12 + this.live() * .04) * dorm * dt;
    this.sugar += photo - pay; if (this.pests) this.leaves = max(0, this.leaves - .35 * s.pests * dt);
    if (this.sugar > 8 && !winter) {
      let spend = min(this.sugar - 8, (.4 + (this.roots + this.leaves + this.wood) * .06) * s.growth * (this.balanced() ? 1.2 : 1 - .35 * tr_ - .2 * tl_) * dt);
      if (this.food < 3) spend *= .2;
      const w = EW[this.energy]; let tr = spend * w[0], tl = spend * w[1], tw = spend * w[2];
      tl = min(tl, max(0, this.leafCap() - this.leaves) * 2); tr = min(tr, (ROOT_CAP - this.roots) * 2);
      this.roots += tr * .5; this.leaves += tl * .5 * (1 + .6 * tr_); this.wood += tw * .15;
      this.sugar -= tr + tl + tw; this.food = max(0, this.food - (tr + tl + tw) * .6 * s.hunger);
    }
    this.sugar = min(this.sugar, this.sugarCap());
    let dmg = 0, worst = 0; const hurt = (d, c) => { dmg += d; if (d > worst) { worst = d; this.cause = c; } };
    if (this.sugar < 0) { this.sugar = 0; this.leaves = max(0, this.leaves - .15 * dt); hurt(4, 1); }
    if (this.water < 15) hurt((15 - this.water) * .4, 2);
    if (this.soil > 88) { this.roots = max(.1, this.roots - .03 * dt); hurt(2.5, 3); }
    if (this.food < 3) hurt(1, 4);
    if (dmg > 0) this.health -= dmg * s.tough * (this.mode ? 1 : .5) * dt; else { this.health = min(100, this.health + (this.balanced() ? 3 : 2) * dt); this.cause = 0; }
    if (this.health <= 0) { this.health = 0; this.dead = true; this.note = N_DIED; return; }
    const b = this.live(), g = b >= 15 && this.wood >= 5 ? 3 : b >= 8 && this.wood >= 2.5 ? 2 : b >= 3 ? 1 : 0;
    if (g > this.stage) { this.stage = g; this.note = N_STAGE; }
    if (!this.won && b >= 15 && this.wood >= 5 && this.leaves >= 10 && this.day >= this.yearLen()) { this.won = true; this.note = N_WIN; }
  }
  run(days, rs) { while (days > 0 && !this.dead) { const d = min(days, .05); this.step(d, rs); days -= d; } }
  score() { return int(min(1, this.wood / 11) * 25 + min(1, this.roots / 7) * 20 + min(1, this.live() / 28) * 25 + min(1, this.leaves / max(8, this.leafCap() * .6)) * 15 + this.health * .15); }
}

const [A_WATER, A_FEED, A_GROW, A_CUT, A_SUN, A_ENERGY, A_PORES, A_SPEED, A_N] = Array(9).keys();
function tipFor(g) {   // [text, action] or null
  if (g.phase != TREE || g.dead) return null; const own = g.mode != 0;
  if (own && g.soil < 38) return ["Give it water", A_WATER];
  if (own && g.sun && (g.hot || (g.season == 1 && g.water < 45))) return ["Move it to the shade", A_SUN];
  if (g.pores && g.water < 20) return ["Close the pores", A_PORES];
  if (!g.pores && (g.water > 45 || g.sugar < 5)) return ["Open the pores", A_PORES];
  if (own && g.soilFood < 40 && !g.fertCd) return ["Give plant food", A_FEED];
  if (own && !g.sun && !g.hot && (g.season != 1 || g.water > 75)) return ["Move it to the sun", A_SUN];
  if (g.season == 3) return null;
  const small = g.live() < g.branchCap(), full = g.leaves >= g.leafCap() - .3, l = g.lean();
  if (l > .15 && g.roots < 7.9 && g.energy != 1) return ["Sugar to Roots", A_ENERGY];
  if (l < -.15 && !full && g.energy != 2) return ["Sugar to Leaves", A_ENERGY];
  if (g.sugar > 12 && small && g.live() < 24) for (let i = 0; i < g.n; i++) if (!g.cantGrow(i)) return ["Grow a branch", A_GROW];
  if ((g.balanced() || full) && !small && g.energy != 3 && Math.abs(l) < .12) return ["Sugar to Wood", A_ENERGY];
  if (l < -.15 && full && !small && g.energy != 3) return ["Sugar to Wood", A_ENERGY];
  return null;
}
function followTips(g) {
  for (let k = 0; k < 8; k++) { const t = tipFor(g); if (!t) return;
    if (t[1] == A_WATER) g.addWater(); else if (t[1] == A_FEED) g.feed(); else if (t[1] == A_SUN) g.sun = !g.sun; else if (t[1] == A_PORES) g.pores = !g.pores;
    else if (t[1] == A_ENERGY) g.energy = t[0][9] == 'R' ? 1 : t[0][9] == 'L' ? 2 : 3;
    else { for (let i = 0; i < g.n; i++) if (!g.cantGrow(i)) { g.grow(i); break; } return; } }
}
function botDay(g, plan = -1) {
  if (g.mode && g.soil < 38) g.addWater(); if (g.mode && g.soilFood < 45) g.feed(); if (g.mode) g.sun = !(g.season == 1 && g.water < 60);
  g.pores = g.water > 22 || g.sugar < 6;
  g.energy = plan >= 0 ? plan : g.lean() > .1 ? 1 : g.lean() < -.1 && g.leaves < g.leafCap() ? 2 : g.wood < 5.5 ? 3 : 0;
  if (g.sugar > 14) for (let k = 0; k < g.n; k++) { const i = (k * 7 + int(g.day)) % g.n; if (!g.cantGrow(i) && g.live() < 18) { g.grow(i); break; } }
}

// ---- the battle
const [M_NONE, M_LEAF, M_BARK, M_SPECIAL] = Array(4).keys(), [D_LOBBY, D_FIGHT, D_OVER, D_GONE] = Array(4).keys(), K_SP = [136, 123, 178, 165, 162, 130];
const SPECIAL = ["Old roots", "Fire leaves", "Acorn bombs", "Needle rain", "Whip", "Blossom sip"];
const SPECIAL_WHAT = ["also heals you", "keeps burning", "hits hardest", "goes through bark", "drains their charge", "drinks their health"];
function packTree(g) {
  const at = []; let k = 0; for (const s of g.seg) at.push(s.alive ? k++ : -1);
  const p = { n: k, dead: g.dead ? 1 : 0, species: g.species, season: g.season, day: int(g.day) & 65535, health: int(g.health), water: int(g.water), soil: int(clamp(g.soil, 0, 100)), leaves5: int(min(255, g.leaves * 5)), wood10: int(min(255, g.wood * 10)), seg: [] };
  g.seg.forEach((s, i) => { if (at[i] < 0) return; const f = 127 / .25 * s.grown, c = v => int(clamp(v * f, -127, 127)); p.seg[at[i]] = [s.parent < 0 ? -1 : at[s.parent], c(s.dx), c(s.dy), c(s.dz)]; });
  return p;
}
function unpackTree(p) {
  const g = new Game(), f = .25 / 127; Object.assign(g, { rs: 7, mode: 2, phase: TREE, sun: true, pores: true, species: p.species, season: p.season, day: p.day, health: p.health, water: p.water, soil: p.soil, leaves: p.leaves5 / 5, wood: p.wood10 / 10, dead: !!p.dead });
  g.seg = p.seg.map(s => ({ parent: s[0], dx: s[1] * f, dy: s[2] * f, dz: s[3] * f, grown: 1, alive: true, kids: 0, depth: 0 }));
  for (const s of g.seg) { if (s.parent >= 0) g.seg[s.parent].kids++; let d = 0; for (let q = s.parent; q >= 0; q = g.seg[q].parent) d++; s.depth = d; }
  return g;
}
const whole = (v, a, b) => Number.isInteger(v) && v >= a && v <= b;
function packetOk(p) {   // anything can come in over the air: trust nothing
  if (!p || typeof p != 'object' || !whole(p.n, 1, MAXSEG) || !Array.isArray(p.seg) || p.seg.length != p.n || !whole(p.species, 0, 5) || !whole(p.season, 0, 3) || !whole(p.day, 0, 65535) || !whole(p.leaves5, 0, 255) || !whole(p.wood10, 0, 255)) return false;
  for (const k of ['health', 'water', 'soil']) if (!whole(p[k], 0, 100)) return false; if (!whole(p.dead, 0, 1)) return false;
  for (const s of p.seg) if (!Array.isArray(s) || s.length != 4 || !whole(s[0], -1, p.n - 1) || !s.every(v => whole(v, -127, 127))) return false;
  for (let i = 0; i < p.n; i++) { let q = i, hops = 0; while (q >= 0) { if (++hops > MAXSEG) return false; q = p.seg[q][0]; } }
  return true;
}
const choiceOk = c => c && typeof c == 'object' && whole(c.move, 0, 3) && whole(c.power, 0, 100);
function duelOk(m) { return !!m && m.k == 'TTB1' && /^[0-9A-F]{6}$/.test(m.from) && typeof m.to == 'string' && whole(m.nonce, 1, 4294967295) && whole(m.peer, 0, 4294967295) && whole(m.fighting, 0, 1) && whole(m.round, 0, 255) && choiceOk(m.now) && choiceOk(m.before) && whole(m.roots10, 0, 100) && packetOk(m.tree); }
function inBalance(p, r10) { const l = p.leaves5 * 2, r = int(min(r10, 100) * 22 / 10); return Math.abs(l - r) * 5 <= l + r; }
function fighterOf(p, r10, nonce) {
  const f = { sp: p.species, burn: 0, nonce: nonce >>> 0 }; f.maxhp = f.hp = max(20, int((34 + int(min(r10, 100) * 63 / 100)) * (50 + int(p.health / 2)) / 100));
  f.dmg = 8 + int(min(p.leaves5, 125) * 11 / 100); f.armor = int(min(p.wood10, 120) * 4 / 100); f.left = f.hp; f.charge = inBalance(p, r10) ? 2 : 1; return f;
}
function hit(a, b, ca, cb, round) {
  let r = a.nonce + b.nonce * 3 + round * 7919 >>> 0; r = (r ^ r >>> 16) >>> 0; r = Math.imul(r, 0x7feb352d) >>> 0; r = (r ^ r >>> 15) >>> 0; r = Math.imul(r, 0x846ca68b) >>> 0; r = (r ^ r >>> 16) >>> 0;
  const o = { c: ca, dmg: 0, heal: 0, thorns: 0, burned: 0, crit: false, weak: false }, late = round > 12 ? (round - 12) * 15 : 0;
  if (ca.move == M_BARK) { o.heal = late ? 0 : int(a.maxhp * (2 + int(ca.power / 25)) / 100); return o; }
  let d = int(int(a.dmg * (60 + int(ca.power * 8 / 10)) / 100) * (90 + r % 21) / 100); const sp = ca.move == M_SPECIAL;
  if (sp) { d = int(d * K_SP[a.sp] / 100); if (cb.move == M_LEAF) { d = int(d * 75 / 100); o.weak = true; } }
  if ((r >>> 8 & 127) < 10 + int(ca.power / 8)) { d = int(d * 3 / 2); o.crit = true; }
  if (!(sp && a.sp == 3)) d -= b.armor;
  if (!sp && cb.move == M_BARK) { d = int(d * (60 - int(cb.power * 4 / 10)) / 100); o.thorns = 2 + b.armor + int(cb.power / 20); }
  d += int(d * late / 100); o.dmg = max(1, d); if (sp && a.sp == 0) o.heal = int(a.maxhp * 10 / 100); if (sp && a.sp == 5) o.heal = int(o.dmg / 2);
  return o;
}
function fightRound(a, b, ca, cb, round) {
  ca = { ...ca }; cb = { ...cb }; if (ca.move == M_SPECIAL && a.charge < 3) ca.move = M_LEAF; if (cb.move == M_SPECIAL && b.charge < 3) cb.move = M_LEAF;
  const oa = hit(a, b, ca, cb, round), ob = hit(b, a, cb, ca, round);
  a.charge = ca.move == M_SPECIAL ? 0 : min(3, a.charge + 1); b.charge = cb.move == M_SPECIAL ? 0 : min(3, b.charge + 1);
  if (ca.move == M_SPECIAL && a.sp == 4) b.charge = 0; if (cb.move == M_SPECIAL && b.sp == 4) a.charge = 0;
  oa.burned = a.burn ? 4 : 0; ob.burned = b.burn ? 4 : 0; if (a.burn) a.burn--; if (b.burn) b.burn--;
  if (ca.move == M_SPECIAL && a.sp == 1) b.burn = 3; if (cb.move == M_SPECIAL && b.sp == 1) a.burn = 3;
  a.left = min(a.maxhp, a.hp + oa.heal - ob.dmg - oa.thorns - oa.burned); b.left = min(b.maxhp, b.hp + ob.heal - oa.dmg - ob.thorns - ob.burned);
  a.hp = max(0, a.left); b.hp = max(0, b.left); return [oa, ob];
}
const NO_MOVE = { move: 0, power: 0 };
class Duel {
  begin(id, tree, r10, n) { Object.assign(this, { me: id, foe: '', want: false, bot: false, nonce: (n | 1) >>> 0, foeNonce: 0, heard: 0, state: D_LOBBY, round: 0, now: NO_MOVE, before: NO_MOVE, myTree: tree, foeTree: null, myRoots: r10, a: null, b: null, oa: null, ob: null, fresh: false }); }
  challenge(id) { this.foe = id; this.want = true; }
  fight(t, r10, n, ms) { this.foeTree = t; this.foeNonce = n; this.a = fighterOf(this.myTree, this.myRoots, this.nonce); this.b = fighterOf(t, r10, n); this.state = D_FIGHT; this.round = 1; this.now = this.before = NO_MOVE; this.heard = ms; }
  out() { return { k: 'TTB1', from: this.me, to: this.want ? this.foe : '', nonce: this.nonce, peer: this.foeNonce, fighting: this.state != D_LOBBY ? 1 : 0, round: this.round, now: this.now, before: this.before, roots10: this.myRoots, tree: this.myTree }; }
  in(m, ms) {
    if (this.bot || !this.want || m.from != this.foe || m.to != this.me) return;
    if (this.state == D_LOBBY && (!m.fighting || m.peer == this.nonce)) this.fight(m.tree, m.roots10, m.nonce, ms);
    if (this.state == D_LOBBY || this.state == D_GONE || m.nonce != this.foeNonce) return;
    this.heard = ms; if (this.state != D_FIGHT || !this.now.move || !m.fighting) return;
    if (m.round == this.round && m.now.move) this.step(m.now); else if (m.round == this.round + 1 && m.before.move) this.step(m.before);
  }
  choose(c) { if (this.state == D_FIGHT && !this.now.move) this.now = c; }
  step(theirs) { [this.oa, this.ob] = fightRound(this.a, this.b, this.now, theirs, this.round); this.before = this.now; this.now = NO_MOVE; this.round++; this.fresh = true; if (!this.a.hp || !this.b.hp || this.round > 40) this.state = D_OVER; }
  tick(ms, dice) {
    if (this.state != D_FIGHT) return;
    if (this.bot) { if (this.now.move) { const d = dice >>> 8 & 127; this.step({ power: 25 + dice % 60, move: this.b.charge >= 3 && d < 75 ? M_SPECIAL : this.a.charge >= 3 ? (d < 90 ? M_LEAF : M_BARK) : d < 82 ? M_LEAF : M_BARK }); } }
    else if (ms - this.heard > 8000) this.state = D_GONE;
  }
  result() { const x = int(this.a.left * 1000 / this.a.maxhp), y = int(this.b.left * 1000 / this.b.maxhp); return x > y ? 1 : x < y ? -1 : 0; }
}

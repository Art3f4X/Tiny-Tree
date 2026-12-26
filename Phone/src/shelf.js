// The shelf: every finished tree is kept with its name and medal, and can go to battle. And the goals.
const SHELF_MAX = 60, NAMES = ["Pip", "Mos", "Knoest", "Twig", "Bolle", "Spriet", "Kruin", "Fien", "Boris", "Saar", "Joep", "Lotte", "Guus", "Roos", "Bas", "Noor", "Teun", "Sien", "Droppie", "Kwast"], MEDAL = [[90, 100, 90], [206, 134, 74], [206, 216, 226], [255, 210, 60]];
const U_SHADE = 1, U_CUT = 2, U_PORES = 4, U_TIPS = 8;   // what was used on a tree, for the goals
let shelf = [], done = {}, shelfPage = 0, openId = 0, fighterAt = 0, sureGone = false, fresh_ = [], shelfFull = false;
const cleanName = s => String(s).normalize('NFD').replace(/[^\x20-\x7e]/g, '').trim().slice(0, 10);
function shelfOk(e) { return e && typeof e == 'object' && whole(e.id, 1, 4294967295) && typeof e.name == 'string' && whole(e.r10, 0, 100) && whole(e.pts, 0, 100) && Array.isArray(e.parts) && e.parts.length == 4 && packetOk(e.t); }
function shelfLoad() { try { const l = JSON.parse(HW.get('shelf')); shelf = Array.isArray(l) ? l.filter(shelfOk) : []; } catch { shelf = []; } try { done = JSON.parse(HW.get('goals')) || {}; } catch { done = {}; } for (const e of shelf) beaten(e.t.species); for (const m of [1, 2]) { const t = read(m); if (t && t.won) beaten(t.species); } }
const shelfSave = () => { if (!testing) HW.put('shelf', JSON.stringify(shelf)); }, treeOf = e => e.g || Object.defineProperty(e, 'g', { value: Object.assign(unpackTree(e.t), { roots: e.r10 / 10 }), configurable: true }).g;   // the drawable tree is not saved
function shelve() {   // called when the tree wins, and again when it is saved later on: the shelf keeps its best day
  if (!G.won || G.dead || lesson || G.off) return; if (!G.id) G.id = (dice32() | 1) >>> 0; const j = judge(G), was = shelf.find(e => e.id == G.id); if (was && was.pts >= j.total) return;
  if (!was && shelf.length >= SHELF_MAX) { shelfFull = true; return; }
  const e = { id: G.id, name: was ? was.name : NAMES.find(n => !shelf.some(q => q.name == n)) || 'Boom ' + (shelf.length + 1), pts: j.total, parts: [j.outline, j.balance, j.space, j.care].map(v => Math.round(v * 100)), days: int(G.day), mode: G.mode, r10: roots10(G), t: Object.assign(packTree(G), { soil: 70, water: 90 }) };
  if (was) shelf[shelf.indexOf(was)] = e; else shelf.unshift(e); shelfSave();
}

// ---- goals: [name, English, Dutch, test]
const GOALS_ = [
  ["first", "Grow a bonsai", "Maak een bonsai", () => true], ["gold", "Win gold", "Win goud", (g, j) => medalOf(j.total) == 3],
  ["lean", "A leaning tree", "Een scheve boom", (g, j) => j.lean > .3], ["even", "In perfect balance", "Precies in balans", (g, j) => j.balance >= .9],
  ["low", "A branch down low", "Een tak bij de grond", (g, j) => j.low < .08], ["wide", "Perfect outline", "De mooiste vorm", (g, j) => j.outline >= .85],
  ["sunny", "Win without shade", "Win zonder schaduw", g => g.mode && !(g.used & U_SHADE)], ["whole", "Win without cutting", "Win zonder knippen", g => !(g.used & U_CUT)],
  ["open", "Win with pores open", "Win met poren open", g => !(g.used & U_PORES)], ["alone", "Win with tips off", "Win zonder tips", g => g.mode && !(g.used & U_TIPS)],
  ["six", "All 6 kinds of trees", "Alle 6 soorten bomen", () => new Set(shelf.map(e => e.t.species)).size == 6], ["fight", "Win a tree battle", "Win een boomgevecht", null]
];
const goalName = q => q.tree ? F("New tree: %s", L_(SP[q.tree].name)) : q[dutch ? 2 : 1];
// the first 2 trees are open from the start; beating tree 1, 2, 3 or 4 (on any level) opens tree 3, 4, 5 or 6, for good
const isOpen = s => s < 2 || !!done['k' + (s - 2)];
function beaten(s, tell) { if (done['k' + s]) return; done['k' + s] = 1; if (!testing) HW.put('goals', JSON.stringify(done)); if (tell && s < 4) fresh_.push({ tree: s + 2 }); }
function goalDone(q) { if (done[q[0]] || testing) return; done[q[0]] = 1; HW.put('goals', JSON.stringify(done)); fresh_.push(q); }
function checkGoals() { if (!G.won || G.dead || lesson) return; beaten(G.species, true); const j = judge(G); for (const q of GOALS_) if (q[3] && !done[q[0]] && q[3](G, j)) goalDone(q); }
function finish() { fresh_ = []; shelfFull = false; shelve(); checkGoals(); }

// ---- pictures
function medal(x, y, m) { const c = MEDAL[m]; box(x + 1, y - 3, 2, 3, C(200, 60, 50)); box(x + 4, y - 3, 2, 3, C(60, 100, 200)); ell(x + 3, y + 3, 3.4, 3.4, c[0], c[1], c[2], .6); }
const MARKS = [["Shape", [120, 210, 90]], ["Even", [84, 168, 255]], ["Space", [255, 206, 60]], ["Care", [255, 110, 120]]];
function marks(y, parts, ms) { MARKS.forEach(([n, c], i) => gauge((i % 2 ? 70 : 3) + OX, y + (i >> 1) * 11, L_(n), parts[i] / 100, C(...c), false, ms)); }   // what the judge thinks
function better(parts, g) { const i = parts.indexOf(min(...parts)); return parts[i] >= 90 ? "Perfect!" : i == 0 ? "Wide below, narrow on top" : i == 1 ? "Fill the empty side" : i == 2 ? "Give branches more room" : g.wood < 9 ? "a thicker trunk" : g.live() < 26 ? "more branches" : g.roots < 7 ? "more roots" : "more leaves"; }
function head(t, back) { YO = 0; dim(0, 0, W, 14); center(4, t, LIME); backArrow(back); }
function pager(y, n, at, set) { if (n < 2) return; btn(4, y, 34, 18, 'left', '<', () => { play(T.T_TICK); set((at + n - 1) % n); }, { text: '' }); btn(W - 38, y, 34, 18, 'right', '>', () => { play(T.T_TICK); set((at + 1) % n); }, { text: '' }); center(y + 5, `${at + 1} / ${n}`, INK); }
function drawShelf(ms) {
  YO = MID; backdrop(bg, { night: 0, heat: 0, sun: true }, ms, 1); YO = 0; for (let y = 14; y < H; y++) box(0, y, W, 1, y % 24 ? C(74, 52, 36) : C(56, 38, 26)); head(L_("Shelf"), () => { play(T.T_BACK); go(TITLE); });
  const rows = max(1, int((H - 14 - 24 - BOT) / 92)), gap = int((H - 14 - 24 - BOT) / rows), per = rows * 2, n = max(1, Math.ceil(shelf.length / per)); shelfPage = min(shelfPage, n - 1);
  for (let r = 0; r < rows; r++) {
    const y = 14 + gap * (r + 1) - 18; box(0, y, W, 4, C(176, 126, 78)); box(0, y + 4, W, 2, C(96, 62, 38));
    for (let c = 0; c < 2; c++) { const e = shelf[shelfPage * per + r * 2 + c], x = int(W * (c * 2 + 1) / 4); if (!e) continue; smallTree(treeOf(e), x, y - 17, .5, ms, ms * .0003 + c, 0); const w = e.name.length * 6 - 1, on = zone(x - int(W / 4), y - gap + 18, int(W / 2), gap, () => { openId = e.id; sureGone = false; play(T_TREE[e.t.species]); go(VIEW); }, 'tree' + (r * 2 + c)); medal(x - int((w + 11) / 2), y + 9, medalOf(e.pts)); text(x - int((w + 11) / 2) + 11, y + 8, e.name, on ? C(255, 255, 255) : INK); }
  }
  if (!shelf.length) { dim(0, 40, W, 40); center(46, L_("Still empty."), INK); center(58, L_("Finished trees"), SOFT); center(68, L_("come to stand here"), SOFT); }
  YO = H - 240; pager(218 - BOT, n, shelfPage, v => shelfPage = v);
}
function drawView(ms) {
  const e = shelf.find(q => q.id == openId); if (!e) { go(SHELF); return; } const g = treeOf(e);
  YO = MID; backdrop(g, { night: 0, heat: 0, sun: true }, ms, 1); cy_ = cos(yaw); sy_ = sin(yaw); moss(g, 1); tree(g, 1, ms); head(e.name, () => { play(T.T_BACK); go(SHELF); });
  dim(0, 15, W, 26); medal(5, 24, medalOf(e.pts)); text(17, 18, L_(SP[e.t.species].name) + ', ' + L_(MODES[e.mode]), INK); text(17, 29, F("%d points, day %d", e.pts, e.days), C(255, 226, 120));
  YO = EX; box(0, 172, W, 68 + BOT, PANEL); box(0, 171, W, 1, C(70, 100, 60)); marks(175, e.parts, ms); const w = int(W / 2) - 5;
  btn(4, 198, w, 19, 'pen', "Name", () => { play(T.T_OK); HW.ask(L_("Name of your tree"), e.name, s => { s = cleanName(s || ''); if (s) { e.name = s; shelfSave(); } }); }); btn(int(W / 2) + 1, 198, w, 19, 'heart', "Battle", () => { play(T.T_OK); battleOpen(e.id); });
  btn(4, 219, w, 19, 'cut', sureGone ? "Sure?" : "Remove", () => { if (!sureGone) { sureGone = true; play(T.T_NO); return; } shelf = shelf.filter(q => q.id != e.id); shelfSave(); for (const m of [1, 2]) { const t = read(m); if (t && t.id == e.id) { t.off = true; if (!testing) HW.put(key(m), JSON.stringify(t)); } } play(T.T_SNIP); go(SHELF); }, { red: sureGone }); btn(int(W / 2) + 1, 219, w, 19, 'left', "Back", () => { play(T.T_BACK); go(SHELF); });
}
let goalPage = 0;
function drawGoals(ms) {
  YO = MID; backdrop(P, { night: 0, heat: 0, sun: true }, ms, 1); YO = 0; dim(0, 0, W, H); head(L_("Goals") + ` ${GOALS_.filter(q => done[q[0]]).length}/${GOALS_.length}`, () => { play(T.T_BACK); go(TITLE); });
  const per = min(12, int((H - 14 - 26 - BOT) / 20)), n = Math.ceil(GOALS_.length / per); goalPage = min(goalPage, n - 1); GOALS_.slice(goalPage * per, goalPage * per + per).forEach((q, i) => { const y = 20 + i * 20, ok = done[q[0]]; box(4, y, W - 8, 17, ok ? C(30, 66, 28) : C(16, 26, 18)); frame(4, y, W - 8, 17, ok ? LIME : C(60, 78, 56)); if (ok) icon(8, y + 4, 'ok'); else frame(9, y + 5, 7, 7, SOFT); text(W < 155 ? 19 : 21, y + 5, goalName(q), ok ? INK : SOFT); });
  YO = H - 240; pager(218 - BOT, n, goalPage, v => goalPage = v);
}

// ---- who fights: your growing trees and everything on the shelf
function fighters() { const l = []; for (const m of [1, 2]) { const t = read(m); if (strength(t)) l.push({ id: t.id || 0, g: t, r10: roots10(t), name: L_(t.sp().name) }); } for (const e of shelf) if (!l.some(q => q.id == e.id)) l.push({ id: e.id, g: treeOf(e), r10: e.r10, name: e.name }); return l; }

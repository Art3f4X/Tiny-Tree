// Touch: everything you can see can be tapped. Each picture leaves a list of zones behind; a tap runs the topmost zone it hits.
let zones = [], finger = null, hotIcon = '';
const inside = (z, p) => p && p.x >= z[0] && p.x < z[0] + z[2] && p.y >= z[1] && p.y < z[1] + z[3];
function zone(x, y, w, h, fn, name = '') { const z = [x, y + YO, w, h, fn, name]; zones.push(z); return inside(z, finger); }
function tapped(x, y) { lastInput = millis(); if (asleep) { wake(); return; } for (let i = zones.length - 1; i >= 0; i--) if (inside(zones[i], { x, y })) { zones[i][4](x, y); return; } }
const INKS = { b: [84, 168, 255], w: [240, 244, 250], g: [96, 200, 74], k: [16, 40, 16], y: [255, 214, 70], r: [240, 90, 70], n: [150, 100, 60], o: [206, 160, 104], p: [190, 120, 235], s: [120, 134, 150] };
const ICON = {
  water: ["....b....", "....b....", "...bbb...", "..bbbbb..", "..bwbbb..", "..bwbbb..", "..bbbbb..", "...bbb..."], feed: ["..p.p.p..", "...ppp...", "..ppppp..", ".ppwwwpp.", ".pwpppwp.", ".ppwwwpp.", ".ppppppp.", "..ppppp.."],
  sun: ["....y....", ".y.yyy.y.", "..yyyyy..", "y.yyyyy.y", "..yyyyy..", ".y.yyy.y.", "....y....", "........."], shade: ["...yy....", "..ywww...", "..wwwww..", ".wwwwwww.", "wwwwwwwww", "wwwwwwwww", ".sssssss.", "........."],
  cut: ["w.......w", ".w.....w.", "..w...w..", "...www...", "....w....", ".rr...rr.", "r..r.r..r", ".rr...rr."], open: ["...ggg...", "..ggggg..", ".ggkkkgg.", "ggkkkkkgg", "ggkkkkkgg", ".ggkkkgg.", "..ggggg..", "...ggg..."], shut: ["...ggg...", "..ggggg..", ".ggggggg.", "ggggggggg", "gkkkkkkkg", ".ggggggg.", "..ggggg..", "...ggg..."],
  mix: ["...gg....", "..gggg...", "...gg....", "....o....", "..ooooo..", "....n....", "...n.n...", "..n...n.."], roots: ["....n....", "....n....", "...nnn...", "..n.n.n..", ".n..n..n.", ".n..n..n.", "n..n.n..n", "n..n.n..n"], leaves: ["......gg.", "....gggg.", "..gggggg.", ".ggggggg.", ".gggggg..", ".ggggg...", ".ngg.....", "n........"], wood: ["..nnnnn..", ".nooooon.", "noonnnoon", "nononnoon", "noonnooon", "nooooooon", ".nooooon.", "..nnnnn.."],
  pause: ["..ww.ww..", "..ww.ww..", "..ww.ww..", "..ww.ww..", "..ww.ww..", "..ww.ww..", "..ww.ww..", "........."], x1: ["...w.....", "...ww....", "...www...", "...wwww..", "...www...", "...ww....", "...w.....", "........."], x2: ["w...w....", "ww..ww...", "www.www..", "wwwwwwww.", "www.www..", "ww..ww...", "w...w....", "........."],
  menu: [".........", "wwwwwwwww", ".........", "wwwwwwwww", ".........", "wwwwwwwww", ".........", "........."], cold: ["....w....", "..w.w.w..", "...www...", ".wwwwwww.", "...www...", "..w.w.w..", "....w....", "........."], plant: ["gg.....gg", ".ggg.ggg.", "..ggggg..", "....g....", "....g....", ".nnnnnnn.", "..nnnnn..", "..nnnnn.."],
  left: ["....w....", "...ww....", "..www....", ".wwww....", "..www....", "...ww....", "....w....", "........."], right: ["....w....", "....ww...", "....www..", "....wwww.", "....www..", "....ww...", "....w....", "........."], ok: [".........", "........g", ".......gg", "g.....gg.", "gg...gg..", ".gg.gg...", "..ggg....", "...g....."],
  fall: ["......rr.", "....rryr.", "..rryrr..", ".rryrrrr.", ".ryrrrr..", ".rrrrr...", ".nrr.....", "n........"], pen: [".......ww", "......yyw", ".....yyy.", "....yyy..", "...yyy...", "..oyy....", "..oo.....", ".s......."], lock: ["...www...", "..w...w..", "..w...w..", ".yyyyyyy.", ".yyy.yyy.", ".yyy.yyy.", ".yyyyyyy.", "........."], shelf: [".gg...gg.", "ggg..gggg", ".n....nn.", "ooooooooo", ".........", ".gg..ggg.", "..n...n..", "ooooooooo"], goal: ["k..rrrrr.", "s.rrrrrr.", "s.rrrrr..", "s.rrrrrr.", "s........", "s........", "s........", "sss......"], bug: ["y.......y", ".y.yyy.y.", "..yyyyy..", "yyykykyyy", "..yyyyy..", "yyyyyyyyy", "..yyyyy..", ".y.yyy.y."], heat: ["...r.....", "...rr....", "..rrr.r..", ".rryrrr..", ".ryyyrr..", ".ryyyyr..", ".rryyrr..", "..rrrr..."], dot: [".........", "....g....", "...ggg...", "..ggggg..", "...ggg...", "....g....", ".........", "........."], heart: [".rr...rr.", "rrrr.rrrr", "rrrrrrrrr", "rrrrrrrrr", ".rrrrrrr.", "..rrrrr..", "...rrr...", "....r...."], leaf2: ["......gg.", "....gggg.", "..gggggg.", ".ggggggg.", ".gggggg..", ".ggggg...", ".ngg.....", "n........"]
};
function icon(x, y, n, faint = false, k = 1) { ICON[n].forEach((r, j) => { for (let i = 0; i < 9; i++) if (r[i] != '.') { const c = INKS[r[i]], f = faint ? .4 : 1, q = C(c[0] * f, c[1] * f, c[2] * f); if (k == 1) px(x + i, y + j, q); else box(x + i * k, y + j * k, k, k, q); } }); }
// a button: wide ones have the picture beside the word, small ones above it
function btn(x, y, w, h, pic, name, fn, o = {}) {
  const t = o.text ?? L_(name), press = zone(x, y, w, h, fn, name), lit = o.blink && int(millis() / 350) % 2; box(x, y, w, h, press ? C(76, 124, 60) : lit ? C(52, 84, 40) : C(24, 42, 22)); frame(x, y, w, h, press || o.blink ? lit || press ? C(255, 255, 255) : LIME : o.red ? RED : C(70, 98, 62));
  const col = o.faint ? SOFT : INK, tw = t.length * 6 - 1;
  if (!t) { icon(x + int((w - 9) / 2), y + int((h - 7) / 2), pic, o.faint); return; }
  if (!pic || (w >= tw + 16 && !o.stack)) { const s = tw + (pic ? 13 : 0), a = x + int((w - s) / 2); if (pic) icon(a, y + int((h - 8) / 2), pic, o.faint); text(a + (pic ? 13 : 0), y + int((h - 7) / 2), t, col); return; }
  icon(x + int((w - 9) / 2), y + 2, pic, o.faint); const n = min(t.length, int((w + 2) / 6)); text(x + int((w - n * 6 + 1) / 2), y + 11, t.slice(0, n), col); if (n < t.length) tooWide = t;
}
function grid(y, h, list) { const n = list.length, cols = n <= 4 ? 2 : n <= 6 ? 3 : 4, w = int((W - 2 - (cols - 1)) / cols), x0 = int((W - w * cols - cols + 1) / 2); list.forEach((b, i) => btn(x0 + i % cols * (w + 1), y + int(i / cols) * (h + 1), w, h, b[0], b[1], b[2], { ...b[3], stack: cols == 4 })); }
function backArrow(fn) { const p = zone(0, -UP, 32, 22 + UP, fn, 'Back'); icon(2, 3, 'left', p); }

// the nearest green dot or branch to a finger. draw.js keeps where they are in the picture
function nearest(x, y, far, ok, where) { let best = -1, bd = far * far; for (let i = 0; i < G.n; i++) if (G.seg[i].alive && spots[i] && ok(i)) { const d = where(spots[i], x, y - MID); if (d < bd) { bd = d; best = i; } } return best; }
const toDot = (s, x, y) => (s[2] - x) ** 2 + (s[3] - y) ** 2, toLimb = (s, x, y) => { const dx = s[2] - s[0], dy = s[3] - s[1], t = clamp(((x - s[0]) * dx + (y - s[1]) * dy) / (dx * dx + dy * dy || 1), 0, 1); return (s[0] + dx * t - x) ** 2 + (s[1] + dy * t - y) ** 2; };
const isDot = i => G.isBud(i) && G.seg[i].grown >= 1;
function growAt(i, way) {
  const w = G.cantGrow(i), cost = Math.ceil(G.cost(i)); if (lesson && lesson != LS_BUDS) { play(T.T_NO); return; }
  if (!w) { G.grow(i, way); play(T.T_GROW); HW.buzz(15); say(F("New branch! -%d sugar", cost)); save(); return; }
  play(T.T_NO); say(F(w == 4 ? "Trunk too weak. Grow wood." : w == 5 ? "Needs %d sugar." : w == 6 ? "Needs plant food." : w == 3 ? "Asleep till spring." : "Still growing...", cost));
}
// a swipe that starts on a green dot pulls a branch out of it, that way. The pot stands still meanwhile
let pull = null;
function pullStart(x, y) { if (asleep || scr != PLAY || G.phase != TREE || G.dead || (lesson && lesson != LS_BUDS) || y > 172 + EX) return false; const i = nearest(x, y, 9, i => !G.cantGrow(i), toDot); if (i < 0) return false; pull = { i, x0: x, y0: y, x, y, far: false }; return true; }
function pullMove(x, y) { if (pull) { pull.x = x; pull.y = y; if (Math.hypot(x - pull.x0, y - pull.y0) > 7) pull.far = true; } }
function pullWay() { const u = pull.x - pull.x0, v = pull.y0 - pull.y, l = Math.hypot(u, v); return l > 7 ? [u / l * cos(yaw), v / l, u / l * sin(yaw)] : null; }   // across the picture, as you look at it now
function pullEnd() { const p = pull, way = p && pullWay(); pull = null; if (!p) return; lastInput = millis(); if (!p.far) tapped(p.x0, p.y0); else if (way) growAt(p.i, way); }   // pulled out and back again: never mind
function drawPull(ms) {
  if (!pull || !spots[pull.i]) return; const s = spots[pull.i], u = pull.x - pull.x0, v = pull.y - pull.y0, l = Math.hypot(u, v); if (l <= 7) return; const n = 150 * zoom * .15 * Math.pow(.85, G.seg[pull.i].depth + 1), a = u / l, b = v / l;
  for (let t = n + 3; t < max(l, n + 16); t += 4) box(s[2] + a * t, s[3] + b * t, 2, 2, C(255, 255, 255)); for (let t = 0; t <= n; t++) box(s[2] + a * t - 1, s[3] + b * t - 1, 3, 3, int(ms / 150) % 2 ? C(200, 255, 150) : C(150, 255, 80)); ell(s[2] + a * n, s[3] + b * n, 4, 3, 130, 230, 90, .5);
}
function tapTree(x, y) {
  if (G.dead || G.phase != TREE) return;
  if (scr == CUTS) { const i = nearest(x, y, 11, i => i > 0, toLimb); if (i >= 0) { cutSel = i; play(T.T_AIM); } return; }
  let i = nearest(x, y, 11, i => !G.cantGrow(i), toDot); if (i < 0) i = nearest(x, y, 13, isDot, toDot); if (i >= 0) growAt(i);
}

// ---- the picture guide
const GUIDE = [   // title, picture, [icon, English, Dutch]...
  ["Your goal", "tree", ["plant", "Grow a seed into a bonsai.", "Laat een zaadje een bonsai worden."], ["ok", "15 branches, 5 wood, 10 leaves, 1 year old.", "15 takken, 5 hout, 10 blad, 1 jaar oud."], ["heart", "Is the heart 0? Then your tree dies.", "Hartje op 0? Dan gaat je boom dood."]],
  ["The seed", "jar", ["cold", "First winter: into the fridge.", "Eerst winter: in de koelkast."], ["sun", "Then warmth, until you see a root.", "Dan warmte, tot je een wortel ziet."], ["plant", "Root of 10 mm? Plant it!", "Wortel van 10 mm? Planten!"]],
  ["Water and food", "dry", ["water", "Soil bar low? Give water.", "Is Grond laag? Geef water."], ["water", "Too much? The roots rot.", "Te veel? Dan rotten de wortels."], ["feed", "Food bar low? Feed the soil.", "Is Eten laag? Geef voeding."]],
  ["Sugar", "tree", ["sun", "Leaves make sugar from sun, water and air. Your tree grows on it.", "Blad maakt suiker van zon, water en lucht. Daar groeit je boom van."], ["shade", "Very hot? Put the pot in the shade.", "Heel heet? Zet de pot in de schaduw."], ["shut", "Pores shut: saves water, but makes little sugar.", "Poren dicht: spaart water, maar geeft weinig suiker."]],
  ["Branches", "buds", ["dot", "Swipe from a green dot: the branch grows that way.", "Veeg vanaf een groene stip: de tak groeit die kant op."], ["wood", "No room? A thicker trunk holds more.", "Lukt het niet? Een dikke stam draagt meer."], ["cut", "Scissors: tap a branch, then snip.", "Schaar: tik op een tak en knip."]],
  ["Share the sugar", "tree", ["roots", "Roots drink water and food.", "Wortels drinken water en eten."], ["leaves", "Leaves make sugar.", "Bladeren maken suiker."], ["wood", "Wood makes the trunk thick.", "Hout maakt de stam dik."], ["mix", "Mix: a bit of everything.", "Mix: van alles wat."]],
  ["Balance", "scale", ["ok", "White in the green: roots and leaves match. Grows fast!", "Wit in het groen: wortels en blad passen bij elkaar. Groeit snel!"], ["leaves", "Too many leaves: thirsty.", "Te veel blad: dorst."], ["roots", "Too many roots: slow.", "Te veel wortels: traag."]],
  ["Seasons", "season", ["leaves", "Spring: grow! Summer: mind the water.", "Lente: groeien! Zomer: let op water."], ["fall", "Autumn: save sugar.", "Herfst: spaar suiker."], ["cold", "Winter: your tree sleeps.", "Winter: je boom slaapt."]],
  ["Danger!", "bugs", ["bug", "Aphids eat your leaves. Shake the phone!", "Luizen eten je blad. Schud je telefoon!"], ["heat", "Heatwave: shade, or pores shut.", "Hittegolf: schaduw, of poren dicht."], ["water", "Red bar? Help fast!", "Rood balkje? Help snel!"]],
  ["Tree battle", "tree", ["heart", "Roots = health. Leaves = hit. Wood = armor.", "Wortels = leven. Blad = slag. Hout = bast."], ["leaves", "Swing the phone: leaves fly.", "Zwaai je telefoon: blad vliegt."], ["wood", "Hold still: bark shield.", "Hou stil: schild van bast."], ["ok", "Any tree on your shelf can fight. It never gets hurt.", "Elke boom op je plank kan vechten. Hij blijft heel."]],
  ["The judge", "tree", ["ok", "Half your points: good care.", "De helft van je punten: goed zorgen."], ["plant", "The rest is shape: wide below, narrow on top.", "De rest is vorm: breed onder, smal boven."], ["mix", "The same on every side, with space between branches.", "Aan elke kant evenveel, met ruimte tussen de takken."]],
  ["Shelf and goals", "tree", ["shelf", "Finished trees go on your shelf. They open new trees.", "Bomen die klaar zijn, komen op je plank. Zo krijg je nieuwe soorten."], ["pen", "Give them a name.", "Geef ze een naam."], ["goal", "Try the goals: can you do all 12?", "Probeer de doelen: haal jij ze alle 12?"]]
];
const GUIDE_NL = { "Your goal": "Je doel", "The seed": "Het zaadje", "Water and food": "Water en eten", "Sugar": "Suiker", "Branches": "Takken", "Share the sugar": "Suiker delen", "Balance": "Balans", "Seasons": "Seizoenen", "Danger!": "Gevaar!", "Tree battle": "Boomgevecht", "The judge": "De jury", "Shelf and goals": "Plank en doelen" };
let page = 0, pageG = null;
function guideOpen(from) { back_ = from; page = 0; go(HELP); guidePage(0); }
function guidePage(d) {
  page = (page + d + GUIDE.length) % GUIDE.length; const kind = GUIDE[page][1], g = pageG = new Game(), sp = page == 0 ? 1 : page == 9 ? 4 : page % 3 == 0 ? 0 : 5;
  if (kind == 'jar') { g.start(0, 1, 9); Object.assign(g, { cloth: 70, rootMm: 14, fridge: false }); return; }
  const small = kind == 'buds' || kind == 'dry'; g.start(sp, 1, 77 + page * 31); g.plantIt(); Object.assign(g, { wood: small ? 2.6 : 6, leaves: kind == 'scale' ? 17 : small ? 4 : 12, roots: 5, water: 90, soil: kind == 'dry' ? 6 : 65, day: sp == 1 ? 85 : 45, season: sp == 1 ? 2 : 1 });
  for (let q = 0; q < 400 && g.live() < (small ? 5 : 17); q++) { const i = g.next() % g.n; if (g.seg[i].kids < 2 && g.seg[i].depth < 6) g.grow(i); g.sugar = 40; g.food = 90; } for (const s of g.seg) s.grown = 1; if (kind == 'bugs') g.pests = 5;
}
function drawGuide(ms) {
  const [title, kind, ...rows] = GUIDE[page], g = pageG; if (kind == 'season') { g.season = int(ms / 2500) % 4; g.day = g.season * 30 + 18; } if (kind == 'scale') g.leaves = 11 + 9 * sin(ms * .0009);
  const jar_ = g.phase == JAR, k = jar_ ? .62 : 1; YO = MID; showBuds = kind == 'buds'; backdrop(g, { night: 0, heat: kind == 'bugs' ? 1 : 0, sun: !jar_ }, ms, k); if (jar_) jar(g, k, ms); else { cy_ = cos(yaw); sy_ = sin(yaw); moss(g, k); tree(g, k, ms); } showBuds = false;
  YO = 0; dim(0, 0, W, 14); center(4, dutch ? GUIDE_NL[title] : title, LIME); backArrow(() => { go(back_); play(T.T_BACK); });
  const cols = int((W - 24) / 6), lines = rows.map(r => { let s = r[dutch ? 2 : 1]; const l = []; while (s) { const n = cutAt(s, cols); l.push(s.slice(0, n)); s = s.slice(n).trimStart(); } return l; }); let h = 4; const last = rows.length - 1; lines.forEach((l, i) => { if (i < last) h += l.length * 10 + 4; }); dim(0, 15, W, h); YO = EX; box(0, 172, W, 68 + BOT, PANEL); box(0, 171, W, 1, C(70, 100, 60)); YO = 0;   // the last line goes below the picture
  let y = 19; rows.forEach((r, i) => { if (i == last) { YO = EX; y = 178 + int((30 - lines[i].length * 10) / 2); } icon(5, y, r[0]); lines[i].forEach((l, j) => text(20, y + j * 10, l, i % 2 ? INK : C(255, 226, 120))); y += lines[i].length * 10 + 4; });
  YO = 0; if (kind == 'scale') scales(int(W / 2) - 25, h + 22, g, ms);
  YO = EX; btn(4, 217, 34, 18, 'left', '<', () => { play(T.T_TICK); guidePage(-1); }, { text: '' }); btn(W - 38, 217, 34, 18, 'right', '>', () => { play(T.T_TICK); guidePage(1); }, { text: '' }); center(222, `${page + 1} / ${GUIDE.length}`, INK); YO = 0;
}

// The game: screens, buttons, lesson, battle. The same as TinyTreeStick.ino, lesson.h and battle.h, minus the parts that need the stick's own plugs.
let dutch = true, soundOn = true, tipsOn = true, bright = 2, wins = 0, losses = 0, testing = false;
const PHONE_NL = {   // words that differ because this is a phone
  "Aphids! Shake the phone!": "Luizen! Schud je telefoon!", "Tap: wake up": "Tik: wakker worden", "Same Wi-Fi? Friends": "Zelfde wifi? Dan", "show up by themselves": "zie je ze vanzelf", "Tap to go on": "Tik om door te gaan", "Tap your move": "Tik op je keuze", "Charging...": "Laadt op...", "Balanced: faster trick": "Balans: snellere truc",
  "Feed": "Voed", "Sun": "Zon", "Shade": "Koel", "Cut": "Knip", "Open": "Open", "Shut": "Dicht", "Mix": "Mix", "Roots": "Wortel", "Leaves": "Blad", "Wood": "Hout", "Pause": "Pauze", "Menu": "Menu", "Mist": "Nevel", "Fridge": "Koelkast", "Warmth": "Warmte", "Plant it": "Planten", "Snip": "Knip!", "Done": "Klaar", "This one": "Deze", "Again": "Opnieuw", "Stop": "Stop", "More": "Meer", "How to play": "Uitleg", "Start again": "Opnieuw",
  "New tree: %s": "Nieuwe boom: %s", "Locked": "Op slot", "First make a bonsai": "Maak eerst een bonsai", "of the %s": "van de %s",
  "Lesson": "Les", "Guide": "Uitleg", "Shelf": "Plank", "Goals": "Doelen", "Battle": "Gevecht", "Shape": "Vorm", "Even": "Balans", "Space": "Ruimte", "Care": "Zorg", "Name": "Naam", "Remove": "Weg", "Sure?": "Zeker?", "Name of your tree": "Naam van je boom", "%d points, day %d": "%d punten, dag %d",
  "Still empty.": "Nog leeg.", "Finished trees": "Bomen die klaar zijn", "come to stand here": "komen hier te staan", "Wide below, narrow on top": "Breed onder, smal boven", "Fill the empty side": "Vul de lege kant", "Give branches more room": "Geef takken meer ruimte", "Goal: %s": "Doel: %s", "On your shelf now": "Staat nu op je plank", "Your shelf is full": "Je plank is vol", "The judge looks:": "De jury kijkt:", "On": "Verder",
  "New branch! -%d sugar": "Nieuwe tak! -%d suiker", "In the sun": "In de zon", "In the shade": "In de schaduw", "Pores open: makes sugar": "Poren open: maakt suiker", "Pores shut: saves water": "Poren dicht: spaart water", "Sugar to all": "Suiker naar alles", "Grow: swipe from a green dot": "Groei: veeg vanaf een groene stip", "Tap a branch to cut": "Tik op een tak om te knippen", "Cut this one? Tap Snip": "Deze eraf? Tik op Knip!",
  "1. Needs winter first. Tap Fridge.": "1. Eerst winter. Tik op Koelkast.", "2. Winter is over! Tap Warmth.": "2. De winter is voorbij! Tik op Warmte.", "3. Ready! Tap Plant it.": "3. Klaar! Tik op Planten.", "A real tree lives here. Tap again to replace it.": "Hier woont een echte boom. Tik nog eens om hem te vervangen.", "Tap again to start": "Tik nog eens"
};
const L_ = s => dutch ? PHONE_NL[s] || WORDS[s] || s : s;
const F = (s, ...a) => { let i = 0; return L_(s).replace(/%(0?)(\d*)([dsu%])/g, (m, z, w, t) => t == '%' ? '%' : String(a[i++]).padStart(+w || 0, z ? '0' : ' ')); };

const [TITLE, PICK, LEVEL, PLAY, CUTS, PAUSE, END, OPTS, BATTLE, HELP, SHELF, VIEW, GOALS] = Array(13).keys();
let scr = TITLE, back_ = TITLE, G = new Game(), P = new Game(), sel = 0, act = 0, cutSel = -1, asleep = false;
let lastInput = 0, lastSave = 0, noteAt = 0, dropAt = 0, note = '', noteBad = false, sure = false, reals = false, quicks = false, spin = .6, tilt0 = 0, tick_ = 0;
const T_ENERGY = [T.T_BAL, T.T_ROOTS, T.T_LEAVES, T.T_WOOD], T_SPEED = [T.T_PAUSED, T.T_X1, T.T_X2, T.T_X4], T_SEASON = [T.S_SPRING, T.S_SUMMER, T.S_AUTUMN, T.S_WINTER], T_TREE = [T.K_ZELKOVA, T.K_ACER, T.K_OAK, T.K_PINE, T.K_BIRCH, T.K_CHERRY];
const play = t => { if (soundOn) HW.play(t); }, millis = () => HW.ms();
const now = () => HW.seconds(), calOf = t => { const d = new Date(t * 1000); return { m: d.getUTCMonth() + 1, hh: d.getUTCHours(), mm: d.getUTCMinutes() }; }, realSeason = () => int((calOf(now()).m + 9) % 12 / 3);
const say = (s, bad = false) => { note = s; noteBad = bad; noteAt = millis(); };
const key = mode => mode == 2 ? 'real' : 'quick';
const inGame = () => (scr >= PLAY && scr <= END) || ((scr == OPTS || scr == HELP) && back_ != TITLE);
function save() { if (!inGame() || G.magic != 0x54543031 || testing || lesson) return; shelve(); if (G.dead) HW.put(key(G.mode), null); else HW.put(key(G.mode), JSON.stringify(G)); lastSave = millis(); }
function read(mode) { try { const t = JSON.parse(HW.get(key(mode))); if (!t || t.magic != 0x54543031 || !Array.isArray(t.seg)) return null; return Object.assign(new Game(), t); } catch { return null; } }
function load(mode) { const t = read(mode); if (!t) return false; G = t; return true; }
function showOff(sp) {
  P.start(sp, 1, 4242 + sp * 31); P.plantIt(); Object.assign(P, { wood: 6.5, leaves: 13, water: 90, day: sp == 1 ? 85 : sp == 5 ? 5 : 45, season: sp == 1 ? 2 : sp == 5 ? 0 : 1 });
  for (let q = 0; q < 400 && P.live() < 19; q++) { const i = P.next() % P.n; if (P.seg[i].kids < 2 && P.seg[i].depth < 6) P.grow(i); P.sugar = 40; P.food = 90; } for (const s of P.seg) s.grown = 1;
}
function go(s) { scr = s; sure = false; if (s == TITLE || s == PICK) lesson = 0; sel = 0; cutSel = -1; showBuds = false; zones = []; pull = null; lastInput = millis(); if (s == TITLE) { reals = !!read(2); quicks = !!read(1); showOff(1); } if (s == PICK) showOff(0); }

function notes() {
  const n = G.note; G.note = N_NONE;
  if (n == N_APHIDS) { say(L_("Aphids! Shake the phone!"), true); play(T.T_APHID); HW.buzz(120); }
  else if (n == N_GONE) { say(L_("The aphids left.")); play(T.T_GONE); }
  else if (n == N_HEAT) { say(L_("Heatwave! Shade or close the pores."), true); play(T.T_HEAT); }
  else if (n == N_SEASON) { say(L_(["Spring! Time to grow.", "Summer. Mind the water.", "Autumn. Save some sugar.", "Winter. The tree sleeps."][G.season])); play(T_SEASON[G.season]); }
  else if (n == N_ROOT) { say(L_("A root! Plant it at 10 mm.")); play(T.T_ROOT); }
  else if (n == N_STAGE) { say(F("You are a %s!", L_(STAGE[G.stage]))); play(T.T_STAGE); }
  else if (n == N_GARDENER) { say(L_("The gardener waters you.")); play(T.T_WATER); }
  else if (n == N_WIN) { play(T.T_WIN); finish(); save(); go(END); } else if (n == N_DIED) { play(T.T_DIE); save(); go(END); }
}
const allowed = a => !(G.mode == 0 && (a == A_WATER || a == A_FEED || a == A_SUN)) && !(G.mode == 2 && a == A_SPEED);

// ---- the lesson
const [, LS_HI, LS_WATER, LS_BUDS, LS_SUGAR, LS_WOOD, LS_WHY, LS_SCALE, LS_APHIDS, LS_GOAL, LS_DONE] = Array(11).keys();
const STEPS = [[], ["Hi! You are a little tree. Tap the screen.", "Hoi! Jij bent een boompje. Tik op het scherm."], ["The soil is dry! Tap Water.", "De grond is droog! Tik op Water."], ["Well done! Swipe from a green dot: a branch grows that way. Make 2!", "Goed zo! Veeg vanaf een groene stip: zo groeit er een tak. Maak er 2!"],
  ["Leaves make sugar from sun, water and air. Branches cost sugar. Tap the screen.", "Blad maakt suiker van zon, water en lucht. Takken kosten suiker. Tik op het scherm."], ["You share out the sugar. Tap Mix until it says Wood.", "Jij verdeelt de suiker. Tik op Mix tot er Hout staat."], ["More wood = more branches. More roots = more water. Tap the screen.", "Meer hout = meer takken. Meer wortels = meer water. Tik op het scherm."],
  ["Keep white in the green: then roots and leaves are in balance. Tap the screen.", "Hou wit in het groen: dan zijn wortels en blad in balans. Tik op het scherm."], ["Aphids eat your leaves! Shake the phone!", "Luizen eten je blad op! Schud je telefoon!"], ["Your goal: 15 branches, 5 wood, 10 leaves and 1 year old. Tap the screen.", "Je doel: 15 takken, 5 hout, 10 blad en 1 jaar oud. Tik op het scherm."], ["Clever! Now grow your own tree. Tap the screen.", "Knap! Nu je eigen boom. Tik op het scherm."]];
let lesson = 0, lessonLive = 0, lessonAt = 0;
const lessonRead = () => [LS_HI, LS_SUGAR, LS_WHY, LS_SCALE].includes(lesson) || lesson >= LS_GOAL || (lesson == LS_APHIDS && millis() - lessonAt > 12000), lessonAct = () => lesson == LS_WATER ? A_WATER : lesson == LS_WOOD ? A_ENERGY : -1;
function lessonNext() { lesson++; lessonAt = millis(); play(lesson == LS_DONE ? T.T_WIN : T.T_STAGE); note = ''; G.pests = lesson == LS_APHIDS ? 9 : 0; if (lesson == LS_WOOD) G.energy = 0; if (lesson == LS_BUDS) lessonLive = G.live(); if (lesson > LS_DONE) { go(PICK); play(T.T_OK); } }
function lessonStart() {
  G.start(0, 1, 777); G.plantIt(); Object.assign(G, { energy: 0, wood: 2.6, leaves: 4.2, roots: 2, water: 60, sugar: 40, food: 80, soil: 16, day: 2, lastDay: 2 });
  for (let q = 0; q < 60 && G.live() < 4; q++) { const i = G.next() % G.n; if (G.seg[i].kids < 2) G.grow(i); } for (const s of G.seg) s.grown = 1;
  go(PLAY); act = A_PORES; note = ''; dropAt = 0; lesson = LS_HI; lessonAt = millis(); play(T.T_START);
}
function lessonTick(dt) {
  G.run(dt / 2.6, 0); Object.assign(G, { note: N_NONE, dead: false, won: false, health: 100, cause: 0, hot: 0, season: 0, speed: 1, sun: true, pores: true, water: max(55, G.water), sugar: clamp(G.sugar, 38, 50), food: max(70, G.food), soilFood: 70 });
  G.soil = lesson <= LS_WATER && G.soil < 38 ? 16 : max(45, min(75, G.soil)); if (lesson != LS_APHIDS) G.pests = 0; else { G.pests = 9; G.leaves = max(3, G.leaves); } if (G.day > 20) { G.day = 2; G.lastDay = 2; }
  for (const s of G.seg) if (s.grown < 1) s.grown = min(1, s.grown + dt * .5);
  if (lesson == LS_WATER && G.soil > 38 && millis() - dropAt > 900) lessonNext();
  if (lesson == LS_BUDS && G.live() >= lessonLive + 2 && G.seg.every(s => s.grown >= 1)) lessonNext();
  if (lesson == LS_WOOD && G.energy == 3) lessonNext();
}

// ---- what a tap does
function doAct(a) {
  act = a; if (lesson && a != lessonAct()) { play(T.T_NO); return; }
  if (G.phase == JAR) {
    if (act == 0) { G.cloth = min(100, G.cloth + 30); play(T.T_MIST); dropAt = millis(); }
    else if (act == 1) { G.fridge = !G.fridge; play(G.fridge ? T.T_COLD : T.T_WARM); say(L_(G.fridge ? "In the fridge. Winter!" : "In a warm, dark cupboard.")); }
    else if (G.rootMm < 10) { play(T.T_NO); say(L_(G.rootMm > 0 ? "Wait for 10 mm of root." : "No root yet.")); }
    else { const bad = G.rootMm > 50; G.plantIt(); play(T.T_PLANT); say(L_(bad ? "Roots were tangled. Some broke." : "Planted! Now make it a tree."), bad); save(); }
  }
  else if (act == A_WATER) { G.addWater(); play(T.T_WATER); dropAt = millis(); if (G.soil > 88) say(L_("Too wet! Roots can rot."), true); }
  else if (act == A_FEED) { if (G.feed()) { play(T.T_FEED); say(L_("Plant food added.")); } else { play(T.T_NO); say(L_("Too soon. It would burn.")); } }
  else if (act == A_CUT) { if (G.live() < 2) { play(T.T_NO); say(L_("Nothing to cut yet.")); } else { note = ''; go(CUTS); play(T.T_AIM); } }
  else if (act == A_SUN) { G.sun = !G.sun; if (!G.sun) G.used |= U_SHADE; play(G.sun ? T.T_SUN : T.T_SHADE); say(L_(G.sun ? "In the sun" : "In the shade")); }
  else if (act == A_ENERGY) { G.energy = (G.energy + 1) % 4; play(T_ENERGY[G.energy]); say(L_(["Sugar to all", "Sugar to Roots", "Sugar to Leaves", "Sugar to Wood"][G.energy])); }
  else if (act == A_PORES) { G.pores = !G.pores; if (!G.pores) G.used |= U_PORES; play(G.pores ? T.T_OPEN : T.T_SHUT); say(L_(G.pores ? "Pores open: makes sugar" : "Pores shut: saves water")); }
  else if (act == A_SPEED) { G.speed = (G.speed + 1) % 4; play(T_SPEED[G.speed]); }
}
function snip() { G.used |= cutSel < 0 ? 0 : U_CUT; if (cutSel < 0 || !G.seg[cutSel].alive) { play(T.T_NO); return; } G.cut(cutSel); cutSel = -1; play(T.T_SNIP); HW.buzz(30); say(L_("Snip!")); save(); if (G.live() < 2) go(PLAY); }
function keepOn(mode) { play(T.T_OK); if (load(mode)) go(PLAY); }
function choose(i) {   // how hard?
  if (i == 3) { go(PICK); play(T.T_BACK); return; }
  if (i == 2 && !sure) { sel = 2; sure = true; if (reals) say(L_("A real tree lives here. Tap again to replace it."), true); play(reals ? T.T_NO : T.T_TICK); return; }
  G.start(act, i, dice32()); G.clock = now(); G.season = i == 2 ? realSeason() : 0; note = ''; go(PLAY); play(T.T_START); if (G.mode == 2) say(L_("One day here is one real day.")); save();
}
function option(i) {
  sel = i; play(T.T_OK); if (i == 0) { soundOn = !soundOn; HW.put('sound', soundOn); play(T.T_OK); } else if (i == 1) { bright = (bright + 1) % 3; HW.put('bright', bright); HW.light(bright); }
  else if (i == 2) { tipsOn = !tipsOn; HW.put('tips', tipsOn); } else if (i == 3) { dutch = !dutch; HW.put('dutch', dutch); } else { go(back_); play(T.T_BACK); }
}
function goBack() { if (scr == BATTLE) { battleLeave(); return; } play(scr == PLAY ? T.T_MENU : T.T_BACK); if (scr == PLAY) { if (lesson) go(TITLE); else go(PAUSE); } else if (scr == CUTS || scr == PAUSE) go(PLAY); else if (scr == OPTS || scr == HELP) go(back_); else if (scr == PICK || scr == END || scr == SHELF || scr == GOALS) go(TITLE); else if (scr == VIEW) go(SHELF); else if (scr == LEVEL) go(PICK); }
function shaken() { if (scr <= LEVEL || scr >= PAUSE || !G.pests) return; G.pests = 0; G.leaves *= .97; play(T.T_SHAKE); HW.buzz(60); say(L_("Shaken off!")); if (lesson == LS_APHIDS) lessonNext(); }
function toSleep() { save(); if (scr == BATTLE) HW.air(false); play(T.T_SLEEP); asleep = true; if (HW.sleep) HW.sleep(); }
function wake() { asleep = false; lastInput = millis(); if (!inGame() || G.dead || lesson) { go(TITLE); play(T.T_START); } else { if (scr != PLAY) go(PLAY); play(T.T_WAKE); } }
function backKey() { if (asleep) return true; if (scr == TITLE) return false; goBack(); return true; }   // the phone's own back button

// ---- pictures
function menu(y, items, fn) { items.forEach((t, i) => { const x = 12, yy = y + i * 17, on = zone(x, yy - 1, W - 24, 17, () => fn(i), t) || (scr == LEVEL && i == sel && sel == 2); box(x, yy, W - 24, 15, on ? C(56, 92, 44) : PANEL); frame(x, yy, W - 24, 15, on ? LIME : C(96, 134, 86)); center(yy + 4, L_(t), on ? C(255, 255, 255) : INK); }); }
function scales(x, y, g, ms) {
  const l = clamp(g.lean() / .6, -1, 1), off = !g.balanced(), root = C(190, 130, 80), leaf = C(90, 200, 70); box(x, y, 50, 11, C(8, 16, 8)); frame(x, y, 50, 11, off ? C(255, 200, 70) : LIME);
  for (let i = 0; i < 3; i++) box(x + 3 + i * 2, y + 3 + (i & 1), 1, 5 - (i & 1), root); box(x + 2, y + 2, 7, 1, root); box(x + 42, y + 3, 4, 4, leaf); px(x + 41, y + 5, leaf); px(x + 46, y + 3, leaf); px(x + 41, y + 7, C(140, 160, 90));
  box(x + 11, y + 5, 28, 1, C(70, 90, 66)); box(x + 20, y + 4, 10, 3, C(36, 140, 44)); const m = x + 25 + int(l * 13); box(m - 1, y + 2, 3, 7, off && int(ms / 300) % 2 ? RED : C(255, 255, 255));
}
function tell(s, c) {
  const l = []; while (s) { const n = cutAt(s, int((W - 8) / 6)); l.push(s.slice(0, n)); s = s.slice(n).trimStart(); }
  dim(0, 15, W, l.length * 11 + 4); l.forEach((t, i) => text(5, 18 + i * 11, t, c));
}
function draw(ms) { zones = []; YO = 0; if (scr == HELP) drawGuide(ms); else if (scr == SHELF) drawShelf(ms); else if (scr == VIEW) drawView(ms); else if (scr == GOALS) drawGoals(ms); else if (scr == BATTLE) drawBattle(ms); else drawGame(ms); YO = 0; }
function drawGame(ms) {
  YO = MID;
  const show = scr <= LEVEL || (scr == OPTS && back_ == TITLE), g = show ? P : G, YEL = C(255, 226, 120); let night = 0;
  if (!show && G.mode == 2) { const c = calOf(now()), h = c.hh + c.mm / 60, up = 6.5 + 1.7 * cos((c.m - .5) / 12 * 6.283), dn = 19 - 2.4 * cos((c.m - .5) / 12 * 6.283); night = clamp(max(up - h, h - dn) + .5, 0, 1); }
  const Lk = { night, heat: g.hot ? 1 : 0, sun: g.phase == JAR ? false : g.sun }, k = (Lk.sun ? 1 : .78) * (1 - night * .55); backdrop(g, Lk, ms, k);
  if (g.phase == TREE && g.season == 3) for (let i = 0; i < 24; i++) { const t = int(ms / 40) + hash(i) % 150, y = t % (128 + UP + MID) - UP - MID; if (y > 14 - MID || y < -MID) px((hash(i * 3) + int(t / 9)) % W, y, C(240, 246, 255)); }
  if (g.phase == JAR) jar(g, g.fridge ? .8 : .62, ms); else { cy_ = cos(yaw); sy_ = sin(yaw); showBuds = scr == PLAY && !show; moss(g, k); tree(g, k, ms); if (scr == CUTS) highlight(G, cutSel, ms); drawPull(ms); if (!show && (scr == PLAY || scr == CUTS)) zone(0, -MID, W, 172 + EX, tapTree, 'tree'); }
  if (dropAt && ms - dropAt < 900) for (let i = 0; i < 22; i++) { const y = int(40 + hash(i * 5) % 60 + (ms - dropAt) * .11); if (y < SOIL + 4) box(CX - 34 + hash(i) % 68, y, 1, 4, C(130, 200, 255)); }
  if (g.phase == TREE && g.season == 2 && g.sp().leaf != 2 && g.leaves > 1) for (let i = 0; i < 5; i++) { const t = int(ms / 24) + i * 997, y = 50 + t % 110, c = i & 1 ? g.sp().fallA : g.sp().fallB; box(CX - 45 + hash(i + int(t / 110) * 7) % 90 + 5 * sin(t * .08), y, 2, 2, C(c[0] * k, c[1] * k, c[2] * k)); }
  if (scr == OPTS) {
    YO = 0; dim(0, -UP, W, H + UP); dim(0, -UP, W, H + UP); YO = int(EX / 2); center(14, L_("Options"), LIME, 2);
    menu(40, [soundOn ? "Sound: on" : "Sound: off", ["Light: low", "Light: middle", "Light: high"][bright], tipsOn ? "Tips: on" : "Tips: off", "Language: English", "Back"], option); if (sel == 2) wrap(6 + OX, 150, 21, L_("Tells you what your tree needs."), INK); return;
  }
  YO = EX; box(0, 172, W, 68 + BOT, PANEL); box(0, 171, W, 1, C(70, 100, 60)); YO = 0;
  if (scr == TITLE) {
    dim(0, 8, W, 30); center(12, "Tiny Tree", LIME, 2); const it = [], f = []; if (quicks) { it.push("Keep growing"); f.push(() => keepOn(1)); } if (reals) { it.push("My real tree"); f.push(() => keepOn(2)); }
it.push("New tree"); f.push(() => { play(T.T_OK); go(PICK); }); const w = int(W / 2) - 4, y0 = 238 - it.length * 17 - 57; YO = EX; if (y0 < 172) box(0, y0 - 3, W, 175 - y0, PANEL); box(0, y0 - 4, W, 1, C(70, 100, 60)); menu(y0, it, i => f[i]());
    [['plant', "Lesson", lessonStart], ['ok', "Guide", () => { play(T.T_OK); guideOpen(TITLE); }], ['shelf', "Shelf", () => { play(T.T_OK); go(SHELF); }], ['goal', "Goals", () => { play(T.T_OK); go(GOALS); }], ['heart', "Battle", () => { play(T.T_OK); battleOpen(); }], ['menu', "Options", () => { play(T.T_OK); back_ = TITLE; go(OPTS); }]].forEach((b, k) => btn(3 + k % 2 * (w + 2), y0 + it.length * 17 + (k >> 1) * 19, w, 18, ...b)); return;
  }
  if (scr == PICK) {
    dim(0, 0, W, 14); center(4, L_("Pick your tree"), INK); backArrow(goBack); YO = EX; const s = SP[sel], turn = d => () => { sel = (sel + d + 6) % 6; showOff(sel); play(T_TREE[sel]); }; center(176, L_(s.name), LIME, 2); const open = isOpen(sel); center(195, open ? L_(s.good) : L_("First make a bonsai"), INK); center(206, open ? L_(s.bad) : F("of the %s", L_(SP[sel - 2].name)), open ? SOFT : YEL); if (!open) { YO = 0; dim(0, 14, W, MID + 157); const x = int(W / 2) - 13; YO = MID; icon(x, 80, 'lock', false, 3); YO = EX; }
    btn(4, 218, 34, 20, 'left', '<', turn(-1), { text: '' }); btn(W - 38, 218, 34, 20, 'right', '>', turn(1), { text: '' }); if (!open) btn(41, 218, W - 82, 20, 'lock', "Locked", () => { play(T.T_NO); }); else btn(41, 218, W - 82, 20, 'ok', "This one", () => { act = sel; note = ''; go(LEVEL); play(T_TREE[act]); }); return;
  }
  if (scr == LEVEL) {
    dim(0, 0, W, 14); center(4, L_("How hard?"), INK); backArrow(goBack); YO = EX; menu(174, ["Easy: with gardener", "Normal: only you", "Real time", "Back"], choose);
    YO = MID; if (note) { dim(0, 60, W, 48); wrap(6 + OX, 64, 21, note, RED); } else if (sel == 2) { dim(0, 60, W, 37); center(64, L_("One day = one real day"), INK); center(75, L_("Even while it's off"), INK); center(86, L_("Tap again to start"), LIME); } else { dim(0, 60, W, 15); center(64, L_("The gardener helps you"), INK); } return;
  }

  dim(0, 0, W, 13); let b;
  if (G.phase == JAR) b = F("Jar, day %d", int(G.day) + 1); else if (G.mode == 2) { const c = calOf(now()); b = F("Day %d  %02d:%02d", int(G.day) + 1, c.hh, c.mm); } else b = L_(SEASONS[G.season]) + ' ' + (int(G.day) % 30 + 1);
  text(3, 3, b, INK);
  if (G.phase == TREE) { b = Math.ceil(G.health) + '%'; let x = W - 3 - b.length * 6; const c = G.cause && !G.dead && int(ms / 300) % 2 ? C(255, 255, 255) : G.health < 40 ? RED : C(255, 110, 120); text(x, 3, b, c); x -= 9; box(x, 4, 3, 3, c); box(x + 4, 4, 3, 3, c); box(x, 6, 7, 2, c); box(x + 1, 8, 5, 1, c); box(x + 2, 9, 3, 1, c); px(x + 3, 10, c); }
  else { b = F("%d seeds", G.seeds); text(W - 3 - b.length * 6, 3, b, INK); }
  const tip = tipsOn && !lesson && scr == PLAY ? tipFor(G) : null, want = lesson ? lessonAct() : tip && int(ms / 1000) % 9 < 6 ? tip[1] : -1;
  if (scr != END && scr != PAUSE) {
    if (lesson) { tell(STEPS[lesson][dutch ? 1 : 0], YEL); if (lesson == LS_SCALE) scales(4, 70, G, ms); }
    else if (note && ms - noteAt < 4200) tell(note, noteBad ? RED : YEL);
    else if (G.phase == JAR) { const s = G.sp(), cold = G.warmDays >= s.warm && G.coldDays < s.cold;
      const t = cold && !G.fridge ? "1. Needs winter first. Tap Fridge." : cold ? "1. Winter in the fridge. Keep the cloth damp." : G.fridge ? "2. Winter is over! Tap Warmth." : G.rootMm > 50 ? "Too long! Plant it now." : G.rootMm >= 10 ? "3. Ready! Tap Plant it." : G.rootMm > 0 ? "A root! Wait for 10 mm." : "2. Warm and dark. Wait for a root.";
      tell(L_(t), (cold != G.fridge || G.rootMm >= 10) && int(ms / 400) % 2 ? LIME : YEL); }
    else if (G.cause && !G.dead) tell(L_(["", "Starving! More light.", "Thirsty! Water me.", "Too wet! Stop water.", "Hungry! Feed me."][G.cause]), RED);
    else if (scr == CUTS) tell(L_(cutSel < 0 ? "Tap a branch to cut" : "Cut this one? Tap Snip"), YEL);
    else if (tip && int(ms / 1000) % 9 < 6) tell(L_(tip[1] == A_GROW ? "Grow: swipe from a green dot" : tip[0]), LIME);
    else if (scr == PLAY && !G.dead && !tipsOn && Math.abs(G.lean()) > .35 && int(ms / 1000) % 14 < 4) tell(L_(G.lean() > 0 ? "Too many leaves!" : "Too many roots!"), YEL);
    else if (!G.dead) scales(4, 16, G, ms);
  }
  if (scr == PAUSE) { YO = MID; dim(0, 30, W, 112); center(42, L_("Paused"), LIME, 2); menu(66, ["Keep growing", "How to play", "Options", "Save and stop"], i => { play(T.T_OK); if (i == 0) go(PLAY); else if (i == 1) guideOpen(PAUSE); else if (i == 2) { back_ = PAUSE; go(OPTS); } else { save(); go(TITLE); play(T.T_STOP); } }); YO = EX; if (G.phase == TREE) { const j = judge(G), q = [j.outline, j.balance, j.space, j.care].map(v => v * 100); center(176, L_("The judge looks:"), INK); marks(188, q, ms); center(213, L_(better(q, G)), LIME); } center(226, L_(G.sp().name) + ', ' + L_(MODES[G.mode]), SOFT); return; }
  if (scr == END) { dim(0, 20, W, G.dead ? 58 : 74);
    if (G.dead) { center(26, L_("Your tree died"), RED); wrap(6 + OX, 42, 21, L_(CAUSE[G.cause]), INK); YO = EX; center(180, F("It lived %d days.", int(G.day)), INK); }
    else {
      const j = judge(G), s = j.total, m = medalOf(s), q = [j.outline, j.balance, j.space, j.care].map(v => v * 100); center(24, "BONSAI!", LIME, 2); center(45, F("The judge says %d", s), INK); const n = L_(["No medal yet", "BRONZE", "SILVER", "GOLD"][m]); center(57, n, C(...(m ? MEDAL[m] : [200, 210, 190]))); if (m) { const x = int((W - n.length * 6) / 2); medal(x - 12, 58, m); medal(W - x + 4, 58, m); }
      center(69, L_(shelfFull ? "Your shelf is full" : "On your shelf now"), SOFT); if (fresh_.length) { dim(0, 96, W, 14 + fresh_.length * 11); center(100, L_("Goals"), C(255, 226, 120)); fresh_.forEach((f, i) => { center(112 + i * 11, goalName(f), INK); }); }
      YO = EX; marks(176, q, ms); center(201, L_(better(q, G)), INK);
    }
    YO = EX; if (G.dead) btn(12, 214, W - 24, 22, 'plant', "Start again", () => { play(T.T_OK); go(TITLE); }); else { const w = int(W / 2) - 5; btn(4, 215, w, 21, 'plant', "On", () => { play(T.T_OK); go(PLAY); say(L_("Keep growing!")); }); btn(int(W / 2) + 1, 215, w, 21, 'shelf', "Shelf", () => { play(T.T_OK); save(); shelfPage = 0; go(SHELF); }); } return; }
  YO = EX;
  if (G.phase == JAR) {
    const s = G.sp(); gauge(3 + OX, 176, L_("Cloth"), G.cloth / 100, C(90, 170, 255), G.cloth < s.dry + 8, ms);
    text(71 + OX, 176, G.warmDays < s.warm ? F("Warm %d%%", int(G.warmDays / s.warm * 100)) : G.coldDays < s.cold ? F("Cold %d%%", int(G.coldDays / s.cold * 100)) : G.rootMm > 0 ? F("Root %dmm", int(G.rootMm)) : F("Warmth %d%%", int(G.heat / s.warmth * 100)), G.rootMm >= 10 ? LIME : INK);
    const cold = G.warmDays >= s.warm && G.coldDays < s.cold; grid(190, 23, [['water', "Mist", () => doAct(0), { blink: G.cloth < s.dry + 12 }], [G.fridge ? 'sun' : 'cold', G.fridge ? "Warmth" : "Fridge", () => doAct(1), { blink: cold != G.fridge }], ['plant', "Plant it", () => doAct(2), { faint: G.rootMm < 10, blink: G.rootMm >= 10 }], ['menu', "Menu", goBack]]); return; }
  gauge(3 + OX, 175, L_("Sugar"), G.sugar / G.sugarCap(), C(255, 206, 60), G.sugar < 3, ms); gauge(70 + OX, 175, L_("Water"), G.water / 100, C(84, 168, 255), G.water < 18, ms); gauge(3 + OX, 186, L_("Food"), G.food / 100, C(190, 120, 235), G.food < 6, ms); gauge(70 + OX, 186, L_("Soil"), G.soil / 100, G.soil > 85 ? RED : C(120, 190, 220), G.soil < 25 || G.soil > 86, ms);
  if (scr == CUTS) { btn(4, 204, int(W / 2) - 6, 26, 'cut', "Snip", snip, { faint: cutSel < 0, red: cutSel >= 0, blink: cutSel >= 0 }); btn(int(W / 2) + 2, 204, int(W / 2) - 6, 26, 'ok', "Done", goBack); return; }
  if (lesson && lessonRead()) { center(204, L_("Tap to go on"), INK); if (int(ms / 500) % 2) icon(int(W / 2) - 9, 220, 'right', false, 2); YO = 0; if (ms - lessonAt > 400) zone(0, -UP, W, H + UP, lessonNext, 'go on'); return; }
  const L = [], add = (a, pic, name, o = {}) => { if (allowed(a)) L.push([pic, name, () => doAct(a), { ...o, blink: a == want }]); };
  add(A_WATER, 'water', "Water"); add(A_FEED, 'feed', "Feed", G.fertCd ? { faint: true, text: G.fertCd + ' d' } : {}); add(A_SUN, G.sun ? 'sun' : 'shade', G.sun ? "Sun" : "Shade"); add(A_PORES, G.pores ? 'open' : 'shut', G.pores ? "Open" : "Shut");
  add(A_ENERGY, ['mix', 'roots', 'leaves', 'wood'][G.energy], ["Mix", "Roots", "Leaves", "Wood"][G.energy]); add(A_CUT, 'cut', "Cut"); add(A_SPEED, ['pause', 'x1', 'x2', 'x2'][G.speed], "Pause", G.speed ? { text: (1 << G.speed - 1) + 'x' } : {}); L.push(['menu', "Menu", goBack]);
  grid(197, 20, L);
}

// ---- tree battle. On phones the messages go over the Wi-Fi instead of the stick's radio
const [B_LOBBY, B_CHOOSE, B_MOVE, B_WAIT, B_SHOW, B_END] = Array(6).keys(), D = new Duel(), myId = (dice32() & 0xFFFFFF).toString(16).toUpperCase().padStart(6, '0');
let step_ = B_LOBBY, stepAt = 0, clock_ = 0, rivals = [], moveNow = 0, gPeak = 0, gSum = 0, gTurn = 0, gN = 0, power = 0, practice = false, counted = false, rang = false, mineG = new Game(), foeG = new Game(), hpA = 0, hpB = 0, oldA = 0, oldB = 0, dirt = 0, sentAt = 0, gyro = 0;
const step = s => { step_ = s; stepAt = clock_; }, roots10 = g => int(clamp(g.roots * 10, 0, 100)), packFighter = g => Object.assign(packTree(g), { soil: 70, water: 90 });
function makeTree(sp, seed, wood, leaves, roots, parts) {
  const g = new Game(); g.start(sp, 1, seed); g.plantIt(); Object.assign(g, { season: 1, day: 45, wood, leaves, roots, health: 100, water: 90 });
  for (let q = 0; q < 400 && g.live() < parts; q++) { const i = g.next() % g.n; if (g.seg[i].kids < 2 && g.seg[i].depth < 6) g.grow(i); g.sugar = 40; g.food = 90; } for (const s of g.seg) s.grown = 1; return g;
}
const strength = g => g && g.phase == TREE && !g.dead ? 1 + int(g.wood * 2 + g.leaves + g.roots * 3) : 0;
let crew = [];
function lobby(d = 0) {
  crew = fighters(); practice = !crew.length; if (crew.length) { fighterAt = (fighterAt + d + crew.length) % crew.length; mineG = crew[fighterAt].g; } else mineG = makeTree(dice32() % 6, dice32(), 3.5, 8, 4, 11);
  const r = practice ? roots10(mineG) : crew[fighterAt].r10, p = packFighter(mineG); D.begin(myId, p, r, dice32()); mineG = unpackTree(p); if (!d) rivals = []; sel = 0; counted = rang = false; step(B_LOBBY);
}
function battleOpen(id = 0) { back_ = TITLE; go(BATTLE); note = ''; HW.air(true); const l = fighters(); let best = -1; l.forEach((q, i) => { const s = id ? (q.id == id ? 1 : 0) : strength(q.g); if (s > best) { best = s; fighterAt = i; } }); lobby(); }
function battleLeave() { HW.air(false); note = ''; go(TITLE); play(T.T_BACK); }
function startShow() { foeG = unpackTree(D.foeTree); hpA = oldA = D.a.hp; hpB = oldB = D.b.hp; D.fresh = false; play(T.T_FIGHT); step(B_CHOOSE); }
function versusBot() {
  D.bot = D.want = true; const k = .85 + dice32() % 26 / 100, t = makeTree(dice32() % 6, dice32(), max(1.5, mineG.wood * k), max(3, mineG.leaves * k), max(1.5, D.myRoots / 10 * k), max(6, mineG.live())); t.season = dice32() % 3;
  D.fight(packFighter(t), roots10(t), (dice32() | 1) >>> 0, millis()); startShow();
}
function battleMove(m) { if (step_ != B_CHOOSE) return; if (m == M_SPECIAL && D.a.charge < 3) { play(T.T_NO); return; } moveNow = m; gPeak = gSum = gTurn = 0; gN = 0; power = 0; play(m == M_BARK ? T.T_SHIELD : T.T_AIM); step(B_MOVE); }
function rivalTap(i) { play(T.T_OK); if (i >= rivals.length) versusBot(); else if (D.want && D.foe == rivals[i].id) D.want = false; else D.challenge(rivals[i].id); }
function battleTick(ms, dt) {
  clock_ = ms; if (step_ != B_LOBBY) lastInput = ms;
  for (const m of HW.hear()) { if (!duelOk(m) || m.from == myId) continue;
    if (step_ == B_LOBBY) { let r = rivals.find(q => q.id == m.from); if (!r && rivals.length < 6) { rivals.push(r = { id: m.from }); play(T.T_RADIO); } if (r) { r.m = m; r.at = ms; if (m.to == myId && !m.fighting && !rang) { rang = true; play(T.T_CALL); HW.buzz(200); lastInput = ms; } } }
    D.in(m, ms); }
  if (step_ == B_LOBBY) for (let i = rivals.length - 1; i >= 0; i--) if (ms - rivals[i].at > 4000) { rivals.splice(i, 1); D.want = rang = false; }
  if (!D.bot && ms - sentAt > (D.state == D_LOBBY ? 350 : 110)) { sentAt = ms; HW.shout(D.out()); }
  if (step_ == B_LOBBY && D.state == D_FIGHT) startShow();
  if (step_ == B_MOVE) {
    gPeak = max(gPeak, gyro); gSum += gyro; gTurn += gyro * dt; gN++; const still = gSum / gN; power = int(clamp(moveNow == M_LEAF ? (gPeak - 100) / 6 : moveNow == M_BARK ? min((ms - stepAt) / 14, 105 - still * 1.6) : gTurn / 9, 0, 100));
    if (ms - stepAt > (moveNow == M_SPECIAL ? 2000 : 1500)) { D.choose({ move: moveNow, power }); step(B_WAIT); }
  }
  if (step_ == B_CHOOSE && !D.bot && ms - stepAt > 25000) { D.choose({ move: M_BARK, power: 0 }); step(B_WAIT); }
  D.tick(ms, dice32()); if (D.fresh && step_ == B_WAIT) { D.fresh = false; step(B_SHOW); dirt = 0; }
  if (step_ == B_SHOW) {
    const t = ms - stepAt, snd = o => { play(o.c.move == M_BARK ? T.T_SHIELD : o.c.move == M_SPECIAL ? T.T_BOOM : o.crit ? T.T_CRIT : T.T_SWISH); };
    if (dirt == 0) { dirt = 1; snd(D.oa); } if (dirt == 1 && t > 1200) { dirt = 2; snd(D.ob); if (D.ob.dmg) HW.buzz(80); }
    if (t > 700) hpB += (clamp(oldB - D.oa.dmg, 0, D.b.maxhp) - hpB) * min(1, dt * 8); if (t > 1900) { hpA += (D.a.hp - hpA) * min(1, dt * 8); hpB += (D.b.hp - hpB) * min(1, dt * 8); }
    if (t > 2700) { hpA = oldA = D.a.hp; hpB = oldB = D.b.hp; step(D.state == D_FIGHT ? B_CHOOSE : B_END); }
  }
  if (D.state == D_GONE && step_ != B_END && step_ != B_SHOW) step(B_END);
  if (step_ == B_END && !counted) { counted = true; const r = D.state == D_GONE ? 0 : D.result(); if (r > 0) goalDone(GOALS_.find(q => q[0] == 'fight')); play(r > 0 ? T.T_WIN : r < 0 ? T.T_DIE : T.T_NO); if (!D.bot && r && !testing) { if (r > 0) HW.put('wins', ++wins); else HW.put('losses', ++losses); } }
}
function smallTree(g, x, y, size, ms, turn, shake) {
  const o = [CX, SOIL, fit, zoom, yaw]; CX = x + (shake ? int(ms / 40) % 3 * 2 - 2 : 0); SOIL = y; fit = size; yaw = turn; cy_ = cos(yaw); sy_ = sin(yaw); const [ext, top] = reach(g);
  zoom = clamp(min(58 / (ext * 150), 108 / (top * 150)), .62, 1) * fit; pot(g, 1); moss(g, 1); tree(g, 1, ms); [CX, SOIL, fit, zoom, yaw] = o;
}
function hpBar(x, y, n, hp, mx, charge, burn) {
  dim(x - 2, y - 2, 64, 30); text(x, y, n, INK); let w = clamp(int(58 * hp / mx), 0, 58); if (hp > 0 && !w) w = 1; box(x, y + 10, 60, 6, C(10, 14, 10)); box(x + 1, y + 11, w, 4, hp * 4 < mx ? RED : hp * 2 < mx ? C(255, 200, 70) : LIME);
  text(x, y + 18, String(Math.ceil(hp)), INK); for (let i = 0; i < 3; i++) box(x + 38 + i * 8, y + 20, 6, 4, i < charge ? C(255, 214, 80) : C(50, 56, 44)); if (burn) text(x + 24, y + 18, "*", C(255, 140, 40));
}
function flying(x0, y0, x1, y1, o, sp, t) {
  if (o.c.move == M_BARK) { const r = 20 + int(t / 90) % 4; for (let a = 0; a < 80; a++) { const q = a * .0785; box(x0 + r * 1.3 * cos(q), y0 - 8 + r * sin(q), 2, 2, C(150, 220, 255)); } return; }
  const s = o.c.move == M_SPECIAL, n = s ? 34 : 10 + int(o.c.power / 8), k = SP[sp];
  for (let i = 0; i < n; i++) { const a = (t - hash(i * 3) % 350) / 520; if (a < 0 || a > 1) continue; const x = int(x0 + (x1 - x0) * a + hash(i) % 26 - 13), y = int(y0 + (y1 - y0) * a - sin(a * 3.14) * 24 + hash(i + 9) % 26 - 13);
    const c = !s ? C(k.summer[0] + i % 3 * 20, k.summer[1] + i % 3 * 20, k.summer[2]) : [C(150, 110, 70), C(255, 90 + i % 4 * 40, 30), C(150, 96, 40), C(60, 150, 80), C(240, 236, 220), C(255, 170, 210)][sp];
    if (s && sp == 2) box(x, y, 4, 5, c); else if (s && sp == 3) box(x, y, 1, 5, c); else if (s && (sp == 4 || sp == 0)) box(x, y, 6, 2, c); else { box(x, y, 3, 2, c); px(x + 1, y - 1, c); } }
}
const nameOf = (sp, id) => L_(SP[sp].name) + ' ' + id.slice(-2), line = (o, sp) => o.c.move == M_BARK ? F("Bark shield, +%d", o.heal) : `${L_(o.c.move == M_SPECIAL ? SPECIAL[sp] : "Leaves")} -${o.dmg}${o.crit ? "!!" : ""}`;
const bg = new Game();
function drawBattle(ms) {
  YO = MID; backdrop(bg, { night: 0, heat: 0, sun: true }, ms, 1); YO = EX; box(0, 172, W, 68 + BOT, PANEL); box(0, 171, W, 1, C(70, 100, 60)); YO = 0; const YEL = C(255, 226, 120), GLD = C(255, 214, 80);
  if (step_ == B_LOBBY) {
    dim(0, 0, W, 14); center(4, L_("Tree battle"), LIME); YO = int(EX * .7); smallTree(mineG, int(W / 2), 84, .62, ms, ms * .0004, 0); const f = fighterOf(D.myTree, D.myRoots, 1);
    YO = EX; dim(0, 112, W, 60); center(115, F("HP %d  Hit %d  Armor %d", f.maxhp, f.dmg, f.armor), INK); center(127, F("Special: %s", L_(SPECIAL[mineG.species])), GLD); center(138, L_(SPECIAL_WHAT[mineG.species]), SOFT);
    center(150, practice ? L_("Practice tree. Grow") : F("Won %d  Lost %d", wins, losses), practice ? YEL : INK); if (!practice) { YO = 0; dim(0, 16, W, 18); center(21, crew[fighterAt].name, YEL); if (crew.length > 1) { const turn = d => () => { play(T.T_TICK); lobby(d); }; icon(6, 21, 'left', zone(0, 15, 40, 60, turn(-1), 'prev tree')); icon(W - 15, 21, 'right', zone(W - 40, 15, 40, 60, turn(1), 'next tree')); } YO = EX; } center(161, L_(practice ? "your own, it's better" : inBalance(D.myTree, D.myRoots) ? "Balanced: faster trick" : "Not in balance"), practice ? YEL : LIME);
    const n = rivals.length, pages = n > 3 ? Math.ceil((n + 1) / 3) : 1; sel %= pages; const rows = []; for (let i = pages > 1 ? sel * 3 : 0; i <= n && rows.length < (pages > 1 ? 3 : 4); i++) rows.push(i); if (pages > 1) rows.push(-1);
    rows.forEach((i, k) => { const y = 174 + k * 17, r = rivals[i], calls = r && r.m.to == myId, on = zone(6, y - 1, W - 12, 17, () => { if (i < 0) { sel++; play(T.T_TICK); } else rivalTap(i); }, i < 0 ? 'More' : i == n ? 'The computer' : 'rival'); box(6, y, W - 12, 15, on ? C(56, 92, 44) : PANEL); frame(6, y, W - 12, 15, calls && int(ms / 250) % 2 ? RED : on ? LIME : C(96, 134, 86));
      center(y + 4, i < 0 ? L_("More") : i == n ? L_("The computer") : nameOf(r.m.tree.species, r.id) + (D.want && D.foe == r.id ? L_(" asked") : calls ? L_(" calls!") : ''), INK); });
    if (!n && HW.canAir) { center(200, L_("Same Wi-Fi? Friends"), SOFT); center(211, L_("show up by themselves"), SOFT); } YO = 0; backArrow(battleLeave); return;
  }
  const t = ms - stepAt, show = step_ == B_SHOW, fx = W - 37, fy = 88, mx = 36, my = 150, hurtB = show && t > 550 && t < 950 && D.oa.dmg, hurtA = show && t > 1750 && t < 2150 && D.ob.dmg;
  YO = MID; box(W - 77, fy + 12, 77, 5, C(150, 104, 62)); box(W - 77, fy + 17, 77, 2, C(84, 54, 32)); box(W - 69, fy + 19, 4, 7, C(84, 54, 32)); box(W - 10, fy + 19, 4, 7, C(84, 54, 32));
  if (!(step_ == B_END && D.state == D_OVER && D.result() > 0 && int(ms / 90) % 2)) smallTree(foeG, fx, fy, .5, ms, 2.4, hurtB); smallTree(mineG, mx, my, .55, ms, .6, hurtA);
  if (show && t < 1000) flying(mx, my - 30, fx, fy - 24, D.oa, D.a.sp, t); if (show && t >= 1200 && t < 2200) flying(fx, fy - 24, mx, my - 30, D.ob, D.b.sp, t - 1200);
  YO = 0; dim(0, 0, W, 14); backArrow(battleLeave); text(16, 4, F("Round %d", min(D.round, 40) - (show || step_ == B_END ? 1 : 0)), INK); const n = D.bot ? L_("Computer") : nameOf(D.b.sp, D.foe);
  YO = MID; hpBar(5, 19, D.bot ? L_(SP[D.b.sp].name) : n, hpB, D.b.maxhp, D.b.charge, D.b.burn); hpBar(W - 63, 142, L_("You"), hpA, D.a.maxhp, D.a.charge, D.a.burn);
  if (hurtB) text(fx - 10, fy - 40 - int((t - 550) / 40), '-' + D.oa.dmg, D.oa.crit ? C(255, 220, 60) : C(255, 255, 255), 2); if (hurtA) text(mx - 10, my - 44 - int((t - 1750) / 40), '-' + D.ob.dmg, RED, 2);
  YO = EX;
  if (step_ == B_CHOOSE) {
    const ready = D.a.charge >= 3, row = (y, m, pic, t, c, col) => { const on = zone(4, y - 1, W - 8, 18, () => battleMove(m), t); box(4, y, W - 8, 16, on ? C(76, 124, 60) : c); icon(9, y + 4, pic); text(24, y + 5, t, col); };
    row(175, M_LEAF, 'leaves', L_("M5 Leaves: swing").slice(3), C(30, 60, 28), INK); row(193, M_BARK, 'wood', L_("B  Bark: hold still").slice(3), C(56, 42, 28), INK); row(211, M_SPECIAL, 'heat', L_(SPECIAL[D.a.sp]), ready ? C(110, 80, 16) : C(24, 28, 24), ready ? C(255, 224, 110) : SOFT);
    if (ready && int(ms / 300) % 2) frame(4, 211, W - 8, 16, GLD); center(231, L_(ready ? "Tap your move" : "Charging..."), SOFT);
  } else if (step_ == B_MOVE) { center(178, L_(moveNow == M_LEAF ? "SWING!" : moveNow == M_BARK ? "STILL..." : "SHAKE!"), moveNow == M_SPECIAL ? GLD : LIME, 2); box(8, 202, W - 16, 12, C(8, 12, 8)); box(9, 203, int((W - 18) * power / 100), 10, power > 75 ? GLD : LIME); center(220, F("Power %d", power), INK); }
  else if (step_ == B_WAIT) { center(190, L_("Waiting for"), INK); center(203, n, LIME); }
  else if (show) {
    text(5, 177, L_("You:"), LIME); text(5, 188, line(D.oa, D.a.sp), INK); if (t > 1200) { text(5, 203, n + ':', RED); text(5, 214, line(D.ob, D.b.sp), INK); }
    if (t > 1900) { if (D.oa.thorns) text(5, 228, F("Their bark hurts: -%d", D.oa.thorns), SOFT); else if (D.ob.thorns) text(5, 228, F("Your bark hurts: -%d", D.ob.thorns), SOFT); else if (D.oa.burned) text(5, 228, L_("You burn: -4"), C(255, 140, 40)); else if (D.ob.burned) text(5, 228, L_("They burn: -4"), C(255, 140, 40)); }
  } else { const r = D.state == D_GONE ? -9 : D.result(); center(177, L_(r == -9 ? "They left" : r > 0 ? "YOU WIN!" : r < 0 ? "You lost" : "A draw!"), r > 0 ? GLD : r < 0 ? RED : INK, 2); center(200, D.bot ? L_("Now try a friend!") : F("Won %d  Lost %d", wins, losses), INK); center(212, L_("Your tree is fine"), SOFT); if (t > 1500) { const w = int(W / 2) - 6; btn(4, 221, w, 18, 'ok', "Again", () => { play(T.T_OK); lobby(); }); btn(int(W / 2) + 2, 221, w, 18, 'left', "Stop", battleLeave); } }
}

// ---- one step of the clock, about 30 times a second like the stick
let goalAt = 0, whirl = 0, prev = 0, slowAt = 0, shook = false;
function begin() { shelfLoad(); dutch = HW.get('dutch') != 'false'; soundOn = HW.get('sound') != 'false'; tipsOn = HW.get('tips') != 'false'; bright = HW.get('bright') == null ? 2 : +HW.get('bright') % 3; wins = +HW.get('wins') || 0; losses = +HW.get('losses') || 0; HW.light(bright); prev = millis(); go(TITLE); }
function tickGame() {
  const ms = millis(), dt = min(.2, (ms - prev) / 1000), mo = HW.motion(); prev = ms; if (asleep) { fb.fill(0); return; }
  gyro = mo.gyro; if (scr == BATTLE) battleTick(ms, dt); if (mo.jolt > .55) { if (!shook) shaken(); shook = true; lastInput = ms; } else if (mo.jolt < .2) shook = false;
  if (scr >= PLAY && scr < PAUSE && !G.dead) {
    if (lesson) lessonTick(dt); else if (G.phase == JAR) G.jar(dt * 2.6);
    else if (G.mode == 2) { if (ms - slowAt > 1000) { slowAt = ms; const t = now(); if (t > G.clock) { const away = (t - G.clock) / 86400; G.run(away, realSeason()); G.clock = t; if (away > .2 && !G.dead) say(away < 1.5 ? F("You were away %d hours.", int(away * 24)) : F("You were away %d days.", int(away))); } } }
    else if (scr == PLAY && G.speed) G.run(dt / 2.6 * (1 << G.speed - 1), 0); else if (scr == CUTS) G.run(dt / 5.2, 0);
    notes();
  }
  if (tipsOn && scr == PLAY && !lesson && G.phase == TREE) G.used |= U_TIPS;
  if (G.won && scr == PLAY && !lesson && ms - goalAt > 2000) { goalAt = ms; fresh_ = []; checkGoals(); if (fresh_.length) { say(fresh_[0].tree ? goalName(fresh_[0]) : F("Goal: %s", goalName(fresh_[0]))); play(T.T_WIN); save(); } }
  if (ms - lastSave > 45000 && inGame()) save();
  if (pull) whirl = 0; else if (mo.held) { spin += mo.drag; whirl = whirl * .5 + clamp(mo.drag, -.5, .5) * .5; } else { spin += whirl; whirl *= Math.pow(.42, dt); if (Math.abs(whirl) < .0004) whirl = 0; }   // a heavy pot: let go and it turns on, slower and slower
  if (!pull) { if (scr != CUTS) spin += dt * .12; tilt0 += (mo.x * 1.6 - tilt0) * .15; } yaw = spin + tilt0 * 1.4;
  draw(ms); if (ms - lastInput > (inGame() && G.mode != 2 ? 300000 : 90000)) toSleep();
}
const alarm = () => !asleep && scr >= PLAY && scr < PAUSE && (G.cause || G.pests) && int(millis() / 120) % 8 == 0;   // the little red light

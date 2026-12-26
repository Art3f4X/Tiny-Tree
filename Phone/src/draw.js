// The picture: 240 dots high and 135 (the stick) or more wide, in the stick's own 65536 colours. The same as TinyTreeStick/draw.h.
const sin = Math.sin, cos = Math.cos, sqrt = Math.sqrt;
let H, EX, MID, BOT, YO = 0, W, UP, OX, CX, fb, keep;   // OX: dots added on each side of the stick's 135. UP: rows of sky added on top, they have a y below 0.
// EX: rows added between the stick's scene and its panel, so the panel sits at the bottom. The scene itself sinks by MID. YO: what is being drawn now sinks by this much
function wide(w, up = 0, more = 0) { BOT = more > 30 ? 8 : 0; EX = max(0, more - BOT); MID = int(EX * .65); H = 240 + EX + BOT; W = w; UP = up; OX = int((w - 135) / 2); CX = int(w / 2); fb = new Uint16Array(W * (H + UP)); keep = new Uint16Array(W * (178 + UP + EX)); keepWas = ''; }
function rgb(r, g, b) { r = r < 0 ? 0 : r > 255 ? 255 : r | 0; g = g < 0 ? 0 : g > 255 ? 255 : g | 0; b = b < 0 ? 0 : b > 255 ? 255 : b | 0; return (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; }
const C = rgb, INK = C(226, 240, 214), SOFT = C(140, 164, 126), LIME = C(154, 255, 128), RED = C(255, 96, 72), PANEL = C(16, 28, 16);
function px(x, y, c) { x |= 0; y = (y | 0) + YO; if (x >= 0 && x < W && y >= -UP && y < H) fb[(y + UP) * W + x] = c; }
function box(x, y, w, h, c) { x |= 0; y = (y | 0) + YO; w |= 0; h |= 0; for (let j = max(-UP, y), e = min(H, y + h); j < e; j++) for (let i = max(0, x), f = min(W, x + w); i < f; i++) fb[(j + UP) * W + i] = c; }
function dim(x, y, w, h) { y += YO; for (let j = max(-UP, y); j < min(H, y + h); j++) for (let i = max(0, x), q = (j + UP) * W; i < min(W, x + w); i++) fb[q + i] = fb[q + i] >> 2 & 0x39E7; }
function frame(x, y, w, h, c) { box(x, y, w, 1, c); box(x, y + h - 1, w, 1, c); box(x, y, 1, h, c); box(x + w - 1, y, 1, h, c); }
let tooWide = '';
function text(x, y, s, c, k = 1) {
  x |= 0; if (x < 0 || x + s.length * 6 * k - k > W) tooWide = s;
  for (let q = 0; q < s.length; q++, x += 6 * k) { const g = FONT[s.charCodeAt(q) - 32]; if (g) for (let j = 0; j < 8; j++) for (let i = 0; i < 5; i++) if (g[j] >> i & 1) { if (k == 1) px(x + i, y + j, c); else box(x + i * k, y + j * k, k, k, c); } }
}
function center(y, s, c, k = 1) { text(int((W - s.length * 6 * k + k) / 2), y, s, c, k); }
function cutAt(s, cols) { let n = s.length; if (n > cols) { n = cols; while (n > 1 && s[n] != ' ') n--; if (n <= 1) n = cols; } return n; }
function wrap(x, y, cols, s, c) { while (s) { const n = cutAt(s, cols); text(x, y, s.slice(0, n), c); y += 11; s = s.slice(n).trimStart(); } }
function hash(v) { v >>>= 0; v = (v ^ v >>> 16) >>> 0; v = Math.imul(v, 0x7feb352d) >>> 0; v = (v ^ v >>> 15) >>> 0; v = Math.imul(v, 0x846ca68b) >>> 0; return (v ^ v >>> 16) >>> 0; }
const hf = v => (hash(v) >>> 8) / 16777216;
let SOIL = 139, fit = 1, yaw = .6, cy_ = 1, sy_ = 0, zoom = 1;
function proj(x, y, z) { const u = x * cy_ + z * sy_, d = -x * sy_ + z * cy_; return [CX + u * 150 * zoom, SOIL - y * 150 * zoom + d * 45 * zoom, d]; }
const SKY = [[150,196,214,214,226,190], [112,182,226,210,232,200], [184,178,170,236,206,160], [150,164,186,214,220,228]], HILL = [[122,158,96], [92,142,78], [176,132,78], [168,178,184]];
function paintBack(g, L, ms) {
  const q = g.phase == JAR ? 0 : g.season, t = SKY[q], h = HILL[q], k = (L.sun ? 1 : .68) * (1 - L.night * .82), kb = k + L.night * .12;
  const T0 = -UP - MID;
  for (let y = T0; y < 150; y++) {
    const a = (y - T0) / (150 - T0), r = int((t[0] + (t[3] - t[0]) * a) * k + L.heat * 30), gg = int((t[1] + (t[4] - t[1]) * a) * k), b = int((t[2] + (t[5] - t[2]) * a) * kb - L.heat * 40), c0 = rgb(r, gg, b), c1 = rgb(r + 6, gg + 5, b + 6);
    for (let x = 0; x < W; x++) fb[(y - T0) * W + x] = x + y & 1 ? c0 : c1;
  }
  if (L.night > .5) for (let i = 0; i < 26; i++) { const b = 150 + int(60 * sin(ms * .002 + i)); px(hash(i * 7) % W, 26 - MID + hash(i * 13) % (70 + MID), rgb(b, b, b)); }
  for (let x = 0; x < W; x++) {
    const a = int(104 + 9 * sin(x * .045 + 1) + 4 * sin(x * .11)), b = int(116 + 7 * sin(x * .06 + 4));
    for (let y = a; y < b; y++) px(x, y, rgb((h[0] + 40) * k, (h[1] + 36) * k, (h[2] + 44) * kb)); for (let y = b; y < 134; y++) px(x, y, rgb(h[0] * k, h[1] * k, h[2] * kb));
  }
  for (let y = 128; y < 178 + EX - MID; y++) {
    const plank = int((y - 128) * (y - 100) / 420), gap = int((y - 127) * (y - 99) / 420) != plank;
    for (let x = 0; x < W; x++) { const n = hf(plank * 977 + (x >> 3) + int(y / 2) * 31) * 14 + hf(y * 131 + (x >> 4)) * 12, f = gap ? .55 : 1; px(x, y, rgb((106 + n) * k * f, (68 + n * .7) * k * f, (44 + n * .5) * kb * f)); }
  }
}
let keepAt = 0, keepWas = '';
function backdrop(g, L, ms, k) {
  const key = [g.phase == JAR ? 9 : g.season, int(L.night * 40), L.sun, L.heat > 0, g.phase == TREE ? int(zoom * 400) : 0].join();
  if (key == keepWas && ms - keepAt < 1000) { fb.set(keep); return; }
  paintBack(g, L, ms); if (g.phase == TREE) pot(g, k); keep.set(fb.subarray(0, W * (178 + UP + EX))); keepWas = key; keepAt = ms;
}
function ell(cx, cy, rx, ry, r, g, b, shade) { for (let j = -int(ry); j <= int(ry); j++) { const w = int(rx * sqrt(max(0, 1 - j * j / (ry * ry)))); for (let i = -w; i <= w; i++) { const s = 1 - shade * (i / rx * .5 + .2); px(cx + i, cy + j, rgb(r * s, g * s, b * s)); } } }
function pot(g, k) {
  const R = 46 * zoom, Q = 14 * zoom, deep = int(25 * fit), by = SOIL + deep;
  if (fit == 1) for (let j = 0; j < 9; j++) for (let i = -46; i < 62; i++) if (i * i / 3200 + (j - 3) * (j - 3) / 30 < 1 && i + j & 1) px(CX + i + 6, by + 6 + j, rgb(30 * k, 18 * k, 10 * k));
  for (let d = deep; d >= 0; d--) {
    let rx = R - d * .34, ry = Q - d * .06; if (d == deep) rx -= 4 * fit; const rim = d < 4 * fit; if (rim) { rx += 2 * fit; ry += .5 * fit; }
    for (let j = 0; j <= int(ry); j++) { const w = int(rx * sqrt(max(0, 1 - j * j / (ry * ry))));
      for (let i = -w; i <= w; i++) { if (d && d < deep - 1 && fit == 1 && i * i / ((rx - 3) * (rx - 3)) + (j + 3) * (j + 3) / (ry * ry) < .8) continue;
        const u = i / rx, s = ((rim ? 1.08 : .92) - .42 * max(0, u) - .18 * max(0, -u - .5) + (u > -.52 && u < -.36 ? .22 : 0)) * k; px(CX + i, SOIL + d + j, rgb(128 * s, 176 * s, 196 * s)); } }
  }
  for (let a = 0; a < 420; a++) { const t = a * .01496, x = int(CX + (R + 1) * cos(t)), y = int(SOIL + (Q + .5) * sin(t)); px(x, y, rgb(176 * k, 212 * k, 224 * k)); px(x, y + 1, rgb(150 * k, 194 * k, 210 * k)); }
}
const MOSS = [[96,146,50], [58,112,52], [44,92,48], [136,168,62], [150,176,132]], RK = [[-.17,-.12,13,38,1], [.16,.1,9,9,0], [-.1,.17,5,5,0], [.21,-.09,4,4,0]];
function moss(g, k) {
  const R = 44 * zoom, Q = 12.6 * zoom, dry = clamp((32 - g.soil) / 30, 0, 1), pxs = [], pzs = [];
  for (let i = 0; i < 8; i++) { const a = hf(g.rs ? 11 + i * 5 : i) * 6.28, r = sqrt(hf(i * 9 + 77)) * .95; pxs.push(cos(a) * r); pzs.push(sin(a) * r); }
  for (let j = -int(Q); j <= int(Q); j++) { const w = int(R * sqrt(max(0, 1 - j * j / (Q * Q))));
    for (let i = -w; i <= w; i++) {
      const u = i / R, v = j / Q, x = u * cy_ - v * sy_, z = u * sy_ + v * cy_; let best = 0, bd = 9;
      for (let q = 0; q < 8; q++) { const dx = x - pxs[q], dz = z - pzs[q], dd = dx * dx + dz * dz; if (dd < bd) { bd = dd; best = q; } }
      const h = hash(int(x * 40 + 99) * 131 + int(z * 40 + 99)), m = MOSS[best % 5]; let s = (.78 + (h & 255) / 255 * .42) * (1 - .25 * max(0, u)) * k; if (g.soil > 88) s *= .7;
      let r = int(m[0] + (132 - m[0]) * dry), gg = int(m[1] + (104 - m[1]) * dry), b = int(m[2] + (60 - m[2]) * dry); if (u * u + v * v > .93) { r = 70; gg = 48; b = 32; }
      px(CX + i, SOIL + j, rgb(r * s, gg * s, b * s)); } }
}
function rock(x, z, w, h, pointy, id, k) {
  const [sx, sy] = proj(x, 0, z); w *= zoom; h *= zoom;
  for (let j = 0; j < int(h); j++) { const t = j / h, hw = w * (pointy ? 1 - t * t * .55 - t * .4 : sqrt(max(0, 1 - t * t))) + (hf(id * 31 + int(j / 3)) - .5) * 2, lean = pointy ? t * 3 : 0;
    for (let i = int(-hw); i <= hw; i++) { const u = i / max(1, hw), s = (.95 - .42 * u + t * .25 + (hf(id * 977 + int(j / 2) * 61 + int((i + 64) / 2)) - .5) * .3) * k; px(sx + i + lean, sy - j + 1, rgb((pointy ? 84 : 122) * s, (pointy ? 88 : 120) * s, (pointy ? 98 : 114) * s)); } }
}
function limb(x0, y0, x1, y1, r0, r1, c, white, id, k) {
  const dx = x1 - x0, dy = y1 - y0, n = max(1, int(sqrt(dx * dx + dy * dy) * 1.5));
  for (let s = 0; s <= n; s++) { const t = s / n, r = r0 + (r1 - r0) * t, x = x0 + dx * t, y = y0 + dy * t, q = Math.ceil(r);
    for (let j = -q; j <= q; j++) for (let i = -q; i <= q; i++) { if (i * i + j * j > r * r + .3) continue;
      const u = r > .8 ? (i * .8 + j * .3) / r : 0, h = hash(int(y + j) * 57 + int(int(x + i) / 2) + id * 991); let sh = (1.02 - .42 * u) * k * (.86 + (h & 63) / 210); if (white && (h >>> 8) % 9 == 0) sh *= .3;
      px(x + i, y + j, rgb(c[0] * sh, c[1] * sh, c[2] * sh)); } }
}
const yearPos = g => g.mode == 2 ? .5 : (g.day - int(g.day / 30) * 30) / 30, DRY = [142, 108, 58];
function leafCol(g, h, s, k, o) {
  const p = g.sp(), q = yearPos(g), f = (h >>> 8 & 255) / 255; let a = p.spring, b = p.summer, m;
  if (g.season == 0) m = q * .7 + f * .2; else if (g.season == 1) m = .8 + f * .2;
  else { m = clamp((g.season == 3 ? 1 : q * 1.7) * p.autumn + f * .5 - .25, 0, 1); a = p.summer; b = h & 1 ? p.fallA : p.fallB; if (p.autumn == 0) m = 0; }
  const dry = g.dead ? 1 : clamp((25 - g.water) / 25, 0, 1) * .7;
  for (let i = 0; i < 3; i++) { let v = a[i] + (b[i] - a[i]) * m; v += (DRY[i] - v) * dry; o[i] = int(clamp(v * s * k, 0, 255)); }
}
let showBuds = false, spots = [];   // spots: where each branch begins and ends in the picture
function reach(g) { let ext = .3, top = .3; for (let i = 0; i < g.n; i++) if (g.seg[i].alive) { const [a, b, c] = g.base(i), s = g.seg[i], x = a + s.dx, z = c + s.dz; ext = max(ext, sqrt(x * x + z * z) + .06); top = max(top, b + s.dy + .07); } return [ext, top]; }
function tree(g, k, ms) {
  cy_ = cos(yaw); sy_ = sin(yaw); const X0 = [], Y0 = [], X1 = [], Y1 = [], D1 = [], it = [], sp = g.sp(), o = [0, 0, 0];
  const girth = (1.3 + g.wood * .62) * sp.girth * fit, droop = g.dead ? 6 : clamp((25 - g.water) / 25, 0, 1) * 5, [ext, top] = reach(g);
  let want = clamp(min(58 / (ext * 150), 108 / (top * 150)), .62, 1) * fit; if (fit < 1) zoom = want; zoom = Math.abs(want - zoom) < .004 ? want : zoom + (want - zoom) * .2;
  for (let i = 0; i < g.n; i++) { const s = g.seg[i]; if (!s.alive) continue; const [x, y, z] = g.base(i); let d0; [X0[i], Y0[i], d0] = proj(x, y, z); const sway = sin(ms * .0011 + s.depth) * .004 * s.depth;
    [X1[i], Y1[i], D1[i]] = proj(x + s.dx * s.grown + sway, y + s.dy * s.grown, z + s.dz * s.grown); it.push([(d0 + D1[i]) / 2, 0, i]); if (g === G) spots[i] = [X0[i], Y0[i], X1[i], Y1[i]]; if (!s.kids || s.depth >= 2) it.push([D1[i] + .03, 1, i]); }
  for (let i = 0; i < 4; i++) it.push([-RK[i][0] * sy_ + RK[i][1] * cy_, 2, i]);
  it.sort((a, b) => a[0] - b[0]);
  const pads = it.filter(q => q[1] == 1).length, bare = g.season == 3 && sp.leaf != 2 ? .3 : g.season == 2 && sp.leaf != 2 ? 1 - yearPos(g) * .45 : 1;
  let per = int(clamp(int(g.leaves * 100 * bare / max(1, pads)) + 4, 0, 90) * (fit < .5 ? .3 : 1)); if (g.leaves < .1) per = 0;
  for (const [depth, kind, i] of it) { const lit = k * (1 + depth * .5);
    if (kind == 2) { const r = RK[i]; rock(r[0] * .95, r[1] * .95, r[2], r[3], r[4], i + 3, k); continue; }
    const s = g.seg[i];
    if (kind == 0) { let r0 = max(.8, girth * Math.pow(.76, s.depth)); const r1 = max(.6, girth * Math.pow(.76, s.depth + 1)); if (!s.depth) r0 *= 1.35; limb(X0[i], Y0[i], X1[i], Y1[i], r0, r1, sp.bark, sp.white, i, lit); continue; }
    const rx = (s.kids ? .06 : .09) + g.leaves * .0022, ry = rx * (sp.leaf == 2 ? .42 : .5), cnt = int((s.kids ? int(per / 2) : per) * s.grown);
    for (let q = 0; q < cnt; q++) { const h = hash(i * 4099 + q * 17 + 5), an = (h & 1023) / 1023 * 6.283, rr = sqrt((h >>> 10 & 1023) / 1023), v = (h >>> 20 & 1023) / 1023 * 2 - 1;
      const x = cos(an) * rr * rx, z = sin(an) * rr * rx, y = v * ry * sqrt(1 - rr * rr * .8) + ry * .5, u = x * cy_ + z * sy_, d = -x * sy_ + z * cy_, lx = int(X1[i] + u * 150 * zoom), ly = int(Y1[i] - y * 150 * zoom + d * 45 * zoom + droop * rr);
      const sh = .72 + .42 * (y / ry) * .7 - u / rx * .16 + hf(h) * .22; leafCol(g, h, sh, lit, o);
      if (sp.blossom && g.season == 0 && !g.dead && h % 100 < 62) { const e = lit * (sh + .22); o[0] = min(255, 250 * e); o[1] = min(255, 176 * e); o[2] = min(255, 200 * e); }
      const col = rgb(o[0], o[1], o[2]), dk = rgb(o[0] * .72, o[1] * .72, o[2] * .72);
      if (sp.leaf == 1) { px(lx, ly, col); px(lx - 1, ly - 1, col); px(lx + 1, ly - 1, col); px(lx, ly - 1, col); px(lx, ly + 1, dk); px(lx + (h & 1 ? 2 : -2), ly, col); }
      else if (sp.leaf == 2) { px(lx, ly, col); px(lx, ly - 1, col); px(lx + (h & 1 ? 1 : -1), ly - 2, col); px(lx, ly + 1, dk); }
      else { px(lx, ly, col); px(lx - 1, ly, col); px(lx + 1, ly, col); px(lx, ly - 1, col); px(lx + 1, ly + 1, dk); } }
    if (g.pests) for (let q = 0; q < 3; q++) { const h = hash(i * 77 + q + int(ms / 400)), x = int(X1[i] + h % 13 - 6), y = int(Y1[i] - (h >>> 8) % 9 + 2); px(x, y, rgb(220, 255, 90)); px(x + 1, y, rgb(20, 40, 10)); }
  }
  if (!g.dead && g.season != 3) for (let i = 0; i < g.n; i++) if (g.isBud(i) && g.seg[i].grown >= 1 && showBuds) {
    const can = g !== G || !g.cantGrow(i), x = int(X1[i]), y = int(Y1[i]); if (!can) { box(x - 1, y - 1, 3, 3, rgb(96, 120, 60)); continue; }   // a dull dot: not now
    const beat = int(ms / 400 + i) % 2; box(x - 2, y - 2, 5, 5, rgb(30, 70, 20)); box(x - 1, y - 1, 3, 3, beat ? rgb(220, 255, 170) : rgb(150, 255, 80)); for (const [a, b] of [[0, -3], [0, 3], [-3, 0], [3, 0]]) if (beat) px(x + a, y + b, rgb(170, 255, 90)); }
}
function highlight(g, i, ms) {
  if (i < 0 || !(int(ms / 200) % 2)) return;
  for (let j = 0; j < g.n; j++) { const s = g.seg[j]; if (!s.alive) continue; let hit_ = false; for (let p = j; p >= 0; p = g.seg[p].parent) if (p == i) hit_ = true; if (!hit_) continue;
    const [x, y, z] = g.base(j), [a, b] = proj(x, y, z), [c, d] = proj(x + s.dx * s.grown, y + s.dy * s.grown, z + s.dz * s.grown); for (let t = 0; t <= 16; t++) box(a + (c - a) * t / 16, b + (d - b) * t / 16, 2, 2, rgb(255, 60, 40)); }
}
function gauge(x, y, n, v, c, bad, ms) {
  const at = dutch ? 37 : 31, w = 62 - at, bx = x + at; text(x, y, n, bad && int(ms / 300) % 2 ? rgb(255, 80, 60) : rgb(214, 226, 200)); frame(bx, y, w + 2, 8, rgb(92, 112, 84)); box(bx + 1, y + 1, w, 6, rgb(14, 24, 14)); box(bx + 1, y + 1, clamp(int(v * w), 0, w), 6, c);
}
function jar(g, k, ms) {
  const x0 = 26 + OX, x1 = 109 + OX, y0 = 62, y1 = 160, wet = g.cloth / 100; box(x0 + 2, y0, x1 - x0 - 4, y1 - y0, rgb(170 * k, 196 * k, 190 * k));
  for (let y = 118; y < y1 - 3; y++) for (let x = x0 + 3; x < x1 - 3; x++) { if (int(y - 118 - 5 * sin(x * .17)) < 0) continue; const chk = int((x - OX + y) / 7) + int((x - OX - y + 200) / 7) & 1, s = (chk ? 1 : .86) * (1 - wet * .3) * k; px(x, y, rgb(236 * s, 226 * s, (206 + wet * 26) * s)); }
  for (let i = 0; i < 5; i++) { const sx = 42 + OX + i * 13, sy = 124 + (i & 1) * 9, ok = i < g.seeds;
    if (ok && g.rootMm > 0) for (let r = 0; r < min(20, int(g.rootMm * .8 * (.8 + i * .08))); r++) box(sx + 1 + 2 * sin(r * .3 + i), sy + 4 + r, 2, 1, rgb(255 * k, 252 * k, 236 * k));
    ell(sx + 1, sy, 5, 4, ok ? 150 : 84, ok ? 92 : 90, ok ? 48 : 78, .9); if (ok) px(sx - 1, sy - 2, rgb(230, 190, 140)); }
  if (wet > .6) for (let i = 0; i < 14; i++) px(x0 + 6 + hash(i) % 70, y0 + 8 + (hash(i * 3) + int(ms / 60)) % 46, rgb(230, 246, 255));
  frame(x0, y0, x1 - x0, y1 - y0, rgb(220 * k, 236 * k, 236 * k)); box(x0 + 5, y0 + 6, 2, 78, rgb(246 * k, 252 * k, 252 * k)); box(x0 - 2, y0 - 9, x1 - x0 + 4, 9, rgb(196 * k, 150 * k, 86 * k)); box(x0 - 2, y0 - 2, x1 - x0 + 4, 2, rgb(140 * k, 100 * k, 54 * k));
}
wide(135);

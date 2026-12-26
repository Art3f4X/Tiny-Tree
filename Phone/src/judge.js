// The judge (phone only): 50 points for care (half the stick's own score) and 50 for the shape. The shape is measured all around the tree, so turning the pot changes nothing.
function crown(g) { const l = []; for (let i = 0; i < g.n; i++) { const s = g.seg[i]; if (s.alive && !s.kids) { const [x, y, z] = g.base(i); l.push([x + s.dx, y + s.dy, z + s.dz]); } } return l; }
function shape(g) {
  const l = crown(g), n = l.length; if (n < 3) return { outline: 0, balance: 0, space: 0, lean: 0, low: l.length ? l[0][1] : 0 };
  const r = l.map(p => Math.hypot(p[0], p[2])), R = max(.05, ...r), top = max(...l.map(p => p[1])), low = min(...l.map(p => p[1])), band = [0, 0, 0]; let cx = 0, cz = 0, room = 0;
  l.forEach((p, i) => { cx += p[0] / n; cz += p[2] / n; const b = min(2, int((p[1] - low) / max(.01, top - low) * 3)); band[b] = max(band[b], r[i] / R); let near = 9; l.forEach((q, j) => { if (j != i) near = min(near, Math.hypot(p[0] - q[0], p[1] - q[1], p[2] - q[2])); }); room += min(1, near / .15) / n; });
  const off = Math.hypot(cx, cz), err = (Math.abs(band[0] - 1) + Math.abs(band[1] - .75) + Math.abs(band[2] - .4)) / 3, wide = 2 * R / top;   // wide below, narrow on top, not a pole and not a pancake
  return { outline: clamp(1.15 - err * 3.4, 0, 1) * clamp(1 - max(.7 - wide, wide - 1.9, 0) * 1.6, 0, 1), balance: clamp(1.05 - off / R * 3.6, 0, 1), space: clamp((room - .6) / .38, 0, 1), lean: off / top, low };
}
function judge(g) { const s = shape(g), care = g.score(); return { ...s, care: care / 100, total: Math.round(care * .5 + s.outline * 18 + s.balance * 16 + s.space * 16) }; }
const medalOf = p => p >= 80 ? 3 : p >= 65 ? 2 : p >= 50 ? 1 : 0;

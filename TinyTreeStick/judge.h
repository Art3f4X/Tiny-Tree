// The judge: 50 points for care (half of Game::score) and 50 for the shape. Measured all around the tree, so turning the pot changes nothing. Same numbers as Phone/src/judge.js.
#pragma once
#include "tree.h"
struct Judged { float outline, balance, space, care, lean, low; int total; };
static Judged judge(const Game& g) {
  Judged j = {}; j.care = g.score() / 100.0f; float p[MAXSEG][3], r[MAXSEG], R = .05f, top = -9, low = 9, cx = 0, cz = 0, room = 0; int n = 0;
  for (int i = 0; i < g.n; i++) if (g.seg[i].alive && !g.seg[i].kids) { float x, y, z; g.base(i, x, y, z); const Seg& s = g.seg[i]; p[n][0] = x + s.dx; p[n][1] = y + s.dy; p[n][2] = z + s.dz; r[n] = sqrtf(p[n][0] * p[n][0] + p[n][2] * p[n][2]); R = max(R, r[n]); top = max(top, p[n][1]); low = min(low, p[n][1]); n++; }
  j.low = n ? low : 0;
  if (n >= 3) {
    float band[3] = {0, 0, 0}; for (int i = 0; i < n; i++) { cx += p[i][0] / n; cz += p[i][2] / n; int b = min(2, (int)((p[i][1] - low) / max(.01f, top - low) * 3)); band[b] = max(band[b], r[i] / R);
      float near = 9; for (int k = 0; k < n; k++) if (k != i) { float a = p[i][0] - p[k][0], b2 = p[i][1] - p[k][1], c = p[i][2] - p[k][2]; near = min(near, sqrtf(a * a + b2 * b2 + c * c)); } room += min(1.0f, near / .15f) / n; }
    float off = sqrtf(cx * cx + cz * cz), err = (fabsf(band[0] - 1) + fabsf(band[1] - .75f) + fabsf(band[2] - .4f)) / 3, wide = 2 * R / top;   // wide below, narrow on top, not a pole and not a pancake
    j.outline = constrain(1.15f - err * 3.4f, 0.0f, 1.0f) * constrain(1 - max(max(.7f - wide, wide - 1.9f), 0.0f) * 1.6f, 0.0f, 1.0f); j.balance = constrain(1.05f - off / R * 3.6f, 0.0f, 1.0f); j.space = constrain((room - .6f) / .38f, 0.0f, 1.0f); j.lean = off / top;
  }
  j.total = (int)lroundf(j.care * 50 + j.outline * 18 + j.balance * 16 + j.space * 16); return j;
}
static int medalOf(int p) { return p >= 80 ? 3 : p >= 65 ? 2 : p >= 50 ? 1 : 0; }

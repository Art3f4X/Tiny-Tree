
// ---- the phone itself: screen, buttons, sound, motion, saves. "Phone" is the small Android part (Main.java); without it this runs in any browser
var HW = (() => {
  const app = window.Phone || null, mem = {}; let ac = null, voice = null, bat = -1, real = false, acc = [0, 0, 1], turn = 0, jolt_ = 0, tilt = 0, rub = 0, rubJolt = 0, drag = 0, lastX = null, dir = 0;
  if (!app && navigator.getBattery) navigator.getBattery().then(b => { const f = () => bat = Math.round(b.level * 100); f(); b.onlevelchange = f; }).catch(() => {});
  if (!app) addEventListener('devicemotion', e => { const g = e.accelerationIncludingGravity, r = e.rotationRate; if (!g || g.x == null) return; real = true; acc = [g.x / 9.81, g.y / 9.81, g.z / 9.81]; if (r) turn = Math.hypot(r.alpha || 0, r.beta || 0, r.gamma || 0); });
  const c = document.getElementById('c');
  c.addEventListener('pointerdown', e => { lastX = e.clientX; dir = 0; try { c.setPointerCapture(e.pointerId); } catch {} });
  c.addEventListener('pointermove', e => { if (lastX == null) return; const d = e.clientX - lastX; lastX = e.clientX; drag += d * .012; if (!real && !app) { rub = Math.min(700, rub + Math.abs(d) * 9); const s = Math.sign(d); if (Math.abs(d) > 4 && s != dir) { if (dir) rubJolt += .25; dir = s; } } });
  for (const n of ['pointerup', 'pointercancel']) c.addEventListener(n, () => lastX = null);
  return {
    canAir: !!app, ms: () => performance.now(), seconds: () => Date.now() / 1000 - new Date().getTimezoneOffset() * 60,
    get(k) { if (app) { const v = app.get(k); return v == null ? null : v; } try { return localStorage.getItem('tt_' + k); } catch { return k in mem ? mem[k] : null; } },
    put(k, v) { v = v == null ? null : String(v); if (app) { app.put(k, v); return; } try { v == null ? localStorage.removeItem('tt_' + k) : localStorage.setItem('tt_' + k, v); } catch { mem[k] = v; if (v == null) delete mem[k]; } },
    wakeSound() { try { ac = ac || new (window.AudioContext || window.webkitAudioContext)(); if (ac.state != 'running') ac.resume(); } catch {} },
    play(t) {   // one beeper: a new tune stops the old one
      this.wakeSound(); if (!ac) return; try { if (voice) voice.stop(); } catch {}
      const o = ac.createOscillator(), g = ac.createGain(); o.type = 'square'; let at = ac.currentTime + .01; g.gain.setValueAtTime(0, at);
      for (let i = 0; i < t.length && t[i + 1]; i += 2) { if (t[i]) { o.frequency.setValueAtTime(t[i], at); g.gain.setValueAtTime(.09, at); } else g.gain.setValueAtTime(0, at); at += t[i + 1] / 1000; }
      g.gain.setValueAtTime(0, at); o.connect(g).connect(ac.destination); o.start(); o.stop(at + .02); voice = o;
    },
    buzz(n) { if (app) app.buzz(n); else try { navigator.vibrate && navigator.vibrate(n); } catch {} },
    light(b) { c.style.filter = b == 2 ? '' : `brightness(${b ? .78 : .55})`; },
    battery: () => app ? app.battery() : bat,
    motion() {
      if (app) { const m = app.motion().split(',').map(Number); real = m[0] == 1; acc = [m[1], m[2], m[3]]; turn = m[4]; }
      const d = drag; drag = 0; rub *= .86; rubJolt *= .9;
      if (!real) return { x: 0, gyro: rub, jolt: rubJolt, drag: d, held: lastX != null };
      jolt_ = jolt_ * .85 + Math.abs(Math.hypot(...acc) - 1) * .15; tilt += (-acc[0] - tilt) * .15; return { x: tilt, gyro: turn, jolt: jolt_, drag: d, held: lastX != null };
    },
    air(on) { if (app) app.air(on); }, shout(m) { if (app) app.shout(JSON.stringify(m)); },
    hear() { if (!app) return []; const s = app.hear(); if (!s) return []; return s.split('\n').map(q => { try { return JSON.parse(q); } catch { return null; } }).filter(Boolean); },
    sleep() { if (app) app.sleep(); }, noTurn() { lastX = null; },
    ask(title, now, then) { if (app) { window.answered = s => { window.answered = null; then(s); }; app.ask(title, now); } else then(prompt(title, now)); }
  };
})();
(() => {
  const $ = i => document.getElementById(i), c = $('c'), g = c.getContext('2d'), LUT = new Uint32Array(65536);
  for (let i = 0; i < 65536; i++) LUT[i] = 0xFF000000 | ((i & 31) * 255 / 31 | 0) << 16 | ((i >> 5 & 63) * 255 / 63 | 0) << 8 | ((i >> 11) * 255 / 31 | 0);
  let img, out, size = '', dot = 1;
  function fitScreen() {   // whole dots, and enough of them to reach every side of the screen, also behind the camera
    const r = devicePixelRatio || 1, cam = $('cam').offsetHeight; let k = Math.min(innerWidth * r / 135, (innerHeight - cam - 134) * r / 240); if (k >= 1) k = Math.floor(k);
    const w = Math.min(240, Math.ceil(innerWidth * r / k)), up = Math.ceil(cam * r / k), more = Math.max(0, Math.ceil(innerHeight * r / k) - up - 240), all = [w, up, more].join();
    if (all != size) { size = all; wide(w, up, more); c.width = W; c.height = H + UP; img = g.createImageData(W, H + UP); out = new Uint32Array(img.data.buffer); }
    c.style.width = W * k / r + 'px'; c.style.height = (H + UP) * k / r + 'px'; dot = k / r;
  }
  addEventListener('resize', fitScreen); fitScreen(); if (window.ResizeObserver) new ResizeObserver(fitScreen).observe($('cam'));   // the phone tells the camera's size a moment later
  // a finger that slides turns the tree and is no tap
  let down = null; const spot = e => { const q = c.getBoundingClientRect(); return { x: (e.clientX - q.left) / q.width * W, y: (e.clientY - q.top) / dot - UP }; }, letGo = () => { down = finger = null; };
  c.addEventListener('pointerdown', e => { if (!e.isPrimary) return; HW.wakeSound(); if (!HW.canAir && window.DeviceMotionEvent && DeviceMotionEvent.requestPermission) DeviceMotionEvent.requestPermission().catch(() => {}); const p = spot(e); if (pullStart(p.x, p.y)) { HW.noTurn(); return; } finger = p; down = [p, e.clientX, e.clientY]; });
  c.addEventListener('pointermove', e => { if (pull && e.isPrimary) { const p = spot(e); pullMove(p.x, p.y); } if (down && e.isPrimary && Math.hypot(e.clientX - down[1], e.clientY - down[2]) > 14) letGo(); });
  c.addEventListener('pointerup', e => { if (pull && e.isPrimary) pullEnd(); if (down && e.isPrimary) { const p = down[0]; letGo(); tapped(p.x, p.y); } }); c.addEventListener('pointercancel', () => { letGo(); pull = null; }); c.addEventListener('contextmenu', e => e.preventDefault());
  document.addEventListener('visibilitychange', () => { if (document.hidden) { save(); if (scr == BATTLE) battleLeave(); } else { prev = millis(); lastInput = millis(); if (asleep) wake(); } });
  window.backKey = backKey; begin(); let last = 0; window.frames_ = 0; window.cost_ = 0;
  (function loop(t) { requestAnimationFrame(loop); if (t - last < 30) return; last = t; const t0 = performance.now(); tickGame(); if (asleep) center(int(H / 2), L_("Tap: wake up"), SOFT); for (let i = 0; i < fb.length; i++) out[i] = LUT[fb[i]]; g.putImageData(img, 0, 0); $('led').className = alarm() ? 'on' : ''; frames_++; cost_ += performance.now() - t0; })(0);
})();

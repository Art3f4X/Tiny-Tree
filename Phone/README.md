# Tiny Tree on the phone

- `TinyTree.apk` : Android 8 or newer. `adb install -r TinyTree.apk`, or send the file to a phone and open it.
- `TinyTree.html` : the same game in any browser (iPad, iPhone, PC keys A, B, C). No Wi-Fi battle there; no motion chip = rub the screen.
- `make_apk.sh` builds both. `build.py` reads the tree numbers, words, letters and tunes from `../TinyTreeStick/`, so change those there.
- The rules, pictures and screens are JavaScript copies (`src/`): a rule changed in `tree.h`, `draw.h`, `duel.h`, `battle.h`, `lesson.h` or the `.ino` must be changed here too.
- Tests: `node test.js rules`, `node test.js battle`, `node test.js pics out.png nl|en [width up more]` (phone: `155 16 87`) (every screen; prints TOO WIDE if a text doesn't fit).
- Not on the phone: soil sensors, plant radio, red/blue swap, battles against a stick (sticks use ESP-NOW, phones use Wi-Fi, UDP port 47474).
- No battery symbol on the phone (the stick has one); the pause screen still says the percentage.
- The scene fills the whole screen at the stick's own pixel size (`wide()` in `src/draw.js`). Everything you see can be tapped (`src/touch.js`: zones, icon buttons, tapping dots and branches, the 12-page picture guide). Slide = turn the pot, it spins on when you let go.
- Swipe from a green dot = the branch grows that way.
- Phone only: the judge (`src/judge.js`: 50 points care, 50 shape), the shelf (names, medals, any tree can battle), 12 goals and unlocking (`src/shelf.js`). Two trees are open at the start; beating tree 1-4 on any level opens tree 3-6.

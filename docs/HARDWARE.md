# Tiny Tree on the stick: sensors, plant board and building

How to play: see the [manual](MANUAL.md) or the [handleiding](HANDLEIDING.md).

**My real plant** (Options > My real plant)
- Works with the *Real time* tree, while the stick is on
- Soil meter: any meter with an analog output. Signal to G33 or G32 (cable port), or G26 / G36 (top)
- Never put more than 3.3 volt on a signal pin
- Meter in dry soil: "This is dry". Water the plant, wait: "This is wet"
- Light: any analog light sensor. Temp: M5 ENV unit (SHT30, SHT40, DHT12)

**Build:** Arduino, ESP32 core 4.0.0-alpha1, board "M5StickCPlus" (esp32:esp32:m5stack_stickc_plus). No extra libraries.

## How it is put together (TinyTreeStick)

- `tree.h` the rules, `draw.h` the pictures, `judge.h` points for shape, `shelf.h` shelf + goals + locked trees, `lesson.h` lesson and tips, `duel.h` + `battle.h` tree battle, `arcade.h` the eight games, `sense.h` soil and light meters, `radio.h` plant radio, `hw.h` the chips, `lang.h` every text in Dutch
- Never change the shape of `struct Game`: it is saved as it is, and old trees would be lost
- The start of the program is `TinyTreeStick.ino`. It also listens to one-letter test commands over the cable (115200): `s` picture, `p` state, `t3` balance, `T3` tips, `W` battles, `K` mazes, `q1` = don't touch the saves

## Plant board (M5Stack Cardputer or Cardputer ADV)

Shows every plant in the house. No Wi-Fi or internet needed.

- On each stick: Options > Plant radio: on. It shows up on the board by itself (up to 24)
- Stick awake: sends every 10 seconds. Asleep: every 15 minutes
- Orange = thirsty (soil under 20%), blue = too wet, grey = no signal
- Keys: arrows pick, Enter look, R name, D forget, M sound, C swap red and blue, H help
- G26 can't be a sensor pin while the radio is on

**Build:** sketch PlantBoard, board "M5Cardputer" (esp32:esp32:m5stack_cardputer).
The files tree.h, draw.h, font.h and radio.h are shared: change them in TinyTreeStick, then run sync.sh.

# 🌳 Tiny Tree

![Tiny Tree on the phone](docs/cover.png)

Grow a seed into a bonsai. On your **phone**, or on a tiny **M5StickC Plus**.
The stick also has eight small games for kids from 6 to 16.

**[🇳🇱 Handleiding](docs/HANDLEIDING.md)** · **[🇬🇧 Manual](docs/MANUAL.md)**

![Tree](docs/manual/play.png) ![Marble](docs/manual/marble.png) ![Space](docs/manual/space.png) ![Balloon](docs/manual/balloon.png)

## 📱 Phone

<a href="https://art3f4x.github.io/Tiny-Tree/Phone/TinyTree.apk"><img src="docs/install.png" width="420" alt="Install Tiny Tree on Android"></a>

- **Android 8 or newer:** tap the button on your phone, open the download, tap *Install*. The first time, Android asks if your browser may install apps: allow it.
- **iPhone, iPad, computer:** [play it right away in your browser](https://art3f4x.github.io/Tiny-Tree/Phone/TinyTree.html).
- Dutch or English: *Options > Language*. The guide is inside the game.

## 🕹️ M5StickC Plus

<a href="https://art3f4x.github.io/Tiny-Tree/"><img src="docs/install-stick.png" width="420" alt="Install Tiny Tree on the stick"></a>

- **Easy way:** connect the stick to a computer with the USB cable, tap the button, and use the installer page (Chrome, Edge or Firefox). Leave "Erase device" off to keep your saved trees.
- **By hand:** `esptool --chip esp32 write-flash 0x0 firmware/TinyTreeStick.bin`. Trees that were saved on the stick are gone then.
- **From the code:** open `TinyTreeStick/TinyTreeStick.ino` in Arduino, board *M5StickCPlus*. This keeps your saved trees.

| Game | What you do | Uses |
|---|---|---|
| Marble | roll through a maze | tilt |
| Space | fly and shoot | tilt |
| Copycat | remember the moves | buttons, tilt, shake |
| Balloon | blow! | microphone |
| Fast finger | 2 players, 1 stick | buttons |
| Buzz wire | build your own nerve spiral | 2 wires |
| Fruit piano | play a banana | 2 wires |
| Hide and seek | find the hidden stick | radio, 2 sticks |

Also on the stick: tree battles between sticks, a soil meter for your real plant, and a [plant board](docs/HARDWARE.md) on an M5 Cardputer.

## 📁 What is where

- `Phone/` the phone and browser version
- `TinyTreeStick/` the stick version (Arduino)
- `PlantBoard/` the plant board for the Cardputer
- `docs/` manuals, [sensors and building](docs/HARDWARE.md)

No internet, no accounts, no ads.

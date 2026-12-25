# Star Ocean 3 Recomp

An unofficial Windows build of **Star Ocean: Till the End of Time** (PlayStation 2, USA, two discs), made by static
recompilation. It contains **no game files and no game code**: setup translates and builds the game on your PC from your own
two disc images.

It is built on [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp), which translates the game's MIPS code to
C++ and draws with PCSX2's graphics code. Overlays, vector programs and IOP code are translated while you play and kept for the
next time, so a place you visit for the first time can stutter for a moment.

This port adds, as patches in `patches/`:

- **Both discs at once.** When the game asks for the other disc, it is inserted for you.
- **A large speed-up in 3D scenes**: vector programs that start in a branch's delay slot now stay in compiled code.
- **More patience when saving a state** while a virus scanner still holds the last one.
- **Built-in cheats**, written in C++: a fourth title entry, *Cheats*, opens a list. Everything is off until you turn it on.

## Play

You need Windows 10 or 11 (x64), about 5 GB of free space, an internet connection for setup, and both discs as `.iso` files:

| Disc | Serial |
| --- | --- |
| 1 | SLUS-20488 |
| 2 | SLUS-20891 |

Images with changed audio (undub) work as long as the game's program is the original one.

```
StarOcean3.cmd --prepare --disc1="D:\path\disc1.iso" --disc2="D:\path\disc2.iso"
StarOcean3.cmd
```

Setup downloads its own compiler and tools (nothing has to be installed) and takes about ten minutes. Keep the two images where they
are; the game reads them while you play. Press **F1** in the game for controls, resolution, widescreen and sound. Saves are in
`data\saves`, logs in `data\logs`.

The folder must be on a local drive, without `;`, `%`, `[` or `]` in its path. After an update of this package, run setup again;
saves are kept.

The first time you save, the game offers to format the empty memory card: choose **Yes**.

## Cheats

Choose **Cheats** on the title, beside Battle Trophies, or press **F1** while playing and open Cheats. Left and right change a
line, Circle (or Esc) goes back.

| Line | What it does |
| --- | --- |
| Infinite HP / MP / Fury | Your party's HP, MP and Fury (the game shows it as Guts) stay full in battle. HP also stops all damage |
| Enemies start with 1 HP | Ordinary fights only; story and tutorial fights stay as they are |
| EXP per battle, Fol per battle | x1 to x32 |
| Max Fol | Your money stays at 99,999,999 |
| Infinite items | Using an item in the menu or in battle does not use it up |
| Save anywhere | Card > Save works away from save points |

The choices are kept in `data\saves\keys.ini`, not in your save file. What a cheat already gave you (Fol, EXP) stays after you turn
it off and is saved with the game, so keep a separate save if you want a clean one. Turn **Infinite HP** off for a fight the story
wants you to lose. There is no place to type CodeBreaker codes.

## State of the port

Checked so far: see the release notes. The whole story has not been played through.

Known: walking towards the camera in a few narrow hotel corridors shows the dark top of the ceiling. The corridor's own data has
nothing that stops the camera there.

## AI

This port was mostly written with an AI assistant (Claude), and is labelled that way wherever it is listed.

## Credits and licence

- [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) by exoteric33, Samir Nuri and contributors, and
  [PCSX2](https://github.com/PCSX2/pcsx2), whose renderer it contains
- [so3-decomp](https://github.com/celophi/so3-decomp) (MIT), whose names and addresses the disc change support relies on

GPL-3.0-or-later, see `LICENSE`, `LICENSE-MIT.txt` and `NOTICE.txt`. Star Ocean is a trademark of its owner. This project is not
connected with or endorsed by Square Enix or tri-Ace.

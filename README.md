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
- **Built-in cheats**, written in C++: a fourth title entry, *Cheats*, opens a list. Everything is off until you turn it on, except the
  haulers' steering (below). New: *Treasure on the map* marks every chest of the area, and *Game time: always zero* keeps the clock in
  the menu and in your saves at 0:00:00.
- **Soft press**: a key for the few places where the PS2 felt how hard a button was pressed.
- **Haulers that obey**: in the Kirlsa Caverns every hauler turns to the side you press. The original's stubborn ones can be switched
  back on.
- **Over-the-shoulder camera** for exploring, off until you turn it on.
- **Walk around as** Sophia, Maria, Cliff, Albel or Mirage in towns and dungeons.
- **HD textures**: a folder for texture packs made for PCSX2. No pack is included.
- **Fast travel** (new, experimental): from one save point to another on Elicoor II, off until you turn it on.

## Play

You need Windows 10 or 11 (x64), about 5 GB of free space, an internet connection for setup, and both discs as `.iso` files:

| Disc | Serial |
| --- | --- |
| 1 | SLUS-20488 |
| 2 | SLUS-20891 |

Images with changed audio (undub) work as long as the game's program is the original one.

Double-click **StarOcean3.cmd**. A window opens: choose the two discs, press **Set up**, and **Play** when it is done. From then on the
same file starts the game. The same without a window:

```
StarOcean3.cmd --prepare --disc1="D:\path\disc1.iso" --disc2="D:\path\disc2.iso"
StarOcean3.cmd --play
```

Setup downloads its own compiler and tools (nothing has to be installed) and takes about 15 minutes. Keep the two images
where they are; the game reads them while you play. Press **F1** in the game for controls, resolution, widescreen and sound. Saves are in
`data\saves`, logs in `data\logs`.

The folder must be on a local drive, without `;`, `%`, `[` or `]` in its path. A deep folder is fine: the build tools stop at paths of
about 250 characters, so a data folder with a long path is used through a short link in `%LOCALAPPDATA%\SO3Recomp`. The files
themselves stay in the data folder. After an update of this package, start the game as usual; if it has to be built again,
it says so, and you run setup once more. Saves are kept.

### C# or C++

The setup program comes in two versions that do the same, and either one goes on with what the other has built:

| | |
| --- | --- |
| **C#** (`StarOcean3-Recomp-...-windows-x64.zip`) | Source only, in `scripts\src`. The compiler that is part of Windows makes the program on your PC on the first start. |
| **C++** (`StarOcean3-App-...-tool.zip`) | The same package with `StarOcean3-App.exe`, ready-made from `scripts\cpp`. Nothing is compiled for setup itself. |

The C# program is made anew on every PC, so no virus scanner has seen that very file before, and some take it for something bad by
mistake: in our tests Windows Defender did so with about one in twenty. If that happens, or setup says it could not make its own
program, use the C++ version: put `StarOcean3-App.exe` beside `StarOcean3.cmd`, and it is used from then on. Deleting it goes back to C#.

The first time you save, the game offers to format the empty memory card: choose **Yes**.

## Over-the-shoulder camera

Press **F1** and change *Camera* to *over the shoulder*. In towns, dungeons and buildings the view then stays close behind the player:

| | |
| --- | --- |
| Right stick left and right, or L1 and R1 | turn the view |
| Right stick up and down | look up and down |
| Start | behind the player again |
| Left stick up | walk away from the camera |

Walls push the camera closer; right against one, it looks over the player's head. Behind a door it begins once there is room behind the
player, after a step or two. Battles, event scenes and places where the game has a view of its own keep the game's camera. You can
switch at any time, and the choice is kept in `data\saves\keys.ini`.

The game was made to be seen from above. From this low, some places show it: a black sky, walls without a top, plain textures close up. In small rooms
there is little space behind the player, who can be out of the picture until you turn or walk on.

## Walk around as someone else

![Sophia, Maria, Cliff, Albel and Mirage in towns and dungeons](https://raw.githubusercontent.com/goodshepherd23/StarOcean3-Recomp/main/docs/pictures/characters.jpg)

Press **F1** and change *Walk around as*: Fayt, Sophia, Maria, Cliff, Albel or Mirage. The character you walk with in towns and dungeons
then has that look. The models come from your own disc.

- The new look comes with the next door to another area, or after the next battle.
- Only the look changes. Battles, the party and the story stay as they are, and event scenes can still show Fayt.
- All of them move the way Fayt does.
- A state saved with **F5** keeps the look it was saved with until the next door. Normal saves are not affected.

The choice is kept in `data\saves\keys.ini`.

## Fast travel

![The list of save points in the F1 menu, and the arrival in the Irisa Fields](https://raw.githubusercontent.com/goodshepherd23/StarOcean3-Recomp/main/docs/pictures/travel.jpg)

Press **F1**, open *Fast travel* and turn it on. From then on, every save point you stand at on Elicoor II is added to the list. To
travel, stand at a save point, open the list and choose another one.

- It covers the 29 save points in the towns and dungeons of Elicoor II. Other planets and ships are left out.
- Until Albel joins you, only save points you have used since the story last moved on can be chosen. The others are grey. After that,
  everything on your list is open.
- You arrive where you stood when you used that save point. If a scene is due there, it plays, as if you had walked in.
- Every save file has its own list. A save from an older version starts with an empty one. Older versions can still load your saves.

**This is new and has not been tested through the whole story.** Travelling to all 29 places worked in test runs, but not yet in a real
playthrough. Keep a second save from before you travel. If a place looks wrong or the story gets stuck, load that one and please open an
[issue](https://github.com/goodshepherd23/StarOcean3-Recomp/issues) saying from where to where you went.

The switch is kept in `data\saves\keys.ini`.

## HD textures

Texture packs made for PCSX2 work here as well. None is included. For this game there is Panda_Venom's
[HD Remaster](https://gbatemp.net/threads/star-ocean-till-the-end-of-time-usa-hd-remaster-1-0.611779/), a fan-made pack of redrawn
and upscaled textures for the USA discs.

![The battle display, the ground in the Ruins of Mosel and the hotel floor, without and with the pack](https://raw.githubusercontent.com/goodshepherd23/StarOcean3-Recomp/main/docs/pictures/hd-textures.jpg)

Full-size details at three times the PS2's resolution, without and with the pack.

1. Download the pack from its author's page.
2. Unpack it into `data\textures`. Setup makes this folder, and so does the first start after an update; you can also make it yourself.
   In a launcher, the *HD textures* button opens it. Subfolders are fine, but a `.zip` or `.7z` has to be unpacked. Of the pack above, one disc's folder
   (`SLUS-20488`, about 5 GB) is enough: the other one holds the same files, and it works for both discs.
3. Start the game. Press **F1** and raise the resolution to 2x or more, or you will hardly see the difference.

*Texture pack* in the F1 menu switches it off and on while you play, for comparing. To stop using a pack, take it out of the folder.

## Soft press

On disc 2 the Dragon Flute plays four tunes, depending on how hard and how long Circle is pressed. Keys and most controllers only know
pressed or not, which counts as hard. Hold **Z** (*Soft press*) **before** you press Circle for a soft one:

| | Short tap | Held for about a second |
| --- | --- | --- |
| Circle | hard, short | hard, long |
| Z, then Circle | soft, short | soft, long |

To have it on a controller, open **F1**, *Change keys*, and give *Soft press* a button. If your `keys.ini` already uses Z for something
else, the key stays yours and *Soft press* has none until you choose one.

## Cheats

Choose **Cheats** on the title, beside Battle Trophies, or press **F1** while playing and open Cheats. Left and right change a
line, Circle (or Esc) goes back.

![The map before and now, and with the chests marked](https://raw.githubusercontent.com/goodshepherd23/StarOcean3-Recomp/main/docs/pictures/map.jpg)

![The trophy page with All trophy rewards on, before and now](https://raw.githubusercontent.com/goodshepherd23/StarOcean3-Recomp/main/docs/pictures/trophies.jpg)

| Line | What it does |
| --- | --- |
| Infinite HP / MP / Fury | Your party's HP, MP and Fury (the game shows it as Guts) stay full in battle. HP also stops all damage |
| Enemies start with 1 HP | Ordinary fights only; story and tutorial fights stay as they are |
| EXP per battle, Fol per battle | x1 to x32 |
| Max Fol | Your money stays at 99,999,999 |
| Infinite items | Using an item in the menu or in battle does not use it up |
| Save anywhere | Card > Save works away from save points |
| Item drops: always | Beaten enemies leave everything they can leave. A battle gives eight items at most, and nothing goes above 20 |
| All trophy rewards | What the battle trophies unlock is there while this is on: Fully Active, the Universe and 4D difficulties, all colours, and the full trophy page with Music Mode. Trophies you have not earned yourself show a cup with their number. Your trophies and save files stay as they are |
| Treasure on the map | The map marks every chest of the area, also where you have not been. Opened ones are blue. How much you have explored stays as it is |
| Game time: always zero | The main menu and your saves say 0:00:00. The game's own clock goes on for what is timed. Saving with it on loses the save's old time for good |
| Hauler obeys you | **On from the start.** Kirlsa Caverns: every hauler takes the side you press |
| Stubborn haulers | The other way round: haulers may ignore or reverse your turns, as on the PS2. Turning one of the two on turns the other off |

The choices are kept in `data\saves\keys.ini`, not in your save file. What a cheat already gave you (Fol, EXP) stays after you turn
it off and is saved with the game, so keep a separate save if you want a clean one. Turn **Infinite HP** off for a fight the story
wants you to lose. A game started on
Universe or 4D with *All trophy rewards* stays on that difficulty. The trophy page only opens when your memory card already has a
trophy collection. There is no place to type CodeBreaker codes.

## State of the port

Checked so far: see the release notes. The whole story has not been played through.

Known: walking towards the camera in a few narrow hotel corridors shows the dark top of the ceiling. The corridor's own data has
nothing that stops the camera there.

## Questions and ideas

Questions, ideas and screenshots are welcome in the [Discussions](https://github.com/goodshepherd23/StarOcean3-Recomp/discussions).
For a bug, please open an [issue](https://github.com/goodshepherd23/StarOcean3-Recomp/issues).

## AI

This port was mostly written with an AI assistant (Claude), and is labelled that way wherever it is listed.

## Credits and licence

- [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) by exoteric33, Samir Nuri and contributors, and
  [PCSX2](https://github.com/PCSX2/pcsx2), whose renderer it contains
- [so3-decomp](https://github.com/celophi/so3-decomp) (MIT), whose names and addresses the disc change support relies on

GPL-3.0-or-later, see `LICENSE`, `LICENSE-MIT.txt` and `NOTICE.txt`. Star Ocean is a trademark of its owner. This project is not
connected with or endorsed by Square Enix or tri-Ace.

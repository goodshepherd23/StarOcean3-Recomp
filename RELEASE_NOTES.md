# v0.6.0

Fast travel, as an experiment.

- **Fast travel between save points.** Press F1, open *Fast travel* and turn it on. Every save point you stand at on Elicoor II is then
  added to a list, and from one save point you can go straight to another. It covers 29 save points in towns and dungeons. Other planets
  and ships are left out.
- **Kept in step with the story.** Until Albel joins you, only save points you have used since the story last moved on can be chosen.
  After that, everything on your list is open.
- **Every save has its own list.** Older versions can still load these saves.

It is off until you turn it on. Travelling to all 29 places, saving and loading afterwards, and both discs worked in test runs. **It has
not been tested in a real playthrough**, so keep a second save from before you travel.

Thanks to gearbear49 for the idea.

**Updating:** run setup again with your two discs. Saves, settings and cheat choices are kept.

**Which file?** `StarOcean3-Recomp-v0.6.0-windows-x64.zip` is the usual download. `StarOcean3-App-v0.6.0-tool.zip` is the same with the
ready-made C++ setup app, which has not changed since v0.5.0.

# v0.5.1

A clean map, treasure on it, and two fixes.

- **Lines on the map.** From 2x resolution on, thin lines crossed the map where its tiles meet. They are gone.
- **New cheat: Treasure on the map.** Marks every chest of the area, also where you have not been yet. Unopened ones blink pale, opened ones
  are blue. How much of the map you have explored stays as it is.
- **New cheat: Game time: always zero.** The main menu and your saves say 0:00:00. Saving with it on loses that save's old play time for
  good, so use a second slot if you want to keep it.
- **Trophy page.** With *All trophy rewards* on, trophies you have not earned yourself showed a black picture. They now show a cup with
  the trophy's number.

Both cheats are off until you turn them on, under *Cheats* on the title or in the F1 menu.

**Updating:** run setup again with your two discs. Saves, settings and cheat choices are kept.

**Which file?** `StarOcean3-Recomp-v0.5.1-windows-x64.zip` is the usual download. `StarOcean3-App-v0.5.1-tool.zip` is the same with the
ready-made C++ setup app, which has not changed since v0.5.0.

# v0.5.0

HD textures, and a setup window.

- **HD textures.** Texture packs made for PCSX2 now work: unpack one into the new *HD textures* folder (`data\textures`) and start the
  game. None is included; the README names Panda_Venom's HD Remaster, a pack for this game, and how to use it. Raise the resolution
  with F1 to 2x or more to see the difference. The *Texture pack* line in the F1 menu switches it off and on for comparing.
- **Setup window.** Double-click `StarOcean3.cmd`, choose your two discs and press *Set up*. No command has to be typed any more.
- **No PowerShell.** Setup and start are now a small program, in two versions that do the same. The usual download has it as C# source,
  which the compiler that is part of Windows builds on your PC. `StarOcean3-App-v0.5.0-tool.zip` has it ready-made in C++. Take that one
  if a virus scanner stops the C# version by mistake, or put its `StarOcean3-App.exe` beside `StarOcean3.cmd`.

The game itself is the same as in v0.4.1.

**Updating:** a game built with v0.4.1 goes on working without setup. From an older version, run setup again with your two discs. Saves,
settings and cheat choices are kept.

# v0.4.1

Fixes faces and characters that looked wrong.

- **Dark triangles on faces.** In some scenes, such as Fayt's talk with Sophia at the hotel, small dark triangles stood on faces, necks
  and shoulders. The light near a lamp was worked out with the distance of the neighbouring point; it is now timed as on the PS2.
- **Walk around as: hair and clothes.** Maria's hair stood on end and her coat was stiff, and Mirage's shorts, sleeves and braid were out
  of place, because Fayt's motions moved them. They now hang and swing by themselves, for all five. A quick state made with v0.4.0
  shows the right look after the next door to another area.

**Updating:** run setup again with your two discs. Saves, settings and cheat choices are kept.

# v0.4.0

Walk around as Sophia, Maria, Cliff, Albel or Mirage.

- **Walk around as.** Press F1 and pick who you walk around as in towns and dungeons. The new look comes with the next door to another
  area, or after the next battle. Only the look changes: battles, the party and the story stay as they are, and event scenes can still
  show Fayt. The models come from your own disc. It is Fayt until you change it.
- **Camera after doors.** With the over-the-shoulder camera, coming through a door with a wall right behind showed only the floor until
  the first step. The game's own view now stays until there is room behind the player.

It works with either camera; the pictures in the README show the over-the-shoulder camera of v0.3.0. The idea comes from Celophi's
videos of a character model mod; this one is written from scratch for the recomp.

**Updating:** run setup again with your two discs. Saves, settings and cheat choices are kept.

# v0.3.0

An over-the-shoulder camera for exploring.

- **Camera.** Press F1 and change *Camera* to *over the shoulder*: in towns, dungeons and buildings the view stays close behind the
  player. The right stick turns and tilts it, L1 and R1 turn it too, Start puts it back behind the player, and walls push it closer.
  Battles, event scenes and special views keep the game's own camera. It is off until you turn it on, and you can switch at any time.

With the camera off, the game is the same as in v0.2.4.

**Updating:** run setup again with your two discs. Saves, settings and cheat choices are kept.

# v0.2.4

Fixes setup in deep folders, such as Quiver's own games folder.

- **"The maximum full path to an object file is 250 characters"**: the build tools stop at paths of about that length, and Quiver's own
  folder under `AppData` is deep enough to reach it, so setup could fail there. Setup now uses such a folder through a short link
  in `%LOCALAPPDATA%\SO3Recomp`. The game, its saves and its settings stay where they were, and there is nothing to choose.

The game itself is the same as in v0.2.3.

**If setup failed for you:** update and run setup again with your two discs.

# v0.2.3

Soft button presses, new lines in the Cheats list, and haulers that go where you steer.

- **Soft press.** The Dragon Flute puzzle on disc 2 needs the PS2's pressure-sensitive buttons. Hold **Z** first, then tap or hold
  Circle for a soft press; without Z it is a hard one. For a controller, give *Soft press* a button under F1, *Change keys*.
- **Item drops: always** (cheat). Beaten enemies leave everything they can leave: eight items a battle at most, never above 20 of one.
- **All trophy rewards** (cheat). Fully Active, the Universe and 4D difficulties, all colours and the full trophy page with Music Mode,
  while it is on. Your own trophies and saves are not changed.
- **Haulers in the Kirlsa Caverns turn to the side you press**, for everyone. On the PS2 only the Steady one does: the Ill-Natured one
  goes the other way, others ignore some turns. The Cheats list has both: *Hauler obeys you*, on from the start, and *Stubborn haulers*,
  the PS2's way. Turning one on turns the other off.

Apart from the haulers, the game is unchanged while the cheats are off.

**Updating:** run setup again with your two discs. Saves, settings and cheat choices are kept. Quick states (F5) from v0.2.2 still load;
states made with v0.2.3 do not load in older versions.

Checked on Windows 11 x64 in scripted runs of the real game, most of them started from prepared save states:

- the four tunes of the flute: soft and hard, short and long
- drops with the cheat on and off, in simulator battles
- the unlocked options, the trophy page, saving with the cheat on and loading without it: nothing unearned gets into the save
- the first junction with all five haulers, left and right, and longer rides with three of them, one to a missed jump at its end
- with the cheats off, a battle that ends exactly as in v0.2.2, in pictures and in memory

Not checked yet: the flute puzzle played through to its end, drops in fights of the story, a hauler ride
to the exit, disc 2 in general, and the soft press on a real controller. If something does not work, please open an issue.

# v0.2.2

Fixes the stutter in the opening scenes and in play.

- The disc images are read in the background. On a hard disk that had other work, one slow read used to stop picture and sound for up
  to half a second.
- Setup now plays from New Game through the hotel to the first battle, instead of only the first minute, so what the game has to
  translate there is ready before you play. Later areas are still translated the first time you see them, so a short stutter there is
  possible once.
- Updating keeps what was already translated. Before, every update threw it away.

**Updating:** run setup again with your two discs. It takes longer than before (about 15 minutes, on a slow PC up to 25). Saves,
settings and cheat choices are kept.

Measured on Windows 11 x64 (Core i5-12600KF, RTX 4060) at 1920x1080 with double resolution, the images on a hard disk that was kept
busy, for a new installation: the opening scene ran at 23 to 45 pictures a second before and at 59 to 60 now, the first ten seconds
of the first battle at 35 before and at 60 now.

# v0.2.1

The Cheats list now looks like the game's own settings screen for a new game: blue page, heading with a line, white hand, light
blue for the chosen row. It fills the picture in 4:3 and 16:9. What the cheats do has not changed.

**Updating:** run setup again with your two discs. Saves, settings and cheat choices are kept.

Checked on Windows 11 x64: opened from the title in 4:3 and 16:9, values changed and kept; layout and mouse clicks in 18 window sizes.
What was not checked for v0.2.0 is still not checked (see below).

# v0.2.0

Built-in cheats, written in C++. Choose the new fourth entry, **Cheats**, on the title beside Battle Trophies, or press F1 while
playing. Everything is off at first; with everything off the game runs as in v0.1.0.

Infinite HP, MP and Fury; enemies start with 1 HP; EXP and Fol per battle x1 to x32; Max Fol; infinite items; save anywhere; all
cheats off. The choices are kept in `data\saves\keys.ini`, not in your save file.

**Updating:** run setup again with your two discs (about ten minutes). Saves and settings are kept.

Checked on Windows 11 x64 in scripted runs of the real game:

- the title entry in 4:3 and 16:9, opening the list, changing lines, going back
- infinite HP, MP and Fury in a simulator battle; HP turned on and off in the middle of it
- EXP and Fol x32: the results screen shows the multiplied amounts
- infinite items in the menu and in battle, Max Fol, saving away from a save point
- quick states made with a cheat on and loaded with it off
- everything off: the same battle pictures as v0.1.0, byte for byte

Not checked yet: the cheats in fights of the story, against bosses and with a party of three; "Enemies start with 1 HP" in a real
field fight (it was tried in a simulator battle marked as an ordinary one); real controllers; anything after the first hotel.

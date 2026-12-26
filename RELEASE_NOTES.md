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

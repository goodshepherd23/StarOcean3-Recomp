# Cheats menu (v0.2.0): design

Approved 2026-12-25.

**Why:** CodeBreaker-style cheats, reachable from the title screen beside Battle Trophies, built into the port as C++.

**Goals**
- A fourth title entry, "Cheats", reached with left/right like the others. It opens a list; left/right change a row, Circle goes back.
- The same list opens from the F1 menu during play.
- Rows: Infinite HP, Infinite MP, Infinite Fury (Guts), Enemies start with 1 HP, EXP per battle (x1 to x32), Fol per battle (x1 to x32),
  Max Fol, Infinite items, Save anywhere, All cheats off, Back.
- Everything is off at first. Choices are kept in a settings file under `data\saves`, not in the game's save.
- With every cheat off the game behaves exactly as v0.1.0.

**Non-goals:** typing or decrypting CodeBreaker codes; shipping published code lists or game art; a source rewrite of the game.

**Constraints**
- Never change the main program's code: the title menu compares it with a copy and hangs on a difference.
- Values with checksums (Fol, character stats) are written with a valid checksum, or through the game's own functions.
- A cheat checks that the memory it writes is what it expects, and does nothing otherwise.

**Approaches considered**
- Built-in C++ cheats (chosen): fit a statically recompiled game, can be tested one by one.
- Entering CodeBreaker codes: the whole published list, but codes that patch instructions need retranslation and trip the code check.
- Both, codes later: not asked for now.

**Testing:** each cheat is tried in the battle simulator or the hotel. One that cannot be made to work is left out and named in the release
notes. EXP and Fol need a won battle.

**Release:** v0.2.0 is installed on the user's PC first. Publishing needs a separate yes.

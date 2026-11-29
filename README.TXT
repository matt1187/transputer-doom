DOOM for the transputer (Hema card, T414, 2 MB) - Version 1, 2026-11-23, state V22 2026-11-29
==========================================================================================

Contents
  SRC\    Doom (doomgeneric, adapted to INMOS ANSI C D7214)
          MKDOOM.BAT  compiles everything for the transputer -> DOOM.BTL
          CHANGES.TXT every change with its reason, RENAME.TXT the 8.3 names
  HOST\   DOOMHOST.EXE = iserver 1.42i + display/keyboard (Open Watcom)
          MKHOST.BAT  builds DOOMHOST.EXE, CHANGES.TXT the changes

Steps
  1. HOST:  mkhost                      -> DOOMHOST.EXE
  2. SRC:   seticc, then mkdoom         -> DOOM.BTL (takes a while!)
  3. Copy DOOM1.WAD (shareware) into the directory of DOOM.BTL
  4. doomhost /sb doom.btl -iwad doom1.wad

Extra options (any combination)
  -lowres   Low detail (like F5 in the game): the T414 renders only every
            second column, the 3D view goes over the link at half width,
            DOOMHOST doubles the pixels. Status bar, menu, automap and title
            stay at full resolution. F5 also toggles it during the game.
            Recommended: about 2.8-3.0 frames per second.
  -nofloor  (V21) floors and ceilings in one flat colour per sector (as in
            Doom8088). More than 10% faster in scenes with a lot of floor.
  -ttimer   Timing on the transputer. When quitting via the menu
            (Esc, Quit Game, Y) it shows per frame: T414 rendering, link,
            packing, waiting - also written to TTIMER.TXT. No output with
            Ctrl+Alt+Q (DOOMHOST is terminated hard).
  -nowipe   (V13) no melt transition on level change: saves a few seconds
            per transition on the T414.
  -tprof    Profiler, result in TPROF.TXT (counts only inside a level)
  Example: doomhost /sb doom.btl -iwad doom1.wad -lowres -nofloor
  Example: doomhost /sb doom.btl -iwad doom1.wad -lowres -ttimer -tprof

Keys
  Arrows walk/turn, Ctrl fire, Space use, Alt+arrow strafe,
  , and . strafe, Shift run, Esc menu, Enter select,
  1-7 weapons, + and - change the screen size (V22, also on the keypad).
  German layout: Y and Z as labelled, + and - on the main keyboard work.
  EMERGENCY EXIT: Ctrl+Alt+Q (restores text mode and keyboard)

Speed-ups up to V22 (details in SRC\CHANGES.TXT)
  - V18: only changed rows of a frame are sent over the link
  - V19: column and span drawers for low detail in assembler, copied into
         the 2 KB on-chip RAM at run time; frame packing in assembler
  - V20: FixedMul shortened (ldc 16; lshr) - no measurable gain
  - V21: -nofloor
  - V22: savegames work (stored in the current directory); + key fixed

Notes
  - The normal iserver (ISVRB04) cannot display DOOM.BTL: Doom sends
    frames and keys with its own command (200), which only DOOMHOST
    knows. With ISVRB04, Doom stops with a message.
  - Zone memory is chosen as large as possible automatically
    (message "zone memory ..."). Set it with -mb NUMBER in KiB.
  - Savegames (DOOMSAV0.DSG ...) are written to the current directory.
  - After power-on, run a transputer program once (e.g. DOOM) before
    relying on the error signal of the card: the T414's own error flag
    masks it until then.
  - Expectation: a slide show, about 3 frames per second in low detail.

![pictures](https://github.com/matt1187/transputer-doom/blob/master/DOOMTP.PNG)

# doomgeneric for the INMOS T414 transputer

DOOM running on a 1980s **INMOS T414 transputer** at 15 MHz. The board is a Hema ISA card, B004-compatible, with 2 MB DRAM, in an MS-DOS PC.
The transputer runs the whole game. The PC only shows the frames on VGA and passes on the keyboard.

Based on [ozkl/doomgeneric](https://github.com/ozkl/doomgeneric).

## How it works

```
 PC (MS-DOS)                         Hema card
+-------------+   link, 150h   +-----------------------+
| DOOMHOST    | <------------> | T414 @ 15 MHz         |
| VGA, keys   |   frames/keys  | DOOM (doomgeneric)    |
+-------------+                | 2 MB DRAM             |
                               +-----------------------+
```

- **Transputer side:** doomgeneric is built with the INMOS D7214 C toolset (`icc`, `ilink`, `icollect`) and loaded as a bootable `.btl` file.
- **Host side:** `DOOMHOST.EXE` is built with Open Watcom (`MKHOST.BAT`). It boots the transputer, receives packed frames over the link, writes them to VGA mode 13h, and sends key events back.
- **Frame transfer:** only rows that changed since the last frame are sent (pack format 1). This keeps the 10 Mbit/s link from becoming the bottleneck.

## The story: one C line after another

The first working build ran at roughly a frame per second. The T414 has no cache, and its DRAM needs 5 cycles per access. The only fast memory is 2 KB of on-chip RAM. So the work became a long series of small steps: profile, find the hottest C line, rewrite it in transputer assembler, measure again.

- **Column and span drawers** (`R_DrawColumn`, `R_DrawSpan`) were rewritten in inline assembler. At start-up their code is copied into the 2 KB on-chip RAM, so instruction fetches never touch the slow DRAM.
- **Workspace in on-chip RAM:** a `gajw` trick moves the stack frame of these loops into internal RAM too, so locals cost one cycle, not five.
- **Low-detail mode** got separate, unrolled drawers. When the detail level changes, they are swapped into the same on-chip slot.
- **Frame packing** (`PackFrame`) is assembler as well. It compares and packs whole 32-bit words.
- **`FixedMul`** was trimmed down to `ld hi; ld lo; ldc 16; lshr`. That turned out to be correct and elegant, but brought no measurable gain: the end of the road.

When no single line was left to replace, the only way forward was to draw less:

- **`-nofloor`** (inspired by Doom8088) draws floors and ceilings as one flat colour per sector. It is more than 10 % faster in scenes with a lot of floor.

## Performance

| Mode | Frame rate |
| --- | --- |
| Low detail | 2.8–3.0 fps |
| Low detail + `-nofloor` | > 10 % faster in floor-heavy scenes |

It is with patient playable, slowly. And it runs on a chip from 1985.

## DOS-specific fixes

- Savegames are stored in the current directory (`./.savegame/` is not a valid DOS name).
- The German keyboard layout maps `+`/`-` correctly, for resizing the screen.

## Running

1. Put `DOOM1.WAD` (or another IWAD) next to `DOOMHOST.EXE`.
2. Start `DOOMHOST`. It resets the card, boots the transputer and starts the game.
3. Optional: add `-nofloor` for the flat-floor mode.

## Making
- /host folder is for doomhost.exe , openwatcom 1.9
- /src folder is for doom.btl (transputer), INMOS c toolset D7214C
- /tools folder  -> INMOS c toolsset D7214C ansi  c89 compilier.
- /releases -> here is file to executable.

## Credits

- id Software for DOOM (GPL)
- [ozkl/doomgeneric](https://github.com/ozkl/doomgeneric) for the portable base
- INMOS for a beautiful and very strange CPU
- claude

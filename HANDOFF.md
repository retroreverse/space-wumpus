# games/space-wumpus-dos: HANDOFF (2026-12-23)

GraphicWares Space Wumpus 1.1 for DOS (`GWWSW.DLL`, dated 1994-10-31 00:10; The Major BBS 6.x).

**Status: byte-identical.** `out/GWWSW.DLL` is TLINK's own output, 51,861 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `8ce6ab36312e60d2c4173fcd21c93e6df28869934a7089e30c853915ccf33958`.

    python3 build.py        # deletes obj/, ref/ and out/, rebuilds everything, compares; exit 0 = identical
    python3 compare.py      # whole file against a fresh extraction, then segment by segment

| Seg | Object | Kind | Bytes | Data diff | Relocs | Reloc diff |
|---|---|---|---|---|---|---|
| 1 | C0PHDLL | code | 424 | 0 | 12 | 0 |
| 2 | GWWSW | code | 9,343 | 0 | 478 | 0 |
| 3 | GWWSW | data | 36,363 | 0 | 31 | 0 |
| 4 | C0PHDLL | data | 149 | 0 | 0 | 0 |
| 5 | C0PHDLL | stack | 0 | 0 | 0 | 0 |

Header and NE tables: 0 of 512 bytes differ.

## Archive (only read)

`2 Modules/Games/Space Wumpus/Space Wumpus - GWWSW 1.1 DOS.zip`, inner `GWWSW.ZIP`. Both zips use PKZIP 1.x methods
(shrunk, imploded): `7z` reads them all, `unzip` all but `INSTALL.EXE` (it then exits with 81). **`bsdtar` fails on them
and leaves files of the right size full of zeros.**

Vendor: `GWWSW.MDF` says "Developer: GraphicWares"; no file of the archive contains "Elwynor". The NT version in the same
folder (`ELWSW`) is Elwynor's, and was not used. Nor was the crack in `_Cracks`.

## Files

- `SRC/GWWSW.C`, `SRC/WUMPUS.H` (records, constants), `SRC/GWWSW.DEF`: the module, in C, no inline assembly. UTF-8;
  `prepare.py` turns it into code page 437 for the compiler.
- `SRC/LICENSE.H`: constants of the activation check. **Do not publish or commit it**, nor `check_registration()` in
  `GWWSW.C`, nor `out/`, `ref/`, `obj/` (vendor files).
- `prepare.py` (staging), `dos.py` (DOSBox runner), `ne.py` (NE reader). `obj/` holds the last build and the link map.
- `tools/`: not part of the build. `fdiff.py` (instruction differences), `variants.py` (tries other forms of a statement),
  `masked.py` (the activation routine without its constants), `nedis.py` (disassembler).

`GWWSW.H` (message numbers) is made from the release's `GWWSW.MSG` in each build.

## Toolchain (headless DOSBox Staging, all mounted read-only; `build.py` checks the hashes)

| | |
|---|---|
| Compiler | **Borland C++ 3.0** `BCC.EXE` (`e56c6d228191`), from `toolchains/bc30`, with its own headers |
| Linker | TLINK 5.1 (`ab8b8b96c1bd`), `/Twd /s /n`; the DLL's header says 5.10 |
| Start-up object | Phar Lap 286 `BC3\LIB\C0PHDLL.OBJ` (`6a22aed8ab93`) |
| Libraries | Phar Lap `PHAPI.LIB` (`9a3858381611`); Major BBS 6.2 `GALIMP.LIB` (`f2dbdf67b221`), `GSBLIMP.LIB` (`b2d1d7eba42b`) |
| SDK | The Major BBS 6.2 headers and `BBSMSX.EXE` (`dec916da1c16`) |

Flags (the SDK's `MAKDLL.CFG`): `-2 -P-c -d -mh! -h -Tt -O -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op`, plus warnings.

**Borland C++ 3.1 does not match**, for any source form or flag tried. It differs in 8 instructions: it drops the jump to
the loop test in `for (dy = -2; dy < 3; dy++)`, and passes the target address of a local array's start value in another
order. Other GraphicWares modules of that time may need 3.0 too.

## What is certain and what is not

The match proves code and data, not names, comments or layout. These forms look odd, but follow the bytes:

- `start_game`: `i` is loop counter, flag and grid position. `move_ship`: `humans` counts the last loop.
- `game_status`: `keys[0]` is copied to `key`, but the test reads `keys[0]`.
- The variables without start values stand in reverse order: the compiler puts the last one first.

`moved`, `redraw`, `licensed_channels`, `clear_screen` and `dark_green` are never read, so those names are guesses.

## Found in the original, and kept

Read from the code; the DLL was not run on a BBS.

- Nothing starts the timer that saves the top ten, and `add_to_top_ten` sets the flag to 1 where the test wants `'y'`. The
  top ten is saved only at shutdown, so a crash loses it.
- The first half of the activation check compares a value with itself and cannot fail.
- `play` without a number should take the game that starts soonest, but takes the last one that waits.
- Any key that is not a digit moves the ship up; `0` moves it down.
- A hangup during a game leaves the ship in it as a user's ship, so the game goes on among robots until one of them
  destroys it.
- A player who waits at "Press Return for lounge" still writes to the ship's place in that game, which may be a new game.
- `game_status` returns without `rstmbk()` when a player goes back to the lounge.

Nothing outside this directory was changed, apart from scratch files. Nothing committed.

# The Islands of Dawn 1.0 (CPTDAWN.DLL): recovered source code

This package holds the C source code of CPTDAWN.DLL, "The Islands of Dawn" 1.0 (part three of "The
Forbidden Lands"), a role-playing game module for The Major BBS 6.x, recovered from the released
DLL. It builds with the period toolchain into a CPTDAWN.DLL that is **byte-for-byte identical to
the original**:

* **The built DLL equals the original.** Both are 494,746 bytes with SHA-256
  `0ff44d30436c305037b9841def83e5d90dc30f0561aeee18b2e09a536d97df0e`.
* **All 349 functions compile to exactly the original's code** (245,672 bytes of code in 11 code
  segments).
* **All of the module's data compiles to the original's bytes**: variables, their initial values,
  the tables and the string literals in their original order (74,567 bytes in 12 data segments).
* **The linking is exact.** The executable header, every table, all 26 segments and their 20,386
  relocations match.
* **The registration, activation and demonstration code is part of the source** and is
  recreated as the original has it, with its checks unchanged (`RECOVERY.md`, "Registration,
  activation and demonstration code").

The compiler matters: the original was built with Borland C++ 3.0, and this package needs that
release (see "What you need"). Borland C++ 3.1 compiles some of the module's code differently;
`RECOVERY.md` shows how the original's code identifies the compiler.

`RECOVERY.md` explains how the source was recovered and checked, with the results per file;
`FILES.md` describes every file.

## Contents

| Path | What it is |
|---|---|
| `SRC/DAWN.C` | The main file: start-up, the module's input routine, hang-up, account deletion and shut-down, the activation-code check, and the character's name tables |
| `SRC/DAWNUTL.C` | Room entry and the room description, carrying and wearing things, the helpers that move items and monsters between rooms, packs and lockers, the messages to the other players, the skill ranks, and the rest, climb, lock-picking and smash commands |
| `SRC/DAWNROUT.C` | The special rooms: shops, the pawnbroker, the tavern, the trainers, the bank, the look command and the sysop's room commands, with the price lists |
| `SRC/DAWNCOMM.C` | The player's commands, the in-game help and the table that matches the first word typed against them |
| `SRC/DAWNZAP.C` | The table of monster names, the spell table and the routines that cast the spells and list them |
| `SRC/DAWNCOMB.C` | Fighting: the fight command, the blows, the wound reports and the experience of a fight |
| `SRC/DAWNTIME.C` | The timers: the once-a-second player routine, the quick-action timer, the calls of the wandering beggars, pedlars and sellers, and the list of the players in the game |
| `SRC/DAWNMONS.C` | The monster table, the monsters' attacks and the timers that move monsters and place chests and special monsters in the rooms |
| `SRC/DAWNMAP.C` | The reader of the room file, the toll, hiding, lamp and secret-door commands and the room routines of the quest givers |
| `SRC/DAWNHAPP.C` | The room-routine table (data only) |
| `SRC/DAWNITMS.C` | The item table and the default item routine |
| `SRC/DAWNMINE.C` | The other commands, the checks of a typed name, character creation, the game entry, the sysop's commands and the small helpers |
| `SRC/DAWN.H` | The shared header: the record layouts, the variables more than one file uses and the prototypes |
| `SRC/CPTDTXT.H`, `SRC/CPTDRMS.H` | Message and option numbers for `CPTDTXT.MSG` and `CPTDRMS.MSG` |
| `SRC/CPTDAWN.DEF` | Module definition: the DLL name and its two exports |
| `SRC/MAKDLL.CFG` | The compiler options the module was built with |
| `SRC/MAJORBBS.DEF`, `SRC/GALMSG.DEF`, `SRC/GALGSBL.DEF` | The functions the module may import from the BBS kernel; the build turns each into an import library |
| `SRC/BUILD.BAT`, `SRC/BUILD.LNK` | The build: compile, make the import libraries, link in the original's order |
| `FILES.md` | What each file does |
| `RECOVERY.md` | How the source was recovered and checked, with the results |
| `BUILT/CPTDAWN.DLL`, `BUILT/CPTDAWN.MAP` | The DLL that `BUILD.BAT` produced from this source, and its link map, for reference |
| `SHA256.TXT` | SHA-256 hashes of every file in the package and of the original DLL |

The source files use DOS line ends (CR LF), as the SDK's own files do.

## What you need

The module was built with Borland C++ 3.0 and the options of the Major BBS 6.x Developer's C
Source Kit (its `MAKDLL.CFG`, as a 6.x module carried it), linked with the Phar Lap 286|DOS-Extender
SDK. You need:

* **Borland C++ 3.0**: the compiler `BCC` 3.00, the linker `TLINK` 5.0 and the import library
  maker `IMPLIB` 1.0, installed as `N:\BORLANDC`, with its `TURBOC.CFG`
  naming that directory. (If you keep it elsewhere, also change the path of `MATHH` in
  `SRC\BUILD.LNK`: it is the one place the build names the library's folder, as `N:\BORLANDC\LIB\MATHH`.) Use this version. Borland C++ 3.1 gives different code in part of the
  module (and so a different file); Borland C++ 4.0, 4.5 and 4.52 reproduced none of the 11 test
  functions the compiler test used.
* **Borland's floating-point library `MATHH.LIB` of the same release (3.0)** in
  `N:\BORLANDC\LIB`. 26 routines of the module do floating-point arithmetic (the shops and the tavern, the
  bank, the commands that move gold or items and so change the weight carried, the fight command),
  and the build links the library for the routines that
  arithmetic calls. The 3.1 release's library has a conversion module that is 4
  bytes longer; with it the linked file differs.
* **Phar Lap 286|DOS-Extender SDK** (the `RUN286` directory). The build uses
  `BC3\LIB\C0PHDLL.OBJ` (the DLL start-up), `BC3\LIB\FPDMY.OBJ` (the small object that brings in the
  floating-point support, as the Developer's Guide has it), `BC3\LIB\PHAPI.LIB` and `INC\PHAPI.H`.
* **SDK headers and `XLTENV.EXE`** (the `WGSERV` directory): `GCOMM.H`, `MAJORBBS.H` and the
  headers they include, and `SRC\XLTENV.EXE`.

You also need a DOS environment: MS-DOS, a Windows 9x DOS window, or DOSBox-X.

### What the original 6.x kit supplied, and how this package replaces it

The original build used files from the Major BBS 6.x Developer's C Source Kit. We did not have
that kit, so the package and the build kit make up for four things. If you have the 6.x kit, you
may use its own files instead; nothing here depends on the replacements except where noted.

| The 6.x kit's file | What this package uses instead | Why it is equivalent |
|---|---|---|
| `GCOMM.H`, `MAJORBBS.H` and the headers they include | The same headers of the Worldgroup 2 SDK (`WGSERV\SRC`) | All 349 functions compiled with them to the original's code exactly. The record layouts the module touches and the function prototypes it calls are the same |
| `GALIMP.LIB`, `MSGIMP.LIB`, `GSBLIMP.LIB`, the import libraries of the BBS kernel | Made during the build by `IMPLIB` from `MAJORBBS.DEF`, `GALMSG.DEF` and `GALGSBL.DEF` | The Developer's Guide has the programmer make `GALIMP.LIB` the same way. The DEF files list the exports of the 6.x kernel with their ordinals; every function the module imports has the same ordinal as in the original DLL's import table |
| The message compiler's headers for `CPTDTXT.MSG` and `CPTDRMS.MSG` | `CPTDTXT.H` and `CPTDRMS.H`, written by the Worldgroup 2 SDK's message compiler from the module's message files | The module's own distribution does not include these headers. The numbers they give are the ones the code uses; you need the message compiler only if you change the layout of a message file (see "Working on the code") |
| `MAKDLL.CFG`, the compiler options file | `SRC\MAKDLL.CFG`, the options this module was built with | The same options the kit's file holds |

**The Major BBS itself is not needed to build.** To *run* the module you need a Major BBS 6.x
system with the module's files from the 1.0 distribution installed.

The build was tested in DOSBox-X. A ready-made build kit is also available,
`CPTDAWN-1.0-buildkit.zip`. It holds exactly the files the build reads (43 files), as a DOS
drive `C:` (Phar Lap and the SDK headers) and a drive `N:` (Borland C++ 3.0), with a DOSBox-X
configuration. Its `BUILDKIT.md` explains its use.

## Building

1. Copy the `SRC` directory to the DOS machine, to any directory.
2. If the SDKs are not in `C:\WGSERV` and `C:\RUN286`, set `MBBS` and `PHARLAP` to where they
   are, and make sure `BCC`, `TLINK` and `IMPLIB` are on the `PATH`. `BUILD.LNK` names the math
   library as `N:\BORLANDC\LIB\MATHH`; if Borland C++ 3.0 is not on drive `N:`, change that
   path in `BUILD.LNK` to where its `LIB` directory is.
3. In that directory, run `BUILD.BAT`.

`BUILD.BAT` compiles the 12 C files with `MAKDLL.CFG`; the objects go to `OBJ\`. It makes the
three import libraries (`GALIMP.LIB`, `MSGIMP.LIB`, `GSBLIMP.LIB`, also in `OBJ\`) from the three
DEF files, then links with TLINK in the original's order (`BUILD.LNK`, whose `%PHARLAP%` the SDK's
`XLTENV` expands), using `CPTDAWN.DEF`. The result is `CPTDAWN.DLL` and its map file
`CPTDAWN.MAP`, next to the source. The build stops at the first error and prints
`BUILD FAILED`.

The compiler prints 59 warnings: "Constant is long" 17 times (all in `DAWNROUT.C`),
"Suspicious pointer conversion" 17 times (15 in `DAWNROUT.C`, two in `DAWNUTL.C`), "Condition is
always false" five times (three in `DAWNUTL.C`, two in `DAWNMINE.C`), "Conversion may lose
significant digits" three times (two in `DAWNROUT.C`, one in `DAWNCOMM.C`), "declared but never
used" 16 times (15 routines that nothing in the module calls, in `DAWNUTL.C` 6, `DAWNTIME.C` 6,
`DAWNCOMM.C` 2 and `DAWNMINE.C` 1, and the spell table in `DAWNZAP.C`, which no routine reads), and
"assigned a value that is never used" once (`DAWNROUT.C`). They come from constructs of the
original code that the source reproduces as they are, and do not stop the build. The linker prints
none.

## Checking the build

With this package and the toolchain above, the built DLL and the original compare as follows:

| | Original CPTDAWN.DLL | Built from this source |
|---|---|---|
| Size | 494,746 bytes | 494,746 bytes |
| SHA-256 | `0ff44d30436c305037b9841def83e5d90dc30f0561aeee18b2e09a536d97df0e` | `0ff44d30436c305037b9841def83e5d90dc30f0561aeee18b2e09a536d97df0e` |
| Bytes that differ | | 0 |

`BUILT/CPTDAWN.DLL` in this package is that build, so it can be compared without installing the
toolchain: `FC /B CPTDAWN.DLL <original>` reports no differences. If your build gives a
*different* hash, check the compiler version first (`RECOVERY.md`, "Which compiler built it").
Then check that `CPTDAWN.DEF` and the three other DEF files are unchanged, and that
`N:\BORLANDC\LIB\MATHH.LIB` is the Borland C++ 3.0 library.

## Installing

The built DLL is the original: copy `CPTDAWN.DLL` into the BBS directory together with the
module's other files from the 1.0 distribution (`CPTDAWN.MDF`, the message files
`CPTDTXT.MSG` and `CPTDRMS.MSG` with their compiled `.MCV` files, the room file `CPTDAWN.RMS`
that the module reads when it starts, the manual `CPTDAWN.DOC`, and the rest). The module keeps
its characters in the Btrieve file `CPTDPLYR.DAT`. The sysop's activation code is the `CPTDCODE`
option in `CPTDTXT.MSG`; without a code that belongs to the system the game runs as a
demonstration (`RECOVERY.md`, "Registration, activation and demonstration code"). We have
compared the built file with the original byte by byte; we have not run it on a live Major BBS.

## Working on the code

* **Style.** The source follows the SDK's own coding format. Every function has a plain-English
  description, and every logical step has a comment. A comment that marks `(sic)` points at
  something the original does that looks unintended and that the source keeps. Addresses in
  comments (`4:90F3`, `11:0B66`) are those of the original DLL: the number before the colon is
  its code or data segment.
* **Names of functions.** The name of the routine the BBS calls at start-up, `init__dawn`, is
  the original's, from the DLL's export table, and it is the only name the DLL itself carries.
  The 348 other functions are named for what they do (`fight_command`, `spell_fireball`,
  `train_me_command`, `enter_room_dark_by_class`); the routines the BBS calls through the module
  block keep the BBS's own vocabulary (`dawn_input` for the input routine, `dawn_hangup`,
  `dawn_shutdown`), and the commands are named for the word that the command table matches
  (`look_command`, `drop_command`). Each function's description ends with its address in the
  original's code segment (`Original address: 4:90F3.`), so that it can be found in the original
  DLL: the number before the colon is the DLL's code segment (1 to 11) and the number after it
  the offset.
* **Names of fields, variables and parameters.** The DLL carries none of them. Many are the
  author's own: 79 of the 175 declared members of the module's records and 24 of the 38
  variables that the files share (`advptr`, `creeps`, `loots`) have the names that the game's
  earlier source (that of chapter two, written for The Major BBS 5.x) gives the same fields and
  variables, used where the code agrees with it. The others are named from what the code does
  with them: what a message prints, what a test compares, how a value is counted or reset. A
  field's comment gives its offset in the record.
  Of the 175 declared members of the eleven records of the module (the seven in `DAWN.H`, which are
  the player, room, item, monster, spell, command-table and room-routine-table records, and four
  small ones inside `.C` files), 167 have a name. Eight keep a name made of their
  offset (`unk_0x8C`, `unk_0x92`, `unk_0x1A6`, `unk_0x1A8`, `unk_0x1F4`, `unk_0x1F8` and
  `unk_0x24E` of the player record, and `unk_0x12` of the monster record in `DAWN.H`) because the
  code shows no meaning for them: no routine reads them. Each says what the code does with it in
  its declaration comment. Four variables that no code uses (`DAWN.C`) are named `unused_` and
  their address. All parameters have a name.
* **Data layout.** Borland C++ 3.0 puts initialised variables first (in source order), then the
  uninitialised ones in *reverse* source order, then the string literals in order of first use.
  The variables at the top of each file are written in that order. Do not reorder them if you
  want to keep the original's data layout. Two details matter: the ten call counters of the
  monster routines (`DAWNMONS.C`) are `static` variables inside their routines (moving them to
  file scope changes the order of the relocation records in the linked file), and the command
  table is declared before the code that reaches it and defined at the end of its file
  (`DAWNCOMM.C`).
* **Exports.** Only `init__dawn` carries the SDK's `EXPORT` keyword, and `CPTDAWN.DEF` lists it
  with `BCC286_EXE` as the module's two exports. `EXPORT` on any other function adds an export.
* **Imports.** The order of the names in the three DEF files fixes the module's import table.
  Keep them, and keep the library order in `BUILD.LNK`.
* **Compiler options.** The source has no `#pragma option` lines: `MAKDLL.CFG` applies to every
  function.
* **Program text.** The module's own strings (messages, command words, spell words, the names
  that the name checks and the quest givers compare with) are kept byte for byte, including the
  few that name the game's characters; they are program data.
* **After a change** the DLL no longer matches the original. That is expected, and any version
  of the module built this way is a valid DLL. Keep the compiler release: a different one changes
  the code even for the unchanged source.
* **Message files.** If you change the layout of `CPTDTXT.MSG` or `CPTDRMS.MSG` (add, remove or
  reorder options or messages), regenerate `CPTDTXT.H` and `CPTDRMS.H` with a message compiler
  and copy the new headers into `SRC`. The package and kit do not include one.
* **Adding a source file.** Add a compile line to `BUILD.BAT` and the object's name to
  `BUILD.LNK`.

## Where to read next

* `FILES.md`: what each file does, in link order.
* `RECOVERY.md`: the method, the results for every file, the registration, activation and
  demonstration checks, which compiler built the original and how the code shows it, the names,
  and the original program defects that the source keeps as they are.

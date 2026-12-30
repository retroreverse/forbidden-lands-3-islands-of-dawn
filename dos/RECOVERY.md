# The Islands of Dawn 1.0 (CPTDAWN.DLL): recovery report

## Result

| | |
|---|---|
| Original | `CPTDAWN.DLL`, The Islands of Dawn (part three of The Forbidden Lands) for The Major BBS 6.x (1.0 is the version number on the module's opening screen in its message file; the DLL carries none): 494,746 bytes, 26 segments (11 code segments, 12 data segments of the module's objects, one of the math library, the DGROUP and the stack), 2 exports, 79 imported functions from four modules, 20,386 relocations |
| Recovered source | 12 C files (one for each object of the original), 1 shared header, 2 message headers, a definition file for the DLL, three for the kernel imports, and the compiler options file |
| Functions | 349 in 11 files (the twelfth holds data only), 245,672 bytes of code. **All 349 compile to exactly the original's code.** |
| Data | **Identical**: every variable, initial value, table and string literal, in the original's order, in all 12 data segments of the objects (74,567 bytes) |
| Linked DLL | **Byte-identical.** 494,746 bytes, SHA-256 `0ff44d30436c305037b9841def83e5d90dc30f0561aeee18b2e09a536d97df0e`, built with Borland C++ 3.0 |

This is therefore an exact recovery: the source in this package builds the original file. The
compiler release matters, and the original's own code shows which one it was (see "Which compiler
built it"). Everything not known about the original source is listed under "Limits and open
questions".

## How the source was recovered and checked

1. **Compiler.** The original was built with Borland C++ 3.0 (BCC 3.00) and the options file of
   the 6.x SDK for module DLLs (`MAKDLL.CFG`: the Worldgroup 2 SDK's switches plus the
   global optimiser switches `-O -Ob -Oe -Os -Ol -Op`, with `-k-` and `-K`). This was shown by
   compiling 11 functions of the DLL, taken from four of its objects (the command-table search,
   the input routine and the command runner; four routines that turn a player's lists of items
   into item numbers and back; two wound reports; the hunger report; and the yes/no answer test),
   with the candidate compilers and comparing them with the original. Borland C++ 3.0
   reproduced all 11. Borland C++ 3.1 reproduced 5; Borland C++ 4.0, 4.5 and 4.52 reproduced
   none. See "Which compiler built it".
2. **Object boundaries and link order.** The DLL's segments and their relocation records show
   how it was put together. Code segment 1 (7,677 bytes) holds the Phar Lap start-up object
   (`C0PHDLL`), the pieces of the math library (see "Results per file") and, last, the module's
   main object (5,985 bytes); the rest of the module's code is in code segments 2 to 11 (239,687
   bytes; 245,672 with the module's part of segment 1). Every function loads its data segment
   within a few bytes of its start, so the load identifies the object: a data segment is one
   object's, and the code ranges that load it are that object's functions. Code segment 10 holds
   one function of eight bytes (the empty item routine), and one object, the room-routine table,
   has data and no code. This gave 12 objects. In order and in what they hold they match the 12
   objects of the chapter-two module, which carry the file names of the game's chapter-two
   source (most functions here that have a close match in chapter two have it in the
   corresponding file). The files take those names with `DAWN` for `GRIM` (see "Limits and open
   questions") and are in `BUILD.LNK` in the original's order.
3. **Data layout.** Borland C++ 3.0 lays the data out as follows: initialised file-scope
   variables and function statics first, in source order; then the variables without initialiser
   in *reverse* order of their first appearance (an `extern` counts as an appearance); then the
   string literals in order of first use, with duplicates and tails merged by `-d`. Nothing is
   aligned. Four details of this module are worth knowing. The command table is reached through
   a segment load, which the compiler uses only for a variable it has already seen; it is
   declared without an initialiser before the code that uses it and defined, with its values,
   after the last function of its file. The ten call counters of the monster routines are
   `static` variables inside their routines (three without an initialiser, seven set to 1),
   which fixes where the first initialised record of the data segment begins and with it the
   order of the relocation records. The monster table (603 records of 54 bytes) sits just before
   the routine that uses it, because the literals before its first name belong to routines that
   come earlier. And the tables of text pointers in the main object are `char *` arrays whose
   pointers are relocated to the literals; where a table name is the tail of an earlier,
   longer name, the compiler's merging of string tails produced it, so the source writes the
   names in full.
4. **Call forms.** Borland C++ compiles a call to a function defined earlier in the same file as
   `push cs; call near`, and a call to a function defined later as a far call that the linker
   turns into `nop; push cs; call near` when the callee ends up in the same segment. The
   functions are in the order of the original's addresses and later ones have prototypes.
5. **Per-function comparison.** Each function was written as C, compiled with that toolchain and
   compared with the corresponding part of the original DLL, together with every relocation
   target, the data image and the order of the string literals. The shared header and the data
   came first, then the code in pieces of one to a few dozen functions, then the pieces were
   assembled into the 12 files and each whole object was checked again. The comparison does
   not tell the width of an operand of the floating-point processor (`fsub` with a 4-byte or an
   8-byte operand); the one place where that differed was found by the whole-file comparison
   and fixed (see "Floating point").
6. **Exports.** The DLL exports two names: `BCC286_EXE` (from the floating-point start-up
   object) and `_INIT__DAWN`, the module's start-up routine, `init__dawn` in the source, which
   carries the SDK's `EXPORT` keyword. The other 348 functions are not exported.
7. **Imports from the BBS.** The DLL imports four modules (`DOSCALLS` and `PHAPI`, both only from
   the start-up object, and `MAJORBBS` and `GALGSBL` for the BBS kernel), 79 functions in all (71
   from `MAJORBBS`, six from `GALGSBL`), and calls them by ordinal. The linker copies an import
   library's module name as it finds it, so the three libraries are made at build time by
   Borland C++ 3.0's own `IMPLIB`, from DEF files that list the kernel's exports with their
   ordinals, as the Developer's Guide has the programmer make `GALIMP.LIB`. (The module links
   `MSGIMP.LIB` as the guide does, but imports nothing from it.)
8. **Linking.** The start-up object, `FPDMY` and the 12 objects are linked with TLINK 5.0
   (`/Twd /s /n`) and the libraries `PHAPI`, `MATHH`, `GALIMP`, `MSGIMP` and `GSBLIMP`;
   `CPTDAWN.DEF` gives the description (the DLL's file name) and the one export that the
   objects do not carry. The same link of the original's own object code, cut into the records
   TLINK gets from Borland C++ 3.x, gave a DLL identical to the original before any of the source
   was written.
9. **Whole-DLL comparison.** The DLL built from the source was compared with the original:
   header, all tables, every segment, the relocation sets and their order, and finally the whole
   file (equal, hash above). The same comparison was run on a DLL built from the package's own
   `BUILD.BAT` by the build kit, in an empty folder.
10. **Names.** See "Names and meanings" below.

## Results per file

All 12 files were compared whole, code and data, with the original. "Code" is the range of the
original's code segment that the file's functions occupy.

| File | Code (segment:offsets) | Code bytes | Functions | Data segment | Result |
|---|---|---|---|---|---|
| DAWN.C | 1:069C-1DFD | 5,985 | 17 | 12 (3,625 bytes) | code and data identical |
| DAWNUTL.C | 2:0000-FB7E | 64,382 | 75 | 13 (1,038 bytes, literals only) | code and data identical |
| DAWNROUT.C | 3:0000-7D38 | 32,056 | 31 | 14 (2,563 bytes) | code and data identical |
| DAWNCOMM.C | 4:0000-9460 | 37,984 | 53 | 15 (3,105 bytes) | code and data identical |
| DAWNZAP.C | 5:0000-703B | 28,731 | 33 | 16 (9,337 bytes) | code and data identical |
| DAWNCOMB.C | 6:0000-4399 | 17,305 | 10 | 17 (22 bytes, literals only) | code and data identical |
| DAWNTIME.C | 7:0000-18BD | 6,333 | 27 | 18 (8,439 bytes) | code and data identical |
| DAWNMONS.C | 8:0000-5A8B | 23,179 | 29 | 19 (37,271 bytes) | code and data identical |
| DAWNMAP.C | 9:0000-37A0 | 14,240 | 18 | 20 (715 bytes) | code and data identical |
| DAWNHAPP.C | none | 0 | 0 | 21 (3,910 bytes) | data identical |
| DAWNITMS.C | 10:0000-0008 | 8 | 1 | 22 (3,876 bytes) | code and data identical |
| DAWNMINE.C | 11:0000-3C6D | 15,469 | 55 | 23 (666 bytes) | code and data identical |
| **Total** | | **245,672** | **349** | **74,567 bytes** | |

The rest of code segment 1 (0000-069C) is not the module's: it holds the start-up object
(`C0PHDLL`, 0000-01A8) and the pieces of Borland's math library that the link takes
(`REALCVT`, `XCVT`, `_POW10`, `POW10D` and `FFTOL`, 01A8-069C), which are linked from the library
and not recreated. Segment 24 holds the library's table of powers of ten, and the DGROUP
(segment 25) the start-up object's data and the floating-point stub; segment 26 is the stack. All
of these are equal to the original's too, as the whole-file comparison shows.

Source size: the 12 C files have 32,302 lines (the largest, `DAWNUTL.C`, 6,125), the shared
header 801, the two message headers 2,229.

## What the module does

The module is a text role-playing game: 651 rooms read from the room file `CPTDAWN.RMS` when
the module starts, 603 kinds of monster, 121 kinds of item, 28 spells (each with its magic
word), and a table of 72 command words. A player creates a character (a name, a home land,
ability points and a class), then walks, fights, buys and sells, trains for the next level, banks
gold and casts spells; the character has seven skills (fighting, archery, thief, martial arts,
priest, wizard and psionic), each with a rank that grows with its experience. Wandering beggars,
pedlars and sellers, the day clock and the monsters' actions are driven by timers. Characters are
kept in the Btrieve file `CPTDPLYR.DAT`, one record per character, found by the account's
user-id; a player's record is 616 bytes. The module has two message files, one for the room texts
(`CPTDRMS.MSG`, 651 texts) and one for everything else (`CPTDTXT.MSG`).

## Registration, activation and demonstration code

The registration, activation and demonstration code is part of the source and is recreated as the
original has it: no check is bypassed or altered. It is described here by purpose, inputs,
location and effect; the steps themselves are in the readable C. The checks are proved by the
byte-identical rebuild: every function of this code compiles to the original's bytes. No
activation code was run for this report, and none is supplied with this package.

| Check | Purpose | Inputs | Where | Effect |
|---|---|---|---|---|
| Activation-code check | Tells a registered copy from a demonstration copy | The sysop's activation code (the `CPTDCODE` text option of `CPTDTXT.MSG`); the BBS's registration number (`bturno`) | `DAWN.C`: `check_activation_code` (1:1CC2), called by `dawn_input` (the module's input routine) on every input | A code that belongs to this system sets the module's registered flag (`is_registered`); no code, or one that does not belong to the system, leaves the module in demonstration mode. The routine returns 1 or 0 and the flag is only ever set, never cleared, while the module runs |
| Activation-code display | Shows the activation code that belongs to a registration number | The registration number typed after the command word | `DAWNCOMM.C`: `show_activation_code` (4:90F3) | With no number it asks for one; with one it prints the number and the code. Nothing in the module calls it and no table points to it (it is linked in and cannot be reached); the source keeps it, marked as dead code |
| Demonstration limits | Limit what a demonstration copy can do | The registered flag | 34 tests in 19 routines, below | Each test refuses a command, a passage, a spell, a purchase or an item with a message in the demonstration, or (the sysop commands) only works for a registered system |

The 34 tests of the registered flag, by routine:

| Routine (file, original address) | What the demonstration cannot do |
|---|---|
| `wear_command` (`DAWNUTL.C`, 2:19FD), 4 tests | put on four of the kinds of armour |
| `climb_command` (`DAWNUTL.C`, 2:6D98), 2 tests | climb up and climb down |
| `buy_drink_in_tavern` (`DAWNROUT.C`, 3:1893) | buy a drink (the tavern is closed) |
| `train_me_command` (`DAWNROUT.C`, 3:3BE5, the "train me" command) | train beyond a level ceiling |
| `bank_teller_1` to `bank_teller_3` (`DAWNROUT.C`, 3:42CA, 3:45B4, 3:489E), 3 tests each | use the bank (deposit, withdraw and balance each refuse) |
| `make_sysop_a_god` and `make_sysop_mortal` (`DAWNROUT.C`, 3:4B88, 3:5020), 2 tests each | the sysop's commands that raise or lower the sysop's own character work only on a registered system |
| `walk_to_room` (`DAWNCOMM.C`, 4:015B), 2 tests | take two particular passages (a stair and a bridge) |
| `hide_command` (`DAWNMAP.C`, 9:063A) | hide |
| `spell_teleport` (`DAWNZAP.C`, 5:50E6) | cast the spell (the caster is only told so) |
| `tell_sysop_room_number` (`DAWNTIME.C`, 7:1380) | the sysop's "room" command works only on a registered system |
| `rub_item` (`DAWNMINE.C`, 11:0000) | rub an item that has a use |
| `sysop_gold_command` (11:1CEE) and `sysop_level_command` (11:1EA7), 2 tests each; `sysop_zap_command` (11:209F), `sysop_teleport_command` (11:2180) and `sysop_make_item_command` (11:224D), 1 test each (all `DAWNMINE.C`) | the sysop's gold, level, zap, teleport and make-item commands work only on a registered system |

There is no date limit and no expiry mark in this module. The module also tests the sysop's
security key (`haskey`) for its sysop commands; that is access control and is described in the
comments of the functions that test it.

The activation-code display is one of the routines that nothing in the module calls (see
"Original program defects"); it is kept so that the file is the original's.

## Which compiler built it

Three things in the code show the release.

**Division by 2.** A signed integer divided by 2 is compiled by Borland C++ 3.0 as an `idiv`
by a register that holds 2 (the register follows the compiler's allocation), and by Borland C++
3.1 as `cwd` ; `sub ax,dx` ; `sar ax,1` (one byte shorter). The original has the first form at all
18 places where the quotient is used (14 in code segment 3, two in segment 4, two in segment 6),
the first of them in the routine that searches the command table (`find_command_entry`, 4:9262),
and none of the second.

| Compiler | Result for the 11 test functions |
|---|---|
| Borland C++ 3.0 | 11 of 11 identical |
| Borland C++ 3.1 | 5 of 11: the command-table functions, the wound reports and the hunger report differ, each at its division by 2 |
| Borland C++ 4.0, 4.5, 4.52 | none identical |
| Borland C++ 3.0 without `-O` | the command-table functions, the wound reports and the answer test differ |
| Borland C++ 3.0 without `-Ob -Oe -Os -Ol -Op` | the command-table functions and the wound reports differ |
| Borland C++ 3.0 without `-K` | the command-table functions and the answer test differ (a plain `char` read must be unsigned) |
| Turbo C++ 3.0 (no global optimiser) | all but the hunger report differ |

**The math library.** The link includes `MATHH.LIB`. Its conversion module `XCVT`, as it stands in
code segment 1 at offset 037A, is 0x20F (527) bytes long; the Borland C++ 3.0 library's module has
that size and the 3.1 library's is 4 bytes longer. The segment is byte-identical to the original's.

**The linker.** The executable header's linker version bytes are `05 0A`: TLINK 5.0 or 5.1, the
linkers of Borland C++ 3.0 and 3.1; the link with TLINK 5.0 and IMPLIB 1.0 reproduces the
original's header and tables.

The module has no initialised local array and no store through a far pointer indexed by a
register, so the other two tells of the two releases give no evidence here. Nothing in the DLL
was made by an assembler: every function is C (no mangled name, no start-up or exit record, no
assembler call form).

## Compiler options and versions

* **Options.** All files are compiled with `MAKDLL.CFG` as it is, and there is no
  `#pragma option` in the source.
* **Compiler versions.** Only Borland C++ 3.0 reproduced every function tried and the whole DLL.
* **Linker.** TLINK 5.0 (Borland C++ 3.0) with `/Twd /s /n`.
* **Floating point.** 26 routines of the module use floating point (the shops and the tavern,
  the bank, the commands that move gold or items and the fight command), so the link takes the start-up pair `C0PHDLL` and `FPDMY` and Borland's `MATHH`
  library, as the Developer's Guide has a floating-point module do. The library modules this
  brings in are linked from `MATHH` and sit in code segment 1 (see the description of code
  segment 1 above). The compiler stores a constant such as `1.5` as a 4-byte float when it is
  exact as one, and a constant that it folds from a product (the weight of a gold piece times a
  number) as an 8-byte double; the source writes each constant in the form that gives the
  original's operand.
* **Source forms that the bytes require.** A few shapes are written as they are only because the
  original's code needs them: a refusal chain repeats its closing calls in every arm, a few
  functions have a `return` in one arm and none in the next, tests that can never be true
  (`if (0)`, five in all) leave no code but make the compiler merge the jumps of the arms around
  them (each of the two room-entry routines has two, and either one alone is enough), stores
  to an unused variable in four arms of the "train me" routine are dropped by the compiler but
  keep the arms apart (without any of them the routine differs; not every one is needed on its
  own), and 37 `goto` statements to five labels (in the ready command, the routine that readies
  a special weapon and the routine that takes an item from the room in `DAWNCOMM.C`, and in the
  check command of `DAWNUTL.C`) reproduce the original's jump layout.

## Names and meanings

* **Functions.** The DLL carries the name of one function, `_INIT__DAWN` (the module's start-up
  routine); the source uses it as `init__dawn`. The other 348 functions are named for what they
  do, from the messages they print, the command words that the command table (and the room
  table) matches, the spell table's magic words and what the code does. The routines the BBS
  calls through the module block keep the BBS's own vocabulary. Every function's description is
  plain English and ends with its address in the original ('Original address: 4:90F3.'): the
  number before the colon is the original's code segment (1 to 11) and the number after it the
  offset in that segment. All 349 addresses are the entries of the functions of the original's
  code (each begins with a frame set-up or with the load of the data segment).
* **Record fields, variables and parameters.** Many carry the author's own names: 79 of the 175
  declared members of the module's records (53 of the player record's, all ten of the room
  record's) and 24 of the 38 variables that the files share (`advptr`, `oadvtr`, `creeps`,
  `loots`) have the names that the game's earlier source, that of chapter two (written for The
  Major BBS 5.x), gives the same fields and variables; they were used where the code agrees
  with it. The others are named from what the code does with them: what a message prints, what
  a test compares, how a value is counted or reset. The screens
  that print a field with a label (the statistics screen's "Strength", "Weight Carried",
  "Stamina") and the rank tables of the seven skills fix many names. The player record's fields carry
  their offset in the declaration comment; the record is 616 bytes, all of it stored in the
  player file. The module's own terms decide where notes disagree (the two caster ranks, priest
  and wizard, were told apart by the texts that refuse a spell: "You are not a priest!" and
  "You are not a wizard!").
* **What keeps a name for its offset, and why.** 8 record fields and 4 variables.
  The code shows no meaning for them, and each says so in its declaration comment:
  * `unk_0x8C` and `unk_0x1A6` of the player record: set to a start value when a character is
    created and never read.
  * `unk_0x1F8` of the player record: only cleared, together with the weapon state (`magicwep`
    and `wepcnt`); nothing reads it.
  * `unk_0x92`, `unk_0x1A8` (six words), `unk_0x1F4` and `unk_0x24E` (13 words) of the player
    record: no instruction touches them.
  * `unk_0x12` of the monster record: a word between 6 and 30 in the table that no code reads.
  * `unused_0491`, `unused_0495`, `unused_0499` and `unused_049b` (`DAWN.C`): four variables
    that no code uses; they are named for that and for their address in the data segment.
  Counted as the declared members of the eleven records of the module (the seven in `DAWN.H` and
  four small ones inside `.C` files; 175, counting each name), 167 have a name.
  All parameters have a name.

## Original program defects and oddities kept as they are

The source reproduces the original's behaviour, including mistakes. The comments mark 20 places
with `(sic)`; the kinds are:

* **Dead code.** Fifteen static routines that no function of the module calls (the compiler
  warns of each): the activation-code display, a "count" command that no command-table entry
  names, a finder of the player who carries an item, a routine that shows a message to the
  current player, a second wording of the "him/her" room message, the adding of a monster to
  the current room, a lister of the other players' packs, a check of a typed name for letters
  only, a trimmer of the skill totals, a message to a damned player, and five of the nine calls
  of the wandering beggars, pedlars and sellers. The spell table `spells` is declared and
  filled but no routine reads it, and one variable of the "train me" routine is assigned and
  never read.
* **Wrong values and tests kept.** A test that can never be true appears in five places; an
  arm of the turn-undead routine that looks unreachable; a monster record's number field holds 271
  where its own index would be 161; the gold printed by one routine is that of the current
  player, not of the player passed in; a mark is taken from the room's monster at the same
  place in the list, not from the visible one, so with an unseen monster in the room a mark can
  belong to the wrong name; one arm of the climb command tells room 336 where 448 may have been
  meant.
* **Missing returns.** In the pawnbroker's routine the sale of a weapon prints its message and
  the action goes on into the answer that closes the routine, so the player is told twice.
  This is kept: each arm of the source ends where the original's code ends. A text built in
  the routine that shows the spell book is never sent.
* **Unbounded string functions.** The source uses `strcpy`, `strcat` and the kernel's `spr` in 29
  lines (25 `strcpy`, 2 `strcat`, 2 `spr`), as the original does, with no length checks of its
  own.

## Limits and open questions

* **File names.** The module's own file names are not in the DLL. The twelve names follow the
  files of the game's chapter-two source (`grim.c`, `grimutl.c` and the rest, with `DAWN` for
  `GRIM`), whose objects match these in order and content; the author's names for chapter three
  are not known. Where in the original source the variables of a file were declared (inside the
  functions or at file level) the bytes cannot tell, except for the ten call counters of the
  monster routines; the source puts them where the layout requires.
* **Version.** The label 1.0 is the version printed on the module's opening screen (in
  `CPTDTXT.MSG`); the DLL itself has no version string.
* **Meanings.** The 8 fields above keep their offset names. The function names, and the
  field and variable names that the earlier source does not give, are our reading of the code.
  The types in `DAWN.H` are what the code shows (sizes, signs, pointers) and may differ from the
  author's where the code does not tell.
* **Source shapes.** Where several source forms give the same bytes, one was chosen; the shared
  closing calls of long refusal chains are an example. The author's own form is not known.
* **Headers.** The 6.x kit's own headers were not available. The Worldgroup 2 SDK headers
  reproduce every function, so any difference between the two sets does not touch this module's
  code.
* **Message headers.** `CPTDTXT.H` and `CPTDRMS.H` come from the Worldgroup 2 SDK's message
  compiler, not from the original distribution (which has none); the numbers they give are the
  ones the code uses. Some of their identifiers are the names of the game's characters; they are
  program data.
* **Program text.** The module's strings are kept byte for byte. Some lines compare typed names
  with fixed names (the name checks in `DAWNMINE.C` and the quest givers in `DAWNMAP.C`) and some
  command and spell words are fixed words; they belong to the game's own text.
* **Other build.** This package covers the DOS build for Major BBS 6.x only.
* **Run-time testing.** The built DLL was compared with the original byte by byte; it has not been
  run on a live Major BBS.

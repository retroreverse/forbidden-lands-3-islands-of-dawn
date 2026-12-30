# Source files

One entry per file, in the order the files are linked (the order of the code segments in
CPTDAWN.DLL). The text is the description from each file's box comment.

## DAWN.C

The Islands of Dawn, the main file of the module: the start-up routine, which opens the message files and the player file and registers the module, the module's input routine (the state machine that runs while a user is in the game), the routines for hang-up, account deletion and shut-down, the activation-code check, and the name tables of the character (place, sex, class, alignment, armour, shield, age, weapon, cloak, area and the ranks of the seven skills).

## DAWNUTL.C

The Islands of Dawn: the helpers every part of the game uses.  Room entry and the room description, the lists of what a player carries and keeps in the locker, the finding, taking and putting of the items and monsters of a room, a pack or a locker, the messages to the other players in a room, the default room routine, the wear command, the death and revival of a player, the skill ranks and the screens that show them, and the rest, climb, lock-picking and smash commands.

## DAWNROUT.C

The Islands of Dawn: the shops and other special rooms.  The room routines of the towns: the pawnbroker, the weapon, potion, key, food, light and lock-pick shops, the tavern, the beggar's gift, the fountain, the trainers, the bank, the toss command, the look command and the sysop's room commands.  The room-routine table in DAWNHAPP.C names these routines.  The file starts with the price lists.

## DAWNCOMM.C

The Islands of Dawn: the game commands.  The movement commands, the look and examine routine, the inventory, the character sheet, the commands that take, give, drop, wear and ready things, the talking commands, the in-game help, and the table that names the routine of each command word.  The module's input routine ends in a function at the end of the file, which looks the typed word up in the table.

## DAWNZAP.C

The Islands of Dawn: the spells.  The table of 602 monster names (the names the spell routines look for), the table of the 28 spells (the word that casts each one and its routine), the check every cast starts with, the spell routines and the routines that list the spells.

## DAWNCOMB.C

The Islands of Dawn: the fighting.  The fight command, the blows with a hand weapon, a missile weapon and bare hands, the reports of how badly the monster is hurt, the skill points and experience that a fight earns, and the routine that puts a beaten monster back into the game.

## DAWNTIME.C

The Islands of Dawn: the timers.  The routines the module starts with rtkick: the player timer that heals the players, counts down their spells and ailments and tells everybody the time of day, the routine that restores the players' quick-action flags, the routine that sends the wandering beggars', pedlars' and sellers' calls to the rooms one after another, the timers that look after the monsters, the list of the players in the game and the sysop's room command.

## DAWNMONS.C

The Islands of Dawn: the monsters.  The table of the 603 monsters (name, hit points, armour class, level, experience and the working values of each), the timers that run the four rounds of the monsters' actions, the attack routines of the kinds of monster (spell casters, dragons, hydras, martial artists, birds, poisoners, giants, wyrms and medusas), the sounds heard from rooms nearby, and the routines that put chests and special monsters into the rooms.

## DAWNMAP.C

The Islands of Dawn: the map and the room routines.  The routines that read the room file CPTDAWN.RMS into the room array, the commands that go with some rooms (the toll, hiding and coming out of hiding, the lamp, the search for a secret door) and the room routines of the quest givers and of the priest who forgives the damned.

## DAWNHAPP.C

The Islands of Dawn: the room-routine table.  There is one entry for each room description in CPTDRMS.MCV (message numbers 0 to 650, in order).  An entry holds the number of the room's description message and the routine that runs when a player is in that room.  Most rooms have no special behaviour and name the same default routine; the shops, the bank, the trainers and a few other rooms name their own. This file holds data only; the code is in the other objects.

## DAWNITMS.C

The Islands of Dawn: the item table.  There is one record for each kind of object a player can find, buy, carry or look at: its name, a number (the price or weight), the numbers of its description and extra description messages, its flag bits and the routine that runs when a player uses it.  Most items do nothing special and name the empty routine below; the bottles, flasks, jugs and drinks and the key name their own, which are in the other objects.  The record numbers are the item numbers used all over the game.

## DAWNMINE.C

The Islands of Dawn: the other commands.  The commands that use things up (rub, drink, eat, the potions and the jump kick), the checks of a typed character name, the game entry, the item and monster descriptions, the sysop's and the registered-only commands, and the small helpers (the dice).  Some commands only work on a registered system.

## DAWN.H

The Islands of Dawn, chapter three of The Forbidden Lands, a role-playing game module for The Major BBS.  The module is built from twelve source objects: DAWN (the start-up, the module block, the input routine, the player file and the activation-code check), DAWNUTL (room entry, looting and carrying helpers), DAWNROUT (shops, bank, training, room routines), DAWNCOMM (the commands), DAWNZAP (the spells), DAWNCOMB (fighting), DAWNTIME (timers and the who-list), DAWNMONS (the monster table and attacks), DAWNMAP (the room-file reader), DAWNHAPP (the room-routine table, data only), DAWNITMS (the item table) and DAWNMINE (other commands and utilities).  This header holds what they share: the record layouts, the variables that more than one object uses and the prototypes of every function that is called from another object. The prototypes take their argument counts from the code (the callers' clean-up and the callee's use of its arguments).  Many record fields and shared variables keep the author's names from the game's earlier source; the others are named from what the code does with them.  The eight record fields that no instruction reads keep a name made from their offset (unk_0xNN), each explained. The one function the module exports, init__dawn, is declared EXPORT. Include order for the C files: "gcomm.h", "majorbbs.h", "dawn.h", "cptdtxt.h", "cptdrms.h".  The object that owns a group of variables defines DAWN_OWNER, DAWNHAPP_OWNER or DAWNITMS_OWNER before this include and defines those variables itself.  DAWNMONS keeps the externs, since its early routines come before the table.

## CPTDRMS.H, CPTDTXT.H

Message and option numbers for CPTDTXT.MSG and CPTDRMS.MSG, written by the Worldgroup 2 SDK's message compiler (WGSMSX) from the module's message files. The module's own distribution does not include these headers. Regenerate them only when the layout of a message file changes (README.md).

## CPTDAWN.DEF

Module definition: the DLL name (`CPTDAWN`), `PROTMODE`, the description (the DLL's file name) and the module's two exports. `BCC286_EXE` is the entry that the floating-point start-up object brings in (it is ordinal 1); `_INIT__DAWN` is the module's start-up routine, `init__dawn` in the source, which the BBS finds by that name. Keep the file as it is.

## MAKDLL.CFG

The compiler options the module was built with (Borland C++ 3.0): `-2 -P-c -d -mh! -h -Tt -K -c`, the defines `-DTSC_C -DPHARLAP`, the optimiser switches `-O -Ob -Oe -Os -Ol -Op` (`-O` is given twice), `-k-`, the warning switches (`-w...`) and `-g255`. `BUILD.BAT` passes it to `BCC` as a response file. Do not change the optimiser or code-generation switches if you want to keep the original's code.

## MAJORBBS.DEF, GALMSG.DEF, GALGSBL.DEF

The functions the module may call in the BBS kernel (`MAJORBBS`, 994 exports) and its two companion libraries (`GALMSG`, 64 exports, and `GALGSBL`, 100 exports), each with its ordinal. `BUILD.BAT` turns each file into an import library (`GALIMP.LIB`, `MSGIMP.LIB`, `GSBLIMP.LIB`) with Borland's `IMPLIB`; the linker takes the module's import table from them. They are not part of the finished DLL, and the BBS itself is not needed to build.

## BUILD.BAT, BUILD.LNK

The build: `BUILD.BAT` compiles the 12 C files with `MAKDLL.CFG`, makes the three import libraries and links; `BUILD.LNK` lists the start-up object `C0PHDLL` and the floating-point stub `FPDMY`, the 12 objects in the order of the original's code segments, the map file, and the libraries `PHAPI`, Borland's `MATHH`, `GALIMP`, `MSGIMP` and `GSBLIMP`. The SDK's `XLTENV` expands the `%PHARLAP%` in it. See README.md.

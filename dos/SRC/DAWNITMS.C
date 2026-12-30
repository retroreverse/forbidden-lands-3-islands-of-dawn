/***************************************************************************
 *                                                                         *
 *   DAWNITMS.C                                                            *
 *                                                                         *
 *   The Islands of Dawn: the item table.  There is one record for each    *
 *   kind of object a player can find, buy, carry or look at: its name,    *
 *   a number (the price or weight), the numbers of its description and    *
 *   extra description messages, its flag bits and the routine that runs   *
 *   when a player uses it.  Most items do nothing special and name the    *
 *   empty routine below; the bottles, flasks, jugs and drinks and the     *
 *   key name their own, which are in the other objects.  The record       *
 *   numbers are the item numbers used all over the game.                  *
 *                                                                         *
 **************************************************************************/

#define DAWNITMS_OWNER /* this file defines the item table     */

#include "gcomm.h"
#include "majorbbs.h"
#include "dawn.h"
#include "cptdtxt.h"
#include "cptdrms.h"

/*
The empty item routine, named by every item that does nothing special
(106 of the 121).
Original address: 10:0000.
*/
STATIC void item_do_nothing(void) {}

/*
The item table, 121 records of 32 bytes, first in its data segment.
*/
struct loot loots[121] =
    {/* offset 0000 of its data segment */
     /*  0 */ {"tigereye", 1, LOOT00, LOOT00, 0x0006, item_do_nothing},
     /*  1 */ {"quartz", 1, LOOT01, LOOT01, 0x0006, item_do_nothing},
     /*  2 */ {"stone", 2, LOOT02, LOOT02, 0x0006, item_do_nothing},
     /*  3 */ {"pearl", 1, LOOT03, LOOT03, 0x0006, item_do_nothing},
     /*  4 */ {"rock", 2, LOOT12, LOOT12, 0x0006, item_do_nothing},
     /*  5 */ {"dagger", 5, LOOT05, LOOT05, 0x0016, item_do_nothing},
     /*  6 */ {"shortsword", 10, LOOT04, LOOT04, 0x0016, item_do_nothing},
     /*  7 */ {"staff", 2, LOOT11, LOOT11, 0x0016, item_do_nothing},
     /*  8 */ {"sling", 1, SLING, SLING, 0x0016, item_do_nothing},
     /*  9 */ {"club", 5, LOOT24, LOOT24, 0x0016, item_do_nothing},
     /* 10 */ {"handaxe", 5, HANAXE, HANAXE, 0x0016, item_do_nothing},
     /* 11 */ {"knife", 2, KNYFE, KNYFE, 0x4016, item_do_nothing},
     /* 12 */ {"shortbow", 1, DBOW, DBOW, 0x0016, item_do_nothing},
     /* 13 */ {"whip", 5, LOOT13, LOOT13, 0x0016, item_do_nothing},
     /* 14 */ {"book", 1, BOOK, BOOK, 0x0106, item_do_nothing},
     /* 15 */ {"longsword", 10, LOOT06, LOOT06, 0x0016, item_do_nothing},
     /* 16 */ {"hammer", 10, LOOT10, LOOT10, 0x0016, item_do_nothing},
     /* 17 */ {"mace", 10, LOOT09, LOOT09, 0x0016, item_do_nothing},
     /* 18 */ {"spear", 2, LOOT23, LOOT23, 0x0016, item_do_nothing},
     /* 19 */ {"trident", 25, TRIDE, TRIDE, 0x0016, item_do_nothing},
     /* 20 */ {"bastardsword", 20, BRDSWRD, BRDSWRD, 0x0016, item_do_nothing},
     /* 21 */ {"greatsword", 20, LOOT08, LOOT08, 0x0016, item_do_nothing},
     /* 22 */ {"battleaxe", 15, LOOT21, LOOT21, 0x0016, item_do_nothing},
     /* 23 */ {"longbow", 1, LBOW, LBOW, 0x0016, item_do_nothing},
     /* 24 */ {"halberd", 20, HALBRD, HALBRD, 0x0016, item_do_nothing},
     /* 25 */ {"gloves", 5, LOOT15, LOOT15, 0x042e, item_do_nothing},
     /* 26 */ {"clothmail", 10, LOOT16, LOOT16, 0x002e, item_do_nothing},
     /* 27 */ {"splintmail", 15, LOOT17, LOOT17, 0x002e, item_do_nothing},
     /* 28 */ {"scalemail", 25, LOOT18, LOOT18, 0x002e, item_do_nothing},
     /* 29 */ {"ringmail", 30, RMAIL, RMAIL, 0x002e, item_do_nothing},
     /* 30 */ {"chainmail", 35, LOOT19, LOOT19, 0x002e, item_do_nothing},
     /* 31 */ {"platemail", 40, LOOT20, LOOT20, 0x002e, item_do_nothing},
     /* 32 */ {"torch", 1, TORCH, TORCH, 0x0006, item_do_nothing},
     /* 33 */ {"lantern", 5, LANTERN, LANTERN, 0x0006, item_do_nothing},
     /* 34 */ {"helmet", 1, HELMET, HELMET, 0x0026, item_do_nothing},
     /* 35 */ {"shield", 10, SSHEELD, SSHEELD, 0x0026, item_do_nothing},
     /* 36 */ {"buckler", 15, LSHEELD, LSHEELD, 0x0026, item_do_nothing},
     /* 37 */ {"diamond", 1, LOOT07, LOOT07, 0x0006, item_do_nothing},
     /* 38 */ {"emerald", 1, EMERAL, EMERAL, 0x0007, item_do_nothing},
     /* 39 */ {"nugget", 5, GNUG, GNUG, 0x0006, item_do_nothing},
     /* 40 */ {"bottle", 1, BOTTLE, BOTTLE, 0x0086, item_cure_poison},
     /* 41 */ {"flask", 1, FLSK, FLSK, 0x0086, item_restore_hit_points},
     /* 42 */ {"vial", 1, VIAL, VIAL, 0x0086, item_restore_spell_points},
     /* 43 */ {"tapestry", 30, TAPESTRY, TAPESTRY, 0x0006, item_do_nothing},
     /* 44 */ {"scroll", 1, SCROLL, SCROLL, 0x0006, item_do_nothing},
     /* 45 */ {"tome", 1, TOME, TOME, 0x0006, item_do_nothing},
     /* 46 */ {"parchment", 1, PARCH, PARCH, 0x0006, item_do_nothing},
     /* 47 */ {"necklace", 2, NLACE, NLACE, 0x0026, item_do_nothing},
     /* 48 */ {"pendant", 5, PENDANT, PENDANT, 0x0026, item_do_nothing},
     /* 49 */ {"bracelet", 1, BRACEL, BRACEL, 0x0026, item_do_nothing},
     /* 50 */ {"amulet", 5, AMULET, AMULET, 0x0026, item_do_nothing},
     /* 51 */ {"carpet", 25, CARPET, CARPET, 0x0006, item_do_nothing},
     /* 52 */ {"harp", 10, HARP, HARP, 0x0006, item_do_nothing},
     /* 53 */ {"mirror", 1, REFLCT, REFLCT, 0x0016, item_do_nothing},
     /* 54 */ {"bracers", 5, BRACER, BRACER, 0x002e, item_do_nothing},
     /* 55 */ {"comb", 1, COMB, COMB, 0x0006, item_do_nothing},
     /* 56 */ {"cup", 1, CUP, CUP, 0x0006, item_do_nothing},
     /* 57 */ {"ingot", 1, INGOT, INGOT, 0x0006, item_do_nothing},
     /* 58 */ {"chevron", 1, CHEVRON, CHEVRON, 0x0006, item_do_nothing},
     /* 59 */ {"talisman", 1, TALIS, TALIS, 0x0026, item_do_nothing},
     /* 60 */ {"flail", 1, FLAIL, FLAIL, 0x4016, item_do_nothing},
     /* 61 */ {"lance", 20, LANCE, LANCE, 0x4016, item_do_nothing},
     /* 62 */ {"pike", 20, PYKE, PYKE, 0x4016, item_do_nothing},
     /* 63 */ {"sledgehammer", 15, SLEDGE, SLEDGE, 0x4016, item_do_nothing},
     /* 64 */ {"bladed-pole", 22, BPOLE, BPOLE, 0x4016, item_do_nothing},
     /* 65 */ {"katana", 10, RUNES, RUNES, 0x4016, item_do_nothing},
     /* 66 */ {"crossbow", 1, CRBOW, CRBOW, 0x4016, item_do_nothing},
     /* 67 */ {"powerstaff", 5, PSTAFF, PSTAFF, 0x4016, item_do_nothing},
     /* 68 */ {"rod", 1, ROD, ROD, 0x4016, item_do_nothing},
     /* 69 */ {"gauntlets", 5, IRONG, IRONG, 0x442e, item_do_nothing},
     /* 70 */ {"thunderbolt", 1, THBOLT, THBOLT, 0x0016, item_do_nothing},
     /* 71 */ {"lockpick", 1, LPICK, LPICK, 0x0016, item_do_nothing},
     /* 72 */ {"vestment", 20, LOOT25, LOOT25, 0x8706, item_do_nothing},
     /* 73 */ {"robe", 15, WROBE, WROBE, 0x8706, item_do_nothing},
     /* 74 */ {"cape", 20, CAPE, CAPE, 0x8706, item_do_nothing},
     /* 75 */ {"cloak", 15, CLOAK, CLOAK, 0x8706, item_do_nothing},
     /* 76 */ {"fur", 15, FUR, FUR, 0x8706, item_do_nothing},
     /* 77 */ {"beaker", 1, BEAKER, BEAKER, 0x0086, item_make_middle_aged},
     /* 78 */ {"jug", 1, JUG, JUG, 0x0086, item_raise_strength},
     /* 79 */ {"bowl", 1, BOWL, BOWL, 0x0086, item_raise_dexterity},
     /* 80 */ {"jar", 1, JAR, JAR, 0x0086, item_raise_intelligence},
     /* 81 */ {"pot", 1, POT, POT, 0x0086, item_raise_constitution},
     /* 82 */ {"box", 1, BOX, BOX, 0x0086, item_raise_wisdom},
     /* 83 */ {"key", 1, KEYY, KEYY, 0x0046, disk_return_room},
     /* 84 */ {"scales", 45, DRSCALE, DRSCALE, 0x002e, item_do_nothing},
     /* 85 */ {"ration", 1, RATION, RATION, 0x0806, item_ration_food},
     /* 86 */ {"broadsword", 25, LOOT26, LOOT26, 0x4016, item_do_nothing},
     /* 87 */ {"wakizashi", 15, WAKI, WAKI, 0x4016, item_do_nothing},
     /* 88 */ {"silvermail", 50, PRISM, PRISM, 0x002e, item_do_nothing},
     /* 89 */ {"helm", 10, HELM, HELM, 0x0026, item_do_nothing},
     /* 90 */ {"coins", 1, COINS, COINS, 0x000e, item_do_nothing},
     /* 91 */ {"chest", 1, CEST, CEST1, 0x0002, item_do_nothing},
     /* 92 */ {"corpse", 1, DBOBY, DBOBY1, 0x0002, item_do_nothing},
     /* 93 */ {"cloth", 1, CLOTH, CLOTH, 0x8506, item_do_nothing},
     /* 94 */ {"ruby", 1, RUBY, RUBY, 0x8506, item_do_nothing},
     /* 95 */ {"egg", 3, DEGG, DEGG, 0x8506, item_do_nothing},
     /* 96 */ {"wand", 1, WAND, WAND, 0x8506, item_do_nothing},
     /* 97 */ {"ore", 5, ORE, ORE, 0x850e, item_do_nothing},
     /* 98 */ {"coal", 5, COAL, COAL, 0x850e, item_do_nothing},
     /* 99 */ {"blood", 3, BLOOD, BLOOD, 0x850e, item_do_nothing},
     /*100 */ {"heart", 20, HEART, HEART, 0x8506, item_do_nothing},
     /*101 */ {"feather", 1, FEATH, FEATH, 0x8506, item_do_nothing},
     /*102 */ {"wool", 5, WOOL, WOOL, 0x850e, item_do_nothing},
     /*103 */ {"needle", 1, NEEDLE, NEEDLE, 0x8506, item_do_nothing},
     /*104 */ {"sash", 2, SASH, SASH, 0x8506, item_do_nothing},
     /*105 */ {"wire", 5, WIRE, WIRE, 0x850e, item_do_nothing},
     /*106 */ {"ball", 10, GLOBE, GLOBE, 0x8506, item_do_nothing},
     /*107 */ {"symbol", 3, SYMBOL, SYMBOL, 0x8506, item_do_nothing},
     /*108 */ {"sign", 1, APOTIGN, APOTGN1, 0x0100, item_do_nothing},
     /*109 */ {"slate", 1, WPSIGN, WPSGN1, 0x0100, item_do_nothing},
     /*110 */ {"plaque", 1, BSSIGN, BSSGN1, 0x0100, item_do_nothing},
     /*111 */ {"board", 1, DRYSIGN, DRYSGN1, 0x0100, item_do_nothing},
     /*112 */ {"plank", 1, BOARD, BOARD1, 0x0100, item_do_nothing},
     /*113 */ {"notice", 1, NOTICE, NOTICE1, 0x0100, item_do_nothing},
     /*114 */ {"leaflet", 1, BSSIGN, BSSGN1, 0x0100, item_do_nothing},
     /*115 */ {"signpost", 1, SIGNPST, SIGNPST1, 0x0100, item_do_nothing},
     /*116 */ {"blackboard", 1, BLCKBORD, BLKBORD1, 0x0100, item_do_nothing},
     /*117 */ {"rum", 1, RUMDESC, RUMDESC, 0x008e, item_drink_rum},
     /*118 */ {"gin", 1, GINDESC, GINDESC, 0x008e, item_drink_gin},
     /*119 */ {"mead", 1, MEADDESC, MEADDESC, 0x008e, item_drink_mead},
     /*120 */ {"lemonade", 1, LEMDESC, LEMDESC, 0x008e, item_drink_lemonade}};

/*
An item pointer: a far pointer into the table above, which the commands
that look up, carry or use an item read at 81 places (4 bytes).
*/
struct loot* lootptr; /* offset 0F20 of its data segment */

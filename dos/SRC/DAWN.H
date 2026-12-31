/***************************************************************************
 *                                                                         *
 *   DAWN.H                                                                *
 *                                                                         *
 *   The Islands of Dawn, chapter three of The Forbidden Lands, a          *
 *   role-playing game module for The Major BBS.  The module is built      *
 *   from twelve source objects: DAWN (the start-up, the module block,     *
 *   the input routine, the player file and the activation-code check),    *
 *   DAWNUTL (room entry, looting and carrying helpers), DAWNROUT          *
 *   (shops, bank, training, room routines), DAWNCOMM (the commands),      *
 *   DAWNZAP (the spells), DAWNCOMB (fighting), DAWNTIME (timers and the   *
 *   who-list), DAWNMONS (the monster table and attacks), DAWNMAP (the     *
 *   room-file reader), DAWNHAPP (the room-routine table, data only),      *
 *   DAWNITMS (the item table) and DAWNMINE (other commands and            *
 *   utilities).  This header holds what they share: the record layouts,   *
 *   the variables that more than one object uses and the prototypes of    *
 *   every function that is called from another object.                    *
 *                                                                         *
 *   The prototypes take their argument counts from the code (the          *
 *   callers' clean-up and the callee's use of its arguments).  Many       *
 *   record fields and shared variables keep the author's names from       *
 *   the game's earlier source; the others are named from what the code    *
 *   does with them.  The eight record fields that no instruction reads    *
 *   keep a name made from their offset (unk_0xNN), each explained.        *
 *                                                                         *
 *   The one function the module exports, init__dawn, is declared          *
 *   EXPORT.                                                               *
 *                                                                         *
 *   Include order for the C files: "gcomm.h", "majorbbs.h", "dawn.h",     *
 *   "cptdtxt.h", "cptdrms.h".  The object that owns a group of            *
 *   variables defines DAWN_OWNER, DAWNHAPP_OWNER or DAWNITMS_OWNER        *
 *   before this include and defines those variables itself.  DAWNMONS     *
 *   keeps the externs, since its early routines come before the table.    *
 *                                                                         *
 ***************************************************************************/

#ifndef DAWN_H
#define DAWN_H

#ifdef GCWINNT
#ifndef STATIC
#define STATIC static
#endif
typedef short BTVINT;
#else
typedef int BTVINT;
#endif

/*--- flag bits ------------------------------------------------------------*/

#define INSMEM 0x00000001L /* the carried items are held as pointers  */
#define FEMME 0x00000002L  /* the character is female                 */

/* The flag bits of an item record (struct loot, +0x1A). */
#define ANDAN 0x0001   /* the name takes "an" (an apple)         */
#define SAWIT 0x0002   /* the item can be seen lying about        */
#define PLURAL 0x0008  /* the name takes "some" (some boots)     */
#define RUBBED 0x0040  /* the item can be rubbed (rub command)    */
#define READABL 0x0100 /* the item can be read (read command)     */
#define DRANK 0x0080   /* the item can be drunk (drink command)   */
#define FOOD 0x0800    /* the item can be eaten (eat command)     */

/*--- records --------------------------------------------------------------*/

struct loot;  /* defined below                     */
struct creep; /* defined below                     */

/*
The player record: 0x268 = 616 bytes, opnbtv("cptdplyr.dat",0x268) at
1:06F3; one record per channel in the array behind advarr, the current
one behind advptr, a second behind oadvtr.  From the front: four
30-byte texts, the channel at +0x7C, the ability scores, the level at
+0x8E, the name-table indexes, the room at +0x98, the first list of carried
items at +0xC0, the locker at +0x11C, hit points at +0x196, food at
+0x1E8 and seven skill ranks at +0x218.  Every member has its type and
offset from the code's accesses.  53 names are the author's, from the
game's earlier source (uidnam, secnam, str, hitpts); the others come from
the messages and what the code does (stamina, weight, the skill ranks).
Seven members that no instruction reads keep unk_<offset>: unk_0x8C and
unk_0x1A6 are only set, unk_0x1F8 only cleared, unk_0x92, unk_0x1A8,
unk_0x1F4 and unk_0x24E never touched.  The monster record keeps unk_0x12
for the same reason.
*/
#ifdef GCWINNT
#pragma pack(push, 1)
#endif
struct advent {
  char uidnam[30];          /* +0x00  account user-id, the key           */
  char secnam[30];          /* +0x1E  the character name                 */
  char uidcopy[30];         /* +0x3C  copy of the user-id, only written  */
  char tempnam[30];         /* +0x5A  the name others see                */
  unsigned long exp;        /* +0x78  experience points                  */
  BTVINT station;           /* +0x7C  the channel: usrnum is stored here */
                            /*   at login (1:080A); 91 sites push it     */
  BTVINT score;             /* +0x7E  points that rank the Best Player   */
  BTVINT str;               /* +0x80  strength, bonus in strbon          */
  BTVINT dex;               /* +0x82  dexterity, bonus in dexbon         */
  BTVINT iq;                /* +0x84  intelligence                       */
  BTVINT wis;               /* +0x86  wisdom                             */
  BTVINT cha;               /* +0x88  charisma                           */
  BTVINT con;               /* +0x8A  constitution                       */
  BTVINT unk_0x8C;          /* +0x8C  word, 1 in a new record (1:1325),  */
                            /*   no other use                            */
  BTVINT level;             /* +0x8E  the level, 1 in a new record       */
                            /*   (1:1279); 48 uses                       */
  BTVINT hometown;          /* +0x90  index of place_names               */
  BTVINT unk_0x92;          /* +0x92  never used, not even cleared       */
  BTVINT class;             /* +0x94  index of the class names           */
                            /*   class_names (176 uses), 1 in a new      */
                            /*   record                                  */
  BTVINT align;             /* +0x96  index of the alignment names       */
                            /*   alines, 1 in a new record               */
  BTVINT advrroom;          /* +0x98  the number of the room the player  */
                            /*   is in (496 uses), -1 in a new record;   */
                            /*   the room is rooms[advrroom]             */
  BTVINT pgproom;           /* +0x9A  a second room number, the room the */
                            /*   player returns to at login (1:08CA      */
                            /*   reads rooms[pgproom])                   */
  BTVINT AC;                /* +0x9C  armour class, 10 in a new record   */
                            /*   (1:12C6)                                */
  BTVINT sex;               /* +0x9E  index of the sex names sexx        */
  BTVINT age;               /* +0xA0  index of the age names olds,       */
                            /*   1 in a new record                       */
  long agectr;              /* +0xA2  long, 0 in a new record: counted   */
                            /*   up (add/adc) as the game runs, the age  */
                            /*   counter                                 */
  BTVINT armor;             /* +0xA6  index of the armour names          */
                            /*   armours, 1 in a new record              */
  BTVINT weapon;            /* +0xA8  index of the weapon names          */
                            /*   wepons (257 uses), 0 in a new           */
                            /*   record                                  */
  BTVINT shield;            /* +0xAA  index of the shield names          */
                            /*   shealds                                 */
  BTVINT glove;             /* +0xAC  index of the glove names           */
                            /*   glove_names                             */
  BTVINT minhit;            /* +0xAE  low value of the blow dice (set    */
                            /*   with maxhit, pushed as arguments)       */
  BTVINT maxhit;            /* +0xB0  high value of the blow dice        */
  BTVINT monnum;            /* +0xB2  the number of the monster being    */
                            /*   fought, 0 in a new record               */
  long flags;               /* +0xB4  long of bit flags (or / and); no   */
                            /*   sign test                               */
  long gold;                /* +0xB8  the gold carried: 79 uses, added   */
                            /*   to and subtracted from, 0 in a new      */
                            /*   record (1:12BC)                         */
  long bank;                /* +0xBC  the gold in the bank (added and    */
                            /*   subtracted by 12 sites)                 */
  BTVINT nploots;           /* +0xC0  how many items are carried (list   */
                            /*   one, at most 15)                        */
  struct loot* gploots[15]; /* +0xC2  the carried items: far pointers    */
                            /*   into the item table; as item numbers    */
                            /*   (x32) while the record is saved         */
  BTVINT lootval[15];       /* +0xFE  a value kept for each carried item */
                            /*   (copied with the items)                 */
  BTVINT nlocker;           /* +0x11C  how many items the locker holds   */
  struct loot* locker[20];  /* +0x11E  the locker items: far pointers    */
                            /*   into the item table, turned to item     */
                            /*   numbers like the first                  */
  BTVINT lockval[20];       /* +0x16E  a value kept per locker item      */
  BTVINT hitpts;            /* +0x196  hit points, 1 in a new record;    */
                            /*   178 uses                                */
  BTVINT hitmax;            /* +0x198  hit point maximum, 1 in a new     */
                            /*   record                                  */
  BTVINT hitsav;            /* +0x19A  a saved hit point maximum, 1 in a */
                            /*   new record                              */
  BTVINT spts;              /* +0x19C  spell points, 0 in a new record   */
  BTVINT sptmax;            /* +0x19E  spell point maximum, 0 in a new   */
                            /*   record                                  */
  BTVINT roll;              /* +0x1A0  creation step; 10 after home      */
  BTVINT mood1;             /* +0x1A2  1 shows room 501, with stars      */
  BTVINT mood2;             /* +0x1A4  1 shows room 502, with tildes     */
  BTVINT unk_0x1A6;         /* +0x1A6  word, only set to 0 for a new     */
                            /*   record                                  */
  BTVINT unk_0x1A8[6];      /* +0x1A8  never used                        */
  BTVINT damned;            /* +0x1B4  5 is damned (alignment goes to 5) */
  BTVINT god;               /* +0x1B6  1 for a sysop made a god          */
  BTVINT ghost;             /* +0x1B8  1 when the character is dead      */
  BTVINT poison;            /* +0x1BA  hit points lost at each step      */
  BTVINT cloak;             /* +0x1BC  index of cloak_names worn, 0 none */
  BTVINT bracelet;          /* +0x1BE  bracelet worn: 1 or 2, 0 none     */
  BTVINT neck;              /* +0x1C0  neck piece worn: 1 to 4, 0 none   */
  BTVINT armordes;          /* +0x1C2  description message of the armour */
  BTVINT wepdes;            /* +0x1C4  description message of the weapon */
  BTVINT cloakdes;          /* +0x1C6  description message of the cloak  */
  BTVINT glovedes;          /* +0x1C8  description message of the gloves */
  BTVINT bracedes;          /* +0x1CA  description of the bracelet       */
  BTVINT neckdes;           /* +0x1CC  description of the neck piece     */
  BTVINT stammax;           /* +0x1CE  the stamina limit                 */
  BTVINT shielddes;         /* +0x1D0  description message of the shield */
  BTVINT wtmax;             /* +0x1D2  the most the player can carry     */
  BTVINT helm;              /* +0x1D4  helmet worn: 1 or 2, 0 none       */
  BTVINT weight;            /* +0x1D6  the weight carried                */
  BTVINT keyroom;           /* +0x1D8  the disk's way-back room          */
  BTVINT armtmr;            /* +0x1DA  timer of the armour spell         */
  BTVINT strtmr;            /* +0x1DC  timer of the strength spell       */
  BTVINT sleeptmr;          /* +0x1DE  timer of sleep                    */
  BTVINT stuntmr;           /* +0x1E0  timer of the stun                 */
  BTVINT statpts;           /* +0x1E2  ability points left to spend      */
  BTVINT qikkie;            /* +0x1E4  a counter zeroed when the record  */
                            /*   is saved at hangup (1:17DF); 25 uses    */
                            /*   (mov, cmp, inc)                         */
  BTVINT help_state;        /* +0x1E6  1 while the spell book is shown   */
  BTVINT food;              /* +0x1E8  the food level, 180 in a new      */
                            /*   record (1:1457), counted down (4:2109   */
                            /*   reports it)                             */
  BTVINT stone;             /* +0x1EA  1 when turned to stone            */
  BTVINT blind;             /* +0x1EC  blindness timer                   */
  BTVINT stamina;           /* +0x1EE  the stamina                       */
  BTVINT toll;              /* +0x1F0  toll state: 1 or 2                */
  BTVINT resting;           /* +0x1F2  1 or more while resting           */
  BTVINT unk_0x1F4;         /* +0x1F4  never used                        */
  BTVINT infratmr;          /* +0x1F6  timer of infravision              */
  BTVINT unk_0x1F8;         /* +0x1F8  word, only cleared (with the      */
                            /*   weapon state magicwep and wepcnt)       */
  BTVINT magicwep;          /* +0x1FA  1 while a special weapon is held  */
  BTVINT wepcnt;            /* +0x1FC  blows struck with that weapon     */
  BTVINT wepkind;           /* +0x1FE  item number of the weapon held    */
  BTVINT area;              /* +0x200  index of area_names               */
  BTVINT invtmr;            /* +0x202  timer of invisibility, hiding     */
  BTVINT night;             /* +0x204  1 from dusk to dawn               */
  BTVINT torch;             /* +0x206  torch counter; -1 burnt out       */
  BTVINT lantern;           /* +0x208  lantern counter; -1 burnt out     */
  BTVINT reflect;           /* +0x20A  1 when the gaze is reflected      */
  BTVINT feather;           /* +0x20C  1 while a feather fall lasts      */
  BTVINT feathtmr;          /* +0x20E  feather fall timer                */
  BTVINT helmdes;           /* +0x210  description message of the helmet */
  BTVINT queststep;         /* +0x212  the step of the quest chain       */
  BTVINT questgive;         /* +0x214  items handed over in the quest    */
  BTVINT missile;           /* +0x216  1 to 4 for a ranged weapon        */
  BTVINT fight_rank;        /* +0x218  rank of the fighting skill        */
  BTVINT archery_rank;      /* +0x21A  rank of the archery skill         */
  BTVINT thief_rank;        /* +0x21C  rank of the thief skill           */
  BTVINT martial_rank;      /* +0x21E  rank of the martial-arts skill    */
  BTVINT priest_rank;       /* +0x220  rank of the priest skill          */
  BTVINT wizard_rank;       /* +0x222  rank of the wizard skill          */
  BTVINT psionic_rank;      /* +0x224  rank of the psionic skill         */
  long archery_exp;         /* +0x226  experience total, archery skill   */
  long fight_exp;           /* +0x22A  experience total, fighting skill  */
  long thief_exp;           /* +0x22E  experience total, thief skill     */
  long martial_exp;         /* +0x232  experience total, martial arts    */
  long wizard_exp;          /* +0x236  experience total, wizard skill    */
  long priest_exp;          /* +0x23A  experience total, priest skill    */
  long psionic_exp;         /* +0x23E  experience total, psionic skill   */
  BTVINT destroyed;         /* +0x242  1 when destroyed for good         */
  BTVINT strbon;            /* +0x244  strength bonus                    */
  BTVINT dexbon;            /* +0x246  dexterity bonus                   */
  BTVINT blows;             /* +0x248  blows counter of a warrior        */
  BTVINT broken;            /* +0x24A  1 when the weapon is broken       */
  BTVINT drunk;             /* +0x24C  drunkenness counter               */
  BTVINT unk_0x24E[13];     /* +0x24E  never used                        */
};
#ifdef GCWINNT
#pragma pack(pop)
#endif

/*
The room record, 100 bytes, 651 of them behind advrrms (the stride 0x64
is used at 129 sites); advlptr is the current one.
*/
struct advrroom {
  int north;                 /* +0x00  the room to the north (-1 for      */
                             /*   none)                                   */
  int south;                 /* +0x02  the room to the south              */
  int east;                  /* +0x04  the room to the east               */
  int west;                  /* +0x06  the room to the west               */
  int up;                    /* +0x08  the room above                     */
  int down;                  /* +0x0A  the room below                     */
  int nlloots;               /* +0x0C  how many items lie here (79        */
                             /*   compares)                               */
  int nlcrps;                /* +0x0E  how many monsters are here         */
  struct loot* locloots[15]; /* +0x10  the items lying here (the clear of */
                             /*   a room stores +0x10 .. +0x26 and +0x4C  */
                             /*   .. +0x62)                               */
  struct creep* loccrps[6];  /* +0x4C  the monsters here                  */
};

/*
The item record, 32 bytes, 121 of them in the table loots: the
name, the weight, two message numbers, the flag bits and the far item
routine at +0x1C.
*/
struct loot {
  char name[20];         /* +0x00  the name                           */
  int weight;            /* +0x14  weight of the item                 */
  int lootdes;           /* +0x16  message number of the description  */
  int xtdes;             /* +0x18  message number of the extra        */
                         /*   description (equal to lootdes in 110    */
                         /*   rows)                                   */
  int flags;             /* +0x1A  flag bits (0x0002 .. 0x8500)       */
  void (*lootrou)(void); /* +0x1C  the item routine, called with the  */
                         /*   result ignored                          */
};

/*
The monster record, 54 bytes, 603 of them in the table creeps (the
first 0x12 bytes of the segment hold function statics): a far name pointer
first, then the fighting values, the words that describe it (alignment,
armour, weapon, place, age, kind, sex), the rooms it returns to and the
flag bits.
*/
struct creep {
  char* name;    /* +0x00  the name: a far pointer into the   */
                 /*   monster literals                        */
  int seehid;    /* +0x04  0 means it ignores a hiding player */
  int hitpts;    /* +0x06  hit points                         */
  int hitmax;    /* +0x08  hit point maximum                  */
  int AC;        /* +0x0A  armour class (negative in the      */
                 /*   table: -8)                              */
  int level;     /* +0x0C  the level (88 uses)                */
  long exp;      /* +0x0E  the experience it is worth         */
  int unk_0x12;  /* +0x12  word, 6 to 30 in the table (like   */
                 /*   an ability score); no code reads it     */
  int damage;    /* +0x14  added to the strength of a blow    */
  int align;     /* +0x16  alignment index in alines          */
  int number;    /* +0x18  its own table index (0 .. 602)     */
  int armor;     /* +0x1A  index of armours, the armour       */
  int armitem;   /* +0x1C  item number of that armour         */
  int weapon;    /* +0x1E  index of wepons, the weapon        */
  int place;     /* +0x20  index of place_names               */
  int age;       /* +0x22  index of olds, the age             */
  int kind;      /* +0x24  index of kind_names                */
  int attkind;   /* +0x26  1 person; 2 poison, 3 gaze, 4 bird */
  int wepitem;   /* +0x28  item number of that weapon         */
  int sex;       /* +0x2A  index of sexx                      */
  int roomlo;    /* +0x2C  lowest room it returns to; 0 fixed */
  int roomhi;    /* +0x2E  highest room, or its room          */
  int stunned;   /* +0x30  stun countdown                     */
  long flagbits; /* +0x32  flag bits of the monster           */
};

/*
The spell record, 19 bytes, 28 of them in the spell table of DAWNZAP
(16:0E1C): the name and the far routine at +0x0F.
*/
struct presto {
  char name[15];        /* +0x00  the spell name, which is also the  */
                        /*   word that casts it                      */
  void (*splrou)(void); /* +0x0F  the spell routine                  */
};

/*
The entry of the room-routine table, 6 bytes, 651 of them in
locrou: the message number in CPTDRMS.MCV and the far room routine.
*/
struct alocrou {
  int longlook;       /* +0x00  message number of the room         */
                      /*   description                             */
  int (*rmrou)(void); /* +0x02  the room routine; the dispatcher   */
                      /*   tests its result                        */
};

/*
The entry of the command table at 15:0000, 8 bytes, 72 of them, sorted for
the binary search (4:9262): a far command word and the far routine at +4.
*/
struct sayer {
  char* command;         /* +0x00  the command word                   */
  void (*telrout)(void); /* +0x04  the command routine, called with   */
                         /*   the result ignored                      */
};

/*--- variables the objects share ---------------------------------------*/

/* data segment 12: DAWN defines DAWN_OWNER before this include */
#ifndef DAWN_OWNER

/*
+0x0000: the registration flag: 1 when the activation code matches, 0 in
the demo (set at 1:0817 after the check 1:1CC2), tested by the 34 demo
limits, 34 uses in
DAWNCOMM,DAWNMAP,DAWNMINE,DAWNROUT,DAWNTIME,DAWNUTL,DAWNZAP
*/
extern int is_registered;  /* module registration status */

/*
+0x005F: the place names (lands and regions: "Falchon", "Grimyre" ...),
16 far text pointers, 9 uses in DAWNCOMM,DAWNROUT
*/
extern char* place_names[16];  /* place labels by index */

/*
+0x009F: the glove names, 3 far text pointers ("", "gloves",
"gauntlets"), 2 uses in DAWNROUT,DAWNUTL
*/
extern char* glove_names[3];  /* glove labels by index */

/*
+0x00AB: the sex names, 3 far text pointers, 9 uses in DAWNCOMM,DAWNROUT
*/
extern char* sexx[3];  /* gender descriptions */

/*
+0x00B7: the class names, 9 far text pointers ("", "warrior", "monk",
"priest", "wizard" ...), 8 uses in DAWNCOMM,DAWNROUT,DAWNTIME
*/
extern char* class_names[9];  /* class labels by index */

/*
+0x00DB: the names of the kinds of creature and person, 55 far text
pointers ("fighter", "tailor" ... "bartender"), 2 uses in DAWNROUT
*/
extern char* kind_names[55];  /* kind labels by index */

/*
+0x01B7: the alignment names, 5 far text pointers ("good" ... "evil"),
12 uses in DAWNCOMM,DAWNROUT
*/
extern char* alines[5];  /* alignment names */

/*
+0x01CB: the armour names, 13 far text pointers ("", "a tunic" ... "a
cape"), 10 uses in DAWNROUT,DAWNUTL
*/
extern char* armours[13];  /* armor names */

/*
+0x01FF: the shield names, 3 far text pointers ("", "shield",
"buckler"), 2 uses in DAWNROUT
*/
extern char* shealds[3];  /* shield names */

/*
+0x020B: the age names, 7 far text pointers ("", "very young" ...
"ancient"), 7 uses in DAWNROUT
*/
extern char* olds[7];  /* age descriptions */

/*
+0x0227: the weapon names, 35 far text pointers ("your hands", "dagger"
... "bottle"), 45 uses in DAWNCOMB,DAWNCOMM,DAWNMONS,DAWNROUT
*/
extern char* wepons[35];  /* weapon names */

/*
+0x02B3: the cloak names, 6 far text pointers ("", "vestment", "robe",
"cape", "cloak", "fur"), 7 uses in DAWNROUT,DAWNUTL
*/
extern char* cloak_names[6];  /* cloak labels by index */

/*
+0x02CB: the area names, 7 far text pointers ("Isle of Dawn" ...
"Unknown"), 1 uses in DAWNTIME
*/
extern char* area_names[7];  /* area labels by index */

/*
+0x02E7: the ranks of the fighting skill, 15 far text pointers
("Untrained" ... "Master"), 1 uses in DAWNUTL
*/
extern char* fight_ranks[15];  /* fight titles by skill level */

/*
+0x0323: the ranks of the archery skill, 15 far text pointers
("Untrained" ... "Master Archer"), 1 uses in DAWNUTL
*/
extern char* archery_ranks[15];  /* archery titles by skill level */

/*
+0x035F: the ranks of the wizard skill, 15 far text pointers
("Untrained", "Supplicant", "Apprentice" ...), 1 uses in DAWNUTL
*/
extern char* wizard_ranks[15];  /* wizard titles by skill level */

/*
+0x039B: the ranks of the thief skill, 15 far text pointers
("Untrained", "Tentative" ...), 1 uses in DAWNUTL
*/
extern char* thief_ranks[15];  /* thief titles by skill level */

/*
+0x03D7: the ranks of the priest skill, 15 far text pointers
("Untrained", "Initiate", "Novice" ...), 1 uses in DAWNUTL
*/
extern char* priest_ranks[15];  /* priest titles by skill level */

/*
+0x0413: the ranks of the martial-arts skill, 15 far text pointers
("Untrained", "White Belt" ...), 1 uses in DAWNUTL
*/
extern char* martial_ranks[15];  /* martial titles by skill level */

/*
+0x044F: the ranks of the psionic skill, 15 far text pointers
("Untrained", "Clumsy" ...), 1 uses in DAWNUTL
*/
extern char* psionic_ranks[15];  /* psionic titles by skill level */

/*
+0x048B: the Btrieve file pointer of CPTDPLYR.DAT, the result of opnbtv
at 1:06F3, 3 uses in DAWNMINE,DAWNROUT
*/
extern BTVFILE* vbb;  /* player database handle */

/*
+0x0493: an int counter (the index of a monster in a room's list of
monsters: the loop variable of the monster searches, left at the index of
the monster found), read and set in UTL, ROUT, COMB and MINE, 35 uses in
DAWNCOMB,DAWNMINE,DAWNUTL,DAWNZAP
*/
extern int crpno;  /* monster slot */

/*
+0x0497: an int counter (the index of an item in a pack, a locker or a
room's list of items: the loop variable of the item searches, left at the
index of the item found), read and set in COMM, MAP and MINE, 90 uses in
DAWNCOMM,DAWNMAP,DAWNMINE,DAWNROUT,DAWNUTL,DAWNZAP
*/
extern int lootno;  /* item slot */

/*
+0x049D: the message file CPTDRMS.MCV (room texts): the argument of
setmbk, opened by opnmsg at 1:06E4, 32 uses in DAWNMINE,DAWNUTL
*/
#ifdef GCWINNT
extern HMCVFILE vlmb;  /* room description catalog */
#else
extern FILE* vlmb;  /* room description catalog */
#endif

/*
+0x04A1: the message file CPTDTXT.MCV (game texts): the argument of
setmbk, opened by opnmsg at 1:06D1, 205 uses in DAWNCOMB,DAWNCOMM,DAWNMAP,
DAWNMINE,DAWNMONS,DAWNROUT,DAWNTIME,DAWNUTL,DAWNZAP
*/
#ifdef GCWINNT
extern HMCVFILE vmb;  /* game text catalog */
#else
extern FILE* vmb;  /* game text catalog */
#endif

/*
+0x04A5: a room pointer, set to &rooms[n] (04B1 plus n times 100) and
passed to the room helpers (the monster adder 2:16C9), 222 uses in
DAWNCOMB,DAWNCOMM,DAWNMONS,DAWNTIME
*/
extern struct advrroom* malptr;  /* secondary room pointer */

/*
+0x04A9: a second room pointer, set the same way and passed to the room
helpers (the item adder 2:169C), 116 uses in
DAWNCOMB,DAWNMAP,DAWNMINE,DAWNROUT,DAWNZAP
*/
extern struct advrroom* oadvlptr;  /* other room record */

/*
+0x04AD: the current room, a far pointer into the room array, read with
les at 97 sites, 107 uses in
DAWNCOMB,DAWNCOMM,DAWNMINE,DAWNROUT,DAWNTIME,DAWNUTL,DAWNZAP
*/
extern struct advrroom* advlptr;  /* current room record */

/*
+0x04B1: the room array, a far pointer to the 100-byte room records
(stride 100 at 117 sites), 192 uses in DAWNCOMB,DAWNCOMM,DAWNMAP,DAWNMINE,
DAWNMONS,DAWNROUT,DAWNTIME,DAWNUTL,DAWNZAP
*/
extern struct advrroom* advrrms;  /* room records by number */

/*
+0x04B5: a second player pointer, the target of a spell or blow (reads
gold and thief_exp), 639 uses in
DAWNCOMB,DAWNCOMM,DAWNROUT,DAWNUTL,DAWNZAP
*/
extern struct advent* oadvtr;  /* target character */

/*
+0x04B9: the current player record, a far pointer set per input (5,157
sites), 5157 uses in DAWNCOMB,DAWNCOMM,DAWNMAP,DAWNMINE,DAWNMONS,
DAWNROUT,DAWNTIME,DAWNUTL,DAWNZAP
*/
extern struct advent* advptr;  /* current character */

/*
+0x04BD: the player array, a far pointer to one 616-byte record per
channel (alczer(nterms*0x268) at 1:0712), 18 uses in
DAWNMINE,DAWNTIME,DAWNUTL
*/
extern struct advent* advarr;  /* character records by channel */

#endif

/* data segment 19: defined in DAWNMONS.C itself, which does not define
   DAWNMONS_OWNER */
#ifndef DAWNMONS_OWNER

/*
+0x0012: the monster table, 603 records of 54 bytes (the first 0x12
bytes of the segment hold function statics), 8 uses in DAWNCOMB,DAWNMAP
*/
extern struct creep creeps[603];  /* monster records */

/*
+0x7F46: a monster pointer, a far pointer into the monster table, read
at 347 sites, 396 uses in DAWNCOMB,DAWNMINE,DAWNROUT,DAWNTIME,DAWNZAP
*/
extern struct creep* crpsptr;  /* selected monster */

#endif

/* data segment 21: DAWNHAPP defines DAWNHAPP_OWNER before this include */
#ifndef DAWNHAPP_OWNER

/*
+0x0000: the room-routine table, 651 entries of 6 bytes {message number
of CPTDRMS.MCV, far routine pointer}, 9 uses in
DAWNCOMM,DAWNMINE,DAWNUTL
*/
extern struct alocrou locrou[651];  /* room description and handler table */

/*
+0x0F42: a room-routine pointer, a far pointer into the table, used by
the command dispatcher 4:93F0, 2 uses in DAWNCOMM
*/
extern struct alocrou* roomptr;  /* room being processed */

#endif

/* data segment 22: DAWNITMS defines DAWNITMS_OWNER before this include */
#ifndef DAWNITMS_OWNER

/*
+0x0000: the item table, 121 records of 32 bytes (far routine pointer at
+0x1C), 355 uses in DAWN,DAWNCOMB,DAWNCOMM,DAWNMAP,DAWNMINE,DAWNMONS,DAW
NROUT,DAWNUTL,DAWNZAP
*/
extern struct loot loots[121];  /* item records */

/*
+0x0F20: an item pointer, a far pointer into the item table, read at 81
sites, 354 uses in DAWNCOMM,DAWNMAP,DAWNMINE,DAWNROUT,DAWNUTL,DAWNZAP
*/
extern struct loot* lootptr;  /* selected item */

#endif

/*--- DAWN (code segment 1, 1 public functions) ----------------------------*/

void EXPORT init__dawn(void); /* 1:069C */

/*--- DAWNUTL (code segment 2, 34 public functions) ------------------------*/

void enter_room_dark_by_class(int room, struct advent* plr,
                              char* enttxt);                     /* 2:0000                     */
void list_visible_monsters(int roomno);                          /* 2:041C */
int find_player_in_room(char* stg);                              /* 2:0E91 */
int find_player_by_name(char* stg);                              /* 2:0F3D */
struct loot* find_item_in_my_pack(char* stg);                    /* 2:10D3 */
struct loot* find_item_in_my_locker(char* stg);                  /* 2:1181 */
struct loot* find_item_here(char* stg);                          /* 2:1332 */
struct creep* find_monster_here(char* stg);                      /* 2:135A */
struct creep* find_monster_here_2(char* stg);                    /* 2:1382 */
void remove_my_pack_item(int lootino);                           /* 2:141C */
void remove_my_locker_item(int lootino);                         /* 2:14B3 */
void remove_current_room_item(int lootino);                      /* 2:156C */
void remove_current_room_monster(int crpino);                    /* 2:1591 */
void put_my_pack_item(struct loot* itum, int value);             /* 2:15FE */
void put_my_locker_item(struct loot* itum, int value);           /* 2:1671 */
void put_room_item(struct advrroom* room, struct loot* itum);    /* 2:169C */
void put_room_monster(struct advrroom* room, struct creep* crp); /* 2:16C9 */
void put_current_room_item(struct loot* itum);                   /* 2:16F6 */
int default_room_routine(void);                                  /* 2:1746 */
void send_to_my_room_others(void);                               /* 2:1751 */
void tell_room_is_his_her(char* stg);                            /* 2:17C2 */
void send_to_room(int room);                                     /* 2:1870 */
void send_to_next_rooms(void);                                   /* 2:18E7 */
void wear_command(void);                                         /* 2:19FD */
void revive_or_ghost_player(struct advent* plr);                 /* 2:2596 */
void make_player_ghost(void);                                    /* 2:311C */
void revive_or_ghost_target(void);                               /* 2:31F8 */
int show_room_again(int room, struct advent* plr);               /* 2:4138 */
int show_room_by_mood(int room, struct advent* plr);             /* 2:4419 */
void check_command(void);                                        /* 2:66AE */
void climb_command(void);                                        /* 2:6D98 */
void rest_command(void);                                         /* 2:76F2 */
void picklock_command(void);                                     /* 2:790F */
void smash_command(void);                                        /* 2:8573 */

/*--- DAWNROUT (code segment 3, 28 public functions) -----------------------*/

int pawnbroker_buys_item(void);     /* 3:0000 */
int buy_in_weapon_shop_1(void);     /* 3:0EB2 */
int buy_in_weapon_shop_2(void);     /* 3:10BF */
int buy_in_potion_shop_1(void);     /* 3:12CF */
int buy_in_potion_shop_2(void);     /* 3:14BC */
int buy_in_potion_shop_3(void);     /* 3:16A6 */
int buy_drink_in_tavern(void);      /* 3:1893 */
int buy_key_in_shop(void);          /* 3:1CDC */
int buy_food_and_light_1(void);     /* 3:1E7F */
int buy_food_and_light_2(void);     /* 3:216D */
int buy_food_and_light_3(void);     /* 3:245B */
int buy_lockpick_in_shop_1(void);   /* 3:2749 */
int buy_lockpick_in_shop_2(void);   /* 3:28EA */
int donate_gold_to_beggar(void);    /* 3:2A8B */
int drink_from_fountain(void);      /* 3:2C48 */
void disk_return_room(void);        /* 3:2D24 */
void toss_item_command(void);       /* 3:2E1B */
void update_player_age_class(void); /* 3:39F4 */
int train_me_command(void);         /* 3:3BE5 */
int bank_teller_1(void);            /* 3:42CA */
int bank_teller_2(void);            /* 3:45B4 */
int bank_teller_3(void);            /* 3:489E */
void make_sysop_a_god(void);        /* 3:4B88 */
void make_sysop_mortal(void);       /* 3:5020 */
void sysop_go_to_room(void);        /* 3:53B6 */
void sysop_fetch_player(void);      /* 3:545A */
void sysop_put_item_in_room(void);  /* 3:54F6 */
void look_command(void);            /* 3:57D6 */

/*--- DAWNCOMM (code segment 4, 9 public functions) ------------------------*/

char* word_her_or_his(struct advent* plr); /* 4:0000 */
char* word_her_or_him(struct advent* plr); /* 4:0028 */
char* word_she_or_he(struct advent* plr);  /* 4:0050 */
void set_area_from_room(void);             /* 4:1377 */
void show_statistics_screen(void);         /* 4:164D */
void show_health_report(void);             /* 4:1EB6 */
void show_experience(void);                /* 4:24AA */
void say_gold_carried(void);               /* 4:6731 */
void game_input_routine(void);             /* 4:933E */

/*--- DAWNZAP (code segment 5, 2 public functions) -------------------------*/

void show_spell_book_text(void); /* 5:5BF8 */
void cast_spell_command(void);   /* 5:5CBC */

/*--- DAWNCOMB (code segment 6, 3 public functions) ------------------------*/

void fight_command(void);            /* 6:0000 */
void award_monster_experience(void); /* 6:3EBA */
void put_monster_back_in_game(void); /* 6:4106 */

/*--- DAWNTIME (code segment 7, 10 public functions) -----------------------*/

void start_player_timer(void);          /* 7:0000 */
void start_monster_timer(void);         /* 7:0018 */
void start_room_refresh_timer(void);    /* 7:0030 */
void start_quick_timer(void);           /* 7:0048 */
void start_npc_call_timer(void);        /* 7:0060 */
void start_monster_poison_timer(void);  /* 7:0078 */
void start_day_clock_timer(void);       /* 7:0090 */
void list_players_in_game(void);        /* 7:11E1 */
void send_output_to_all_in_rooms(void); /* 7:1330 */
void tell_sysop_room_number(void);      /* 7:1380 */

/*--- DAWNMONS (code segment 8, 6 public functions) ------------------------*/

void start_monster_round_1_timer(void);          /* 8:0000 */
void start_monster_round_2_timer(void);          /* 8:0018 */
void start_monster_round_3_timer(void);          /* 8:0030 */
void start_monster_round_4_timer(void);          /* 8:0048 */
void put_chests_in_rooms(void);                  /* 8:0060 */
void monster_attacks_player(struct advent* plr); /* 8:0685 */

/*--- DAWNMAP (code segment 9, 17 public functions) ------------------------*/

void read_room_file(char* rmfil);        /* 9:002F */
void pay_toll_command(void);             /* 9:0466 */
void hide_command(void);                 /* 9:063A */
void unhide_command(void);               /* 9:081A */
void light_command(void);                /* 9:08D3 */
void search_for_secret_door(void);       /* 9:0A8A */
int quest_giver_nugget_sash_wire(void);  /* 9:0F57 */
int quest_giver_sets_path(void);         /* 9:1438 */
int quest_giver_wool_cloth(void);        /* 9:1606 */
int quest_giver_cloth_needle(void);      /* 9:192C */
int quest_giver_armor_smith(void);       /* 9:1CEF */
int quest_giver_points_to_smith(void);   /* 9:2373 */
int priest_forgives_the_damned(void);    /* 9:2541 */
int quest_giver_weapon_smith(void);      /* 9:2745 */
int quest_giver_staff_maker(void);       /* 9:2D8A */
int quest_giver_wants_talisman(void);    /* 9:33CF */
int quest_giver_points_to_brother(void); /* 9:35FF */

/*--- DAWNMINE (code segment 11, 47 public functions) ----------------------*/

void rub_item(void);                                           /* 11:0000 */
void drink_item(void);                                         /* 11:0171 */
void eat_item(void);                                           /* 11:025F */
void tell_dont_have_one(void);                                 /* 11:034D */
void item_restore_hit_points(void);                            /* 11:036B */
void item_cure_poison(void);                                   /* 11:03F1 */
void item_raise_strength(void);                                /* 11:0461 */
void item_raise_dexterity(void);                               /* 11:04E5 */
void item_raise_intelligence(void);                            /* 11:0569 */
void item_raise_constitution(void);                            /* 11:05ED */
void item_raise_wisdom(void);                                  /* 11:072B */
void item_drink_rum(void);                                     /* 11:07AF */
void item_drink_gin(void);                                     /* 11:0807 */
void item_drink_mead(void);                                    /* 11:085F */
void item_drink_lemonade(void);                                /* 11:08B7 */
void item_restore_spell_points(void);                          /* 11:08FF */
void item_make_middle_aged(void);                              /* 11:0985 */
void item_ration_food(void);                                   /* 11:09F6 */
void jumpkick_command(void);                                   /* 11:0A4F */
void shoot_command(void);                                      /* 11:0AE2 */
void check_typed_name(int nmode);                              /* 11:0B66 */
int answer_is_yes(void);                                       /* 11:0C5B */
int load_character_record(void);                               /* 11:0C96 */
void alloc_channel_user_ids(void);                             /* 11:0E82 */
void send_to_others_in_room(struct advent* gp);                /* 11:0EBD */
void drop_filler_words(void);                                  /* 11:0F2B */
void drop_article_words(void);                                 /* 11:10A5 */
void drop_given_word(char* word);                              /* 11:11AD */
void leave_room_with_message(struct advent* gp, char* rmvtxt); /* 11:1273 */
void list_items_in_room(int roomno);                           /* 11:12EA */
char* item_name_with_article(struct loot* itum);               /* 11:14F0 */
char* monster_name_buffer(struct creep* thing);                /* 11:1563 */
int throw_dice(int low, int hi);                               /* 11:15B8 */
long throw_dice_long(long low, long hi);                       /* 11:1601 */
void list_other_players_in_room(struct advent* plr);           /* 11:16B9 */
int other_player_in_room(struct advent* plr);                  /* 11:1817 */
void enter_room(int room, struct advent* plr, char* enttxt);   /* 11:18B9 */
void sysop_gold_command(void);                                 /* 11:1CEE */
void sysop_level_command(void);                                /* 11:1EA7 */
void sysop_zap_command(void);                                  /* 11:209F */
void sysop_teleport_command(void);                             /* 11:2180 */
void sysop_make_item_command(void);                            /* 11:224D */
void turn_command(void);                                       /* 11:23DF */
void kill_me_command(void);                                    /* 11:2873 */
void choose_character_class(void);                             /* 11:2961 */
void choose_home_area(void);                                   /* 11:2F2C */
void spend_ability_points(void);                               /* 11:33F2 */

#ifdef GCWINNT
/* Btrieve -> DFA compatibility wrappers (implemented in nt/wg3_compat.c) */
DFAFILE *opnbtv(char *fn, int sz);
void setbtv(DFAFILE *fp);
void rstbtv(void);
void insbtv(void *buf);
void updbtv(void *buf);
void delbtv(void);
void clsbtv(DFAFILE *fp);
int qrybtv(void *key, int knum, int op);
void getbtv(void *buf, void *key, int knum, int op);
int obtbtv(void *buf, void *key, int knum, int op);
long absbtv(void);
void gabbtv(void *buf, long pos, int key);
#endif

#endif

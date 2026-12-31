/***************************************************************************
 *                                                                         *
 *   DAWN.C                                                                *
 *                                                                         *
 *   The Islands of Dawn, the main file of the module: the start-up        *
 *   routine, which opens the message files and the player file and        *
 *   registers the module, the module's input routine (the state machine   *
 *   that runs while a user is in the game), the routines for hang-up,     *
 *   account deletion and shut-down, the activation-code check, and the    *
 *   name tables of the character (place, sex, class, alignment, armour,   *
 *   shield, age, weapon, cloak, area and the ranks of the seven skills).  *
 *                                                                         *
 **************************************************************************/

#define DAWN_OWNER /* this file defines the shared variables */

#include "gcomm.h"
#include "majorbbs.h"
#include "dawn.h"
#include "cptdtxt.h"
#include "cptdrms.h"

STATIC int dawn_input(void);
STATIC void fill_new_player_record(struct advent* adv);
STATIC void inventory_to_numbers(void);
STATIC void inventory2_to_numbers(void);
STATIC void inventory_to_pointers(void);
STATIC void inventory2_to_pointers(void);
STATIC void dawn_hangup(void);
STATIC void dawn_delete_account(char* userid);
STATIC void dawn_shutdown(void);
STATIC void remake_player_record(void);
STATIC int is_one_short_word(void);
STATIC int answer_is_exit(void);
STATIC void show_help_page(void);
STATIC void show_best_player(void);
STATIC void find_best_player(void);
STATIC int check_activation_code(void);

/*
The file's variables, in data-layout order (data segment 12; the literals
of the code start at 04C1, behind the variables without a value).
*/

/*
0000  The registration flag: 1 once the activation code has matched (set
by the input routine), 0 in the demo.  Other files test it to limit the
demo.
*/
int is_registered = 0;  /* module registration status */

/*
0002  The highest value of the player record's word score seen so far,
kept by the input routine together with the user ID that reached it.
*/
unsigned int top_value = 0;  /* leading score */

/* 0004  the user ID that holds the top value; "No one" until someone does */
char top_holder[30] = "No one";  /* current record holder */

struct module dawn_module = {  /* host callback table */
    /* 0022  module interface block         */
    "",                  /*   description, from CPTDAWN.MDF at    */
                         /*   start-up                            */
    NULL,                /*   user logon supplemental routine     */
    dawn_input,          /*   input routine                       */
    dfsthn,              /*   status-input routine (the kernel's  */
                         /*   default)                            */
    NULL,                /*   "injoth" routine                    */
    NULL,                /*   user logoff supplemental routine    */
    dawn_hangup,         /*   hangup (lost carrier) routine       */
    NULL,                /*   midnight cleanup routine            */
    dawn_delete_account, /*   delete-account routine              */
    dawn_shutdown        /*   finish-up (sys shutdown) routine    */
};

/*
The name tables, one entry for each value of the character field that
indexes them.  They are 005F to 048A; the texts are in the literal pool.
*/

/* 005F  place names (lands, isles and regions of the game) */
char* place_names[16] = {  /* place labels by index */
    "Falchon",    "Grimyre",     "Stygia",           "Eyrie",
    "Aquaton",    "Scariton",    "Olympus",          "Galgotha",
    "Hades",      "Hefestion",   "Dalmora",          "Rocky Tor",
    "Deep Cleft", "Solice Isle", "the Morai Swamps", "the Black Eyrie"};

/* 009F  glove names */
char* glove_names[3] = {"", "gloves", "gauntlets"};  /* glove labels by index */

/* 00AB  sex names: 1 male, 2 female */
char* sexx[3] = {"", "male", "female"};  /* gender descriptions */

/* 00B7  class names */
char* class_names[9] = {"",       "warrior", "monk",     "priest", "wizard",  /* class labels by index */
                        "ranger", "god",     "crusader", "esper"};

/* 00DB  names of the kinds of creature and person */
char* kind_names[55] = {"",  /* kind labels by index */
                        "fighter",
                        "tailor",
                        "blacksmith",
                        "ninja",
                        "banker",
                        "alchemist",
                        "paladin",
                        "knight",
                        "priest",
                        "wizard",
                        "thief",
                        "master thief",
                        "priestess",
                        "princess",
                        "demon",
                        "daemon",
                        "dwarf fighter",
                        "dwarf smith",
                        "dwarf guard",
                        "dwarf shopkeeper",
                        "dwarf banker",
                        "dwarf thief",
                        "undead warrior",
                        "undead wizard",
                        "undead priest",
                        "undead thief",
                        "undead monk",
                        "goblin fighter",
                        "goblin shaman",
                        "goblin thief",
                        "goblin mage",
                        "goblin queen",
                        "goblin king",
                        "goblin monk",
                        "guardian",
                        "troll warrior",
                        "troll wizard",
                        "troll cleric",
                        "lizardman",
                        "esper",
                        "ranger",
                        "orc fighter",
                        "orc priest",
                        "orc mage",
                        "orc thief",
                        "orc ninja",
                        "orc leader",
                        "orc psionic",
                        "pirate",
                        "buccaneer",
                        "pirate captain",
                        "mercenary",
                        "birdman",
                        "bartender"};

/* 01B7  alignment names */
char* alines[5] = {"good", "lawful", "neutral", "chaotic", "evil"};  /* alignment names */

/* 01CB  armour names */
char* armours[13] = {"",          "a tunic",  "clothmail",  "splintmail",  /* armor names */
                     "scalemail", "ringmail", "chainmail",  "platemail",
                     "scales",    "a robe",   "silvermail", "a cloak",
                     "a cape"};

/* 01FF  shield names */
char* shealds[3] = {"", "shield", "buckler"};  /* shield names */

/* 020B  age names: 1 very young ... 6 ancient */
char* olds[7] = {"",    "very young", "young",  "middle-aged",  /* age descriptions */
                 "old", "very old",   "ancient"};

/* 0227  weapon names: 0 is the bare hands */
char* wepons[35] = {  /* weapon names */
    "your hands",   "dagger",     "shortsword", "staff",        "sling",
    "club",         "handaxe",    "knife",      "shortbow",     "whip",
    "longsword",    "hammer",     "mace",       "spear",        "trident",
    "bastardsword", "greatsword", "battleaxe",  "longbow",      "halberd",
    "flail",        "lance",      "pike",       "sledgehammer", "bladed-pole",
    "katana",       "crossbow",   "powerstaff", "rod",          "thunderbolt",
    "lockpick",     "broadsword", "wakizashi",  "mirror",       "bottle"};

/* 02B3  cloak names */
char* cloak_names[6] = {"", "vestment", "robe", "cape", "cloak", "fur"};  /* cloak labels by index */

/* 02CB  area names (the part of the islands a room is in) */
char* area_names[7] = {"Isle of Dawn", "Island of Luna", "Solice Isle",  /* area labels by index */
                       "Keys of Dusk", "Isle of Night",  "Reefs of Death",
                       "Unknown"};

/* 02E7  ranks of the fighting skill, from "Untrained" up to "Master" */
char* fight_ranks[15] = {"Untrained", "Awkward", "Mediocre",   "Capable",  /* fight titles by skill level */
                         "Competent", "Skilled", "Proficient", "Expert",
                         "Gifted",    "Amazing", "Brilliant",  "Deadly",
                         "Genius",    "Godlike", "Master"};

/* 0323  ranks of the archery skill */
char* archery_ranks[15] = {"Untrained", "Awkward", "Mediocre",     "Capable",  /* archery titles by skill level */
                           "Competent", "Skilled", "Proficient",   "Expert",
                           "Gifted",    "Amazing", "Brilliant",    "Deadly",
                           "Genius",    "Godlike", "Master Archer"};

/* 035F  ranks of the wizard skill */
char* wizard_ranks[15] = {"Untrained",  /* wizard titles by skill level */
                          "Supplicant",
                          "Apprentice",
                          "Apprentice of Water",
                          "Apprentice of Earth",
                          "Apprentice of Fire",
                          "Apprentice of Air",
                          "Master of Water",
                          "Master of Earth",
                          "Master of Fire",
                          "Master of Air",
                          "Waterlord",
                          "Earthlord",
                          "Firelord",
                          "Archmage"};

/* 039B  ranks of the thief skill */
char* thief_ranks[15] = {"Untrained", "Tentative", "Mediocre",     "Competent",  /* thief titles by skill level */
                         "Agile",     "Graceful",  "Adroit",       "Slick",
                         "Stealthy",  "Cunning",   "Dextrous",     "Wondrous",
                         "Mystical",  "Masterful", "Master Ranger"};

/* 03D7  ranks of the priest skill */
char* priest_ranks[15] = {  /* priest titles by skill level */
    "Untrained",   "Initiate", "Novice",   "Brother",       "Monk",
    "Friar",       "Curate",   "Priest",   "Senior Priest", "Cleric",
    "High Cleric", "Bishop",   "Cardinal", "Proconsul",     "High Priest"};

/* 0413  ranks of the martial-arts skill */
char* martial_ranks[15] = {  /* martial titles by skill level */
    "Untrained",  "White Belt", "Yellow Belt", "Blue Belt", "Red Belt",
    "Brown Belt", "Black Belt", "1st Dan",     "2nd Dan",   "3rd Dan",
    "4th Dan",    "5th Dan",    "6th Dan",     "7th Dan",   "Sensei"};

/* 044F  ranks of the psionic skill */
char* psionic_ranks[15] = {  /* psionic titles by skill level */
    "Untrained",  "Clumsy",   "Mediocre", "Competent", "Kinetic",
    "Telepathic", "Forceful", "Psionic",  "Empathic",  "Brilliant",
    "Stunning",   "Genius",   "Mystic",   "Savant",    "Master Savant"};

/*
The variables without a value, 048B to 04C0.  The compiler lays them out
in the reverse of their order in the source, so they are written from the
highest address down.
*/
struct advent* advarr;     /* 04BD  player records, one per channel */
struct advent* advptr;     /* 04B9  the current player              */
struct advent* oadvtr;     /* 04B5  the target of a spell or blow   */
struct advrroom* advrrms;  /* 04B1  the room array                  */
struct advrroom* advlptr;  /* 04AD  the current room                */
struct advrroom* oadvlptr; /* 04A9  a room pointer                  */
struct advrroom* malptr;   /* 04A5  a second room pointer           */
#ifdef GCWINNT
HMCVFILE vmb;              /* 04A1  CPTDTXT.MCV, the game texts     */
HMCVFILE vlmb;             /* 049D  CPTDRMS.MCV, the room texts     */
#else
FILE* vmb;                 /* 04A1  CPTDTXT.MCV, the game texts     */
FILE* vlmb;                /* 049D  CPTDRMS.MCV, the room texts     */
#endif
int unused_049b;           /* 049B  (never used)                    */
int unused_0499;           /* 0499  (never used)                    */
int lootno;                /* 0497  a counter                       */
int unused_0495;           /* 0495  (never used)                    */
int crpno;                 /* 0493  a counter                       */
int unused_0491;           /* 0491  (never used)                    */
int module_number;         /* 048F  the module number that          */
                           /*   register_module returned            */
BTVFILE* vbb;              /* 048B  CPTDPLYR.DAT, the player file   */

/*
1:069C  The module's start-up routine, the one export of the DLL.  It
copies the module's description from CPTDAWN.MDF into the module block,
registers the module with the kernel, opens the two message files (the
game texts and the room texts) and the player file CPTDPLYR.DAT, and gets
one player record for each channel, all marked as "not in a room"
(room -1, advrroom).  Then it starts the game: it gives each channel its
areas, builds the world from the room file CPTDAWN.RMS, starts the
timers and the monster routines and seeds the random numbers from the
clock.
*/
/* Register the module and initialize the world and channel records. */
void EXPORT init__dawn(void) /* module start-up                      */
{
  int chan;  /* terminal number */

  stzcpy(dawn_module.descrp, gmdnam("CPTDAWN.MDF"), MNMSIZ);
  module_number = register_module(&dawn_module);
  vmb = opnmsg("cptdtxt.mcv");
  vlmb = opnmsg("cptdrms.mcv");
  vbb = opnbtv("cptdplyr.dat", sizeof(struct advent));
  advarr = (struct advent*)alczer(nterms * sizeof(struct advent));
  for (chan = 0; chan < nterms; chan++) {
    advarr[chan].advrroom = -1;
  }
  alloc_channel_user_ids();
  read_room_file("cptdawn.rms");
  start_player_timer();
  start_day_clock_timer();
  start_room_refresh_timer();
  start_monster_round_1_timer();
  start_monster_round_2_timer();
  start_quick_timer();
  start_monster_poison_timer();
  start_monster_round_3_timer();
  start_monster_round_4_timer();
  put_chests_in_rooms();
  start_monster_timer();
  start_npc_call_timer();
  find_best_player();
  srand((unsigned)(now() % 23));
}

/*
1:07AE  The module's input routine: the state machine that runs each time
the user types a line while in the game.  It makes the user's record the
current player (advptr) and checks the activation code (a match
switches the game from demo to registered mode, see check_activation_code).
Then it either leaves the game, when the user typed "exit" or "x", or acts
on the user's state (usrptr->substt):
     0, 1      the opening screen and its menu (1 story, 2 help, 3 and 4
               play, 5 who is in the game, 6 a further list)
     2 - 4     the story pages
     5         a new character: the record is filled in and the name asked
     13, 136   the character's name (GETNAME), and "is the name all
               right?" (ISITOK)
     14, 16    the home land (GETHOME) and the ability points (ADDPTS)
     17        the class (GETCLSS)
     12        the character is complete: enter the game
     23        playing: the command interpreter
     24, 25    the help pages of the islands
Returns 1 to stay in the module, 0 to leave it.
*/
/* Dispatch input according to the current character state. */
STATIC int dawn_input(void) /*   returns 1 to stay in the module    */
{
  /* this module's texts and player file, and the user's record */
  setmbk(vmb);
  setbtv(vbb);
  advptr = &advarr[usrnum];
  advptr->station = usrnum;
  /* a matching activation code switches off the demo limits */
  if (check_activation_code()) {
    is_registered = 1;
  }
  if (sameas(margv[0], "exit") || sameas(margv[0], "x")) {
    /* the highest value of the record's word score seen so far */
    /* is kept with the user-id that reached it, and the user-id is */
    /* copied into the record (+0x3C) */
    if (advptr->score > top_value) {
      top_value = advptr->score;
      strcpy(top_holder, usaptr->userid);
      strcpy(advptr->uidcopy, usaptr->userid);
    }
    if (usrptr->substt != 1) {
      /* typed in the game or in the creation: back to the menu */
      advlptr = &advrrms[advptr->pgproom];
      if (advptr->ghost == 1) {
        /* ghost is 1 (a dead character, as the limbo text */
        /* shown at login says): 1:18D2 is called, the */
        /* items go back to numbers and the room is left */
        remake_player_record();
        inventory_to_numbers();
        inventory2_to_numbers();
        advptr->advrroom = -1;
        btupmt(usrnum, 0);
        if (usaptr->ansifl & ANSON) {
          prfmsg(SCREEN1);
        } else {
          prfmsg(SCREEN2);
        }
        outprf(usrnum);
        usrptr->substt = 1;
        return (1);
      } else {
        /* a record held in memory is written back to the */
        /* player file */
        if (advptr->flags & INSMEM) {
          advptr->flags &= ~INSMEM;
          advptr->qikkie = 0;
          inventory_to_numbers();
          inventory2_to_numbers();
          if (!obtbtv(NULL, usaptr->userid, 0, 5)) {
            catastro("DAWNEXIT ERROR");
          }
          updbtv(advptr);
        }
        setmem(advptr, sizeof(struct advent), 0);
        advptr->advrroom = -1;
        btupmt(usrnum, 0);
        if (usaptr->ansifl & ANSON) {
          prfmsg(SCREEN1);
        } else {
          prfmsg(SCREEN2);
        }
        outprf(usrnum);
        usrptr->substt = 1;
        return (1);
      }
    } else {
      /* typed at the menu: leaving the module */
      /* a quick action in progress (qikkie) holds the user */
      if (advptr->qikkie > 0) {
        prfmsg(UNESECE);
        outprf(usrnum);
        return (1);
      }
      if (advptr->ghost == 1) {
        remake_player_record();
      }
      advlptr = &advrrms[advptr->pgproom];
      /* the others in the room see the player vanish */
      if (advptr->advrroom != -1) {
        leave_room_with_message(advptr, "vanished!");
        advptr->advrroom = -1;
      }
      /* a record held in memory is written back to the file */
      if (advptr->flags & INSMEM) {
        advptr->flags &= ~INSMEM;
        advptr->qikkie = 0;
        inventory_to_numbers();
        inventory2_to_numbers();
        if (!obtbtv(NULL, usaptr->userid, 0, 5)) {
          catastro("DAWNEXIT ERROR");
        }
        updbtv(advptr);
      }
      /* the record is cleared and the user's prompt put back */
      setmem(advptr, sizeof(struct advent), 0);
      advptr->advrroom = -1;
      btupmt(usrnum, 0);
      btupbc(usrnum, 20);
      return (0);
    }
  }
  switch (usrptr->substt) {
    case 0:
      /* the opening screen */
      btuxnf(usrnum, 0, 19);
      btupbc(usrnum, 0);
      if (usaptr->ansifl & ANSON) {
        prfmsg(SCREEN1);
      } else {
        prfmsg(SCREEN2);
      }
      outprf(usrnum);
      usrptr->substt = 1;
      break;
    case 1:
      /* the menu choice: 1 story, 2 help, 3 and 4 enter the game, */
      /* 5 and 6 lists */
      if (margc && sameas(margv[0], "1")) {
        prfmsg(LSSN1);
        outprf(usrnum);
        usrptr->substt = 3;
      } else if (margc && sameas(margv[0], "2")) {
        prfmsg(LSSN);
        outprf(usrnum);
        usrptr->substt = 25;
      } else if (margc && sameas(margv[0], "3")) {
        /* a saved character is loaded and put in its room */
        if (load_character_record()) {
          btupmt(usrnum, '>');
          inventory_to_pointers();
          inventory2_to_pointers();
          advptr->flags |= INSMEM;
          if (advptr->ghost == 1) {
            advptr->pgproom = 1;
          }
          if (advptr->pgproom <= 0) {
            advptr->pgproom = 3;
          }
          enter_room(advptr->pgproom, advptr, "entered the Forbidden Lands.");
          advptr->help_state = 0;
          btuxnf(usrnum, 0, 19);
          btupbc(usrnum, 0);
          prfmsg(CREDA, advptr->secnam);
          outprf(usrnum);
          usrptr->substt = 23;
        } else {
          /* none yet: go on to the character creation */
          prfmsg(CHARGEN);
          outprf(usrnum);
          usrptr->substt = 5;
        }
      } else if (margc && sameas(margv[0], "4")) {
        /* as 3, but a dead character is told so */
        if (load_character_record()) {
          btupmt(usrnum, '>');
          inventory_to_pointers();
          inventory2_to_pointers();
          advptr->flags |= INSMEM;
          if (advptr->ghost == 1) {
            advptr->pgproom = 1;
          }
          if (advptr->pgproom <= 0) {
            advptr->pgproom = 3;
          }
          enter_room(advptr->pgproom, advptr, "entered the Forbidden Lands.");
          advptr->help_state = 0;
          btuxnf(usrnum, 0, 19);
          btupbc(usrnum, 0);
          prfmsg(CREDA, advptr->secnam);
          if (advptr->ghost == 1) {
            prfmsg(LIMBO);
          }
          outprf(usrnum);
          usrptr->substt = 23;
        } else {
          if (usaptr->ansifl & ANSON) {
            prfmsg(SCREEN1);
          } else {
            prfmsg(SCREEN2);
          }
          outprf(usrnum);
          break;
        }
      } else if (margc && sameas(margv[0], "5")) {
        /* list the players now in the game */
        list_players_in_game();
        usrptr->substt = 1;
      } else if (margc && sameas(margv[0], "6")) {
        show_best_player();
        usrptr->substt = 1;
      } else {
        if (usaptr->ansifl & ANSON) {
          prfmsg(SCREEN1);
        } else {
          prfmsg(SCREEN2);
        }
        outprf(usrnum);
      }
      break;
    case 2:
      /* the story, page 1 */
      prfmsg(LSSN1);
      outprf(usrnum);
      usrptr->substt = 3;
      break;
    case 3:
      /* the story, page 2 */
      prfmsg(LSSN2);
      outprf(usrnum);
      usrptr->substt = 4;
      break;
    case 4:
      /* the story, page 3, then back to the menu */
      prfmsg(LSSN3);
      outprf(usrnum);
      usrptr->substt = 1;
      break;
    case 5:
      /* a new character: its record is filled in with the start */
      /* values and the player is asked for a name */
      fill_new_player_record(advptr);
      insbtv(advptr);
      advptr->ghost = 0;
      prfmsg(usrptr->substt = GETNAME);
      btumil(usrnum, 15);
      outprf(usrnum);
      break;
    case GETNAME:
      /* the player types the character's name */
      check_typed_name(0);
      outprf(usrnum);
      break;
    case ISITOK:
      /* "is the name all right?"; an empty line asks again */
      if (!margc) {
        prfmsg(usrptr->substt = ISITOK, advptr->secnam);
        outprf(usrnum);
        break;
      }
      /* a yes: a name already on the file is refused (55, query equal) */
      if (answer_is_yes()) {
        if (qrybtv(advptr->secnam, 1, 55)) {
          prfmsg(usrptr->substt = GETNAME);
          outprf(usrnum);
          break;
        }
        prfmsg(usrptr->substt = GETHOME);
        outprf(usrnum);
        break;
      }
      prfmsg(usrptr->substt = GETNAME);
      outprf(usrnum);
      break;
    case GETHOME:
      /* the home land, then the abilities and the school */
      choose_home_area();
      outprf(usrnum);
      break;
    case ADDPTS:
      /* the ability points are spent */
      spend_ability_points();
      outprf(usrnum);
      break;
    case GETCLSS:
      /* the class (school) is chosen; the record is now in memory */
      choose_character_class();
      outprf(usrnum);
      advptr->flags |= INSMEM;
      break;
    case 12:
      /* the character is complete: enter the game */
      btupmt(usrnum, '>');
      enter_room_dark_by_class(2, advptr, "landed on the Islands of Dawn");
      btumil(usrnum, 127);
      advptr->flags |= INSMEM;
      getbtv(NULL, usaptr->userid, 0, 5);
      updbtv(advptr);
      set_area_from_room();
      /* a user who is invisible to the others (the kernel's INVISB */
      /* flag) gets the record's flag bit 0x10 (the character is */
      /* hidden too) */
      if (usrptr->flags & INVISB) {
        advptr->flags |= 16;
      }
      usrptr->substt = 23;
      break;
    case 23:
      /* playing: the command interpreter (it prints its own reply) */
      game_input_routine();
      break;
    case 24:
      /* the help pages of the islands */
      prfmsg(HLPISLE);
      outprf(usrnum);
      usrptr->substt = 25;
      break;
    case 25:
      if (answer_is_exit()) {
        /* the help is finished: the player leaves the module */
        btupmt(usrnum, 0);
        btupbc(usrnum, 20);
        return (0);
      }
      show_help_page();
      break;
  }
  return (1);
}

/*
1:11EA  Fills a player record with the values of a new character.  The
record is cleared first; then the account's user-id is copied in (+0x00),
and the character name (+0x1E) and the text at +0x3C are the placeholder
"abcdef" until the player chooses a name.  Level 1 with 1 hit point, no
spell points, no gold or experience, armour class 10, every ability 9,
the first place, class, alignment, age and armour, the food level 180
(food) and the area 11 (area); every other counter and state word is
set to zero.  The sex is taken from the account: male (index 1, no flag)
or female (index 2, the flag bit 1 set in flags).
Called by the input routine in state 5.
*/
/* Set the starting attributes for a new character. */
STATIC void fill_new_player_record(/* fill in the record of a new character*/
                                   struct advent* adv) /*   the record, of
                                                          channel adv->station*/
{
  int qik;  /* quick action state */

  /* the account of the channel that the record belongs to */
  qik = adv->station;
  usaptr = uacoff(qik);
  setmem(adv, sizeof(struct advent), 0);
  strcpy(adv->uidnam, usaptr->userid);
  strcpy(adv->secnam, "abcdef");
  strcpy(adv->uidcopy, "abcdef");
  /* in no room */
  adv->advrroom = -1;
  /* level 1 */
  adv->level = 1;
  /* one hit point (hitpts), maximum and saved maximum too */
  adv->hitpts = 1;
  adv->hitmax = 1;
  adv->hitsav = 1;
  /* no spell points */
  adv->spts = 0;
  adv->sptmax = 0;
  /* no gold carried (gold) */
  adv->gold = 0;
  /* armour class 10 */
  adv->AC = 10;
  /* (experience points? exp) */
  adv->exp = 0;
  adv->unk_0x1A6 = 0;
  /* the six ability scores start at 9 (str to con) */
  adv->str = 9;
  adv->dex = 9;
  adv->iq = 9;
  adv->wis = 9;
  adv->cha = 9;
  adv->con = 9;
  /* word, 1 in a new record */
  adv->unk_0x8C = 1;
  /* no monster being fought */
  adv->monnum = 0;
  /* the age counter */
  adv->agectr = 0;
  adv->missile = 0;
  /* the youngest age (index of the age names) */
  adv->age = 1;
  /* alignment index 1 */
  adv->align = 1;
  /* place-name index 1 (the first land) */
  adv->hometown = 1;
  /* class index 1 */
  adv->class = 1;
  /* armour index 1 */
  adv->armor = 1;
  adv->helm = 0;
  /* nothing wielded or worn */
  adv->weapon = 0;
  adv->shield = 0;
  adv->glove = 0;
  /* nothing carried */
  adv->nploots = 0;
  adv->minhit = 0;
  adv->score = 0;
  adv->maxhit = 0;
  adv->roll = 0;
  adv->god = 0;
  /* not dead (ghost) */
  adv->ghost = 0;
  adv->statpts = 0;
  adv->blows = 0;
  adv->cloak = 0;
  adv->mood2 = 0;
  adv->mood1 = 0;
  adv->stammax = 0;
  adv->wtmax = 0;
  adv->keyroom = 0;
  /* no quick action in progress */
  adv->qikkie = 0;
  adv->help_state = 0;
  /* a full stomach (food) */
  adv->food = 180;
  adv->stone = 0;
  adv->blind = 0;
  adv->stamina = 0;
  adv->toll = 0;
  adv->resting = 0;
  adv->reflect = 0;
  adv->poison = 0;
  adv->bracelet = 0;
  adv->neck = 0;
  adv->unk_0x1F8 = 0;
  adv->magicwep = 0;
  adv->wepcnt = 0;
  adv->wepkind = 0;
  adv->invtmr = 0;
  adv->fight_rank = 0;
  adv->archery_rank = 0;
  adv->martial_rank = 0;
  adv->thief_rank = 0;
  adv->wizard_rank = 0;
  adv->priest_rank = 0;
  adv->psionic_rank = 0;
  adv->night = 0;
  adv->drunk = 0;
  adv->torch = 0;
  adv->lantern = 0;
  adv->feather = 0;
  adv->infratmr = 0;
  adv->queststep = 0;
  adv->questgive = 0;
  adv->broken = 0;
  adv->destroyed = 0;
  adv->strbon = 0;
  adv->dexbon = 0;
  /* area 11 (index of the area names, area) */
  adv->area = 11;
  adv->station = qik;
  adv->flags = (usaptr->sex == 'M' ? 0 : FEMME);
  if (usaptr->sex == 'M') {
    adv->sex = 1;
  } else {
    adv->sex = 2;
  }
}

/*
The player record is saved with its items as item numbers and held in
memory with them as far pointers into the item table.  These four
routines convert the current player's two lists of items (the carried
items, counted by nploots, and the locker, counted by nlocker): numbers
from pointers (a pointer difference over the 32-byte items) and pointers
back from numbers.
*/

/*
1:160F  Turns the carried items of the current player (the first list,
nploots of them in gploots) from pointers into item numbers, ready to be
saved.
*/
/* Replace pack pointers with item numbers for storage. */
STATIC void inventory_to_numbers(void) {
  int i;

  for (i = 0; i < advptr->nploots; i++) {
    advptr->gploots[i] = (struct loot*)(advptr->gploots[i] - loots);
  }
}

/*
1:1663  The same for the second list, the current player's locker: the
count is nlocker and the item pointers are in locker.
*/
/* Convert the second inventory to stored item numbers. */
STATIC void inventory2_to_numbers(void) {
  int i;

  for (i = 0; i < advptr->nlocker; i++) {
    advptr->locker[i] = (struct loot*)(advptr->locker[i] - loots);
  }
}

/*
1:16B7  Turns the carried items of the current player (the first list)
back from item numbers into pointers to the item table.
*/
/* Resolve stored item numbers to live pack entries. */
STATIC void inventory_to_pointers(void) {
  int i;

  for (i = 0; i < advptr->nploots; i++) {
    advptr->gploots[i] = &loots[(int)(advptr->gploots[i])];
  }
}

/*
1:16FC  The same for the second list: the locker's items are turned back
from numbers into pointers.
*/
/* Restore pointers in the second inventory. */
STATIC void inventory2_to_pointers(void) {
  int i;

  for (i = 0; i < advptr->nlocker; i++) {
    advptr->locker[i] = &loots[(int)(advptr->locker[i])];
  }
}

/*
1:1741  The hang-up routine of the module block (lost carrier): takes the
player out of the room and saves the record.  The record of the channel and
the room of its second room number are looked up.  A player still in a room
leaves it with the message "imploded!", no monster being fought.  A record
whose items are held as pointers (the INSMEM flag) is put in saveable form:
the flag and the quick action are cleared, both lists of carried items go
back to item numbers and the record is written to the player file.  At the
end the record is cleared and marked "not in a room".
*/
/* Clean up a character after a lost connection. */
STATIC void dawn_hangup(void) {
  /* the user's record and the room of the second room number */
  advptr = &advarr[usrnum];
  advlptr = &advrrms[advptr->pgproom];
  if (advptr->advrroom != -1) {
    /* still in a room: leave it, no monster being fought */
    leave_room_with_message(advptr, "imploded!");
    advptr->advrroom = -1;
    advptr->monnum = 0;
  }
  if (advptr->flags & INSMEM) {
    /* save the record: the items as numbers, no quick action */
    advptr->flags &= ~INSMEM;
    advptr->qikkie = 0;
    inventory_to_numbers();
    inventory2_to_numbers();
    setbtv(vbb);
    if (!obtbtv(NULL, usaptr->userid, 0, 5)) {
      catastro("DAWNHUP ERROR");
    }
    updbtv(advptr);
  }
  /* clear the record and mark it as not in a room */
  setmem(advptr, sizeof(struct advent), 0);
  advptr->advrroom = -1;
}

/*
1:185F  The account-deletion routine of the module block: deletes the
player record that belongs to the deleted user-id.
*/
/* Remove the character belonging to the deleted account. */
STATIC void dawn_delete_account(char* userid) {
  setbtv(vbb);
  if (obtbtv(NULL, userid, 0, 5)) {
    delbtv();
  }
}

/*
1:189A  The shut-down routine of the module block: closes the player file
and the two message files.
*/
/* Close the files and free game storage at shutdown. */
STATIC void dawn_shutdown(void) {
  clsbtv(vbb);
  clsmsg(vmb);
  clsmsg(vlmb);
}

/*
1:18D2  Makes the current player's record over: the flag that says the
items are held as pointers is cleared, the character name is reset to
"abcdef", the record is read again from the player file and written back,
and the record is cleared.
*/
/* Rebuild the character record for a fresh start. */
STATIC void remake_player_record(void) {
  advptr = &advarr[usrnum];
  setbtv(vbb);
  if (advptr->flags & INSMEM) {
    advptr->flags &= ~INSMEM;
  }
  strcpy(advptr->secnam, "abcdef");
  getbtv(NULL, usaptr->userid, 0, 5);
  updbtv(advptr);
  setmem(advptr, sizeof(struct advent), 0);
}

/*
1:1985  True when the user typed a single short word: the first argument is
not longer than one character and there is no second argument.
*/
/* Test for a single short input token. */
STATIC int is_one_short_word(void) {
  if (strlen(margv[0]) > 1 || margc > 1) {
    return (0);
  }
  return (1);
}

/*
1:19BD  True when the user typed "exit" or a word that starts with X.
*/
/* Recognize a request to leave the dialogue. */
STATIC int answer_is_exit(void) {
  if (sameas(margv[0], "exit") || toupper(*margv[0]) == 'X') {
    return (1);
  }
  return (0);
}

/*
1:1A06  The help menu: a question mark shows the list of topics; one typed
character 1 to 6 shows that page of help (the story, the lands, the
classes, the skills, the quests, the hints) and leaves the user in state 25;
a longer answer shows the list of topics again.  (The input routine tests
for x and exit with 1:19BD before it calls this routine, so the x and X
cases that go back to the opening menu, state 1, are not reached from
there.)
*/
/* Display the help page. */
STATIC void show_help_page(void) {
  /* a question mark: the list of topics */
  if (*margv[0] == '?') {
    prfmsg(LSSN);
    outprf(usrnum);
  } else if (is_one_short_word()) {
    /* one character: the topic's page, state 25 stays */
    switch (*margv[0]) {
      case '1':
        prfmsg(LSSN1);
        outprf(usrnum);
        usrptr->substt = 25;
        break;
      case '2':
        /* the lands */
        prfmsg(HLANDS);
        outprf(usrnum);
        usrptr->substt = 25;
        break;
      case '3':
        prfmsg(HCLASS);
        outprf(usrnum);
        usrptr->substt = 25;
        break;
      case '4':
        /* the skills */
        prfmsg(HSKILL);
        outprf(usrnum);
        usrptr->substt = 25;
        break;
      case '5':
        prfmsg(HQUEST);
        outprf(usrnum);
        usrptr->substt = 25;
        break;
      case '6':
        /* the hints */
        prfmsg(HHINTS);
        outprf(usrnum);
        usrptr->substt = 25;
        break;
      case 'x':
        /* back to the opening menu, in colour or without */
        if (usaptr->ansifl & ANSON) {
          prfmsg(SCREEN1);
        } else {
          prfmsg(SCREEN2);
        }
        outprf(usrnum);
        usrptr->substt = 1;
        break;
      case 'X':
        if (usaptr->ansifl & ANSON) {
          prfmsg(SCREEN1);
        } else {
          prfmsg(SCREEN2);
        }
        outprf(usrnum);
        usrptr->substt = 1;
        break;
      default:
        /* no such topic: the list again */
        prfmsg(LSSN);
        outprf(usrnum);
        usrptr->substt = 25;
        break;
    }
  } else {
    /* more than one short word: back to the opening menu */
    if (usaptr->ansifl & ANSON) {
      prfmsg(SCREEN1);
    } else {
      prfmsg(SCREEN2);
    }
    outprf(usrnum);
    usrptr->substt = 1;
  }
}

/*
1:1B40  Finds the best player of the game and tells the user: every record
in the player file is read in turn; one whose word score is higher than
the best so far becomes the best (its user-id, the key at +0x00, is copied
to +0x3C and kept in top_holder).  Then "<user-id> is the Best Player of
the game!" is shown.
*/
/* Display the best player. */
STATIC void show_best_player(void) {
  int i;

  setbtv(vbb);
  advptr = advarr;
  for (i = 0; i < nterms; i++) {
    if (qrybtv(NULL, 0, 62)) {
      gabbtv(NULL, absbtv(), 0);
      if (advarr[i].score > top_value) {
        top_value = advarr[i].score;
        strcpy(advarr[i].uidcopy, advarr[i].uidnam);
        strcpy(top_holder, advarr[i].uidnam);
      }
    }
  }
  prf("   %s is the Best Player of the game!\r", top_holder);
  outprf(usrnum);
}

/*
1:1C20  The same search without the message (called at start-up): the best
player's word score becomes the best value and the user-id is kept in
top_holder.
*/
/* Look up best player. */
STATIC void find_best_player(void) {
  int i;

  setbtv(vbb);
  advptr = advarr;
  for (i = 0; i < nterms; i++) {
    if (qrybtv(NULL, 0, 62)) {
      gabbtv(NULL, absbtv(), 0);
      if (advarr[i].score > top_value) {
        top_value = advarr[i].score;
        strcpy(top_holder, advarr[i].uidnam);
      }
    }
    advptr++;
  }
}

/*
1:1CC2  The activation-code check (called by the input routine, whose
result switches the game from demo to registered mode).  Compares the
activation code the sysop entered in the module's text options (CPTDCODE)
with the code that belongs to this system's registration number (bturno).
Returns 1 when they are the same, 0 when they are not.
*/
/* Determine whether the module is registered. */
STATIC int check_activation_code(void) {
  char* entered;  /* supplied input */
  char* expected;  /* expected result */
  unsigned long regno;  /* registration number */
  unsigned long code;  /* registration text */

  /* the code entered in the text options, and the registration number */
  entered = stgopt(CPTDCODE);
  regno = atol(bturno);
  /* the code that belongs to the registration number */
  code = (unsigned long)((regno * 0.01 * 8.0f - 373567.0f) * 7.0f - 75823493.0 +
                         935.0f);
  code = code * code / 3L + 3725512L;
  /* bring the number into the range of a displayed code */
  if (code < 10000000L) {
    code = code + 10000000L;
  }
  if (code > 99999999L) {
    code /= 10L;
  }
  if (code > 99999999L) {
    code /= 10L;
  }
  expected = l2as(code);
  return (sameas(entered, expected) ? 1 : 0);
}

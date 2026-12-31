/***************************************************************************
 *                                                                         *
 *   DAWNCOMM.C                                                            *
 *                                                                         *
 *   The Islands of Dawn: the game commands.  The movement commands, the   *
 *   look and examine routine, the inventory, the character sheet, the     *
 *   commands that take, give, drop, wear and ready things, the talking    *
 *   commands, the in-game help, and the table that names the routine of   *
 *   each command word.  The module's input routine ends in a function at  *
 *   the end of the file, which looks the typed word up in the table.      *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "dawn.h"
#include "cptdtxt.h"
#include "cptdrms.h"

/*
The file's own functions that no other file calls.  The command table
(at the end of the file, 15:0000) names most of them.
*/
STATIC void walk_north(void);
STATIC void walk_south(void);
STATIC void walk_east(void);
STATIC void walk_west(void);
STATIC void walk_up(void);
STATIC void walk_down(void);
STATIC void walk_to_room(int where, char* clrpge, char* filpge);
STATIC void pass_toll_gate(void);
STATIC void statistics_with_spell_points(void);
STATIC void statistics_no_spell_points(void);
STATIC void report_food_level(void);
STATIC void say_command(void);
STATIC void whisper_command(void);
STATIC void yell_command(void);
STATIC void sysop_restore_command(void);
STATIC void read_command(void);
STATIC void show_reading_question(void);
STATIC void give_gold_command(void);
STATIC void give_gold_to_player(int cnt, int who);
STATIC void ready_item_command(void);
STATIC void ready_special_weapon(void);
STATIC void disarm_command(void);
STATIC void remove_command(void);
STATIC void help_general_topics(void);
STATIC void help_bank_move_topics(void);
STATIC void help_command_word_topics(void);
STATIC void help_spell_topics(void);
STATIC void help_places_stats_topics(void);
STATIC void help_misc_topics_sysop(void);
STATIC void count_command(void);
STATIC void get_command(void);
STATIC void put_command(void);
STATIC void drop_command(void);
STATIC void drop_item_unless_worn(void);
STATIC void put_item_in_locker(void);
STATIC void put_unworn_item_in_locker(void);
STATIC void take_item_from_room(char* word);
STATIC void take_item_from_locker(char* word);
STATIC void search_corpse(void);
STATIC void search_command(void);
STATIC void open_command(void);
STATIC void show_activation_code(void);
STATIC struct sayer* find_command_entry(char* typed, struct sayer* table,
                                        int entries);
STATIC int run_typed_command(void);

/*
The command table, filled in after the last function (its command words
are the last literals of the file).  It is declared here as a tentative
definition, so that the code knows it lies in the file's own data segment
(the binary search 4:9262 gets its address with `push ds`).
*/
struct sayer theword[72];  /* command word */

/*
4:0000  The word for "her" or "his": "her" for a female player, "his"
for a male one.
*/
/* Choose between her or his for the character. */
char* word_her_or_his(struct advent* plr) /* "her" or "his" for the player */
{
  /* the flags word, flags, bit 1 FEMME */
  return ((plr->flags & FEMME) ? "her" : "his");
}

/*
4:0028  The word for "her" or "him": "her" for a female player, "him" for
a male one.
*/
/* Choose between her or him for the character. */
char* word_her_or_him(struct advent* plr) /* "her" or "him" for the player */
{
  /* the flags word, flags, bit 1 FEMME */
  return ((plr->flags & FEMME) ? "her" : "him");
}

/*
4:0050  The word for "She" or "He": "She" for a female player, "He" for a
male one.
*/
/* Choose between she or he for the character. */
char* word_she_or_he(struct advent* plr) /* "She" or "He" for the player */
{
  /* the flags word, flags, bit 1 FEMME */
  return ((plr->flags & FEMME) ? "She" : "He");
}

/*
4:0078  The north command: walks to the room north of the current one.
*/
/* Try the north exit from the current room. */
STATIC void walk_north(void) /* walk north                           */
{
  walk_to_room(advlptr->north, "went north", "entered from the south");
}

/*
4:009D  The south command: walks to the room south of the current one.
*/
/* Try the south exit from the current room. */
STATIC void walk_south(void) /* walk south                           */
{
  walk_to_room(advlptr->south, "went south", "entered from the north");
}

/*
4:00C3  The east command: walks to the room east of the current one.
*/
/* Try the east exit from the current room. */
STATIC void walk_east(void) /* walk east                            */
{
  walk_to_room(advlptr->east, "went east", "entered from the west");
}

/*
4:00E9  The west command: walks to the room west of the current one.
*/
/* Try the west exit from the current room. */
STATIC void walk_west(void) /* walk west                            */
{
  walk_to_room(advlptr->west, "went west", "entered from the east");
}

/*
4:010F  The up command: walks to the room above the current one.
*/
/* Try the up exit from the current room. */
STATIC void walk_up(void) /* walk up                              */
{
  walk_to_room(advlptr->up, "went up", "entered from below");
}

/*
4:0135  The down command: walks to the room below the current one.
*/
/* Try the down exit from the current room. */
STATIC void walk_down(void) /* walk down                            */
{
  walk_to_room(advlptr->down, "went down", "entered from above");
}

/*
4:015B  The common walk: every direction command (north, south, east,
west, up, down) calls this with the room number in that direction and
the two lines to show the other players (what the room being left is
told, what the room being entered is told).  It rolls a dice from 1 to
101 (a) and one from 1 to 5 (b), points the room pointer at the room
walked to, selects the text file and calls the area set-up 4:1377.  Then
it works through the things that stop a walk, in the order they are
tested: dead (ghost), turned to stone (stone), stunned (stuntmr), asleep
(sleeptmr), no endurance left (stamina), then the room numbers -1 (no way),
-2 (a locked door) and -3 (water).  The numbers -4 to -6 are the three
steps down the shafts to rooms 618, 617 and 616; any other number outside
1 to 650 sends the player to room 2.  Then come the locked gates (night,
rooms 26, 37, 20 and 5), the two demo limits (rooms 94 to 113 and 106 to
111 are for registered games only), a game operator (class 6)
who just walks, the drunk stagger (drunk over 1 and a over 50), the
dragon of room 370, the two doors handled by 4:1569, the falls (a
player floating, feather, lands softly, any other loses hit points; the
three shaft rooms 619 to 616 too), and at last the plain walk, which
costs 2 endurance points when the weight carried (weight) is over 3/4
of the limit (wtmax).
*/
/* Move the player into the destination room. */
STATIC void walk_to_room(
    int where,    /* the room number in the direction walked   */
    char* clrpge, /* what the room being left is told          */
    char* filpge) /* what the room being entered is told       */
{
  /* the dice: a decides the drunk stagger, b which text of it */
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 5);

  malptr = &advrrms[where]; /* the room walked to           */
  setmbk(vmb);
  set_area_from_room();

  /* the things that stop a walk, in the order they are tested */
  if (advptr->ghost == 1) {
    /* dead: must be reborn first */
    prfmsg(RBORN);
    outprf(usrnum);
  } else if (advptr->stone > 0) {
    /* turned to stone */
    prfmsg(NWLK);
    outprf(usrnum);
  } else if (advptr->stuntmr > 0) {
    /* stunned */
    prfmsg(OUTOFIT);
    outprf(usrnum);
  } else if (advptr->sleeptmr > 0) {
    /* asleep */
    prfmsg(SLEEP);
    outprf(usrnum);
  } else if (advptr->stamina == 0) {
    /* no endurance left */
    prfmsg(NOENDUR);
    outprf(usrnum);
  } else if (where == -1) {
    /* no way that way */
    prfmsg(NWAY);
    outprf(usrnum);
  } else if (where == -2) {
    /* a locked door */
    prfmsg(DLOCKD);
    outprf(usrnum);
  } else if (where == -3) {
    /* water: "you would drown" */
    prfmsg(UDROWN);
    outprf(usrnum);
  } else if (where == -4) {
    /* the way down a shaft: room 618, a fall of 100 hit points */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(618, advptr, filpge);
    if (advptr->feather > 0) {
      /* floating (feather): lands softly */
      prfmsg(UWFLOT);
      outprf(usrnum);
    } else {
      advptr->hitpts -= 100;
      prfmsg(FALL100);
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
      outprf(usrnum);
      revive_or_ghost_player(advptr);
    }
  } else if (where == -5) {
    /* the way down a shaft: room 617, a fall of 100 hit points */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(617, advptr, filpge);
    if (advptr->feather > 0) {
      /* floating (feather): lands softly */
      prfmsg(UWFLOT);
      outprf(usrnum);
    } else {
      advptr->hitpts -= 100;
      prfmsg(FALL100);
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
      outprf(usrnum);
      revive_or_ghost_player(advptr);
    }
  } else if (where == -6) {
    /* the way down a shaft: room 616, a fall of 100 hit points */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(616, advptr, filpge);
    if (advptr->feather > 0) {
      /* floating (feather): lands softly */
      prfmsg(UWFLOT);
      outprf(usrnum);
    } else {
      advptr->hitpts -= 100;
      prfmsg(FALL100);
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
      outprf(usrnum);
      revive_or_ghost_player(advptr);
    }
  } else if (where > 650 || where < -6 || where == 0) {
    /* no real room that way: the player is sent to room 2 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(2, advptr, filpge);
  } else if (advptr->night == 1 &&
             (advptr->advrroom == 26 || advptr->advrroom == 37 ||
              advptr->advrroom == 20 || advptr->advrroom == 5)) {
    /* the gates (night is 1) of four rooms are locked */
    if (where == 27 || where == 4 || where == 33 || where == 43) {
      prfmsg(LKGATE);
      outprf(usrnum);
    } else {
      leave_room_with_message(advptr, clrpge);
      enter_room_dark_by_class(where, advptr, filpge);
    }
  } else if (advptr->advrroom == 94 && where == 113 && is_registered == 0) {
    /* the demo limit: the way from room 94 to room 113 is for
       registered games only */
    prf("Sorry, only registered games allow you to enter here.\r");
    outprf(usrnum);
  } else if (advptr->advrroom == 106 && where == 111 && is_registered == 0) {
    /* the demo limit: the bridge from room 106 to room 111 is for
       registered games only */
    prf("Sorry, only registered games allow you to cross this "
        "bridge.\r");
    outprf(usrnum);
  } else if (advptr->class == 6) {
    /* a game operator (class 6) just walks */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(where, advptr, filpge);
  } else if (advptr->drunk > 1 && a > 50) {
    /* the drunk stagger (drunk): one of four texts for the player
       and the same for the others in the room */
    if (b == 1) {
      prfmsg(DRUNK1);
      outprf(usrnum);
      prfmsg(DRUNK1A, advptr->tempnam);
    } else if (b == 2) {
      prfmsg(DRUNK2);
      outprf(usrnum);
      prfmsg(DRUNK2A, advptr->tempnam);
    } else if (b == 3) {
      prfmsg(DRUNK3);
      outprf(usrnum);
      prfmsg(DRUNK3A, advptr->tempnam);
    } else {
      prfmsg(DRUNK4);
      outprf(usrnum);
      prfmsg(DRUNK4A, advptr->tempnam);
    }
    send_to_my_room_others();
  } else if (advptr->advrroom == 370 && where == 468 &&
             advrrms[advptr->advrroom].nlcrps == 1) {
    /* the dragon of room 370 (the one monster there) blocks the way */
    prfmsg(DRGLEP);
    outprf(usrnum);
  } else if ((advptr->advrroom == 112 && where == 119) ||
             (advptr->advrroom == 171 && where == 172)) {
    /* the two doors with their own routine, 4:1569 */
    pass_toll_gate();
  } else if (advptr->advrroom == 94 && where == 113) {
    /* the fall from room 94 to 113 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(113, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FALL20);
      advptr->hitpts -= 20;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if (advptr->advrroom == 145 && where == 147) {
    /* the fall from room 145 to 147 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(147, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FALL50);
      advptr->hitpts -= 50;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if (advptr->advrroom == 248 && where == 245) {
    /* the fall from room 248 to 245 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(245, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FALL80);
      advptr->hitpts -= 80;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if (advptr->advrroom == 284 && where == 324) {
    /* the fall from room 284 to 324 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(324, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FALL100);
      advptr->hitpts -= 100;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if (advptr->advrroom == 324 && where == 325) {
    /* the fall from room 324 to 325 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(325, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FALL100);
      advptr->hitpts -= 100;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if (advptr->advrroom == 325 && where == 326) {
    /* the fall from room 325 to 326 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(326, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FALL100);
      advptr->hitpts -= 100;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if (advptr->advrroom == 332 && where == 336) {
    /* the fall from room 332 to 336 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(336, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FALL100);
      advptr->hitpts -= 100;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if (advptr->advrroom == 451 && where == 448) {
    /* the fall from room 451 to 448 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(448, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FAL1000);
      advptr->hitpts -= 1000;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if (advptr->advrroom == 487 && where == 488) {
    /* the fall from room 487 to 488 */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(488, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FAL1000);
      advptr->hitpts -= 1000;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else if ((advptr->advrroom == 619 && where == 618) ||
             (advptr->advrroom == 618 && where == 617) ||
             (advptr->advrroom == 617 && where == 616)) {
    /* the way down the three shafts, one room at a time */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(616, advptr, filpge);
    if (advptr->feather > 0) {
      prfmsg(UWFLOT);
    } else {
      prfmsg(FALL100);
      advptr->hitpts -= 100;
    }
    /* the extra points the player has (poison) fall away at each fall */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    if (advptr->hitpts < advptr->hitmax) {
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    revive_or_ghost_player(advptr);
  } else {
    /* the plain walk */
    leave_room_with_message(advptr, clrpge);
    enter_room_dark_by_class(where, advptr, filpge);
    /* a weight carried (weight) over 3/4 of the limit (wtmax)
       costs two points of endurance (stamina), at least 0 left */
    if (advptr->weight > advptr->wtmax * 0.75f) {
      advptr->stamina -= 2;
      if (advptr->stamina < 0) {
        advptr->stamina = 0;
      }
    }
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
      outprf(usrnum);
      revive_or_ghost_player(advptr);
    }
  }
}

/*
4:1377  Sets the area of the player's room.  The room number (advrroom)
is sorted into one of seven areas, and the number of the area is stored
in area of the player record (the index of the area names).  Rooms 2
to 100 are area 0, 28 to 31 area 1, 51 to 54 area 2, 70 to 116 and 144 to
151 area 3, 117 to 143 area 4, 152 to 183, 190 to 225 and 270 to 282
area 5; every other room (also the numbers below 2) is area 6.
*/
/* Set area from room. */
void set_area_from_room(void) {
  /* the numbers below 2 belong to no area */
  if (advptr->advrroom < 2) {
    advptr->area = 6;
  } else if (advptr->advrroom >= 2 && advptr->advrroom <= 100) {
    advptr->area = 0;
  } else if (advptr->advrroom >= 28 && advptr->advrroom <= 31) {
    advptr->area = 1;
  } else if (advptr->advrroom >= 51 && advptr->advrroom <= 54) {
    advptr->area = 2;
  } else if ((advptr->advrroom >= 70 && advptr->advrroom <= 116) ||
             (advptr->advrroom >= 144 && advptr->advrroom <= 151)) {
    advptr->area = 3;
  } else if (advptr->advrroom >= 117 && advptr->advrroom <= 143) {
    advptr->area = 4;
  } else if ((advptr->advrroom >= 152 && advptr->advrroom <= 183) ||
             (advptr->advrroom >= 190 && advptr->advrroom <= 225) ||
             (advptr->advrroom >= 270 && advptr->advrroom <= 282)) {
    advptr->area = 5;
  } else {
    advptr->area = 6;
  }
}

/*
4:1569  The two toll gates of the walk (called from 4:015B when room
112 is left for room 119 or room 171 for room 172).  The gate keeper asks
for a toll (1000 gold pieces at the first gate, 5000 at the second).  The
player may pass only when the toll flag (toll) holds the number of the
gate, 1 for the first and 2 for the second (set when the toll is paid);
then the flag is cleared and the player walks in.  With any other value
the gate keeper's demand is shown.
*/
/* Pass toll gate. */
STATIC void pass_toll_gate(void) {
  /* the first gate, room 112 to 119 */
  if (advptr->advrroom == 112) {
    if (advptr->toll != 1) {
      prfmsg(ZORN1);
      outprf(usrnum);
    } else {
      enter_room_dark_by_class(119, advptr, "entered from the south");
      advptr->toll = 0;
    }
  }

  /* the second gate, room 171 to 172 */
  if (advptr->advrroom == 171) {
    if (advptr->toll != 2) {
      prfmsg(AMOD1);
      outprf(usrnum);
    } else {
      enter_room_dark_by_class(172, advptr, "entered from the south");
      advptr->toll = 0;
    }
  }
}

/*
4:164D The statistics report ("check stats"): shows the character sheet.
A dead player or one turned to stone (stone) is only told so. The
classes 3, 4 and 7, which have spell points, get the sheet of 4:1707,
the others the sheet of 4:1AE6 (without the spell points). Then the
output is sent and the age class is brought up to date.
*/
/* Display the statistics screen. */
void show_statistics_screen(void) {
  /* dead (ghost is 1) */
  if (advptr->ghost == 1) {
    prfmsg(DEDSTA);
    outprf(usrnum);
  }
  /* turned to stone (stone) */
  else if (advptr->stone > 0) {
    prfmsg(STASTA);
    outprf(usrnum);
  }
  /* the classes with spell points */
  else if (advptr->class == 3 || advptr->class == 4 || advptr->class == 7) {
    statistics_with_spell_points();
    outprf(usrnum);
    update_player_age_class();
  } else {
    statistics_no_spell_points();
    outprf(usrnum);
    update_player_age_class();
  }
}

/*
4:1707 The character sheet of a class with spell points: the vital numbers
(message 36, with the six ability scores str to con and the two bonuses strbon
and dexbon, the weight carried (weight), the stamina (stamina), the weight
limit (wtmax), the hit point and spell point maximums, the level, and the names
of alignment, sex, class and place), then one line for each thing the character
wears or carries.
*/
/* Print statistics including the spell reserve. */
STATIC void statistics_with_spell_points(void) {
  /* the vital numbers first */
  setmbk(vmb);
  prfmsg(VITAL, advptr->str, advptr->strbon, advptr->dex, advptr->dexbon,
         advptr->iq, advptr->wis, advptr->cha, advptr->con, advptr->weight,
         advptr->stamina, advptr->wtmax, advptr->hitmax, advptr->sptmax,
         advptr->level, alines[advptr->align], sexx[advptr->sex],
         class_names[advptr->class], place_names[advptr->hometown]);

  /* the weapon (weapon) or, if there is none, the glove (glove) */
  if (advptr->weapon == -1 && advptr->glove == 0) {
    ;
  } else if (advptr->weapon > 0) {
    prfmsg(URARMD);
    prfmsg(advptr->wepdes);
    /* a broken weapon (broken is 1) */
    if (advptr->broken == 1) {
      prfmsg(DISBROK, wepons[advptr->weapon]);
    }
  } else if (advptr->glove > 0) {
    prfmsg(URWEARG);
    prfmsg(advptr->glovedes);
  } else {
    prfmsg(HNDARM);
  }

  /* the armour (armor) */
  if (advptr->armor != 0) {
    if (advptr->armor > 1) {
      prfmsg(URWERGS);
      prfmsg(advptr->armordes);
    } else {
      prfmsg(WRATUN);
    }
  }

  /* the other things worn, each with the line of its description */
  /* the first is the item at helm */
  if (advptr->helm > 0) {
    prfmsg(URWEARG);
    prfmsg(advptr->helmdes);
  }
  if (advptr->bracelet > 0) {
    prfmsg(URWEARG);
    prfmsg(advptr->bracedes);
  }
  /* the shield (shield) */
  if (advptr->shield > 0) {
    prfmsg(UHVRDY);
    prfmsg(advptr->shielddes);
  }
  /* the cloak (cloak) */
  if (advptr->cloak >= 1) {
    prfmsg(URWEARG);
    prfmsg(advptr->cloakdes);
  }
  /* the neck piece (neck) */
  if (advptr->neck > 0) {
    prfmsg(NEKWER);
    prfmsg(advptr->neckdes);
  }

  /* the light: a lit torch (torch) or lantern (lantern), then
     invisible if invtmr is over 1 */
  if (advptr->torch > 0) {
    prfmsg(LITTOR);
  }
  if (advptr->lantern > 0) {
    prfmsg(LITLAMP);
  }
  if (advptr->invtmr > 1) {
    prfmsg(DISINV);
  }
  prf("\r");
}

/*
4:1AE6  The character sheet of a class without spell points: the same as
4:1707 but the vital numbers (message 37) leave out the spell points, and
the last line says hidden (invtmr over 1) where 4:1707 says invisible.
*/
/* Print statistics for a character without spell points. */
STATIC void statistics_no_spell_points(void) {
  /* the vital numbers first */
  setmbk(vmb);
  prfmsg(VITAL1, advptr->str, advptr->strbon, advptr->dex, advptr->dexbon,
         advptr->iq, advptr->wis, advptr->cha, advptr->con, advptr->weight,
         advptr->stamina, advptr->wtmax, advptr->hitmax, advptr->level,
         alines[advptr->align], sexx[advptr->sex], class_names[advptr->class],
         place_names[advptr->hometown]);

  /* the weapon (weapon) or, if there is none, the glove (glove) */
  if (advptr->weapon == -1 && advptr->glove == 0) {
    ;
  } else if (advptr->weapon > 0) {
    prfmsg(URARMD);
    prfmsg(advptr->wepdes);
    /* a broken weapon (broken is 1) */
    if (advptr->broken == 1) {
      prfmsg(DISBROK, wepons[advptr->weapon]);
    }
  } else if (advptr->glove > 0) {
    prfmsg(URWEARG);
    prfmsg(advptr->glovedes);
  } else {
    prfmsg(HNDARM);
  }

  /* the armour (armor) */
  if (advptr->armor != 0) {
    if (advptr->armor > 1) {
      prfmsg(URWERGS);
      prfmsg(advptr->armordes);
    } else {
      prfmsg(WRATUN);
    }
  }

  /* the other things worn, each with the line of its description */
  /* the first is the item at helm */
  if (advptr->helm > 0) {
    prfmsg(URWEARG);
    prfmsg(advptr->helmdes);
  }
  if (advptr->bracelet > 0) {
    prfmsg(URWEARG);
    prfmsg(advptr->bracedes);
  }
  /* the shield (shield) */
  if (advptr->shield > 0) {
    prfmsg(UHVRDY);
    prfmsg(advptr->shielddes);
  }
  /* the cloak (cloak) */
  if (advptr->cloak >= 1) {
    prfmsg(URWEARG);
    prfmsg(advptr->cloakdes);
  }
  /* the neck piece (neck) */
  if (advptr->neck > 0) {
    prfmsg(NEKWER);
    prfmsg(advptr->neckdes);
  }

  /* the light: a lit torch (torch) or lantern (lantern), then
     hidden if invtmr is over 1 */
  if (advptr->torch > 0) {
    prfmsg(LITTOR);
  }
  if (advptr->lantern > 0) {
    prfmsg(LITLAMP);
  }
  if (advptr->invtmr > 1) {
    prfmsg(DINSHAD);
  }
  prf("\r");
}

/*
4:1EB6 The health report ("check health"): tells the caller the hit
points (and the spell points of the classes 3, 4 and 7), the endurance
(stamina of the limit stammax) and the hunger. A dead player or one turned
to stone is only told so. A poisoned player (poison over 0) loses the
points that the poison counter still holds, and the counter falls by one
at each call. Then the dead are given the chance to be revived and the
output is sent.
*/
/* Display the health report. */
void show_health_report(void) {
  /* dead (ghost is 1) */
  if (advptr->ghost == 1) {
    prfmsg(URDED);
  }
  /* turned to stone (stone) */
  else if (advptr->stone > 0) {
    prfmsg(URSTONE);
  } else {
    if (advptr->class == 3 || advptr->class == 4 || advptr->class == 7) {
      /* the spell casting classes: with the spell points */
      if (advptr->poison == 0) {
        prfmsg(URHELTH1, advptr->hitpts, advptr->hitmax, advptr->spts,
               advptr->sptmax);
        prfmsg(DENDUR1, advptr->stamina, advptr->stammax);
      } else {
        /* poisoned: the counter (poison) falls and is lost */
        advptr->poison--;
        advptr->hitpts -= advptr->poison;
        prfmsg(URHELTH2, advptr->hitpts, advptr->hitmax, advptr->spts,
               advptr->sptmax);
        prfmsg(DENDUR2, advptr->stamina, advptr->stammax);
      }
    } else {
      /* everyone else: the hit points only */
      if (advptr->poison == 0) {
        prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
        prfmsg(DENDUR1, advptr->stamina, advptr->stammax);
      } else {
        advptr->poison--;
        advptr->hitpts -= advptr->poison;
        prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
        prfmsg(DENDUR2, advptr->stamina, advptr->stammax);
      }
    }
    report_food_level();
  }
  revive_or_ghost_player(advptr);
  outprf(usrnum);
}

/*
4:2109  Tells the caller how hungry the character is: the food level
(food) counted down.
*/
/* Report food level. */
STATIC void report_food_level(void) {
  setmbk(vmb);

  /* more than 2: the days of food left are half the level */
  if (advptr->food > 2) {
    prfmsg(EATINM, advptr->food / 2);
  }
  /* exactly 2: soon starving */
  else if (advptr->food == 2) {
    prfmsg(SOONST);
  }
  /* less: starving now */
  else {
    prfmsg(NOWSTAV);
  }
}

/*
4:217D  The chat command (the word "/"): says a line to the others in
the room.
*/
/* Handle the say command. */
STATIC void say_command(void) {
  setmbk(vmb);

  /* nothing typed after the command word */
  if (margc == 1) {
    prfmsg(DUH);
    outprf(usrnum);
  }
  /* a player on the lowest privilege level (3) may not chat */
  else if (pfnlvl == 3) {
    prfmsg(CUSSIN);
    outprf(usrnum);
  }
  /* send the typed line to the caller, with his name (+0x5A) in front
     of it, and to the others in the room */
  else {
    btuxmt(usrnum, "!!!\r");
    prf("\r%s: ", advptr->tempnam);
    rstrin();
    prf("%s\r", margv[1]);
    send_to_my_room_others();
  }
}

/*
4:222F  The whisper command: tells one named player a line in private.
The first word after the command word names the player (a filler word
such as "to" is dropped first).
*/
/* Handle the whisper command. */
STATIC void whisper_command(void) {
  /* drop a filler word (such as "to") from the typed words */
  drop_filler_words();

  setmbk(vmb);

  /* the command word and fewer than two more words: no one to tell */
  if (margc < 3) {
    prfmsg(DUH);
    outprf(usrnum);
  }
  /* a player on the lowest privilege level (3) may not talk */
  else if (pfnlvl == 3) {
    prfmsg(CUSSIN);
    outprf(usrnum);
  }
  /* a player turned to stone (stone) */
  else if (advptr->stone > 0) {
    prfmsg(NOSTLK);
    outprf(usrnum);
  }
  /* the addressee is the word "Someone" (either spelling) */
  else if (sameas(margv[1], "Someone") || sameas(margv[1], "someone")) {
    prfmsg(TLKTOU);
    outprf(usrnum);
  } else {
    /* the named player is here: send him the line, with the
       speaker's character name (+0x1E) in front of it, then
       echo the marker line to the speaker */
    if (find_player_in_room(margv[1])) {
      rstrin();
      prf("\r%s whispers: %s\r", advptr->secnam, margv[2]);
      outprf(oadvtr->station);
      btuxmt(usrnum, "***\r");
    }
    /* no such player here */
    else {
      prfmsg(HENOTH);
      outprf(usrnum);
    }
  }
}

/*
4:2366  The yell command: shouts a line in capitals to the room and, with
no name, to the rooms next to it.
*/
/* Handle the yell command. */
STATIC void yell_command(void) {
  char* line; /* walks the typed line                 */

  setmbk(vmb);

  /* nothing typed after the command word */
  if (margc == 1) {
    prfmsg(YELHUH);
    outprf(usrnum);
  }
  /* a player on the lowest privilege level (3) may not talk */
  else if (pfnlvl == 3) {
    prfmsg(CUSSIN);
    outprf(usrnum);
  }
  /* a player turned to stone (stone) */
  else if (advptr->stone > 0) {
    prfmsg(NOSTLK);
    outprf(usrnum);
  } else {
    btuxmt(usrnum, "***\r");
    if (pfnlvl < 3) {
      /* tell the room: the caller's name (+0x5A), the command
         word used and the line in capitals */
      prf("\r%s %ss: ", advptr->tempnam, margv[0]);
      rstrin();
      for (line = margv[1]; *line != '\0'; line++) {
        *line = toupper(*line);
      }
      prf("%s!\r", margv[1]);
      send_to_my_room_others();
      /* tell the next rooms, without a name */
      prfmsg(DNRBY, margv[1]);
      send_to_next_rooms();
    }
  }
}

/*
4:24AA  The experience command: shows the experience points (exp) of
the caller.  The dead (ghost is 1) have none.  A poisoned player
(poison above 0) also loses hit points for the poison, which counts
down, and may die of it.
*/
/* Display the experience. */
void show_experience(void) {
  /* the dead have no experience */
  if (advptr->ghost == 1) {
    btuxmt(usrnum, "The dead have no experience.\r");
  } else {
    prfmsg(EXPER, l2as(advptr->exp));
    /* poisoned: the counter (poison) falls and is lost as hit
       points */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    /* the poison may have been fatal */
    revive_or_ghost_player(advptr);
  }
}

/*
4:2593  The sysop's restore command: sets a player back to full health
and a clean state.  Only a sysop (the sysop key) may use it.  The named
other player in the room, or the sysop himself when his own name is
typed, loses the dead, stone, poison, blindness and the other bad states
and gets full food, hit points and spell points.
*/
/* Handle the sysop restore command. */
STATIC void sysop_restore_command(void) {
  setmbk(vmb);

  /* only a sysop may use it */
  if (haskey(syskey)) {
    /* another player is named and is here, and is not the caller */
    if (margc >= 2 && find_player_in_room(margv[1]) &&
        !sameas(margv[1], advptr->secnam)) {
      prfmsg(NOWHTHY, oadvtr->tempnam);
      outprf(usrnum);
      /* not dead (ghost) */
      oadvtr->ghost = 0;
      /* well fed (the food level, food) */
      oadvtr->food = 120;
      /* not turned to stone (stone) */
      oadvtr->stone = 0;
      /* full hit points (the maximum from the saved maximum,
         hitsav) */
      oadvtr->hitmax = oadvtr->hitsav;
      oadvtr->hitpts = oadvtr->hitmax;
      /* not poisoned (poison) */
      oadvtr->poison = 0;
      /* not blind (blind) */
      oadvtr->blind = 0;
      /* a clean state (stuntmr) */
      oadvtr->stuntmr = 0;
      /* the age index (age) and its counter (agectr) */
      oadvtr->age = 3;
      oadvtr->agectr = 13000;
      /* full spell points (spts from the maximum) */
      oadvtr->spts = oadvtr->sptmax;
    }
    /* the sysop's own name is typed: restore the caller */
    else if (margc >= 2 && sameas(margv[1], advptr->secnam)) {
      prfmsg(NOWUHTY);
      outprf(usrnum);
      advptr->ghost = 0;
      advptr->food = 180;
      advptr->stone = 0;
      advptr->hitmax = advptr->hitsav;
      advptr->hitpts = advptr->hitmax;
      advptr->poison = 0;
      advptr->blind = 0;
      advptr->stuntmr = 0;
      advptr->spts = advptr->sptmax;
      advptr->age = 1;
      advptr->agectr = 1;
    }
    /* no such player here */
    else {
      prfmsg(HENOTH);
      outprf(usrnum);
    }
  }
  /* not a sysop */
  else {
    prfmsg(IDUNNO);
    outprf(usrnum);
  }
}

/*
4:28A9  The read command.  The dead, the stone and the blind cannot
read; in a dark room (no light, night is 1) nothing can be read, except
by a sysop.  In room 561 the runes can be read.  The spellbook shows the
room.  A readable item carried (flag READABL) is read and used up (its
weight, +0x14 of the item, is taken off the load, weight) and a
question is put (4:2B05); the same item lying here is described.
*/
/* Handle the read command. */
STATIC void read_command(void) {
  /* drop a filler word (such as "the") from the typed words */
  drop_article_words();

  setmbk(vmb);

  /* dead (ghost) */
  if (advptr->ghost == 1) {
    prfmsg(DEDREAD);
    outprf(usrnum);
  }
  /* turned to stone (stone) */
  else if (advptr->stone > 0) {
    prfmsg(STAREAD);
    outprf(usrnum);
  }
  /* blind (blind) */
  else if (advptr->blind > 0) {
    prfmsg(URBLND);
    outprf(usrnum);
  }
  /* no light (night is 1, no torch, no lantern, no
     other light infratmr) in a room above 38: too dark, but not for a
     sysop */
  else if (advptr->night == 1 && advptr->torch <= 0 && advptr->lantern <= 0 &&
           advptr->infratmr == 0 && advptr->advrroom > 38 && !haskey(syskey)) {
    btuxmt(usrnum, "It is too dark to see!\r");
  }
  /* room 561: the runes */
  else if (advptr->advrroom == 561 && sameas(margv[1], "runes")) {
    prfmsg(DRUNE);
    outprf(usrnum);
  }
  /* the word is not "spellbook" */
  else if (!sameas(margv[1], "spellbook")) {
    /* a carried item of that name */
    if ((lootptr = find_item_in_my_pack(margv[1])) != NULL) {
      if (lootptr->flags & READABL) {
        /* the item is used up and its weight (+0x14) taken
           off the load carried (weight) */
        remove_my_pack_item(lootno);
        advptr->weight -= lootptr->weight;
        if (advptr->weight < 0) {
          advptr->weight = 0;
        }
        show_reading_question();
      } else {
        prfmsg(READHUH);
        outprf(usrnum);
      }
    }
    /* an item of that name lying here */
    else if ((lootptr = find_item_here(margv[1])) != NULL) {
      if (lootptr->flags & READABL) {
        prfmsg(lootptr->lootdes);
        outprf(usrnum);
      } else {
        prfmsg(READHUH);
        outprf(usrnum);
      }
    }
    /* no such thing at hand */
    else {
      prfmsg(NOHVON);
      outprf(usrnum);
    }
  }
  /* the spellbook shows the room */
  else {
    look_command();
  }
}

/*
4:2B05  A question is put to the reader (see the read command): one of
six messages, chosen by a die of six.
*/
/* Display the reading question. */
STATIC void show_reading_question(void) {
  setmbk(vmb);

  switch (throw_dice(0, 6)) {
    case 0:
      prfmsg(QST1);
      break;
    case 1:
      prfmsg(QST2);
      break;
    case 2:
      prfmsg(QST3);
      break;
    case 3:
      prfmsg(QST4);
      break;
    case 4:
      prfmsg(QST5);
      break;
    default:
      prfmsg(QST6);
      break;
  }
  outprf(usrnum);
}

/*
4:2B7A  The give command, for gold: sorts out the two spellings ("give
10 gold to Name" and "give Name 10 gold") and refuses a statue or a dead
giver.
*/
/* Handle the give gold command. */
STATIC void give_gold_command(void) {
  /* drop a filler word (such as "the") from the typed words */
  drop_article_words();
  drop_given_word("pieces");

  setmbk(vmb);

  /* turned to stone (stone) */
  if (advptr->stone > 0) {
    prfmsg(STANOND);
    outprf(usrnum);
  }
  /* dead (ghost) */
  else if (advptr->ghost == 1) {
    prfmsg(DEDNOND);
    outprf(usrnum);
  }
  /* "give <amount> gold to <name>" */
  else if (margc == 5 && sameas(margv[2], "gold") && sameas(margv[3], "to")) {
    /* the receiver is the giver */
    if (sameas(margv[4], advptr->tempnam)) {
      prfmsg(NOCANOD);
      outprf(usrnum);
    } else {
      give_gold_to_player(1, 4);
    }
  }
  /* "give <name> <amount> gold" */
  else if (margc == 4 && sameas(margv[3], "gold")) {
    if (sameas(margv[4], advptr->tempnam)) {
      prfmsg(NOCANOD);
      outprf(usrnum);
    } else {
      give_gold_to_player(2, 1);
    }
  } else {
    btuxmt(usrnum, "I don't understand!\r");
  }
}

/*
4:2CF0  Hands gold to another player in the room: checks the amount (not
negative, not more than carried, at most 30000) and the receiver (here,
not a statue, not dead), then moves the gold.  Each purse changes the
load carried (weight) by a hundredth of a unit for each piece.
*/
/* Give gold to player. */
STATIC void give_gold_to_player(int cnt, /* the word number of the amount */
                                int who) /* the word number of the receiver */
{
  int amount; /* the gold named                       */

  /* the amount is negative */
  if ((amount = atol(margv[cnt])) < 0) {
    prfmsg(DCASH0);
    outprf(usrnum);
  }
  /* more than the giver carries (the gold, gold) */
  else if (amount > advptr->gold) {
    prfmsg(DCASH1);
    outprf(usrnum);
  } else if (amount > 30000) {
    prfmsg(DCASH2);
    outprf(usrnum);
  }
  /* the receiver is not here */
  else if (!find_player_in_room(margv[who])) {
    prfmsg(DCASH3);
    outprf(usrnum);
  }
  /* turned to stone (stone) */
  else if (oadvtr->stone > 0) {
    prfmsg(NOCSTAT);
    outprf(usrnum);
  }
  /* dead (ghost) */
  else if (oadvtr->ghost > 0) {
    prfmsg(DEDNOND);
    outprf(usrnum);
  } else {
    btuxmt(usrnum, "Ok.\r");
    prfmsg(DCASH4, advptr->secnam, amount, (amount == 1 ? "" : "s"));
    outprf(oadvtr->station);
    /* the giver loses the gold and the load (weight) */
    advptr->gold -= amount;
    advptr->weight = (int)(advptr->weight - amount * 0.01);
    if (advptr->weight < 0) {
      advptr->weight = 0;
    }
    /* the receiver gets them */
    oadvtr->gold += amount;
    oadvtr->weight = (int)(oadvtr->weight + amount * 0.01);
  }
}

/*
4:2EDF  The ready command: takes a weapon or a shield from the pack in
hand.  The word typed after the command names the item (an article such as
"the" is dropped first).  Weapons are told apart by their item number:
the better weapons first (each also records its item number, wepkind, or a
flag word of its own), then the common ones, then a call for the rest.
Shields are items 35 and 36.
*/
/* Handle the ready item command. */
STATIC void ready_item_command(void) /* the ready command                    */
{
  drop_article_words();
  setmbk(vmb);
  /* no item named */
  if (margc == 1) {
    prfmsg(RDYWHT);
    outprf(usrnum);
  }
  /* the named item is not in the pack */
  else if ((lootptr = find_item_in_my_pack(margv[1])) == NULL) {
    tell_dont_have_one();
  }
  /* dead (ghost) */
  else if (advptr->ghost == 1) {
    prfmsg(DEDNOND);
    outprf(usrnum);
  }
  /* turned to stone (stone) */
  else if (advptr->stone > 0) {
    prfmsg(STANOND);
    outprf(usrnum);
  }
  /* item 67, a weapon only school 8 may ready */
  else if (lootptr->flags & 0x0010 && lootptr == &loots[67]) {
    if (advptr->class != 8) {
      prfmsg(JSTESP);
      outprf(usrnum);
    } else {
      /* the item number (wepkind), the weapon (weapon), its blow
         dice (minhit, maxhit) and a flag word (magicwep) */
      advptr->wepkind = 67;
      advptr->weapon = 27;
      advptr->minhit = 10;
      advptr->maxhit = 35;
      advptr->magicwep = 1;
      /* the common ending of the weapons below: record the weapon
         and tell him (goto readied) */
    readied:
      advptr->wepdes = lootptr->lootdes;
      /* tell him the weapon is ready */
      prfmsg(REDWEP, wepons[advptr->weapon]);
      outprf(usrnum);
    }
  }
  /* school 8 may ready only that weapon */
  else if (advptr->class == 8) {
    prfmsg(JSTESP1);
    outprf(usrnum);
  }
  /* a weapon */
  else if (lootptr->flags & 0x0010) {
    /* a weapon or gloves in use already (weapon, glove) */
    if (advptr->weapon > 0 || advptr->glove > 0) {
      if (advptr->weapon > 0) {
        prfmsg(DEARMF);
        outprf(usrnum);
        return;
      } else {
        prfmsg(DRMVGLS);
        outprf(usrnum);
        return;
      }
    }

    /* the special weapons: the item number is kept (wepkind) with
       the weapon (weapon), its blow dice (minhit, maxhit) and a flag
       word of its own (magicwep, reflect or missile); item 53 */
    if (lootptr == &loots[53]) {
      advptr->wepkind = 53;
      advptr->weapon = 33;
      advptr->minhit = 1;
      advptr->maxhit = 5;
      advptr->reflect = 1;
      /* keep the item's description message (wepdes) */
      advptr->wepdes = lootptr->lootdes;
      /* tell him the weapon is ready */
      prfmsg(REDWEP, wepons[advptr->weapon]);
      outprf(usrnum);
    }
    /* item 12 */
    if (lootptr == &loots[12]) {
      advptr->wepkind = 12;
      advptr->weapon = 8;
      advptr->minhit = 3;
      advptr->maxhit = 15;
      advptr->missile = 2;
      /* keep the item's description message (wepdes) */
      advptr->wepdes = lootptr->lootdes;
      /* tell him the weapon is ready */
      prfmsg(REDWEP, wepons[advptr->weapon]);
      outprf(usrnum);
    }
    /* item 23 */
    if (lootptr == &loots[23]) {
      advptr->wepkind = 23;
      advptr->weapon = 18;
      advptr->minhit = 5;
      advptr->maxhit = 20;
      advptr->missile = 3;
      /* keep the item's description message (wepdes) */
      advptr->wepdes = lootptr->lootdes;
      /* tell him the weapon is ready */
      prfmsg(REDWEP, wepons[advptr->weapon]);
      outprf(usrnum);
    }
    /* item 68 */
    if (lootptr == &loots[68]) {
      advptr->wepkind = 68;
      advptr->weapon = 28;
      advptr->minhit = 5;
      advptr->maxhit = 25;
      advptr->magicwep = 1;
      /* keep the item's description message (wepdes) */
      advptr->wepdes = lootptr->lootdes;
      /* tell him the weapon is ready */
      prfmsg(REDWEP, wepons[advptr->weapon]);
      outprf(usrnum);
    }
    /* item 67 again, with a shield check */
    if (lootptr == &loots[67]) {
      if (advptr->class != 8) {
        prfmsg(JSTESP);
      }
      /* a two-handed weapon: no shield (shield) */
      else if (advptr->shield > 0) {
        prfmsg(N2HWSH);
        outprf(usrnum);
        return;
      } else {
        advptr->wepkind = 67;
        advptr->weapon = 27;
        advptr->minhit = 10;
        advptr->maxhit = 35;
        advptr->magicwep = 1;
        /* keep the item's description message (wepdes) */
        advptr->wepdes = lootptr->lootdes;
        /* tell him the weapon is ready */
        prfmsg(REDWEP, wepons[advptr->weapon]);
      }
      outprf(usrnum);
    }
    /* item 87 */
    if (lootptr == &loots[87]) {
      advptr->wepkind = 87;
      advptr->weapon = 32;
      advptr->minhit = 10;
      advptr->maxhit = 30;
      advptr->magicwep = 1;
      /* keep the item's description message (wepdes) */
      advptr->wepdes = lootptr->lootdes;
      /* tell him the weapon is ready */
      prfmsg(REDWEP, wepons[advptr->weapon]);
      outprf(usrnum);
    }
    /* item 86 */
    if (lootptr == &loots[86]) {
      advptr->wepkind = 86;
      advptr->weapon = 31;
      advptr->minhit = 15;
      advptr->maxhit = 45;
      advptr->magicwep = 1;
      /* keep the item's description message (wepdes) */
      advptr->wepdes = lootptr->lootdes;
      /* tell him the weapon is ready */
      prfmsg(REDWEP, wepons[advptr->weapon]);
      outprf(usrnum);
    }
    /* item 71 */
    if (lootptr == &loots[71]) {
      advptr->weapon = 30;
      advptr->minhit = 1;
      advptr->maxhit = 4;
      /* keep the item's description message (wepdes) */
      advptr->wepdes = lootptr->lootdes;
      /* tell him the weapon is ready */
      prfmsg(REDWEP, wepons[advptr->weapon]);
      outprf(usrnum);
    }
    /* item 5 */
    if (lootptr == &loots[5]) {
      advptr->weapon = 1;
      advptr->minhit = 1;
      advptr->maxhit = 4;
      goto readied;
    }
    /* item 6 */
    else if (lootptr == &loots[6]) {
      advptr->weapon = 2;
      advptr->minhit = 1;
      advptr->maxhit = 6;
      goto readied;
    }
    /* item 7 */
    else if (lootptr == &loots[7]) {
      advptr->weapon = 3;
      advptr->minhit = 1;
      advptr->maxhit = 6;
      goto readied;
    }
    /* item 9 */
    else if (lootptr == &loots[9]) {
      advptr->weapon = 5;
      advptr->minhit = 1;
      advptr->maxhit = 5;
      goto readied;
    }
    /* item 10 */
    else if (lootptr == &loots[10]) {
      advptr->weapon = 6;
      advptr->minhit = 1;
      advptr->maxhit = 6;
      goto readied;
    }
    /* item 11 */
    else if (lootptr == &loots[11]) {
      advptr->weapon = 7;
      advptr->minhit = 1;
      advptr->maxhit = 8;
      goto readied;
    }
    /* item 13 */
    else if (lootptr == &loots[13]) {
      advptr->weapon = 9;
      advptr->minhit = 1;
      advptr->maxhit = 8;
      goto readied;
    }
    /* item 15 */
    else if (lootptr == &loots[15]) {
      advptr->weapon = 10;
      advptr->minhit = 2;
      advptr->maxhit = 10;
      goto readied;
    }
    /* item 16 */
    else if (lootptr == &loots[16]) {
      advptr->weapon = 11;
      advptr->minhit = 2;
      advptr->maxhit = 9;
      goto readied;
    }
    /* item 17 */
    else if (lootptr == &loots[17]) {
      advptr->wepkind = 17;
      advptr->weapon = 12;
      advptr->minhit = 2;
      advptr->maxhit = 10;
      goto readied;
    }
    /* item 18 */
    else if (lootptr == &loots[18]) {
      advptr->weapon = 13;
      advptr->minhit = 1;
      advptr->maxhit = 8;
      goto readied;
    }
    /* item 19 */
    else if (lootptr == &loots[19]) {
      advptr->weapon = 14;
      advptr->minhit = 2;
      advptr->maxhit = 10;
      goto readied;
    }
    /* item 20 */
    else if (lootptr == &loots[20]) {
      advptr->weapon = 15;
      advptr->minhit = 2;
      advptr->maxhit = 11;
      goto readied;
    }
    /* item 21 */
    else if (lootptr == &loots[21]) {
      /* a two-handed weapon: no shield (shield) */
      if (advptr->shield > 0) {
        prfmsg(N2HWSH);
        outprf(usrnum);
        return;
      }
      advptr->weapon = 16;
      advptr->minhit = 4;
      advptr->maxhit = 12;
      goto readied;
    }
    /* item 22 */
    else if (lootptr == &loots[22]) {
      /* a two-handed weapon: no shield (shield) */
      if (advptr->shield > 0) {
        prfmsg(N2HWSH);
        outprf(usrnum);
        return;
      }
      advptr->weapon = 17;
      advptr->minhit = 4;
      advptr->maxhit = 12;
      goto readied;
    }
    /* anything else: the next routine */
    else {
      ready_special_weapon();
    }
  }
  /* a shield is already carried (shield) */
  else if ((lootptr == &loots[35] || lootptr == &loots[36]) &&
           advptr->shield != 0) {
    prfmsg(RMSHFST);
    outprf(usrnum);
  }
  /* a sysop of school 6 may not carry a shield */
  else if ((lootptr == &loots[35] || lootptr == &loots[36]) && haskey(syskey) &&
           advptr->class == 6) {
    prfmsg(NOSHGD);
    outprf(usrnum);
  }
  /* a shield: items 35 and 36 */
  else if (lootptr == &loots[35] || lootptr == &loots[36]) {
    /* the weapons that need both hands forbid a shield */
    if (advptr->weapon == 8 || advptr->weapon == 13 || advptr->weapon == 26 ||
        advptr->weapon == 27 || advptr->weapon == 31 || advptr->weapon == 14 ||
        advptr->weapon == 16 || advptr->weapon == 17 || advptr->weapon == 18 ||
        advptr->weapon == 19 || advptr->weapon == 21 || advptr->weapon == 22 ||
        advptr->weapon == 24) {
      prfmsg(NSHW2H);
      outprf(usrnum);
      return;
    }
    /* item 35 */
    if (lootptr == &loots[35]) {
      advptr->shield = 1;
      advptr->AC += -1;
      advptr->shielddes = lootptr->lootdes;
      prfmsg(WEPSHLD);
      outprf(usrnum);
    }
    /* item 36 */
    else if (lootptr == &loots[36]) {
      advptr->shield = 2;
      advptr->AC += -2;
      advptr->shielddes = lootptr->lootdes;
      prfmsg(WEPSHLD);
      outprf(usrnum);
    }
  }
  /* nothing else can be readied */
  else {
    prfmsg(NRDYTH);
    outprf(usrnum);
  }
}

/*
4:3D95  The rest of the ready command: the special weapons.  Called by the
ready command (4:2EDF) for an item it does not know.  The weapon is told
apart by its item number (24, 60, 61, 66, 8, 62, 63, 64, 65, 70); each one
records its item number (wepkind), the weapon, its blow dice and sometimes a
flag word (missile or magicwep), and the weapons that need both hands refuse a
shield.
*/
/* Ready special weapon. */
STATIC void ready_special_weapon(void) /* readies a special weapon */
{
  /* item 24: a two-handed weapon: no shield (shield) */
  if (lootptr == &loots[24]) {
    if (advptr->shield > 0) {
      prfmsg(N2HWSH);
      outprf(usrnum);
      return;
    }
    advptr->wepkind = 24;
    advptr->weapon = 19;
    advptr->minhit = 3;
    advptr->maxhit = 12;
    goto readied;
  }
  /* item 60 */
  else if (lootptr == &loots[60]) {
    advptr->wepkind = 60;
    advptr->weapon = 20;
    advptr->minhit = 3;
    advptr->maxhit = 10;
    goto flagged;
  }
  /* item 61: a two-handed weapon */
  else if (lootptr == &loots[61]) {
    if (advptr->shield > 0) {
      prfmsg(N2HWSH);
      outprf(usrnum);
      return;
    }
    advptr->wepkind = 61;
    advptr->weapon = 21;
    advptr->minhit = 3;
    advptr->maxhit = 12;
    goto flagged;
  }
  /* item 66: a two-handed weapon */
  else if (lootptr == &loots[66]) {
    if (advptr->shield > 0) {
      prfmsg(N2HWSH);
      outprf(usrnum);
      return;
    }
    advptr->wepkind = 66;
    advptr->weapon = 26;
    advptr->minhit = 4;
    advptr->maxhit = 25;
    advptr->missile = 4;
    goto readied;
  }
  /* item 8 */
  else if (lootptr == &loots[8]) {
    advptr->wepkind = 8;
    advptr->weapon = 4;
    advptr->minhit = 1;
    advptr->maxhit = 6;
    advptr->missile = 1;
    goto readied;
  }
  /* item 62: a two-handed weapon */
  else if (lootptr == &loots[62]) {
    if (advptr->shield > 0) {
      prfmsg(N2HWSH);
      outprf(usrnum);
      return;
    }
    advptr->wepkind = 62;
    advptr->weapon = 22;
    advptr->minhit = 5;
    advptr->maxhit = 20;
    goto flagged;
  }
  /* item 63 */
  else if (lootptr == &loots[63]) {
    advptr->wepkind = 63;
    advptr->weapon = 23;
    advptr->minhit = 8;
    advptr->maxhit = 32;
    goto flagged;
  }
  /* item 64: a two-handed weapon */
  else if (lootptr == &loots[64]) {
    if (advptr->shield > 0) {
      prfmsg(N2HWSH);
      outprf(usrnum);
      return;
    }
    advptr->wepkind = 64;
    advptr->weapon = 24;
    advptr->minhit = 9;
    advptr->maxhit = 30;
    goto flagged;
  }
  /* item 65 */
  else if (lootptr == &loots[65]) {
    advptr->weapon = 25;
    advptr->minhit = 5;
    advptr->maxhit = 25;
    /* the common ending of the weapons above: set the flag word
       (magicwep) */
  flagged:
    advptr->magicwep = 1;
    goto readied;
  }
  /* item 70: only a sysop may ready it */
  else if (lootptr == &loots[70]) {
    if (!haskey(syskey)) {
      prfmsg(OGMHT);
      outprf(usrnum);
      return;
    }
    advptr->weapon = 29;
    advptr->minhit = 75;
    advptr->maxhit = 100;
    /* the common ending: record the weapon and tell him */
  readied:
    advptr->wepdes = lootptr->lootdes;
    prfmsg(REDWEP, wepons[advptr->weapon]);
    outprf(usrnum);
  }
}

/*
4:4247  The disarm command: puts the weapon in hand away.  The word typed
after the command names the item.  An item with the flag 0x4000 is put
away quietly; any other is put away with a message, and when the player's
flag word broken is 1 the item is also taken out of the pack and its
weight (+0x14) taken off the load (weight).  Poison (poison) costs hit
points on the way, and the player may die of it.
*/
/* Handle the disarm command. */
STATIC void disarm_command(void) /* the disarm command                   */
{
  drop_article_words();
  setmbk(vmb);
  /* no item named */
  if (margc == 1) {
    prfmsg(DARMW);
    outprf(usrnum);
    return;
  }
  /* no weapon in hand (weapon) */
  if (advptr->weapon == 0) {
    prfmsg(NOTARM);
    outprf(usrnum);
    return;
  }
  /* the named item is not in the pack */
  if ((lootptr = find_item_in_my_pack(margv[1])) == NULL) {
    tell_dont_have_one();
    return;
  }
  if (lootptr->flags & 0x4000) {
    /* put the weapon away */
    advptr->weapon = 0;
    advptr->missile = 0;
    advptr->unk_0x1F8 = 0;
    advptr->wepcnt = 0;
    advptr->minhit = 0;
    advptr->maxhit = 0;
    advptr->magicwep = 0;
    /* poisoned: the counter (poison) falls and is lost */
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
      outprf(usrnum);
    }
    /* the poison may have been fatal */
    revive_or_ghost_player(advptr);
  } else {
    /* tell him he is disarmed */
    prfmsg(URDARM);
    if (advptr->poison > 0) {
      advptr->poison--;
      advptr->hitpts -= advptr->poison;
      prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
    }
    outprf(usrnum);
    if (advptr->broken == 1) {
      remove_my_pack_item(lootno);
      advptr->weight -= lootptr->weight;
      if (advptr->weight < 0) {
        advptr->weight = 0;
      }
      prfmsg(WEPDIS);
      outprf(usrnum);
      advptr->broken = 0;
    }
    advptr->weapon = 0;
    advptr->missile = 0;
    advptr->minhit = 0;
    advptr->maxhit = 0;
    revive_or_ghost_player(advptr);
  }
}

/*
4:4551  The remove command: takes off a worn item.  The word typed after
the command names the item (an article such as "the" is dropped first).
The item must be in the pack, and each item number is tested together with
the counter that says how it is worn (a ring, other worn things,
armour, a shield, a glove), then the counter is cleared and the armour class
(AC) is given back.  Every arm tells the player and ends the command; an
item that fits no arm is refused.
*/
/* Handle the remove command. */
STATIC void remove_command(void) /* the remove command                   */
{
  drop_article_words();
  setmbk(vmb);
  /* no item named */
  if (margc == 1) {
    btuxmt(usrnum, "Remove what?\r");
  }
  /* the named item is not in the pack */
  else if ((lootptr = find_item_in_my_pack(margv[1])) == NULL) {
    tell_dont_have_one();
  }
  /* items 47, 48, 50, 59: a worn ring's counter (neck) 1 to 4 is
     cleared and what the ring gave goes back (AC, feather,
     ability str, ability iq) */
  else if (lootptr == &loots[47] && advptr->neck == 1) {
    advptr->neck = 0;
    advptr->AC += 2;
    prfmsg(DNKGON);
    outprf(usrnum);
  }
  /* item 48: a ring, counter 2 */
  else if (lootptr == &loots[48] && advptr->neck == 2) {
    advptr->neck = 0;
    advptr->feather = 0;
    prfmsg(DNKGON);
    outprf(usrnum);
  }
  /* item 50: a ring, counter 3 */
  else if (lootptr == &loots[50] && advptr->neck == 3) {
    advptr->neck = 0;
    advptr->str--;
    prfmsg(DNKGON);
    outprf(usrnum);
  }
  /* item 59: a ring, counter 4 */
  else if (lootptr == &loots[59] && advptr->neck == 4) {
    advptr->neck = 0;
    advptr->iq -= 2;
    prfmsg(DNKGON);
    outprf(usrnum);
  }
  /* item 49: the counter bracelet is 2 */
  else if (lootptr == &loots[49] && advptr->bracelet == 2) {
    advptr->bracelet = 0;
    advptr->AC += 4;
    prfmsg(DRMVDIT);
    outprf(usrnum);
  }
  /* items 34, 89: the counter helm is 1 or 2 */
  else if (lootptr == &loots[34] && advptr->helm == 1) {
    prfmsg(DRMVDIT);
    advptr->helm = 0;
    advptr->AC += 2;
    outprf(usrnum);
  }
  /* item 89: a worn item, counter helm = 2 */
  else if (lootptr == &loots[89] && advptr->helm == 2) {
    prfmsg(DRMVDIT);
    advptr->helm = 0;
    advptr->AC += 2;
    advptr->infratmr = 0;
    outprf(usrnum);
  }
  /* item 54: the counter bracelet is 1 */
  else if (lootptr == &loots[54] && advptr->bracelet == 1) {
    prfmsg(DRMVDIT);
    advptr->bracelet = 0;
    advptr->AC += 2;
    outprf(usrnum);
  }
  /* items 72 to 76: the cloak (cloak) 1 to 5, AC back by 3 */
  else if (lootptr == &loots[72] && advptr->cloak == 1) {
    prfmsg(DRMVDIT);
    advptr->cloak = 0;
    advptr->AC += 3;
    outprf(usrnum);
  } else if (lootptr == &loots[73] && advptr->cloak == 2) {
    prfmsg(DRMVDIT);
    advptr->cloak = 0;
    advptr->AC += 3;
    outprf(usrnum);
  } else if (lootptr == &loots[74] && advptr->cloak == 3) {
    prfmsg(DRMVDIT);
    advptr->cloak = 0;
    advptr->AC += 3;
    outprf(usrnum);
  } else if (lootptr == &loots[75] && advptr->cloak == 4) {
    prfmsg(DRMVDIT);
    advptr->cloak = 0;
    advptr->AC += 3;
    outprf(usrnum);
  } else if (lootptr == &loots[76] && advptr->cloak == 5) {
    prfmsg(DRMVDIT);
    advptr->cloak = 0;
    advptr->AC += 3;
    outprf(usrnum);
  }
  /* items 25, 69: a glove (glove); the blow dice go back to nothing */
  else if (lootptr == &loots[25] && advptr->glove == 1) {
    prfmsg(DRMVDIT);
    outprf(usrnum);
    advptr->glove = 0;
    advptr->maxhit = 0;
  }
  /* item 69: a glove, kind 2 */
  else if (lootptr == &loots[69] && advptr->glove == 2) {
    prfmsg(DRMVDIT);
    outprf(usrnum);
    advptr->glove = 0;
    advptr->maxhit = 0;
  }
  /* items 26 to 31, 84, 88: armour (armor), the armour class (AC
     AC) given back */
  else if (lootptr == &loots[26] && advptr->armor == 2) {
    prfmsg(REMVARM);
    advptr->armor = 1;
    advptr->AC++;
    outprf(usrnum);
  }
  /* item 27: armour 3 */
  else if (lootptr == &loots[27] && advptr->armor == 3) {
    prfmsg(REMVARM);
    advptr->armor = 1;
    advptr->AC += 2;
    outprf(usrnum);
  }
  /* item 28: armour 4 */
  else if (lootptr == &loots[28] && advptr->armor == 4) {
    prfmsg(REMVARM);
    advptr->armor = 1;
    advptr->AC += 3;
    outprf(usrnum);
  }
  /* item 29: armour 5 */
  else if (lootptr == &loots[29] && advptr->armor == 5) {
    prfmsg(REMVARM);
    advptr->armor = 1;
    advptr->AC += 4;
    outprf(usrnum);
  }
  /* item 30: armour 6 */
  else if (lootptr == &loots[30] && advptr->armor == 6) {
    prfmsg(REMVARM);
    advptr->armor = 1;
    advptr->AC += 5;
    outprf(usrnum);
  }
  /* item 31: armour 7 */
  else if (lootptr == &loots[31] && advptr->armor == 7) {
    prfmsg(REMVARM);
    advptr->armor = 1;
    advptr->AC += 6;
    outprf(usrnum);
  }
  /* item 84: armour 8 */
  else if (lootptr == &loots[84] && advptr->armor == 8) {
    prfmsg(REMVARM);
    advptr->armor = 1;
    advptr->AC += 7;
    outprf(usrnum);
  }
  /* item 88: armour 10 */
  else if (lootptr == &loots[88] && advptr->armor == 10) {
    prfmsg(REMVARM);
    advptr->armor = 1;
    advptr->AC += 10;
    outprf(usrnum);
  }
  /* items 35, 36: a shield (shield) */
  else if (lootptr == &loots[35] && advptr->shield == 1) {
    prfmsg(REMVSHLD);
    advptr->shield = 0;
    advptr->AC++;
    outprf(usrnum);
  }
  /* item 36: shield 2 */
  else if (lootptr == &loots[36] && advptr->shield == 2) {
    prfmsg(REMVSHLD);
    advptr->shield = 0;
    advptr->AC += 2;
    outprf(usrnum);
  }
  /* nothing fits */
  else {
    btuxmt(usrnum, "You have a problem doing this.\r");
  }
}

/*
4:4FD5  The help command, first of four help routines chained one into the
next.  With no topic it sends the general help.  Otherwise it compares the
first word with the topics "commands" to "climb" (commands, classes, the
game rules, the races and places, the spell lists, the bank and so on),
sends the help text of the one that matches and hands the word on to the
next routine when none does.
*/
/* List the general help topics. */
STATIC void help_general_topics(void) /* the help command                     */
{
  /* no topic given: the general help */
  if (margc == 1) {
    prfmsg(HELPALL);
    outprf(usrnum);
  }
  /* help on commands, classes, hits */
  else if (sameas(margv[1], "commands")) {
    prfmsg(HELPCOM);
    outprf(usrnum);
  } else if (sameas(margv[1], "classes")) {
    prfmsg(HELPCLA);
    outprf(usrnum);
  } else if (sameas(margv[1], "hits")) {
    prfmsg(HELPHIT);
    outprf(usrnum);
  }
  /* help on alignment, experience, monsters */
  else if (sameas(margv[1], "alignment")) {
    prfmsg(HELPALA);
    outprf(usrnum);
  } else if (sameas(margv[1], "experience")) {
    prfmsg(HELPEXP);
    outprf(usrnum);
  } else if (sameas(margv[1], "monsters")) {
    prfmsg(HELPMON);
    outprf(usrnum);
  }
  /* help on weapons, armor, talk */
  else if (sameas(margv[1], "weapons")) {
    prfmsg(HELPWEP);
    outprf(usrnum);
  } else if (sameas(margv[1], "armor")) {
    prfmsg(HELPARM);
    outprf(usrnum);
  } else if (sameas(margv[1], "talk")) {
    prfmsg(HELPTALK);
    outprf(usrnum);
  }
  /* help on the classes: warrior, priest, monk */
  else if (sameas(margv[1], "warrior")) {
    prfmsg(HELPWAR);
    outprf(usrnum);
  } else if (sameas(margv[1], "priest")) {
    prfmsg(HELPPRI);
    outprf(usrnum);
  } else if (sameas(margv[1], "monk")) {
    prfmsg(HELPSAM);
    outprf(usrnum);
  }
  /* help on wizard and the places: falchon, grimyre */
  else if (sameas(margv[1], "wizard")) {
    prfmsg(HELPWIZ);
    outprf(usrnum);
  } else if (sameas(margv[1], "falchon")) {
    prfmsg(HELPFALC);
    outprf(usrnum);
  } else if (sameas(margv[1], "grimyre")) {
    prfmsg(HELPGRI);
    outprf(usrnum);
  }
  /* help on the places: stygia, eyrie, aquaton */
  else if (sameas(margv[1], "stygia")) {
    prfmsg(HELPSTY);
    outprf(usrnum);
  } else if (sameas(margv[1], "eyrie")) {
    prfmsg(HELPEYR);
    outprf(usrnum);
  } else if (sameas(margv[1], "aquaton")) {
    prfmsg(HELPAQU);
    outprf(usrnum);
  }
  /* help on scariton and the spell and prayer lists */
  else if (sameas(margv[1], "scariton")) {
    prfmsg(HELPSCAR);
    outprf(usrnum);
  } else if (sameas(margv[1], "spell-list")) {
    prfmsg(HELPSPLL);
    outprf(usrnum);
  } else if (sameas(margv[1], "prayer-list")) {
    prfmsg(HELPPRAY);
    outprf(usrnum);
  }
  /* help on prayers, age, fighting */
  else if (sameas(margv[1], "prayers")) {
    prfmsg(HLPPRAY);
    outprf(usrnum);
  } else if (sameas(margv[1], "age")) {
    prfmsg(HELPAGE);
    outprf(usrnum);
  } else if (sameas(margv[1], "fighting")) {
    prfmsg(HELPBAT);
    outprf(usrnum);
  }
  /* help on death, keys, names */
  else if (sameas(margv[1], "death")) {
    prfmsg(HELPDED);
    outprf(usrnum);
  } else if (sameas(margv[1], "keys")) {
    prfmsg(HELPKEYS);
    outprf(usrnum);
  } else if (sameas(margv[1], "names")) {
    prfmsg(HELPNAME);
    outprf(usrnum);
  }
  /* help on karma, bank, training */
  else if (sameas(margv[1], "karma")) {
    prfmsg(HELPKARM);
    outprf(usrnum);
  } else if (sameas(margv[1], "bank")) {
    prfmsg(HELPBNK);
    outprf(usrnum);
  } else if (sameas(margv[1], "training")) {
    prfmsg(HELPTRAN);
    outprf(usrnum);
  }
  /* help on climbing */
  else if (sameas(margv[1], "climb")) {
    prfmsg(KLIM);
    outprf(usrnum);
  }
  /* no topic matched: try the next routine */
  else {
    help_bank_move_topics();
  }
}

/*
4:546B  The help command, second of the help routines chained one into
the next.  It compares the first word typed after "help" with the topics
of the bank (balance, deposit, withdraw), shooting, buying and selling,
casting, chanting, the six directions, disarm, drink, drop, examine and
the list of players.  The help text of the one that matches is sent; a
word that matches none is handed on to the next routine.
*/
/* List help topics for banking and travel. */
STATIC void help_bank_move_topics(void) {
  /* the bank */
  if (sameas(margv[1], "balance")) {
    prfmsg(HELPBAL);
    outprf(usrnum);
  } else if (sameas(margv[1], "deposit")) {
    prfmsg(HELPDEP);
    outprf(usrnum);
  }
  /* shooting, buying and selling */
  else if (sameas(margv[1], "shoot")) {
    prfmsg(HLPSHOOT);
    outprf(usrnum);
  }
  /* the help on "withdraw" */
  else if (sameas(margv[1], "withdraw")) {
    prfmsg(HELPWIT);
    outprf(usrnum);
  } else if (sameas(margv[1], "buy")) {
    prfmsg(HELPBUY);
    outprf(usrnum);
  }
  /* the help on "sell" */
  else if (sameas(margv[1], "sell")) {
    prfmsg(HELPSEL);
    outprf(usrnum);
  } else if (sameas(margv[1], "cast") || sameas(margv[1], "casting")) {
    prfmsg(HELPCAST);
    outprf(usrnum);
  }
  /* casting and chanting */
  else if (sameas(margv[1], "chant")) {
    prfmsg(HELPCHT);
    outprf(usrnum);
  }
  /* the six directions */
  else if (sameas(margv[1], "down")) {
    prfmsg(HELPDOWN);
    outprf(usrnum);
  }
  /* the help on "up" */
  else if (sameas(margv[1], "up")) {
    prfmsg(HELPUP);
    outprf(usrnum);
  } else if (sameas(margv[1], "east")) {
    prfmsg(HELPEAST);
    outprf(usrnum);
  }
  /* the help on "west" */
  else if (sameas(margv[1], "west")) {
    prfmsg(HELPWEST);
    outprf(usrnum);
  } else if (sameas(margv[1], "north")) {
    prfmsg(HELPNOR);
    outprf(usrnum);
  }
  /* the help on "south" */
  else if (sameas(margv[1], "south")) {
    prfmsg(HELPSUD);
    outprf(usrnum);
  }
  /* disarm, drink, drop, examine */
  else if (sameas(margv[1], "disarm")) {
    prfmsg(HELPREM);
    outprf(usrnum);
  }
  /* the help on "drink" */
  else if (sameas(margv[1], "drink")) {
    prfmsg(HELPDRNK);
    outprf(usrnum);
  } else if (sameas(margv[1], "drop")) {
    prfmsg(HELPDROP);
    outprf(usrnum);
  }
  /* the help on "examine" */
  else if (sameas(margv[1], "examine")) {
    prfmsg(HELPEXAM);
    outprf(usrnum);
  }
  /* the list of players */
  else if (sameas(margv[1], "players")) {
    prfmsg(PLAYERS);
    outprf(usrnum);
  } else {
    help_command_word_topics();
  }
}

/*
4:5769  The help command, third of the help routines chained one into
the next.  It compares the word with the topics that are command words
(look, exit, the fighting words, get, give, take, help, check, the
kicks and punch, read, ready, remove, rub, toss, talk, search, wear,
whisper and yell), sends the help text of the one that matches and hands
the word on to the next routine when none does.
*/
/* List command words available in help. */
STATIC void help_command_word_topics(void) {
  /* look is explained like examine */
  if (sameas(margv[1], "look")) {
    prfmsg(HELPEXAM);
    outprf(usrnum);
  }
  /* exit and the fighting words */
  else if (sameas(margv[1], "exit")) {
    prfmsg(HELPEGG);
    outprf(usrnum);
  }
  /* the help on "attack" */
  else if (sameas(margv[1], "attack") || sameas(margv[1], "fight") ||
           sameas(margv[1], "hit") || sameas(margv[1], "kill") ||
           sameas(margv[1], "stab")) {
    prfmsg(FIGHTING);
    outprf(usrnum);
  } else if (sameas(margv[1], "get")) {
    prfmsg(HELPGET);
    outprf(usrnum);
  }
  /* the help on "give" */
  else if (sameas(margv[1], "give")) {
    prfmsg(HELPGIVE);
    outprf(usrnum);
  } else if (sameas(margv[1], "take")) {
    prfmsg(HELPGET);
    outprf(usrnum);
  }
  /* help, check, the kicks and punch */
  else if (sameas(margv[1], "help")) {
    prfmsg(HELPHLP);
    outprf(usrnum);
  }
  /* the help on "check" */
  else if (sameas(margv[1], "check")) {
    prfmsg(HELPCHEK);
    outprf(usrnum);
  } else if (sameas(margv[1], "jumpkick")) {
    prfmsg(HELPJK);
    outprf(usrnum);
  }
  /* the help on "kick" */
  else if (sameas(margv[1], "kick")) {
    prfmsg(HELPKICK);
    outprf(usrnum);
  } else if (sameas(margv[1], "punch")) {
    prfmsg(HELPPCH);
    outprf(usrnum);
  }
  /* read, ready, remove, rub, toss */
  else if (sameas(margv[1], "read")) {
    prfmsg(HELPREAD);
    outprf(usrnum);
  }
  /* the help on "ready" */
  else if (sameas(margv[1], "ready")) {
    prfmsg(HELPRDY);
    outprf(usrnum);
  } else if (sameas(margv[1], "remove")) {
    prfmsg(HELPREM);
    outprf(usrnum);
  }
  /* the help on "rub" */
  else if (sameas(margv[1], "rub")) {
    prfmsg(HELPRUB);
    outprf(usrnum);
  } else if (sameas(margv[1], "toss")) {
    prfmsg(HELPTOSS);
    outprf(usrnum);
  }
  /* the help on "/" */
  else if (sameas(margv[1], "/")) {
    prfmsg(HELPTALK);
    outprf(usrnum);
  }
  /* talk, search, wear, whisper, yell */
  else if (sameas(margv[1], "search")) {
    prfmsg(HELPSRCH);
    outprf(usrnum);
  }
  /* the help on "wear" */
  else if (sameas(margv[1], "wear")) {
    prfmsg(HELPWEAR);
    outprf(usrnum);
  } else if (sameas(margv[1], "whisper")) {
    prfmsg(HELPWHIS);
    outprf(usrnum);
  }
  /* the help on "yell" */
  else if (sameas(margv[1], "yell")) {
    prfmsg(HELPYEL);
    outprf(usrnum);
  } else {
    help_spell_topics();
  }
}

/*
4:5B09  The help command, fourth of the help routines chained one into
the next.  It compares the word with "spells" and the names of the
spells (curepoison to teleport), sends the help text of the spell that
matches and hands the word on to the next routine when none does.
*/
/* List the spell help topics. */
STATIC void help_spell_topics(void) {
  /* the spells in alphabetical order */
  if (sameas(margv[1], "spells")) {
    prfmsg(HLPSPELL);
    outprf(usrnum);
  } else if (sameas(margv[1], "curepoison")) {
    prfmsg(HLPCUREP);
    outprf(usrnum);
  }
  /* the help on "restoreyouth" */
  else if (sameas(margv[1], "restoreyouth")) {
    prfmsg(HLPRYSPL);
    outprf(usrnum);
  }
  /* the spells with an f */
  else if (sameas(margv[1], "fear")) {
    prfmsg(HLPFEAR);
    outprf(usrnum);
  }
  /* the help on "featherfall" */
  else if (sameas(margv[1], "featherfall")) {
    prfmsg(HLPFFALL);
    outprf(usrnum);
  } else if (sameas(margv[1], "fireball")) {
    prfmsg(HLPFBALL);
    outprf(usrnum);
  }
  /* the help on "firestorm" */
  else if (sameas(margv[1], "firestorm")) {
    prfmsg(HLPFSTRM);
    outprf(usrnum);
  } else if (sameas(margv[1], "harm")) {
    prfmsg(HLPHARM);
    outprf(usrnum);
  }
  /* the healing spells */
  else if (sameas(margv[1], "heal")) {
    prfmsg(HLPHEAL);
    outprf(usrnum);
  }
  /* the help on "heallight" */
  else if (sameas(margv[1], "heallight")) {
    prfmsg(HLPLHEAL);
    outprf(usrnum);
  } else if (sameas(margv[1], "healserious")) {
    prfmsg(HLPSHEAL);
    outprf(usrnum);
  }
  /* ice, knock, light and lightning */
  else if (sameas(margv[1], "icestorm")) {
    prfmsg(HLPISTRM);
    outprf(usrnum);
  }
  /* the help on "knock" */
  else if (sameas(margv[1], "knock")) {
    prfmsg(HLPKNOCK);
    outprf(usrnum);
  } else if (sameas(margv[1], "light")) {
    prfmsg(HLPLITE);
    outprf(usrnum);
  }
  /* the help on "lightning" */
  else if (sameas(margv[1], "lightning")) {
    prfmsg(HLPLNGN);
    outprf(usrnum);
  } else if (sameas(margv[1], "magicmissile")) {
    prfmsg(HLPMMSL);
    outprf(usrnum);
  }
  /* the make and meteor spells */
  else if (sameas(margv[1], "makelight")) {
    prfmsg(HLPMLIT);
    outprf(usrnum);
  }
  /* the help on "makeserious" */
  else if (sameas(margv[1], "makeserious")) {
    prfmsg(HLPMSER);
    outprf(usrnum);
  } else if (sameas(margv[1], "meteorshower")) {
    prfmsg(HLPMSHWR);
    outprf(usrnum);
  }
  /* the help on "nightvision" */
  else if (sameas(margv[1], "nightvision")) {
    prfmsg(HLPNVSN);
    outprf(usrnum);
  }
  /* protection to teleport */
  else if (sameas(margv[1], "protection")) {
    prfmsg(HLPPROT);
    outprf(usrnum);
  }
  /* the help on "raisedead" */
  else if (sameas(margv[1], "raisedead")) {
    prfmsg(HLPRDED);
    outprf(usrnum);
  } else if (sameas(margv[1], "shield")) {
    prfmsg(HLPSHELD);
    outprf(usrnum);
  }
  /* the help on "snowball" */
  else if (sameas(margv[1], "snowball")) {
    prfmsg(HLPSNBAL);
    outprf(usrnum);
  } else if (sameas(margv[1], "spirithammer")) {
    prfmsg(HLPSHMR);
    outprf(usrnum);
  }
  /* the help on "stonetoflesh" */
  else if (sameas(margv[1], "stonetoflesh")) {
    prfmsg(HLPS2F);
    outprf(usrnum);
  } else if (sameas(margv[1], "stun")) {
    prfmsg(HLPSTUN);
    outprf(usrnum);
  }
  /* the help on "summonaid" */
  else if (sameas(margv[1], "summonaid")) {
    prfmsg(HLPSAID);
    outprf(usrnum);
  } else if (sameas(margv[1], "teleport")) {
    prfmsg(HLPTPRT);
    outprf(usrnum);
  } else {
    help_places_stats_topics();
  }
}

/*
4:5F5A  The help command, last of the chained help routines in this
group.  It compares the word with the topics lairs, arena, the training
hall commands (picklock, hide, unhide, smash, lockers, rest), stamina,
weight, quests, tolls, pay, shortcuts and the six abilities (strength to
dexterity), sends the help text of the one that matches and hands the
word on to the next routine when none does.
*/
/* List help topics for locations and statistics. */
STATIC void help_places_stats_topics(void) {
  /* places and the training hall */
  if (sameas(margv[1], "lairs")) {
    prfmsg(LAIRS);
    outprf(usrnum);
  } else if (sameas(margv[1], "arena")) {
    prfmsg(ARENA);
    outprf(usrnum);
  }
  /* the help on "picklock" */
  else if (sameas(margv[1], "picklock")) {
    prfmsg(PKLOCK);
    outprf(usrnum);
  } else if (sameas(margv[1], "hide")) {
    prfmsg(HYD);
    outprf(usrnum);
  }
  /* the help on "unhide" */
  else if (sameas(margv[1], "unhide")) {
    prfmsg(UNHYD);
    outprf(usrnum);
  } else if (sameas(margv[1], "smash")) {
    prfmsg(SMASH);
    outprf(usrnum);
  }
  /* the help on "lockers" */
  else if (sameas(margv[1], "lockers")) {
    prfmsg(LOKRS);
    outprf(usrnum);
  } else if (sameas(margv[1], "rest")) {
    prfmsg(WREST);
    outprf(usrnum);
  }
  /* stamina, weight, quests, tolls */
  else if (sameas(margv[1], "stamina")) {
    prfmsg(STAM);
    outprf(usrnum);
  }
  /* the help on "weight" */
  else if (sameas(margv[1], "weight")) {
    prfmsg(WEIGH);
    outprf(usrnum);
  } else if (sameas(margv[1], "quests")) {
    prfmsg(QUESTS);
    outprf(usrnum);
  }
  /* the help on "tolls" */
  else if (sameas(margv[1], "tolls")) {
    prfmsg(TOLLS);
    outprf(usrnum);
  } else if (sameas(margv[1], "pay")) {
    prfmsg(PAYYS);
    outprf(usrnum);
  }
  /* the help on "shortcuts" */
  else if (sameas(margv[1], "shortcuts")) {
    prfmsg(SHORTY);
    outprf(usrnum);
  }
  /* the six abilities */
  else if (sameas(margv[1], "strength")) {
    prfmsg(STRENG);
    outprf(usrnum);
  }
  /* the help on "intelligence" */
  else if (sameas(margv[1], "intelligence")) {
    prfmsg(INTELG);
    outprf(usrnum);
  } else if (sameas(margv[1], "charisma")) {
    prfmsg(CHRISM);
    outprf(usrnum);
  }
  /* the help on "wisdom" */
  else if (sameas(margv[1], "wisdom")) {
    prfmsg(WISDO);
    outprf(usrnum);
  } else if (sameas(margv[1], "constitution")) {
    prfmsg(CONSTIT);
    outprf(usrnum);
  }
  /* the help on "dexterity" */
  else if (sameas(margv[1], "dexterity")) {
    prfmsg(DEXTER);
    outprf(usrnum);
  } else {
    help_misc_topics_sysop();
  }
}

/*
4:625F  The help command, last of the help routines chained one into the
next.  With no topic typed (or one that is not known) it sends the general
help; otherwise the help text of the topic: turns, graphics, food, eating,
opening, chests, suicide, begging, donating, the four skill pages, poison,
the town map, light and night, the esper, ranger and crusader classes and
the pack.  A sysop who types "sysop" or "items" is told the sysop commands
and the sysop item commands.  One outprf ends every path.
*/
/* List miscellaneous and operator help topics. */
STATIC void help_misc_topics_sysop(void) {
  /* no topic given: the general help */
  if (margc == 1) {
    prfmsg(HELPALL);
  }
  /* help on turns, graphics and food */
  else if (sameas(margv[1], "turn")) {
    prfmsg(HELPTURN);
  } else if (sameas(margv[1], "graphics")) {
    prfmsg(SYMBL);
  } else if (sameas(margv[1], "food")) {
    prfmsg(EATS);
  } else if (sameas(margv[1], "eat")) {
    prfmsg(MOUTH);
  }
  /* help on opening, chests and suicide */
  else if (sameas(margv[1], "open")) {
    prfmsg(OPEN);
  } else if (sameas(margv[1], "chests")) {
    prfmsg(CHSTS);
  } else if (sameas(margv[1], "suicide")) {
    prfmsg(SUICIDE);
  }
  /* help on begging, donating and the skill pages */
  else if (sameas(margv[1], "begger")) {
    prfmsg(HLPBEG);
  } else if (sameas(margv[1], "donate")) {
    prfmsg(HLPDON);
  } else if (sameas(margv[1], "skill1")) {
    prfmsg(SKILLS1);
  } else if (sameas(margv[1], "skill2")) {
    prfmsg(SKILLS2);
  } else if (sameas(margv[1], "skill3")) {
    prfmsg(SKILLS3);
  } else if (sameas(margv[1], "skill4")) {
    prfmsg(SKILLS4);
  }
  /* help on poison, the town map, light and night */
  else if (sameas(margv[1], "poison")) {
    prfmsg(ARSENIC);
  } else if (sameas(margv[1], "townmap")) {
    prfmsg(TWNMAP);
  } else if (sameas(margv[1], "light")) {
    prfmsg(HLPLIGHT);
  } else if (sameas(margv[1], "night")) {
    prfmsg(HLPNIGHT);
  }
  /* help on the classes and the pack */
  else if (sameas(margv[1], "esper")) {
    prfmsg(HELPESPR);
  } else if (sameas(margv[1], "ranger")) {
    prfmsg(HELPTHI);
  } else if (sameas(margv[1], "crusader")) {
    prfmsg(HELPKNIG);
  } else if (sameas(margv[1], "pack")) {
    prfmsg(HLPPACK);
  }
  /* the sysop's own help, for those who hold the key */
  else if (sameas(margv[1], "sysop") && haskey(syskey)) {
    prfmsg(SYSCMD);
  } else if (sameas(margv[1], "items") && haskey(syskey)) {
    prfmsg(SYSITM);
  } else {
    prfmsg(HELPALL);
  }
  outprf(usrnum);
}

/*
4:6613  The count command.  "count gold" tells the player how much gold the
character carries; anything else is refused, as is everything for the dead,
a statue, a blind character or one in the dark.
*/
/* Handle the count command. */
STATIC void count_command(void) {
  /* no word given, then the refusals, then the one thing to count */
  if (margc == 1) {
    btuxmt(usrnum, "Count what?\r");
  } else if (advptr->ghost == 1) {
    btuxmt(usrnum, "The dead own nothing.\r");
  } else if (advptr->stone > 0) {
    btuxmt(usrnum, "Statues can't do that.\r");
  } else if (advptr->blind > 0) {
    btuxmt(usrnum, "You are blind.\r");
  }
  /* too dark to see: no light (torch, lantern), not a sysop */
  else if (advptr->night == 1 && advptr->torch <= 0 && advptr->lantern <= 0 &&
           advptr->infratmr == 0 && advptr->advrroom > 38 && !haskey(syskey)) {
    btuxmt(usrnum, "It is too dark to see!\r");
  } else if (sameas(margv[1], "gold")) {
    say_gold_carried();
  } else {
    btuxmt(usrnum, "I don't understand.\r");
  }
}

/*
4:6731  Tells the player how much gold the character carries, with "piece"
or "pieces" to suit the amount.  The word poison counts down by one on
each use, and the new value is taken off the hit points (a poison that is
wearing off); the hit points are shown in red.  The character
is then revived or made a ghost if the hit points have run out.
*/
/* Report how much gold the player carries. */
void say_gold_carried(void) {
  setmbk(vmb);
  /* the gold is the long gold */
  prfmsg(DHVGOLD, l2as(advptr->gold), (advptr->gold == 1 ? "" : "s"));
  /* a poison still working (poison) costs hit points */
  if (advptr->poison > 0) {
    advptr->poison--;
    advptr->hitpts -= advptr->poison;
    prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
  }
  outprf(usrnum);
  revive_or_ghost_player(advptr);
}

/*
4:6830  The get and take command.  Drops the article and filler words from
the typed line, refuses the dead, the blind, a player in the dark and a
statue, and takes the single thing named by handing it to the take routine,
or takes it out of the locker ("get thing from locker" in room 500; the
locker word is margv[3] while only margc >= 3 is tested, an original quirk).
*/
/* Handle the get command. */
STATIC void get_command(void) {
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the refusals, then "get <thing>" */
  if (advptr->ghost == 1) {
    btuxmt(usrnum, "Impossible for the dead.\r");
  } else if (advptr->blind > 0) {
    btuxmt(usrnum, "You are blind.\r");
  }
  /* too dark to see: no light (torch, lantern), not a sysop */
  else if (advptr->night == 1 && advptr->torch <= 0 && advptr->lantern <= 0 &&
           advptr->infratmr == 0 && advptr->advrroom > 38 &&
           advptr->advrroom != 500 && advptr->class != 6) {
    btuxmt(usrnum, "It is too dark to see!\r");
  } else if (advptr->stone > 0) {
    btuxmt(usrnum, "Statues can't take things.\r");
  } else if (margc == 2) {
    take_item_from_room(margv[1]);
  }
  /* "get <thing> from locker": only where the lockers are (room 500) */
  else if (margc >= 3 && sameas(margv[3], "locker")) {
    if (advptr->advrroom != 500) {
      prfmsg(DNOLCKR);
      outprf(usrnum);
    } else {
      take_item_from_locker(margv[1]);
    }
  } else {
    btuxmt(usrnum, "You can't do that!\r");
  }
}

/*
4:69D7  The put command: puts a thing into the locker (the twin of the get
command's locker half).  Refuses the dead and statues; the lockers are in
room 500 only; three words are needed.
*/
/* Handle the put command. */
STATIC void put_command(void) {
  drop_article_words();
  drop_filler_words();

  /* the refusals, then the locker test */
  if (advptr->ghost == 1) {
    btuxmt(usrnum, "Impossible for the dead.\r");
  } else if (advptr->stone > 0) {
    btuxmt(usrnum, "Statues can't do that.\r");
  } else if (advptr->advrroom != 500) {
    prfmsg(DNOLCKR);
    outprf(usrnum);
  } else if (margc >= 3) {
    put_item_in_locker();
  } else {
    btuxmt(usrnum, "Please rephrase that.\r");
  }
}

/*
4:6A71  The drop command.  Drops the article words, refuses the dead and
statues, finds the item named in the pack (the item pointer is
lootptr) and refuses to drop worn armour, a wielded weapon or a worn
helmet.  Anything else is handed on to the routine that drops it.
*/
/* Handle the drop command. */
STATIC void drop_command(void) {
  drop_article_words();
  setmbk(vmb);
  if (margc >= 2) {
    /* the dead cannot drop things */
    if (advptr->ghost == 1) {
      btuxmt(usrnum, "Impossible for the dead.\r");
    }
    /* a statue cannot */
    else if (advptr->stone > 0) {
      btuxmt(usrnum, "Statues can't do that.\r");
    } else if ((lootptr = find_item_in_my_pack(margv[1])) != NULL) {
      /* worn armour: the index (armor) fits the name */
      if (advptr->armor == 2 && sameas(margv[1], "clothmail")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      } else if (advptr->armor == 3 && sameas(margv[1], "splintmail")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      } else if (advptr->armor == 4 && sameas(margv[1], "scalemail")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      }
      /* the mail armours */
      else if (advptr->armor == 5 && sameas(margv[1], "ringmail")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      } else if (advptr->armor == 6 && sameas(margv[1], "chainmail")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      } else if (advptr->armor == 7 && sameas(margv[1], "platemail")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      }
      /* scales and the silver mail */
      else if (advptr->armor == 8 && sameas(margv[1], "scales")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      } else if (advptr->armor == 9 && sameas(margv[1], "silvermail")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      }
      /* the weapon in hand (weapon): the first five names */
      else if (advptr->weapon == 1 && sameas(margv[1], "dagger")) {
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (advptr->weapon == 2 && sameas(margv[1], "shortsword")) {
        prfmsg(DEARMF);
        outprf(usrnum);
      }
      /* the staff, the sling and the club */
      else if (advptr->weapon == 3 && sameas(margv[1], "staff")) {
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (advptr->weapon == 4 && sameas(margv[1], "sling")) {
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (advptr->weapon == 5 && sameas(margv[1], "club")) {
        prfmsg(DEARMF);
        outprf(usrnum);
      }

      /* the helmet worn (helm) */
      else if (advptr->helm == 1 && sameas(margv[1], "helmet")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      } else if (advptr->helm == 2 && sameas(margv[1], "helm")) {
        btuxmt(usrnum, "You will have to remove it first!\r");
      }
      /* the rest: the plain drop */
      else {
        drop_item_unless_worn();
      }
    } else {
      btuxmt(usrnum, "You don't have one.\r");
    }
  } else {
    btuxmt(usrnum, "I don't understand.\r");
  }
}

/*
4:6E45  The second half of the drop command: the plain drop.  The typed
word is first tested against the weapon wielded (28 weapons), the shield,
gloves, cloak, neck and wrist things worn, and the player is told to
remove them first.  Otherwise the item is dropped: a key, torch or
lantern clears its own counter, the item is taken out of the pack and
its weight taken off the load carried.  A room that already holds 15 items
destroys the item instead of keeping it; otherwise the item is put in the
room and the others there are told.
*/
/* Drop item unless worn. */
STATIC void drop_item_unless_worn(void) {
  /* weapons 6 to 8 wielded: put it away first */
  if (advptr->weapon == 6 && sameas(margv[1], "handaxe")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 7 && sameas(margv[1], "knife")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 8 && sameas(margv[1], "shortbow")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 9 to 11 */
  else if (advptr->weapon == 9 && sameas(margv[1], "whip")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 10 && sameas(margv[1], "longsword")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 11 && sameas(margv[1], "hammer")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 12 to 14 */
  else if (advptr->weapon == 12 && sameas(margv[1], "mace")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 13 && sameas(margv[1], "spear")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 14 && sameas(margv[1], "trident")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 15 to 17 */
  else if (advptr->weapon == 15 && sameas(margv[1], "bastardsword")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 16 && sameas(margv[1], "greatsword")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 17 && sameas(margv[1], "battleaxe")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 18 to 20 */
  else if (advptr->weapon == 18 && sameas(margv[1], "longbow")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 19 && sameas(margv[1], "halberd")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 20 && sameas(margv[1], "flail")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 21 to 23 */
  else if (advptr->weapon == 21 && sameas(margv[1], "lance")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 22 && sameas(margv[1], "pike")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 23 && sameas(margv[1], "sledgehammer")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 24 to 26 */
  else if (advptr->weapon == 24 && sameas(margv[1], "bladed-pole")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 25 && sameas(margv[1], "katana")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 26 && sameas(margv[1], "crossbow")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 27 to 29 */
  else if (advptr->weapon == 27 && sameas(margv[1], "powerstaff")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 28 && sameas(margv[1], "rod")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 29 && sameas(margv[1], "thunderbolt")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 30 to 33 */
  else if (advptr->weapon == 30 && sameas(margv[1], "lockpick")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 31 && sameas(margv[1], "broadsword")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 32 && sameas(margv[1], "wakizashi")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 33 && sameas(margv[1], "mirror")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* shields worn: remove it first */
  else if (advptr->shield == 1 && sameas(margv[1], "shield")) {
    prfmsg(UMRMVF);
    outprf(usrnum);
  } else if (advptr->shield == 2 && sameas(margv[1], "buckler")) {
    prfmsg(UMRMVF);
    outprf(usrnum);
  }
  /* gloves worn: remove them first */
  else if ((advptr->glove == 1 && sameas(margv[1], "gloves")) ||
           (advptr->glove == 2 && sameas(margv[1], "gauntlets"))) {
    btuxmt(usrnum, "You will have to remove them first!\r");
  }
  /* cloaks, necklaces and bracelets worn: remove it first */
  else if ((advptr->cloak == 1 && sameas(margv[1], "vestment")) ||
           (advptr->cloak == 2 && sameas(margv[1], "robe")) ||
           (advptr->cloak == 3 && sameas(margv[1], "cape")) ||
           (advptr->cloak == 4 && sameas(margv[1], "cloak")) ||
           (advptr->cloak == 5 && sameas(margv[1], "fur")) ||
           (sameas(margv[1], "necklace") && advptr->neck == 1) ||
           (sameas(margv[1], "pendant") && advptr->neck == 2) ||
           (sameas(margv[1], "amulet") && advptr->neck == 3) ||
           (sameas(margv[1], "talisman") && advptr->neck == 4) ||
           (sameas(margv[1], "bracelet") && advptr->bracelet == 2)) {
    btuxmt(usrnum, "You will have to remove it first!\r");
  }
  /* bracers worn */
  else if (advptr->bracelet == 1 && sameas(margv[1], "bracers")) {
    prfmsg(UMRMVF);
    outprf(usrnum);
  }
  /* the room is full (15 items): the item is destroyed */
  else if (advlptr->nlloots >= 15) {
    /* a key, torch or lantern clears its state (keyroom,
       torch, lantern) */
    if (sameas(margv[1], "key")) {
      advptr->keyroom = 0;
    }
    if (sameas(margv[1], "torch")) {
      advptr->torch = 0;
    }
    if (sameas(margv[1], "lantern")) {
      advptr->lantern = 0;
    }
    /* out of the pack, and its weight (+0x14) off the load (weight) */
    remove_my_pack_item(lootno);
    advptr->weight -= lootptr->weight;
    if (advptr->weight < 0) {
      advptr->weight = 0;
    }
    /* tell the player and the others in the room */
    prfmsg(GONINS);
    outprf(usrnum);
    prfmsg(HDRPGO, advptr->tempnam, word_her_or_his(advptr), lootptr->name);
    send_to_my_room_others();
  } else {
    /* out of the pack, and its weight (+0x14) off the load (weight) */
    remove_my_pack_item(lootno);
    advptr->weight -= lootptr->weight;
    if (advptr->weight < 0) {
      advptr->weight = 0;
    }
    /* a key, torch or lantern clears its counter */
    if (sameas(margv[1], "key")) {
      advptr->keyroom = 0;
    }
    if (sameas(margv[1], "torch")) {
      advptr->torch = 0;
      btuxmt(usrnum, "Dropped.\r");
    } else if (sameas(margv[1], "lantern")) {
      advptr->lantern = 0;
      btuxmt(usrnum, "Dropped.\r");
    }
    /* a magic item (flags 0x4000, 0x8500) says so */
    else if ((lootptr->flags & 0x4000) || (lootptr->flags & 0x8500)) {
      if (lootptr->flags & 0x4000) {
        prfmsg(WUPINSM);
      } else {
        prfmsg(UPDASM);
      }
      outprf(usrnum);
    }
    /* the item goes into the room and the others see it */
    else {
      put_current_room_item(lootptr);
      btuxmt(usrnum, "Dropped.\r");
      prf("\r%s dropped %s %s!\r", advptr->tempnam, word_her_or_his(advptr),
          lootptr->name);
      send_to_my_room_others();
    }
  }
}

/*
4:7A26  The put command with a second word: put an item in the locker.  It
needs two words after the command ("I don't understand." otherwise),
refuses the dead and statues, and finds the item in the pack ("You don't
have one."). The second word must be "locker". A locker already holding
20 items is full; worn armour and the weapon in hand are refused by name;
any other item goes on to the routine at 4:7DD5.
*/
/* Put item in locker. */
STATIC void put_item_in_locker(void) {
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);
  if (margc >= 3) {
    /* the dead cannot put things away */
    if (advptr->ghost == 1) {
      btuxmt(usrnum, "Impossible for the dead.\r");
    }
    /* a statue cannot */
    else if (advptr->stone > 0) {
      btuxmt(usrnum, "Statues can't do that.\r");
    } else if ((lootptr = find_item_in_my_pack(margv[1])) != NULL) {
      /* the second word has to be the locker */
      if (sameas(margv[2], "locker")) {
        /* the locker holds 20 items (nlocker) at most */
        if (advptr->nlocker >= 20) {
          prfmsg(DNLCKR1);
          outprf(usrnum);
        }
        /* worn armour (armor) cannot be put away */
        else if ((advptr->armor == 2 && sameas(margv[1], "clothmail")) ||
                 (advptr->armor == 3 && sameas(margv[1], "splintmail")) ||
                 (advptr->armor == 4 && sameas(margv[1], "scalemail")) ||
                 (advptr->armor == 5 && sameas(margv[1], "ringmail")) ||
                 (advptr->armor == 6 && sameas(margv[1], "chainmail")) ||
                 (advptr->armor == 7 && sameas(margv[1], "platemail")) ||
                 (advptr->armor == 8 && sameas(margv[1], "scales")) ||
                 (advptr->armor == 9 && sameas(margv[1], "silvermail"))) {
          btuxmt(usrnum, "You will have to remove it first!\r");
        }
        /* nor the weapon in hand (weapon): the first five
         */
        else if ((advptr->weapon == 1 && sameas(margv[1], "dagger")) ||
                 (advptr->weapon == 2 && sameas(margv[1], "shortsword")) ||
                 (advptr->weapon == 3 && sameas(margv[1], "staff")) ||
                 (advptr->weapon == 4 && sameas(margv[1], "sling")) ||
                 (advptr->weapon == 5 && sameas(margv[1], "club"))) {
          prfmsg(DEARMF);
          outprf(usrnum);
        }
        /* anything else goes on to the routine at 4:7DD5 */
        else {
          put_unworn_item_in_locker();
        }
      }
      /* not the locker: say what can be put where */
      else {
        prfmsg(DPUTW);
        outprf(usrnum);
      }
    } else {
      btuxmt(usrnum, "You don't have one.\r");
    }
  } else {
    btuxmt(usrnum, "I don't understand.\r");
  }
}

/*
4:7DD5  The last step of putting an item in the locker (the routine at
4:7A26 hands the item on to it).  The typed word is first tested against
the weapon wielded (28 weapons), the shield, gloves, and neck and wrist
things worn; the player is told to remove them first.  A key, torch or
lantern is not kept: its own counter is cleared, it is taken out of the
pack, its weight taken off the load carried and the player is told it
disappears into the shadows.  Any other item is taken out of the pack,
put in the locker (put_my_locker_item), its weight taken off the load
carried, and the player is told "Ok."
*/
/* Put unworn item in locker. */
STATIC void put_unworn_item_in_locker(void) {
  /* weapons 6 to 8 wielded: put it away first */
  if (advptr->weapon == 6 && sameas(margv[1], "handaxe")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 7 && sameas(margv[1], "knife")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 8 && sameas(margv[1], "shortbow")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 9 to 11 */
  else if (advptr->weapon == 9 && sameas(margv[1], "whip")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 10 && sameas(margv[1], "longsword")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 11 && sameas(margv[1], "hammer")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 12 to 14 */
  else if (advptr->weapon == 12 && sameas(margv[1], "mace")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 13 && sameas(margv[1], "spear")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 14 && sameas(margv[1], "trident")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 15 to 17 */
  else if (advptr->weapon == 15 && sameas(margv[1], "bastardsword")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 16 && sameas(margv[1], "greatsword")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 17 && sameas(margv[1], "battleaxe")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 18 to 20 */
  else if (advptr->weapon == 18 && sameas(margv[1], "longbow")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 19 && sameas(margv[1], "halberd")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 20 && sameas(margv[1], "flail")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 21 to 23 */
  else if (advptr->weapon == 21 && sameas(margv[1], "lance")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 22 && sameas(margv[1], "pike")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 23 && sameas(margv[1], "sledgehammer")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 24 to 26 */
  else if (advptr->weapon == 24 && sameas(margv[1], "bladed-pole")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 25 && sameas(margv[1], "katana")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 26 && sameas(margv[1], "crossbow")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 27 to 29 */
  else if (advptr->weapon == 27 && sameas(margv[1], "powerstaff")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 28 && sameas(margv[1], "rod")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 29 && sameas(margv[1], "thunderbolt")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* weapons 30 to 33 */
  else if (advptr->weapon == 30 && sameas(margv[1], "lockpick")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 31 && sameas(margv[1], "broadsword")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 32 && sameas(margv[1], "wakizashi")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  } else if (advptr->weapon == 33 && sameas(margv[1], "mirror")) {
    prfmsg(DEARMF);
    outprf(usrnum);
  }
  /* shields worn: remove it first */
  else if (advptr->shield == 1 && sameas(margv[1], "shield")) {
    prfmsg(UMRMVF);
    outprf(usrnum);
  } else if (advptr->shield == 2 && sameas(margv[1], "buckler")) {
    prfmsg(UMRMVF);
    outprf(usrnum);
  }
  /* gloves worn: remove them first */
  else if ((advptr->glove == 1 && sameas(margv[1], "gloves")) ||
           (advptr->glove == 2 && sameas(margv[1], "gauntlets"))) {
    btuxmt(usrnum, "You will have to remove them first!\r");
  }
  /* necklaces and bracelets worn: remove it first */
  else if ((sameas(margv[1], "necklace") && advptr->neck == 1) ||
           (sameas(margv[1], "pendant") && advptr->neck == 2) ||
           (sameas(margv[1], "amulet") && advptr->neck == 3) ||
           (sameas(margv[1], "talisman") && advptr->neck == 4) ||
           (sameas(margv[1], "bracelet") && advptr->bracelet == 2)) {
    btuxmt(usrnum, "You will have to remove it first!\r");
  }
  /* a key: the remembered room (keyroom) is cleared, the key leaves
     the pack */
  else if (sameas(margv[1], "key")) {
    advptr->keyroom = 0;
    remove_my_pack_item(lootno);
    advptr->weight -= lootptr->weight;
    if (advptr->weight < 0) {
      advptr->weight = 0;
    }
    /* it is not kept: "disappears into the shadows" */
    prfmsg(TOSS1, lootptr->name);
    outprf(usrnum);
  }
  /* a torch: its counter (torch) is cleared, the same way */
  else if (sameas(margv[1], "torch")) {
    advptr->torch = 0;
    remove_my_pack_item(lootno);
    advptr->weight -= lootptr->weight;
    if (advptr->weight < 0) {
      advptr->weight = 0;
    }
    /* it is not kept: "disappears into the shadows" */
    prfmsg(TOSS1, lootptr->name);
    outprf(usrnum);
  }
  /* a lantern: its counter (lantern) is cleared, the same way */
  else if (sameas(margv[1], "lantern")) {
    advptr->lantern = 0;
    remove_my_pack_item(lootno);
    advptr->weight -= lootptr->weight;
    if (advptr->weight < 0) {
      advptr->weight = 0;
    }
    /* it is not kept: "disappears into the shadows" */
    prfmsg(TOSS1, lootptr->name);
    outprf(usrnum);
  }
  /* anything else goes in the locker; its weight (+0x14) comes off the
     load carried (weight) */
  else {
    remove_my_pack_item(lootno);
    put_my_locker_item(lootptr, 0);
    advptr->weight -= lootptr->weight;
    if (advptr->weight < 0) {
      advptr->weight = 0;
    }
    prf("Ok.\r");
    outprf(usrnum);
  }
}

/*
4:8785  Take an item from the room (the typed word is the argument).  Two
dice are rolled first: 1 to 11 for a small heap of coins and 1 to 100 for
a big one.  The item must be here, be one that can be taken (flag 4), the
pack must hold fewer than 15 items, and the load (weight) with the item's
weight (+0x14) must not pass the most the player can carry (wtmax).  In
the five rooms where one monster stands guard the take is refused with the
battle message; where several are, with the "monsters block" message.
"coins" is picked up as gold (gold): the small heap in the rooms below
100, the big one elsewhere, and the load grows by a hundredth of the
gold.  Anything else goes into the pack, the load grows by the item's
weight and the others in the room are told.
*/
/* Take item from room. */
STATIC void take_item_from_room(char* word) {
  int small_heap = throw_dice(1, 11);  /* small pile roll from 1 to 11 */
  int big_heap = throw_dice(1, 100);  /* large pile roll from 1 to 100 */

  setmbk(vmb);
  /* is the item here, can it be taken, is there room in the pack */
  if ((lootptr = find_item_here(word)) == NULL) {
    prfmsg(NOTARD, word);
  done:
    outprf(usrnum);
  } else if (!(lootptr->flags & 4)) {
    prfmsg(NOCANOD);
    goto done;
  } else if (advptr->nploots >= 15) {
    prfmsg(CNTCRY);
    goto done;
  }
  /* too heavy: the load (weight) plus the weight over the limit (wtmax) */
  else if (advptr->weight + lootptr->weight > advptr->wtmax) {
    prfmsg(DTOMCH);
    goto done;
  }
  /* one monster here, in the five guarded rooms */
  else if (advrrms[advptr->advrroom].nlcrps == 1 &&
           (advptr->advrroom == 118 || advptr->advrroom == 155 ||
            advptr->advrroom == 219 || advptr->advrroom == 330 ||
            advptr->advrroom == 370)) {
    prfmsg(MONBATT);
    goto done;
  }
  /* several monsters here, in the same five rooms */
  else if (advrrms[advptr->advrroom].nlcrps > 1 &&
           (advptr->advrroom == 118 || advptr->advrroom == 155 ||
            advptr->advrroom == 219 || advptr->advrroom == 330 ||
            advptr->advrroom == 370)) {
    prfmsg(MONSBLA);
    goto done;
  }
  /* coins become gold; the load (weight) grows by a hundredth of it */
  else if (sameas(margv[1], "coins")) {
    if (advptr->advrroom < 100) {
      remove_current_room_item(lootno);
      advptr->gold += small_heap;
      advptr->weight = (int)(advptr->weight + small_heap * 0.01);
      prfmsg(DFGOLD, small_heap);
    } else {
      remove_current_room_item(lootno);
      advptr->gold += big_heap;
      advptr->weight = (int)(advptr->weight + big_heap * 0.01);
      prfmsg(DFGOLD, big_heap);
    }
    goto done;
  }
  /* any other item goes into the pack, and the others are told */
  else {
    remove_current_room_item(lootno);
    put_my_pack_item(lootptr, 0);
    btuxmt(usrnum, "Taken.\r");
    advptr->weight += lootptr->weight;
    prfmsg(DTAKN, advptr->tempnam, lootptr->name);
    send_to_my_room_others();
  }
}

/*
4:8B32  Take an item out of the locker (the typed word is the argument):
"You don't have one in the locker" when it is not there, "You can't
carry" when the pack already holds 15 items.  Otherwise the item leaves
the locker for the pack, the load (weight) grows by its weight (+0x14)
and the player is told "Taken."
*/
/* Take item from locker. */
STATIC void take_item_from_locker(char* word) {
  setmbk(vmb);
  if ((lootptr = find_item_in_my_locker(word)) == NULL) {
    prfmsg(DNLCKR2);
    outprf(usrnum);
  } else if (advptr->nploots >= 15) {
    prfmsg(CNTCRY);
    outprf(usrnum);
  } else {
    remove_my_locker_item(lootno);
    put_my_pack_item(lootptr, 0);
    advptr->weight += lootptr->weight;
    btuxmt(usrnum, "Taken.\r");
  }
}

/*
4:8C03  Search a corpse (margv[1] is the corpse lying in the room).  A roll
of 1 to 101 decides what the searcher finds, and the corpse always
collapses into dust: up to 25 nothing; 26 to 75 a heap of coins (item 90
of the item table) is left in the room; above 75 a chest (item 91) in
rooms 70 to 649, and elsewhere one of the items 1 to 24 (the weapons),
which is named to the player.  Without a second word or a corpse here the
player is told there is nothing.
*/
/* Search corpse. */
STATIC void search_corpse(void) {
  int roll = throw_dice(1, 101);  /* dice result */

  drop_article_words();
  drop_filler_words();
  setmbk(vmb);
  if (margc >= 2 && (lootptr = find_item_here(margv[1])) != NULL) {
    /* the first quarter: nothing found, the corpse turns to dust */
    if (roll <= 25) {
      remove_current_room_item(lootno);
      prfmsg(NOTING);
      prfmsg(SINK);
    }
    /* the middle half: a heap of coins (item 90) is left */
    else if (roll > 25 && roll <= 75) {
      remove_current_room_item(lootno);
      put_current_room_item(&loots[90]);
      prfmsg(SINK1);
    }
    /* the rest: a chest (item 91) in rooms 70 to 649, else a weapon */
    else {
      if ((advptr->advrroom < 50 || advptr->advrroom > 69) &&
          advptr->advrroom >= 70 && advptr->advrroom <= 649) {
        roll = 91;
      } else {
        roll = throw_dice(1, 24);
      }
      remove_current_room_item(lootno);
      put_current_room_item(&loots[roll]);
      prfmsg(SINK3, loots[roll].name);
    }
  }
  /* no second word, or no such corpse here */
  else {
    prfmsg(NOTING);
  }
  outprf(usrnum);
}

/*
4:8D7C  The search command.  With no word it answers "Search what?"
(SERHUH).  A word that is neither "corpse" nor "room" names an item: a
dead player (ghost), a stone statue (stone) and a blind player
(blind) cannot search, a dark room is refused, and otherwise the
answer is "Search what?" if the pack holds the item or "You find
nothing." if it does not (SERNON).  For "corpse" and "room" the same
refusals apply, and then the corpse is searched (search_corpse) or the
room is searched for a secret door.
*/
/* Handle the search command. */
STATIC void search_command(void) {
  /* drop a, the, an from the command */
  drop_article_words();
  setmbk(vmb);
  if (margc == 1) {
    prfmsg(SERHUH);
    outprf(usrnum);
  } else if (!sameas(margv[1], "corpse") && !sameas(margv[1], "room")) {
    /* a dead player cannot search */
    if (advptr->ghost == 1) {
      prfmsg(IMPDED);
      outprf(usrnum);
    }
    /* nor a stone statue */
    else if (advptr->stone > 0) {
      prfmsg(IMPSTA);
      outprf(usrnum);
    }
    /* nor a blind player */
    else if (advptr->blind > 0) {
      btuxmt(usrnum, "You are blind.\r");
    }
    /* no light (night is 1, no torch, no lantern, no
       other light infratmr) in a room above 38: too dark, but not
       for a sysop */
    else if (advptr->night == 1 && advptr->torch <= 0 && advptr->lantern <= 0 &&
             advptr->infratmr == 0 && advptr->advrroom > 38 &&
             !haskey(syskey)) {
      btuxmt(usrnum, "It is too dark to see!\r");
    }
    /* a carried item of that name */
    else if ((lootptr = find_item_in_my_pack(margv[1])) != NULL) {
      prfmsg(SERHUH);
      outprf(usrnum);
    } else {
      prfmsg(SERNON);
      outprf(usrnum);
    }
  } else if (advptr->ghost == 1) {
    prfmsg(IMPDED);
    outprf(usrnum);
  } else if (advptr->stone > 0) {
    prfmsg(IMPSTA);
    outprf(usrnum);
  } else if (advptr->blind > 0) {
    btuxmt(usrnum, "You are blind.\r");
  } else {
    if (sameas(margv[1], "corpse")) {
      search_corpse();
    }
    if (sameas(margv[1], "room")) {
      search_for_secret_door();
    }
  }
}

/*
4:8F9A  The open command.  Only a chest can be opened.  For any other
word a dead player, a stone statue and a blind player are refused, and
the rest is told "Open what?" (OPENHUH) if the pack holds the item or
"You find nothing." if not.  For a chest the same refusals apply, and
then the room is searched for it: "There is no chest here!" (DNOCHST)
or, if one is here, "The chest is locked." (DCHSTL).  Nothing in this
command ever opens a chest.
*/
/* Handle the open command. */
STATIC void open_command(void) {
  /* drop a, the, an from the command */
  drop_article_words();
  setmbk(vmb);
  if (!sameas(margv[1], "chest")) {
    /* a dead player cannot open anything */
    if (advptr->ghost == 1) {
      prfmsg(IMPDED);
      outprf(usrnum);
    }
    /* nor a stone statue */
    else if (advptr->stone > 0) {
      prfmsg(IMPSTA);
      outprf(usrnum);
    }
    /* nor a blind player */
    else if (advptr->blind > 0) {
      btuxmt(usrnum, "You are blind.\r");
    }
    /* a carried item of that name */
    else if ((lootptr = find_item_in_my_pack(margv[1])) != NULL) {
      prfmsg(OPENHUH);
      outprf(usrnum);
    } else {
      prfmsg(SERNON);
      outprf(usrnum);
    }
  } else if (advptr->ghost == 1) {
    prfmsg(IMPDED);
    outprf(usrnum);
  } else if (advptr->stone > 0) {
    prfmsg(IMPSTA);
    outprf(usrnum);
  } else if (advptr->blind > 0) {
    btuxmt(usrnum, "You are blind.\r");
  } else if ((lootptr = find_item_here(margv[1])) == NULL) {
    prfmsg(DNOCHST);
    outprf(usrnum);
  } else {
    prfmsg(DCHSTL);
    outprf(usrnum);
  }
}

/*
4:90F3  Registration helper (dead code: nothing calls it).  Takes a
registration number typed after the command word and shows the
activation code that belongs to it, using the same arithmetic as the
activation-code check in DAWN (1:1CC2).  With no number typed it asks
for one.
*/
/* Display the activation code. */
STATIC void show_activation_code(void) {
  unsigned long regno;  /* registration number */
  unsigned long code;  /* registration text */
  char* shown;  /* entries already displayed */

  if (margc == 1) {
    prf("What is the Reg#?\r");
  } else {
    /* the registration number typed after the command word */
    regno = atol(margv[1]);
    /* the code that belongs to it, as the activation check has it */
    code = (unsigned long)((regno * 0.01 * 8.0f - 373567.0f) * 7.0f -
                           75823493.0 + 935.0f);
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
    shown = l2as(code);
    prf("The Reg# is %s.\r", margv[1]);
    prf("The code is %s.\r", shown);
  }
  outprf(usrnum);
}

/*
4:9262  The binary search of the command table: finds the entry whose
command word equals the typed word.  The table is sorted, with `entries`
entries of 8 bytes; the search narrows the range [low,high] around the
middle entry and gives up (NULL) when the typed word sorts outside it.
Returns the entry, or NULL for an unknown word.
*/
/* Look up command entry. */
STATIC struct sayer* find_command_entry(char* typed, struct sayer* table,
                                        int entries) {
  int cmp;  /* comparison result */
  struct sayer* low;  /* lower search bound */
  struct sayer* mid;  /* search midpoint */
  struct sayer* high;  /* upper search bound */

  /* the whole table is the first range */
  low = table;
  high = table + (entries - 1);
  while (low <= high) {
    /* compare the typed word with the middle entry */
    mid = low + (int)(high - low) / 2;
    if ((cmp = strcmp(typed, mid->command)) < 0) {
      /* sorts before the middle entry: keep the lower half */
      if (mid == low) {
        return (NULL);
      }
      high = mid - 1;
    } else if (cmp > 0) {
      /* sorts after the middle entry: keep the upper half */
      if (mid == high) {
        return (NULL);
      }
      low = mid + 1;
    } else {
      return (mid);
    }
  }
  return (NULL);
}

/*
4:933E  The module's input routine while a player is in the game: every
line the player types comes here.  An empty line answers "?".  Otherwise
the current room and its routine entry are set from the player's room
number (the room at advrroom), the first typed word is turned to lower case,
the room's own routine gets the first try, and when it lets the line pass
the word is looked up in the command table and run; a word nobody knows
answers "?" after the input is restored.
*/
/* Dispatch typed commands to the appropriate game routine. */
void game_input_routine(void) {
  char* pt2cmd;  /* command table position */

  if (margc == 0) {
    /* nothing was typed */
    btuxmt(usrnum, "?\r");
  } else {
    /* the room the player is in, and that room's routine entry */
    advlptr = &advrrms[advptr->advrroom];
    roomptr = &locrou[advptr->advrroom];
    /* the first word in lower case, as the table keeps it */
    for (pt2cmd = margv[0]; *pt2cmd != '\0'; pt2cmd++) {
      *pt2cmd = tolower(*pt2cmd);
    }
    /* the room routine returns non-zero to let the command run */
    if ((*(roomptr->rmrou))()) {
      if (!run_typed_command()) {
        /* an unknown word: restore the input and answer "?" */
        rstrin();
        btuxmt(usrnum, "?\r");
      }
    }
  }
}

/*
4:941F  Looks the typed first word up in the command table (72 entries)
and runs its routine; the routine's result is ignored.  Returns 1 when the
word was a command and 0 when it was not.
*/
/* Match the typed verb and invoke its handler. */
STATIC int run_typed_command(void) {
  struct sayer* comptr;  /* selected command entry */

  if ((comptr = find_command_entry(margv[0], theword, 72)) != NULL) {
    (*(comptr->telrout))();
    return (1);
  }
  return (0);
}

/*
0000  The command table: 72 entries of 8 bytes, in the alphabetical order
the binary search needs (it compares the typed word with each entry's
command word).  Each entry names a command word and the routine that runs
it.  Several words share one routine ("n" and "north", "look" and
"examine").  The routines of the combat, magic, utility, map, clock and
miner files are in their own files.
*/
struct sayer theword[72] = {{"/", say_command},  /* command word */
                            {"?", help_general_topics},
                            {"attack", fight_command},
                            {"cast", cast_spell_command},
                            {"check", check_command},
                            {"ck", check_command},
                            {"climb", climb_command},
                            {"d", walk_down},
                            {"disarm", disarm_command},
                            {"down", walk_down},
                            {"drink", drink_item},
                            {"drop", drop_command},
                            {"e", walk_east},
                            {"east", walk_east},
                            {"eat", eat_item},
                            {"examine", look_command},
                            {"f", fight_command},
                            {"fight", fight_command},
                            {"find", sysop_teleport_command},
                            {"fix", sysop_restore_command},
                            {"get", get_command},
                            {"give", give_gold_command},
                            {"go", sysop_zap_command},
                            {"god", make_sysop_a_god},
                            {"gold", sysop_gold_command},
                            {"help", help_general_topics},
                            {"hide", hide_command},
                            {"hit", fight_command},
                            {"jk", jumpkick_command},
                            {"jumpkick", jumpkick_command},
                            {"k", fight_command},
                            {"kick", jumpkick_command},
                            {"kill", fight_command},
                            {"l", look_command},
                            {"level", sysop_level_command},
                            {"light", light_command},
                            {"look", look_command},
                            {"make", sysop_make_item_command},
                            {"mortal", make_sysop_mortal},
                            {"n", walk_north},
                            {"north", walk_north},
                            {"open", open_command},
                            {"pay", pay_toll_command},
                            {"picklock", picklock_command},
                            {"players", list_players_in_game},
                            {"punch", fight_command},
                            {"put", put_command},
                            {"read", read_command},
                            {"ready", ready_item_command},
                            {"remove", remove_command},
                            {"rest", rest_command},
                            {"room", tell_sysop_room_number},
                            {"rub", rub_item},
                            {"s", walk_south},
                            {"search", search_command},
                            {"shoot", shoot_command},
                            {"smash", smash_command},
                            {"south", walk_south},
                            {"stab", fight_command},
                            {"suicide", kill_me_command},
                            {"t", get_command},
                            {"take", get_command},
                            {"toss", toss_item_command},
                            {"turn", turn_command},
                            {"u", walk_up},
                            {"unhide", unhide_command},
                            {"up", walk_up},
                            {"w", walk_west},
                            {"wear", wear_command},
                            {"west", walk_west},
                            {"whisper", whisper_command},
                            {"yell", yell_command}};

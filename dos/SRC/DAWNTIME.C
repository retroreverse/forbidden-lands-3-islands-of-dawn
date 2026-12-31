/***************************************************************************
 *                                                                         *
 *   DAWNTIME.C                                                            *
 *                                                                         *
 *   The Islands of Dawn: the timers.  The routines the module starts      *
 *   with rtkick: the player timer that heals the players, counts down     *
 *   their spells and ailments and tells everybody the time of day, the    *
 *   routine that restores the players' quick-action flags, the routine    *
 *   that sends the wandering beggars', pedlars' and sellers' calls to     *
 *   the rooms one after another, the timers that look after the           *
 *   monsters, the list of the players in the game and the sysop's room    *
 *   command.                                                              *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "dawn.h"
#include "cptdtxt.h"
#include "cptdrms.h"

/*
The file's own functions that no other file calls.
*/
STATIC void run_day_clock(void);
STATIC void refresh_players_rooms(void);
STATIC void run_down_player_timers(void);
STATIC void clear_quick_action_counters(void);
STATIC void send_next_npc_call(void);
STATIC void beggar_1_calls_room_14(void);
STATIC void peddler_1_calls_room_31(void);
STATIC void seller_1_calls_room_188(void);
STATIC void giant_calls_room_118(void);
STATIC void prisoner_calls_room_460(void);
STATIC void seller_2_calls_room_489(void);
STATIC void beggar_2_calls_room_393(void);
STATIC void beggar_3_calls_room_229(void);
STATIC void peddler_2_calls_room_386(void);
STATIC void trim_skill_totals(void);
STATIC void count_down_monster_timers(void);
STATIC void monster_attacks_and_poison(void);

/*
The variables that the routines of this file keep between calls, in
data-layout order (data segment 18, 0000-005F).  They are the "static"
variables of the routines named at each one, in the order of the routines
in the file.
*/

/*
0000  The clock of the day, kept by the player timer 7:00A8.  It starts at
1 and counts the calls: when it reaches 140 the timer tells everybody
SUNDUSK, at 180 SUNDOWN and at 240 SUNDAWN, and then it starts again at 0.
*/
int day_clock = 1;  /* world time counter */

/* 0002  Which of the five call routines runs next (0 to 4); kept by 7:0DF3. */
int npc_turn = 0;  /* next scheduled NPC call */

/*
0004-005F  The nine routines that send a beggar's, pedlar's or seller's
calls to a room (7:0E49 to 7:1187) each keep a list of message numbers (4,
for 7:0FE8 5) and the place they have reached in it (the word after the
list; any value outside the list starts again from the first).
*/
int beggar_14_calls[4] = {BEG1, BEG2, BEG3, BEG4};  /* 0004  7:0E49 */
int beggar_14_next = 0;                             /* 000C */
int peddler_31_calls[4] = {PED1, PED2, PED3, PED4}; /* 000E  7:0EA3 */
int peddler_31_next = 0;                            /* 0016 */
int seller_188_calls[4] = {SEL1, SEL2, SEL3, SEL4}; /* 0018  7:0EFD */
int seller_188_next = 0;                            /* 0020 */
int giant_118_calls[4] = {FOE1, FOE2, FOE3, FOE4};  /* 0022  7:0F57 */
int giant_118_next = 0;                             /* 002A */
int prisoner_460_calls[5] = {PRIS1, PRIS2, PRIS3, PRIS4, PRIS5};  /* prisoner calls in room 460 */
/* 002C  7:0FE8 */
int prisoner_460_next = 0;                           /* 0036 */
int seller_489_calls[4] = {SEL1, SEL2, SEL3, SEL4};  /* 0038  7:1079 */
int seller_489_next = 0;                             /* 0040 */
int beggar_393_calls[4] = {BEG1, BEG2, BEG3, BEG4};  /* 0042  7:10D3 */
int beggar_393_next = 0;                             /* 004A */
int beggar_229_calls[4] = {BEG5, BEG6, BEG7, BEG8};  /* 004C  7:112D */
int beggar_229_next = 0;                             /* 0054 */
int peddler_386_calls[4] = {PED1, PED2, PED3, PED4}; /* 0056  7:1187 */
int peddler_386_next = 0;                            /* 005E */

/*
Starts the clock timer: runs the day clock routine (7:00A8) every 10
seconds.  The module's startup code calls it.
*/
/* Schedule the player timer. */
void start_player_timer(void) { rtkick(30, run_down_player_timers); }

/*
Starts the monster timer 7:1549, every 10 seconds.
*/
/* Schedule the monster timer. */
void start_monster_timer(void) { rtkick(10, count_down_monster_timers); }

/*
Starts the quick-action timer 7:02CB, every 20 seconds.
*/
/* Schedule the room refresh timer. */
void start_room_refresh_timer(void) { rtkick(20, refresh_players_rooms); }

/*
Starts the calls timer 7:0D6E, every 5 seconds.
*/
/* Schedule the quick timer. */
void start_quick_timer(void) { rtkick(5, clear_quick_action_counters); }

/*
Starts the timer 7:0DF3, every 10 seconds.
*/
/* Schedule the npc call timer. */
void start_npc_call_timer(void) { rtkick(10, send_next_npc_call); }

/*
Starts the monster timer 7:1638, every 13 seconds.
*/
/* Schedule the monster poison timer. */
void start_monster_poison_timer(void) {
  rtkick(13, monster_attacks_and_poison);
}

/*
Starts the day clock routine 7:00A8, every 10 seconds.
*/
/* Schedule the day clock timer. */
void start_day_clock_timer(void) { rtkick(10, run_day_clock); }

/*
The day clock, run by the kernel every 60 seconds.  The clock
(day_clock) counts its calls.  At 140 everybody is told that the sun
sets (SUNDUSK) and each player's night is set to 0; from 141 to 179
the clock only counts.  At 180 the dark falls (SUNDOWN) and every
player in a room gets night=1, which stays 1 until 240, when the
dawn comes (SUNDAWN), night is set to 0 again and the clock starts
over at 0.  It starts itself again at the end.
*/
/* Advance the world clock and process changes of daylight. */
STATIC void run_day_clock(void) {
  int i;

  setmbk(vmb);
  if (day_clock < 140) {
    /* first part of the day: the players' night is 0 */
    for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
      if (advptr->advrroom != -1) {
        advptr->night = 0;
      }
    }
    day_clock++;
  }
  /* at 140 the sun sets: tell everybody (SUNDUSK) */
  if (day_clock == 140) {
    prfmsg(SUNDUSK);
    send_output_to_all_in_rooms();
    day_clock++;
  }
  /* dusk lasts until 180 */
  if (day_clock > 140 && day_clock < 180) {
    day_clock++;
  }
  /* at 180 the dark falls: tell everybody (SUNDOWN) and set the flag */
  if (day_clock == 180) {
    prfmsg(SUNDOWN);
    send_output_to_all_in_rooms();
    for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
      if (advptr->advrroom != -1) {
        advptr->night = 1;
      }
    }
    day_clock++;
  }
  /* through the night the flag is set for every player in a room */
  if (day_clock > 180 && day_clock < 240) {
    for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
      if (advptr->advrroom != -1) {
        advptr->night = 1;
      }
    }
    day_clock++;
  }
  /* at 240 the dawn comes (SUNDAWN): the flag goes and the day starts
     over */
  if (day_clock >= 240) {
    prfmsg(SUNDAWN);
    send_output_to_all_in_rooms();
    for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
      if (advptr->advrroom != -1) {
        advptr->night = 0;
      }
    }
    day_clock = 0;
  }
  /* run again in 60 seconds */
  rtkick(60, run_day_clock);
}

/*
Shows the room again.  The routine goes through the player record of
every channel; for each player in a room it looks at two flags, mood1
and mood2: a flag that is 1 makes the room shown again (show_room_again)
and the flag is cleared.  The output is sent by the routines that have
been run, and what is left in the output buffer is cleared.  It starts
itself again at the end (every 15 seconds).
*/
/* Redraw the occupied rooms for connected players. */
STATIC void refresh_players_rooms(void) {
  int i;

  setmbk(vmb);
  for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
    if (advptr->advrroom != -1) {
      if (advptr->mood1 == 1) {
        show_room_again(advptr->advrroom, advptr);
        advptr->mood1 = 0;
      }
      if (advptr->mood2 == 1) {
        show_room_again(advptr->advrroom, advptr);
        advptr->mood2 = 0;
      }
      clrprf();
    }
  }
  rtkick(15, refresh_players_rooms);
}

/*
The player timer, run by the kernel every 30 seconds.  It walks the
player records of all channels and, for each one that is in a room,
looks after the things that count down.
*/
/* Run down player timers. */
STATIC void run_down_player_timers(void) {
  int i;

  setmbk(vmb);
  for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
    if (advptr->advrroom != -1) {
      /* the torch: counts down; at 1 it burns out (torch) */
      if (advptr->torch > 0) {
        if (advptr->torch > 1) {
          advptr->torch--;
        } else {
          prfmsg(TORBURN);
          outprf(advptr->station);
          advptr->torch = -1;
        }
      }
      /* the lantern (lantern) */
      if (advptr->lantern > 0) {
        if (advptr->lantern > 1) {
          advptr->lantern--;
        } else {
          prfmsg(LANBURN);
          outprf(advptr->station);
          advptr->lantern = -1;
        }
      }
      /* the casters (classes 3, 4 and 7) regain a spell point, two
         with the item in cloak being 1, up to their maximum */
      if (advptr->class == 3 || advptr->class == 4 || advptr->class == 7) {
        if (advptr->spts < 0) {
          advptr->spts = 0;
        }
        advptr->spts++;
        if (advptr->cloak == 1) {
          advptr->spts++;
        }
        if (advptr->spts >= advptr->sptmax) {
          advptr->spts = advptr->sptmax;
        }
      }
      /* hit points come back a point, two for class 8, up to the
         maximum; at the maximum the word stamina (kept below
         stammax) gains a point */
      if (advptr->hitpts < advptr->hitmax) {
        advptr->hitpts++;
      }
      if (advptr->class == 8) {
        if (advptr->hitpts < advptr->hitmax) {
          advptr->hitpts++;
        }
      }
      if (advptr->hitpts >= advptr->hitmax) {
        advptr->hitpts = advptr->hitmax;
        if (advptr->stamina < advptr->stammax) {
          advptr->stamina++;
        }
      }
      /* the word infratmr counts down; at 1 it ends (NITOFF) */
      if (advptr->infratmr > 1) {
        advptr->infratmr--;
      }
      if (advptr->infratmr == 1) {
        prfmsg(NITOFF);
        outprf(advptr->station);
        advptr->infratmr--;
      }
      /* blindness */
      if (advptr->blind > 1) {
        advptr->blind--;
      }
      if (advptr->blind == 1) {
        prfmsg(CANSEE);
        outprf(advptr->station);
        advptr->blind--;
      }
      /* the word drunk counts down; at 1 the player sobers
         (NSOBER) */
      if (advptr->drunk > 1) {
        advptr->drunk--;
      }
      if (advptr->drunk == 1) {
        prfmsg(NSOBER);
        outprf(advptr->station);
        advptr->drunk--;
      }
      /* invisibility */
      if (advptr->invtmr > 1) {
        advptr->invtmr--;
      }
      if (advptr->invtmr == 1) {
        prfmsg(CSEEU);
        outprf(advptr->station);
        advptr->invtmr--;
      }
      /* the armour spell */
      /* the armour spell (armtmr): at its end the two points it
         added are taken off the armour class, and a result of
         11 becomes 9, one of 12 or more 10 */
      if (advptr->armtmr > 1) {
        advptr->armtmr--;
      }
      if (advptr->armtmr == 1) {
        prfmsg(ACOFF);
        outprf(advptr->station);
        advptr->AC += 2;
        advptr->armtmr--;
        if (advptr->AC == 11) {
          advptr->AC = 9;
        }
        if (advptr->AC == 12) {
          advptr->AC = 10;
        }
        if (advptr->AC > 12) {
          advptr->AC = 10;
        }
      }
      /* hunger */
      /* hunger: the food level falls a point each call, with a
         warning at 30, at 10 and at 1 */
      if (advptr->food > 30) {
        advptr->food--;
      }
      if (advptr->food == 30) {
        prfmsg(UHUNG);
        outprf(advptr->station);
        advptr->food--;
      }
      if (advptr->food >= 11 && advptr->food < 30) {
        advptr->food--;
      }
      if (advptr->food == 10) {
        prfmsg(UVHUNG);
        outprf(advptr->station);
        advptr->food--;
      }
      if (advptr->food > 1 && advptr->food < 10) {
        advptr->food--;
      }
      if (advptr->food == 1) {
        prfmsg(USTARVE);
        outprf(advptr->station);
        advptr->food--;
      }
      /* out of food: a hit point is lost and the player may die
         of it */
      if (advptr->food <= 0) {
        advptr->hitpts--;
        revive_or_ghost_player(advptr);
      }
      /* the strength spell */
      if (advptr->strtmr > 1) {
        advptr->strtmr--;
      }
      if (advptr->strtmr == 1) {
        prfmsg(STROFF);
        outprf(advptr->station);
        advptr->str -= 2;
        advptr->strtmr--;
      }
      /* the stun */
      if (advptr->stuntmr > 1) {
        advptr->stuntmr--;
      }
      if (advptr->stuntmr == 1) {
        prfmsg(STUNOFF);
        outprf(advptr->station);
        advptr->stuntmr--;
      }
      /* the pair feather (set) and feathtmr (counter): the counter
         runs down; at 1 the effect ends (FETHOFF) and both are
         cleared */
      if (advptr->feather == 1 && advptr->feathtmr > 1) {
        advptr->feathtmr--;
      }
      if (advptr->feather == 1 && advptr->feathtmr == 1) {
        prfmsg(FETHOFF);
        outprf(advptr->station);
        advptr->feather = 0;
        advptr->feathtmr = 0;
      }
      /* asleep */
      if (advptr->sleeptmr > 1) {
        advptr->sleeptmr--;
        prfmsg(SLEEP);
        outprf(advptr->station);
      }
      if (advptr->sleeptmr == 1) {
        prfmsg(ZOFF);
        outprf(advptr->station);
        advptr->sleeptmr--;
      }
      /* the item 1 in cloak gives a caster (class 3 or 4) 5
         more spell points */
      if (advptr->cloak == 1 && (advptr->class == 3 || advptr->class == 4)) {
        advptr->spts += 5;
        if (advptr->spts >= advptr->sptmax) {
          advptr->spts = advptr->sptmax;
        }
      }
      /* the item 4 in cloak gives 5 more hit points */
      if (advptr->cloak == 4) {
        advptr->hitpts += 5;
        if (advptr->hitpts >= advptr->hitmax) {
          advptr->hitpts = advptr->hitmax;
        }
      }
      /* the text for this player has been sent; clear the
         buffer */
      clrprf();
    }
  }
  /* run again in 30 seconds */
  rtkick(30, run_down_player_timers);
}

/*
The quick-action timer, run by the kernel every 8 seconds (the first
time 5 seconds after start_quick_timer).  It sets the quick-action
counter (qikkie) and the word resting of every player in a room back
to 0, so that the commands a player may only repeat after a pause are
free again.  It starts itself again at the end.
*/
/* Clear quick action counters. */
STATIC void clear_quick_action_counters(void) {
  int i;

  /* go through the player record of every channel */
  for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
    if (advptr->advrroom != -1) {
      /* the quick-action counter, qikkie, and the word resting */
      advptr->qikkie = 0;
      advptr->resting = 0;
    }
  }
  rtkick(8, clear_quick_action_counters);
}

/*
The calls timer, run by the kernel every 4 seconds once
start_npc_call_timer has started it.  Each time it runs one of the
calls to a room below, in turn: a beggar, a pedlar, the beggar again, a
prisoner and last a foe, and then starts again from the first.  It
starts itself again at the end.
*/
/* Advance the rotation of scripted room announcements. */
STATIC void send_next_npc_call(void) {
  switch (npc_turn) {
    case 0:
      beggar_1_calls_room_14();
      break;
    case 1:
      peddler_1_calls_room_31();
      break;
    case 2:
      beggar_1_calls_room_14();
      break;
    case 3:
      prisoner_calls_room_460();
      break;
    default:
      giant_calls_room_118();
      npc_turn = -1;
  }
  npc_turn++;
  rtkick(4, send_next_npc_call);
}

/*
Sends the next of the four calls of a beggar to room 14: the
message number is taken from the list beggar_14_calls by the place
beggar_14_next has reached in it, and the place moves on by one.
*/
/* Send the beggar 1 call to room 14. */
STATIC void beggar_1_calls_room_14(void) {
  int room;  /* room identifier or record */

  room = 14;
  setmbk(vmb);
  if (beggar_14_next > 3 || beggar_14_next < 0) {
    beggar_14_next = 0;
  }
  prfmsg(beggar_14_calls[beggar_14_next]);
  send_to_room(room);
  beggar_14_next++;
}

/*
Sends the next of the four calls of a pedlar to room 31.  Nothing
calls it from this file but the calls timer 7:0DF3 (case 1).
*/
/* Send the peddler 1 call to room 31. */
STATIC void peddler_1_calls_room_31(void) {
  int room;  /* room identifier or record */

  room = 31;
  setmbk(vmb);
  if (peddler_31_next > 3 || peddler_31_next < 0) {
    peddler_31_next = 0;
  }
  prfmsg(peddler_31_calls[peddler_31_next]);
  send_to_room(room);
  peddler_31_next++;
}

/*
Sends the next of the four calls of a seller to room 188.  Nothing in
the module calls it.
*/
/* Send the seller 1 call to room 188. */
STATIC void seller_1_calls_room_188(void) {
  int room;  /* room identifier or record */

  room = 188;
  setmbk(vmb);
  if (seller_188_next > 3 || seller_188_next < 0) {
    seller_188_next = 0;
  }
  prfmsg(seller_188_calls[seller_188_next]);
  send_to_room(room);
  seller_188_next++;
}

/*
Sends the next of the four calls of a giant to room 118, but only
while there are monsters in that room (the room record's +0x0E, the
number of monsters here, is not 0).
*/
/* Send the giant call to room 118. */
STATIC void giant_calls_room_118(void) {
  int room;  /* room identifier or record */

  room = 118;
  malptr = advrrms + room;
  setmbk(vmb);
  if (giant_118_next > 3 || giant_118_next < 0) {
    giant_118_next = 0;
  }
  if (malptr->nlcrps != 0) {
    prfmsg(giant_118_calls[giant_118_next]);
    send_to_room(room);
    giant_118_next++;
  }
}

/*
Sends the next of the five calls of a prisoner to room 460, but only
while there are monsters in that room (the room record's +0x0E).
*/
/* Send the prisoner call to room 460. */
STATIC void prisoner_calls_room_460(void) {
  int room;  /* room identifier or record */

  room = 460;
  malptr = advrrms + room;
  setmbk(vmb);
  if (prisoner_460_next > 4 || prisoner_460_next < 0) {
    prisoner_460_next = 0;
  }
  if (malptr->nlcrps != 0) {
    prfmsg(prisoner_460_calls[prisoner_460_next]);
    send_to_room(room);
    prisoner_460_next++;
  }
}

/*
Sends the next of the four calls of a second seller to room 489.
Nothing in the module calls it.
*/
/* Send the seller 2 call to room 489. */
STATIC void seller_2_calls_room_489(void) {
  int room;  /* room identifier or record */

  room = 489;
  setmbk(vmb);
  if (seller_489_next > 3 || seller_489_next < 0) {
    seller_489_next = 0;
  }
  prfmsg(seller_489_calls[seller_489_next]);
  send_to_room(room);
  seller_489_next++;
}

/*
Sends the next of the four calls of a second beggar to room 393.
Nothing in the module calls it.
*/
/* Send the beggar 2 call to room 393. */
STATIC void beggar_2_calls_room_393(void) {
  int room;  /* room identifier or record */

  room = 393;
  setmbk(vmb);
  if (beggar_393_next > 3 || beggar_393_next < 0) {
    beggar_393_next = 0;
  }
  prfmsg(beggar_393_calls[beggar_393_next]);
  send_to_room(room);
  beggar_393_next++;
}

/*
Sends the next of the four calls of a third beggar to room 229
(messages BEG5 to BEG8).  Nothing in the module calls it.
*/
/* Send the beggar 3 call to room 229. */
STATIC void beggar_3_calls_room_229(void) {
  int room;  /* room identifier or record */

  room = 229;
  setmbk(vmb);
  if (beggar_229_next > 3 || beggar_229_next < 0) {
    beggar_229_next = 0;
  }
  prfmsg(beggar_229_calls[beggar_229_next]);
  send_to_room(room);
  beggar_229_next++;
}

/*
Sends the next of the four calls of a second pedlar to room 386.
Nothing in the module calls it.
*/
/* Send the peddler 2 call to room 386. */
STATIC void peddler_2_calls_room_386(void) {
  int room;  /* room identifier or record */

  room = 386;
  setmbk(vmb);
  if (peddler_386_next > 3 || peddler_386_next < 0) {
    peddler_386_next = 0;
  }
  prfmsg(peddler_386_calls[peddler_386_next]);
  send_to_room(room);
  peddler_386_next++;
}

/*
The "players" command: the list of who is playing, run for the
caller.  It tells the first line, then a line for each player who is in a
room and whose second name is not "abcdef" (the name a character has before
it is made) and who is not invisible (the INVISB bit of usrptr->flags):
the name, the second name, the class and the area; then, when the
caller's substate (usrptr->substt) is 1, the closing line.  It sends it to
the caller.
*/
/* List players in game. */
void list_players_in_game(void) {
  int i;

  setmbk(vmb);
  prfmsg(FSTLINE);
  /* one line for each player who is in a room and shows */
  for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
    if (advptr->advrroom != -1 && !sameas(advptr->secnam, "abcdef") &&
        !(usrptr->flags & INVISB)) {
      /* the class names class_names (class, class), the area
         names area_names (area) */
      prfmsg(SCDLINE, advptr->uidnam, advptr->secnam,
             class_names[advptr->class], area_names[advptr->area]);
    }
  }
  if (usrptr->substt == 1) {
    prfmsg(PHRET);
  }
  outprf(usrnum);
}

/*
Sends what has been written for the players to every player who is
in a room, then clears the output buffer.
*/
/* Flush buffered output to players in the affected rooms. */
void send_output_to_all_in_rooms(void) {
  int i;
  struct advent* tlkptr;  /* speaker record */

  for (tlkptr = advarr, i = 0; i < nterms; tlkptr++, i++) {
    if (tlkptr->advrroom != -1) {
      outprf(i);
    }
  }
  clrprf();
}

/*
The "room" command.  With no argument and the sysop key it tells the
caller the number of the room the caller is in; in the demo version it
only says that this does not work there (a registered-version limit).
Anyone else is told "?".
*/
/* Include the room number for operators. */
void tell_sysop_room_number(void) {
  setmbk(vmb);
  if (margc == 1 && haskey(syskey)) {
    if (is_registered == 0) {
      prf("Sorry, but this doesn't work in the demo version.\r");
    } else {
      prfmsg(URROOM, advptr->advrroom);
    }
  } else {
    prf("?\r");
  }
  outprf(usrnum);
}

/*
Takes one off each of six per-skill totals (fight_exp, thief_exp, martial_exp,
wizard_exp, priest_exp and archery_exp) of the current player while the total
is above 550. Nothing in the module calls it.
*/
/* Limit the accumulated skill points. */
STATIC void trim_skill_totals(void) {
  /* each total wears down by one while it is above 550 */
  if (advptr->fight_exp > 550L) {
    advptr->fight_exp--;
  }
  if (advptr->thief_exp > 550L) {
    advptr->thief_exp--;
  }
  if (advptr->martial_exp > 550L) {
    advptr->martial_exp--;
  }
  if (advptr->wizard_exp > 550L) {
    advptr->wizard_exp--;
  }
  if (advptr->priest_exp > 550L) {
    advptr->priest_exp--;
  }
  if (advptr->archery_exp > 550L) {
    advptr->archery_exp--;
  }
}

/*
0060  A table of the 603 monster names, in the order of the monster table
of DAWNMONS.  Each entry is a far pointer to the name and a word that is 0
or 1 (in runs; the first 43 are 0).  The monster timers 7:1549 and 7:1638
read the names (they pass each one to the monster finder 2:1382 and count
down a field of the monster found, +0x30); nothing here reads the word.
The name texts lie in the literal pool after the texts of the routines
before 7:1549, so the original declares the table just before 7:1549.
*/
static struct monster_name {
  char* name; /* +0  the monster's name               */
  int flag;   /* +4  0 or 1 (nothing here reads it)   */
} monster_names[603] = {
    {"weasel", 0},       {"rat", 0},         {"cat", 0},
    {"lynx", 0},         {"owl", 0},         {"snake", 0},
    {"wolverine", 0},    {"panther", 0},     {"lion", 0},
    {"brigand", 0},      {"robber", 0},      {"orc", 0},
    {"highwayman", 0},   {"kobold", 0},      {"zombie", 0},
    {"troll", 0},        {"gnoll", 0},       {"lemure", 0},
    {"piercer", 0},      {"wolf", 0},        {"troglodyte", 0},
    {"hobgoblin", 0},    {"magician", 0},    {"ogre", 0},
    {"gargoyle", 0},     {"babboon", 0},     {"tiger", 0},
    {"bear", 0},         {"python", 0},      {"monkey", 0},
    {"cheetah", 0},      {"wyrm", 0},        {"fireworm", 0},
    {"dragonet", 0},     {"rockworm", 0},    {"imp", 0},
    {"wizard", 0},       {"wyvern", 0},      {"daemon", 0},
    {"gorgon", 0},       {"drake", 0},       {"sorcerer", 0},
    {"devil", 0},        {"Demiter", 1},     {"Cullen", 1},
    {"Enoch", 1},        {"Hersit", 1},      {"Dathon", 1},
    {"Tiyr", 1},         {"Darkarm", 1},     {"Ashter", 1},
    {"Mitron", 1},       {"archmage", 0},    {"Lachius", 1},
    {"Irlan", 1},        {"Rhania", 1},      {"Marcellus", 1},
    {"Palilon", 1},      {"Chadran", 1},     {"Draziek", 1},
    {"Ydrell", 1},       {"giant", 0},       {"Astoran", 1},
    {"Taelin", 1},       {"lizard", 0},      {"icetoad", 0},
    {"roc", 0},          {"wight", 0},       {"saurian", 0},
    {"yeti", 0},         {"goblin", 0},      {"buccaneer", 0},
    {"pirate", 0},       {"seal", 0},        {"seahag", 0},
    {"walrus", 0},       {"crow", 0},        {"seagull", 0},
    {"falcon", 0},       {"vulture", 0},     {"hawk", 0},
    {"albatross", 0},    {"Vermithrax", 1},  {"mastodon", 0},
    {"sabretooth", 0},   {"sloth", 0},       {"caveman", 0},
    {"manticore", 0},    {"medusa", 0},      {"griffin", 0},
    {"nightmare", 0},    {"Mordred", 1},     {"Amodeous", 1},
    {"Zornast", 1},      {"vampire", 0},     {"Izikial", 1},
    {"Marius", 1},       {"ghast", 0},       {"ghost", 0},
    {"lich", 0},         {"phantom", 0},     {"shadow", 0},
    {"ghoul", 0},        {"mummy", 0},       {"slime", 0},
    {"scorpion", 0},     {"witch", 0},       {"scum", 0},
    {"hydra", 0},        {"sphinx", 0},      {"chimera", 0},
    {"naga", 0},         {"golem", 0},       {"dragon", 0},
    {"guard", 0},        {"statue", 0},      {"lavawyrm", 0},
    {"firelich", 0},     {"elemental", 0},   {"harpy", 0},
    {"eagle", 0},        {"Deidra", 0},      {"Sareena", 1},
    {"Sabreena", 1},     {"Konran", 1},      {"Iyoshi", 1},
    {"Rhodan", 1},       {"Onoshita", 1},    {"Ishitara", 1},
    {"Nakanita", 1},     {"cobra", 0},       {"worm", 0},
    {"snakeman", 0},     {"slug", 0},        {"leech", 0},
    {"Lachisis", 1},     {"Aragon", 1},      {"Vulcan", 1},
    {"Sebastipol", 1},   {"Atobodai", 1},    {"Bemmi", 1},
    {"Catisonu", 1},     {"Delsai", 1},      {"Ectua", 1},
    {"Fuji", 1},         {"Gama", 1},        {"Husaki", 1},
    {"Itasui", 1},       {"Jaki", 1},        {"Khama", 1},
    {"Lomuto", 1},       {"Mia", 1},         {"Noboru", 1},
    {"Okani", 1},        {"Puzu", 1},        {"Quaroi", 1},
    {"Rhitori", 1},      {"Satakai", 1},     {"Toritusa", 1},
    {"Uni", 1},          {"Vyami", 1},       {"Walatasa", 1},
    {"Xako", 1},         {"Yori", 1},        {"Zumikama", 1},
    {"Tallos", 1},       {"Angela", 1},      {"Rotani", 1},
    {"Torian", 1},       {"Ulnia", 1},       {"Veam", 1},
    {"Walt", 1},         {"Dick", 1},        {"Privel", 1},
    {"Pusiun", 1},       {"Qurithian", 1},   {"Rhirrill", 1},
    {"Stakkiol", 1},     {"Titiusan", 1},    {"Snipe", 1},
    {"Valliat", 1},      {"Watasak", 1},     {"Xemmos", 1},
    {"Yiapth", 1},       {"Phaklor", 1},     {"Qir", 1},
    {"Rippor", 1},       {"Staid", 1},       {"Oorill", 1},
    {"Ussipic", 1},      {"Byiffon", 1},     {"Whahafen", 1},
    {"Akkossion", 1},    {"Klimbee", 1},     {"Pyros", 1},
    {"Aroint", 1},       {"Fitor", 1},       {"Sakios", 1},
    {"Tsusad", 1},       {"Wereth", 1},      {"Zmi", 1},
    {"Asdad", 1},        {"Jakoz", 1},       {"Ithenia", 1},
    {"Argus", 1},        {"Qssiiti", 1},     {"Pporuu", 1},
    {"Sssstii", 1},      {"Ooriiio", 1},     {"Ussilii", 1},
    {"Iifuoxu", 1},      {"Waaenuu", 1},     {"Kkoionii", 1},
    {"Ooimziee", 1},     {"Posiiuu", 1},     {"Aoinxxi", 1},
    {"Iiitoruu", 1},     {"Saaazioi", 1},    {"Sssusaii", 1},
    {"Weeereiiu", 1},    {"Zzzmioou", 1},    {"Asssaii", 1},
    {"Jaozzzii", 1},     {"Ithhheiaa", 1},   {"Slade", 1},
    {"Cright", 1},       {"Rhock", 1},       {"Druss", 1},
    {"Schale", 1},       {"Belam", 1},       {"Fatch", 1},
    {"Chryss", 1},       {"Darkin", 1},      {"Gorakin", 1},
    {"Zelbakin", 1},     {"Onasikin", 1},    {"Pharkin", 1},
    {"Arlokin", 1},      {"Falakin", 1},     {"Zorikin", 1},
    {"Shamkin", 1},      {"Breskin", 1},     {"Anixakin", 1},
    {"Salskin", 1},      {"Kalakin", 1},     {"Swenkin", 1},
    {"Regikin", 1},      {"Firnkin", 1},     {"Whaikin", 1},
    {"Delfkin", 1},      {"Huokin", 1},      {"Lharlkin", 1},
    {"Santkin", 1},      {"Palikin", 1},     {"Goskin", 1},
    {"Lasakin", 1},      {"Quorkin", 1},     {"Shekin", 1},
    {"Simbikin", 1},     {"Duskkin", 1},     {"lavalich", 1},
    {"salamander", 1},   {"firewight", 1},   {"lavaworm", 1},
    {"riaska", 1},       {"pyrosnake", 1},   {"lavatroll", 1},
    {"deathknight", 1},  {"eyepod", 1},      {"airshark", 1},
    {"hellhound", 1},    {"deathsteed", 1},  {"fireimp", 1},
    {"assassin", 1},     {"mage", 1},        {"priest", 1},
    {"thief", 1},        {"fighter", 1},     {"thamaturge", 1},
    {"firesprite", 1},   {"pixie", 1},       {"moltenman", 1},
    {"bladesman", 1},    {"ninja", 1},       {"samurai", 1},
    {"cutthroat", 1},    {"sailor", 1},      {"paladin", 1},
    {"soulstealer", 1},  {"berserker", 1},   {"freebooter", 1},
    {"warrior", 1},      {"Galahad", 1},     {"Arthur", 1},
    {"Gwenivere", 1},    {"Gawain", 1},      {"Perceval", 1},
    {"Morgana", 1},      {"Lancelot", 1},    {"Uther", 1},
    {"Prithon", 1},      {"Nathan", 1},      {"Conan", 1},
    {"Genghis", 1},      {"Christopher", 1}, {"Solomon", 1},
    {"Sheba", 1},        {"Mystrial", 1},    {"Hercules", 1},
    {"Joshua", 1},       {"Romulus", 1},     {"Callista", 1},
    {"Augustus", 1},     {"Destrin", 1},     {"Qistor", 1},
    {"Lamastin", 1},     {"Realan", 1},      {"Welada", 1},
    {"Scinca", 1},       {"Espresin", 1},    {"Acabar", 1},
    {"Porita", 1},       {"Daqua", 1},       {"Sida", 1},
    {"Balanx", 1},       {"Morantha", 1},    {"Plia", 1},
    {"Zalgora", 1},      {"Dreax", 1},       {"Stanila", 1},
    {"Likarn", 1},       {"Illiana", 1},     {"Plewan", 1},
    {"Frestal", 1},      {"Stangor", 1},     {"Knostak", 1},
    {"Swillta", 1},      {"Rhubec", 1},      {"Qwesat", 1},
    {"Khillan", 1},      {"Dwoura", 1},      {"Nyall", 1},
    {"Codsai", 1},       {"brawler", 1},     {"prowler", 1},
    {"cutpurse", 1},     {"sneakthief", 1},  {"barbarian", 1},
    {"ruffian", 1},      {"pimp", 1},        {"slaver", 1},
    {"rogue", 1},        {"mercenary", 1},   {"Magog", 1},
    {"Suriog", 1},       {"Restog", 1},      {"Awalog", 1},
    {"Dewog", 1},        {"Gariog", 1},      {"Ogiog", 1},
    {"Lerrog", 1},       {"Chaog", 1},       {"Stewog", 1},
    {"Distog", 1},       {"Jikog", 1},       {"Kelog", 1},
    {"Vosog", 1},        {"Zaphog", 1},      {"Treesog", 1},
    {"Iliog", 1},        {"Stretog", 1},     {"Quaog", 1},
    {"Millog", 1},       {"Tyorog", 1},      {"Algog", 1},
    {"Minnog", 1},       {"Brucog", 1},      {"Dasilog", 1},
    {"Churlog", 1},      {"Plifog", 1},      {"Dennog", 1},
    {"Bhurfog", 1},      {"Lhamog", 1},      {"Niallin", 1},
    {"Blackjack", 1},    {"Pegleg", 1},      {"Longjohn", 1},
    {"One-eye", 1},      {"Scurvyjim", 1},   {"Bigbadbob", 1},
    {"Rederic", 1},      {"Sloppyjoe", 1},   {"Blackbart", 1},
    {"Killercain", 1},   {"Dirtydave", 1},   {"Onetooth", 1},
    {"Billyboy", 1},     {"Birdbrain", 1},   {"Stinkysam", 1},
    {"Wierdo", 1},       {"Rumlover", 1},    {"Garygold", 1},
    {"Widowmaker", 1},   {"Thenoose", 1},    {"Twofingers", 1},
    {"Mactheknife", 1},  {"Deadlydan", 1},   {"Samsnitch", 1},
    {"Denholm Hart", 1}, {"Grakin", 1},      {"Zeakin", 1},
    {"Oikin", 1},        {"Parkin", 1},      {"Aokin", 1},
    {"Flakin", 1},       {"Zokin", 1},       {"Samkin", 1},
    {"Beskin", 1},       {"Anikin", 1},      {"Slakin", 1},
    {"Klokin", 1},       {"Senkin", 1},      {"Rekin", 1},
    {"Firkin", 1},       {"Whikin", 1},      {"Delkin", 1},
    {"Hukin", 1},        {"Larlkin", 1},     {"Pelicol", 1},
    {"Zerikcol", 1},     {"Vincol", 1},      {"Damicol", 1},
    {"Sincol", 1},       {"Kialcol", 1},     {"Qucol", 1},
    {"Wercol", 1},       {"Azicol", 1},      {"Pliocol", 1},
    {"Dyocol", 1},       {"Whycol", 1},      {"Mikcol", 1},
    {"Eddcol", 1},       {"Sadicol", 1},     {"Dennicol", 1},
    {"Dariscol", 1},     {"Jharlcol", 1},    {"Nijcol", 1},
    {"Vixcol", 1},       {"Klomcol", 1},     {"Azilcol", 1},
    {"Niodcol", 1},      {"Fharilcol", 1},   {"Xyicol", 1},
    {"Jilcol", 1},       {"Dandcol", 1},     {"Feecol", 1},
    {"Colicol", 1},      {"Milkcol", 1},     {"Eiricol", 1},
    {"Tresacol", 1},     {"Yiddicol", 1},    {"Umpicol", 1},
    {"Isiscol", 1},      {"Oldsicol", 1},    {"Pleecicol", 1},
    {"Aisancol", 1},     {"Strumcol", 1},    {"Dalocol", 1},
    {"Frediscol", 1},    {"Gannecol", 1},    {"Huicol", 1},
    {"Jawicol", 1},      {"Zimmicol", 1},    {"Lydiacol", 1},
    {"Plootcol", 1},     {"Numicol", 1},     {"Qazipcol", 1},
    {"Whazicol", 1},     {"Bevericol", 1},   {"Fawicol", 1},
    {"Mikwacol", 1},     {"Vaelcol", 1},     {"Khausicol", 1},
    {"Hifficol", 1},     {"Peelpicol", 1},   {"Khannicol", 1},
    {"Sacol", 1},        {"Uricol", 1},      {"Polilcol", 1},
    {"Breicol", 1},      {"Farricol", 1},    {"Dallhiss", 1},
    {"Pluchiss", 1},     {"Werhiss", 1},     {"Nalhiss", 1},
    {"Chuchiss", 1},     {"Fachiss", 1},     {"Silhiss", 1},
    {"Ryhiss", 1},       {"Thathiss", 1},    {"Slachiss", 1},
    {"Unghiss", 1},      {"Shishiss", 1},    {"Frilhiss", 1},
    {"Kodhiss", 1},      {"Plishiss", 1},    {"Brohiss", 1},
    {"Stryhiss", 1},     {"Ovinhiss", 1},    {"Alihiss", 1},
    {"puma", 1},         {"boar", 1},        {"gorilla", 1},
    {"Sadismer", 1},     {"Dencamer", 1},    {"Leirhamer", 1},
    {"Wisimer", 1},      {"Astomer", 1},     {"Orofmer", 1},
    {"Quarmer", 1},      {"Plamer", 1},      {"Ilimer", 1},
    {"Chaldmer", 1},     {"Kitomer", 1},     {"Strumer", 1},
    {"Nielmer", 1},      {"Fruinmer", 1},    {"Yikamer", 1},
    {"Dastemer", 1},     {"Lipomer", 1},     {"Xyntimer", 1},
    {"Riosamer", 1},     {"Jhalmer", 1},     {"Bevamer", 1},
    {"Ehlmer", 1},       {"Intomer", 1},     {"Swikmer", 1},
    {"Nikomer", 1},      {"Khalimer", 1},    {"Bomdimer", 1},
    {"Sudimer", 1},      {"Drewmer", 1},     {"Munimer", 1},
    {"Alban", 1},        {"Osoban", 1},      {"Hyniban", 1},
    {"Whyuban", 1},      {"Stawban", 1},     {"Chaoban", 1},
    {"Plonban", 1},      {"Miklban", 1},     {"Quarmban", 1},
    {"Uriban", 1},       {"Ploaban", 1},     {"Dalban", 1},
    {"Hijoban", 1},      {"Yilliban", 1},    {"Ghoban", 1},
    {"Zulban", 1},       {"Plosban", 1},     {"Eriban", 1},
    {"Fresban", 1},      {"Redban", 1},      {"Jidiban", 1},
    {"Midoban", 1},      {"Dewban", 1},      {"Lewaban", 1},
    {"Cavenban", 1},     {"Yipban", 1},      {"Dexiban", 1},
    {"Zaroban", 1},      {"Minuban", 1},     {"Higiban", 1},
    {"Daqiban", 1},      {"Nuniban", 1},     {"Polbiban", 1},
    {"Frabban", 1},      {"Inoban", 1},      {"Etiban", 1},
    {"Voreban", 1},      {"Llyban", 1},      {"Bernban", 1},
    {"Greywing", 1},     {"Blackwing", 1},   {"Whitewing", 1},
    {"Bluewing", 1},     {"Razorwing", 1},   {"Goosewing", 1},
    {"Dreadwing", 1},    {"Bloodwing", 1},   {"Deathwing", 1},
    {"Powerwing", 1},    {"Swordwing", 1},   {"Steelwing", 1},
    {"Goldwing", 1},     {"Silverwing", 1},  {"Redwing", 1},
    {"Ironwing", 1},     {"Hawkwing", 1},    {"Ghostwing", 1},
    {"Azurewing", 1},    {"Copperwing", 1},  {"Finn", 1}};

/*
The monster counter timer, run by the kernel every 10 seconds and
starting itself again every 9.  For every player in a room it looks in the
player's room for each of the 603 monster names of the table and counts
down by one the word at +0x30 of a monster found, while it is 1 or more.
*/
/* Count down monster timers. */
STATIC void count_down_monster_timers(void) {
  int i;
  int j;

  for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
    if (advptr->advrroom != -1) {
      /* the room record of the player's room, 100 bytes each */
      advlptr = advrrms + advptr->advrroom;
      /* the monster's count, +0x30, goes down by one */
      for (j = 0; j < 603; j++) {
        if ((crpsptr = find_monster_here_2(monster_names[j].name)) != NULL &&
            crpsptr->stunned >= 1) {
          crpsptr->stunned--;
        }
      }
    }
  }
  rtkick(9, count_down_monster_timers);
}

/*
The monster timer, run by the kernel every 13 seconds and starting
itself again every 9.  For every player in a room with monsters in it who
is not of class 6 (the sysop class) and whose words ghost, stone and
invtmr are all 0 (dead, and the like), it looks in the room for each of
the first 602 monster names of the table and lets a monster whose +0x30
count is 0 attack the player.  Then a player who is in a fight (monster
number 1) with hit points below the maximum is shown the hit points, and
a poisoned one (poison above 0) loses as many hit points as the poison,
which wears off by one each time, and may die of it.
*/
/* Advance monster attacks and poison damage. */
STATIC void monster_attacks_and_poison(void) {
  int i;
  int j;

  setmbk(vmb);
  for (advptr = advarr, i = 0; i < nterms; advptr++, i++) {
    if (advptr->advrroom != -1) {
      /* the room record of the player's room, 100 bytes each */
      advlptr = advrrms + advptr->advrroom;
      /* monsters here (+0x0E), the player is not dead, not of
         class 6 and stone and invtmr are 0 */
      if (advrrms[advptr->advrroom].nlcrps >= 1 && advptr->ghost == 0 &&
          advptr->class != 6 && advptr->stone == 0 && advptr->invtmr == 0) {
        prf("\r");
        /* a monster whose count is 0 attacks the player */
        for (j = 0; j < 602; j++) {
          if ((crpsptr = find_monster_here_2(monster_names[j].name)) != NULL &&
              crpsptr->stunned == 0) {
            monster_attacks_player(advptr);
          }
        }
        /* in a fight and hurt: poison bites, else just show the
           hit points (hitpts of hitmax) */
        if (advptr->monnum == 1 && advptr->hitpts < advptr->hitmax) {
          if (advptr->poison > 0) {
            /* the poison, poison, wears off by one and
               takes as many hit points */
            advptr->poison--;
            advptr->hitpts -= advptr->poison;
            revive_or_ghost_player(advptr);
            prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
          } else {
            prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
          }
          outprf(advptr->station);
        }
      }
    }
  }
  rtkick(9, monster_attacks_and_poison);
}

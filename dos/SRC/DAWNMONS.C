/***************************************************************************
 *                                                                         *
 *   DAWNMONS.C                                                            *
 *                                                                         *
 *   The Islands of Dawn: the monsters.  The table of the 603 monsters     *
 *   (name, hit points, armour class, level, experience and the working    *
 *   values of each), the timers that run the four rounds of the           *
 *   monsters' actions, the attack routines of the kinds of monster        *
 *   (spell casters, dragons, hydras, martial artists, birds, poisoners,   *
 *   giants, wyrms and medusas), the sounds heard from rooms nearby, and   *
 *   the routines that put chests and special monsters into the rooms.     *
 *                                                                         *
 **************************************************************************/

/*
DAWNMONS_OWNER is not defined: the header's externs for the monster table
and the monster pointer stay in force, so the routines that come before
their definitions reach them through their own segment (mov ax,SEG; mov
es,ax; les bx,es:[7F46]), as the original does.  The table is defined
between 8:4F1A and 8:58B1 (below); the pointer is defined after the last
function.
*/

#include "gcomm.h"
#include "majorbbs.h"
#include "dawn.h"
#include "cptdtxt.h"
#include "cptdrms.h"

/*
The file's own functions that no other file calls.
*/
STATIC void monster_round_1(void);
STATIC void monster_round_2(void);
STATIC void monster_round_3(void);
STATIC void monster_round_4(void);
STATIC void move_monster_44_between_rooms(void);
STATIC void move_monster_82_between_rooms(void);
STATIC void move_monster_224_between_rooms(void);
STATIC void spell_caster_attacks_player(struct advent* plr);
STATIC void dragon_attacks_player(struct advent* plr);
STATIC void hydra_attacks_player(struct advent* plr);
STATIC void martial_arts_monster_attack(struct advent* plr);
STATIC void bird_monster_attack(struct advent* plr);
STATIC void poisonous_monster_attack(struct advent* plr);
STATIC void giant_monster_attack(struct advent* plr);
STATIC void wyrm_monster_attack(struct advent* plr);
STATIC void medusa_monster_attack(struct advent* plr);
STATIC void put_challenger_monster(void);
STATIC void flap_sounds_near_room_370(void);
STATIC void clang_sounds_near_room_335(void);
STATIC void ice_scrape_sounds_near_451(void);
STATIC void prisoner_cries_to_room_370(void);
STATIC void wake_monster_and_drop_items(void);
STATIC void put_elemental_monster(void);

/*
The variables that the routines of this file keep between calls, in
data-layout order (data segment 19, 0000-0011).  They are the "static"
variables of the routines named at each one, in the order of the routines
in the file; each is declared as a static of its routine.
The three routines that start the rounds with a switch on a counter (chg)
are 8:0558, 8:05A7 and 8:0636; each of the other six routines that make
monsters counts its calls (ctr) and tests the count against 1, 2, 3 and so
on (the call number decides which room or rooms it fills); at the end of
its count it starts again.  The seventh counter, 7F44, lies after the
table because its routine (8:58B1) comes after the table in the file.
*/

/*
Starts the 15-second timer of the first monster round: when it expires
the routine at 8:0558 runs.  The module's startup code calls it.
Original address: 8:0000.
*/
void start_monster_round_1_timer(void) { rtkick(15, monster_round_1); }

/*
Starts the 5-second timer of the second monster round (routine 8:05A7).
Original address: 8:0018.
*/
void start_monster_round_2_timer(void) { rtkick(5, monster_round_2); }

/*
Starts the 10-second timer of the third monster round (routine 8:0601).
Original address: 8:0030.
*/
void start_monster_round_3_timer(void) { rtkick(10, monster_round_3); }

/*
Starts the 10-second timer of the fourth monster round (routine 8:0636).
Original address: 8:0048.
*/
void start_monster_round_4_timer(void) { rtkick(10, monster_round_4); }

/*
Puts a chest (number 91 of the item table) into fourteen rooms.  The module's
startup code calls it once.  Fourteen room numbers are thrown first, two for
each of seven stretches of rooms (66 to 111, 121 to 171, 175 to 245, 252 to
323, 336 to 370, 371 to 451 and 462 to 516); then the chest is put into each
of the fourteen rooms in turn (a room record is 100 bytes in the room array).
Original address: 8:0060.
*/
void put_chests_in_rooms(void) {
  int a = throw_dice(66, 111);
  int b = throw_dice(121, 171);
  int c = throw_dice(175, 245);
  int d = throw_dice(252, 323);
  int e = throw_dice(336, 370);
  int f = throw_dice(371, 451);
  int g = throw_dice(462, 516);
  int h = throw_dice(66, 111);
  int i = throw_dice(121, 171);
  int j = throw_dice(175, 245);
  int k = throw_dice(252, 323);
  int l = throw_dice(336, 370);
  int m = throw_dice(371, 451);
  int n = throw_dice(462, 516);
  int stufno;

  /* all fourteen rooms are thrown before the first chest is put */
  /* the chest (item 91) is put into every one of the rooms; the */
  /* room pointer is the room array entry of the thrown number */
  stufno = 91;
  malptr = advrrms + a;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + b;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + c;
  put_room_item(malptr, &loots[stufno]);
  /* the room thrown from the fourth stretch (252 to 323) */
  malptr = advrrms + d;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + e;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + f;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + g;
  put_room_item(malptr, &loots[stufno]);
  /* the second throw of each stretch, in the same order */
  malptr = advrrms + h;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + i;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + j;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + k;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + l;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + m;
  put_room_item(malptr, &loots[stufno]);
  malptr = advrrms + n;
  put_room_item(malptr, &loots[stufno]);
}

/*
The first monster round.  Each time its timer expires it runs the next of
three monster makers (one per call, starting over after the last), then
starts the 10-second timer again.  The counter (the call number) is at
0000; it is reset to -1 and incremented to 0 after the last maker.
Original address: 8:0558.
*/
STATIC void monster_round_1(void) {
  static int monster_round_1_chg; /* the call number */
  switch (monster_round_1_chg) {
    case 0:
      move_monster_44_between_rooms();
      break;
    case 1:
      move_monster_82_between_rooms();
      break;
    case 2:
      move_monster_224_between_rooms();
      break;
    default:
      move_monster_44_between_rooms();
      monster_round_1_chg = -1; /* start over */
  }
  /* next call: the next maker */
  monster_round_1_chg++;
  /* ask to be called again */
  rtkick(10, monster_round_1);
}

/*
The second monster round.  Each time its timer expires it runs one of two
monster makers (8:58B1 and 8:4927, one per call, starting over after the
second), then starts the 100-second timer again.  The counter is at 0002.
Original address: 8:05A7.
*/
STATIC void monster_round_2(void) {
  static int monster_round_2_chg; /* the call number */
  setmbk(vmb);                    /* use the game texts */
  switch (monster_round_2_chg) {
    case 0:
      put_elemental_monster();
      break;
    case 1:
      put_challenger_monster();
      break;
    default:
      put_elemental_monster();
      monster_round_2_chg = -1; /* start over */
  }
  /* next call: the next maker */
  monster_round_2_chg++;
  /* ask to be called again */
  rtkick(100, monster_round_2);
}

/*
The third monster round: runs the monster maker at 8:4F1A, then starts
the 900-second timer again.
Original address: 8:0601.
*/
STATIC void monster_round_3(void) {
  setmbk(vmb); /* use the game texts */
  wake_monster_and_drop_items();
  /* ask to be called again */
  rtkick(900, monster_round_3);
}

/*
The fourth monster round.  Each time its timer expires it runs the next of
four monster makers (one per call, starting over after the last), then
starts the 5-second timer again.  The counter is at 0004.
Original address: 8:0636.
*/
STATIC void monster_round_4(void) {
  static int monster_round_4_chg; /* the call number */
  switch (monster_round_4_chg) {
    case 0:
      flap_sounds_near_room_370();
      break;
    case 1:
      ice_scrape_sounds_near_451();
      break;
    case 2:
      clang_sounds_near_room_335();
      break;
    default:
      prisoner_cries_to_room_370();
      monster_round_4_chg = -1; /* start over */
  }
  /* next call: the next maker */
  monster_round_4_chg++;
  /* ask to be called again */
  rtkick(5, monster_round_4);
}

/*
A monster attacks the player.  The monster is the one the monster pointer
holds (the working monster), the player is the current player record, and
plr is that same record (it is only used to tell the others in the room).
Three dice are thrown first: a (1-101) decides whether the monster gets
through (it needs 25 or more), b (1-101) is held against the player's skill
and c (1-1001) is the chance of a stunning blow.  The strength s of a blow is
thrown by the monster's level (1d3, 1d6, 1d10, 2d15 or 3d20) plus the
monster's word at +0x14.
A monster whose word at +0x16 is 2 or less does not fight a player whose
alignment (align) is 2 or less, and no monster fights an invisible player:
the fight is cleared (monnum set to 0).  The same happens when the player's
word invtmr is 1 and the monster's word at +0x04 is 0.
On a of 25 or more a monster with a special attack (flag bits 8, 4 or 0x8000
of +0x32, the word +0x26 equal to 2, 3 or 4, or the monster number 31, 61 or
108) hands over to its own routine.  Any other monster hits for s plus the
player's armour class less 10, unless the player's skill beats b: the
martial arts rank (martial_rank) for a player with no weapon, the fighting rank
(fight_rank) for one with a weapon, times 6 less the monster's level.  A blow
of no strength is only reported.  A real blow takes the hit points (hitpts)
and marks the fight (monnum set to 1); a c of 950 or more with hit points left
stuns the player (stuntmr up by 2) and tells the room.  On a of less than 25
the monster misses, and the text says the blow was stopped by the hand, the
weapon or (class 8, the esper) the mental shield.  Last, the player is
revived or made a ghost.
A monster whose +0x26 is 1 has a proper name: its texts (the ones numbered
one higher) leave out the "The".
Original address: 8:0685.
*/
void monster_attacks_player(struct advent* plr) {
  int a = throw_dice(1, 101);  /* the monster gets through on 25 */
  int b = throw_dice(1, 101);  /* held against the player's skill */
  int c = throw_dice(1, 1001); /* 950 or more stuns the player */
  int o;                       /* (the dice before the damage word) */
  int s;                       /* the strength of the blow */

  setmbk(vmb); /* use the game texts */
  /* the blow's strength grows with the monster's level (+0x0C): */
  /* 1d3, 1d6, 1d10, 2d15 and 3d20, plus its word at +0x14 */
  if (crpsptr->level < 5) {
    o = throw_dice(1, 3);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 5 && crpsptr->level < 10) {
    o = throw_dice(1, 6);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 10 && crpsptr->level < 15) {
    o = throw_dice(1, 10);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 15 && crpsptr->level < 20) {
    o = throw_dice(2, 15);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 20) {
    o = throw_dice(3, 20);
    s = o + crpsptr->damage;
  }
  /* a monster that does not fight this player (alignment align), or */
  /* an invisible player: the fight is cleared (monnum) */
  if ((crpsptr->align <= 2 && advptr->align <= 2) || (usrptr->flags & INVISB)) {
    advptr->monnum = 0;
    return;
  }
  if (advptr->invtmr == 1 && crpsptr->seehid == 0) {
    advptr->monnum = 0;
    return;
  }
  if (a >= 25) {
    /* the monsters with their own attack routine, each of which */
    /* ends the attack itself */
    if (crpsptr->flagbits & 8) {
      dragon_attacks_player(advptr);
      return;
    } else if (crpsptr->flagbits & 4) {
      spell_caster_attacks_player(advptr);
      return;
    } else if (crpsptr->flagbits & 0x8000) {
      martial_arts_monster_attack(advptr);
      return;
    } else if (crpsptr->attkind == 2) {
      poisonous_monster_attack(advptr);
      return;
    } else if (crpsptr->number == 31) {
      wyrm_monster_attack(advptr);
      return;
    } else if (crpsptr->number == 61) {
      giant_monster_attack(advptr);
      return;
    } else if (crpsptr->number == 108) {
      hydra_attacks_player(advptr);
      return;
    } else if (crpsptr->attkind == 3) {
      medusa_monster_attack(advptr);
      return;
    } else if (crpsptr->attkind == 4) {
      bird_monster_attack(advptr);
      return;
    } else {
      /* the blow: s plus the player's armour class (AC) less 10 */
      s = advptr->AC + s - 10;
      if (advptr->weapon == 0 &&
          advptr->martial_rank * 6 - crpsptr->level > b) {
        /* bare hands (martial arts rank martial_rank) turn the
           blow */
        if (crpsptr->attkind != 1) {
          prfmsg(HANBLOC, crpsptr->name);
          outprf(advptr->station);
        } else {
          prfmsg(HANBLOC1, crpsptr->name);
          outprf(advptr->station);
        }
      } else if (advptr->weapon > 0 &&
                 advptr->fight_rank * 6 - crpsptr->level > b) {
        /* the weapon (fighting rank fight_rank) turns the blow */
        if (crpsptr->attkind != 1) {
          prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
          outprf(advptr->station);
        } else {
          prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
          outprf(advptr->station);
        }
      } else if (s <= 0) {
        /* the blow does no damage: it is only said, then the */
        /* attack is over (no revive) */
        if (crpsptr->attkind != 1) {
          prfmsg(ATTABS, crpsptr->name);
        } else {
          prfmsg(ATTABS1, crpsptr->name);
        }
        outprf(advptr->station);
        return;
      } else if (crpsptr->weapon > 0) {
        /* the monster hits with a weapon (+0x1E is its number */
        /* in the weapon names): the fight is marked (monnum) and
         */
        /* the hit points go; a stun roll of 950 or more with */
        /* hit points left stuns the player (stuntmr up by 2) */
        if (crpsptr->attkind != 1) {
          prfmsg(THITSW, crpsptr->name, wepons[crpsptr->weapon]);
          outprf(advptr->station);
          advptr->monnum = 1;
          advptr->hitpts -= s;
          if (c >= 950 && advptr->hitpts > 0) {
            advptr->stuntmr += 2;
            prfmsg(STUNBYB);
            outprf(advptr->station);
            prfmsg(ISSTUN, advptr->tempnam);
            send_to_others_in_room(plr);
          }
        } else {
          prfmsg(HITSW, crpsptr->name, wepons[crpsptr->weapon]);
          outprf(advptr->station);
          advptr->monnum = 1;
          advptr->hitpts -= s;
          if (c >= 950 && advptr->hitpts > 0) {
            advptr->stuntmr += 2;
            prfmsg(STUNBYB);
            outprf(advptr->station);
            prfmsg(ISSTUN, advptr->tempnam);
            send_to_others_in_room(plr);
          }
        }
      } else {
        /* the monster hits with no weapon, the same way */
        if (crpsptr->attkind != 1) {
          prfmsg(HITYOU, crpsptr->name);
          outprf(advptr->station);
          advptr->monnum = 1;
          advptr->hitpts -= s;
          if (c >= 950 && advptr->hitpts > 0) {
            advptr->stuntmr += 2;
            prfmsg(STUNBYB);
            outprf(advptr->station);
            prfmsg(ISSTUN, advptr->tempnam);
            send_to_others_in_room(plr);
          }
        } else {
          prfmsg(HITYOU1, crpsptr->name);
          outprf(advptr->station);
          advptr->monnum = 1;
          advptr->hitpts -= s;
          if (c >= 950 && advptr->hitpts > 0) {
            advptr->stuntmr += 2;
            prfmsg(STUNBYB);
            outprf(advptr->station);
            prfmsg(ISSTUN, advptr->tempnam);
            send_to_others_in_room(plr);
          }
        }
      }
    }
    revive_or_ghost_player(advptr);
  } else {
    /* the monster misses: a hand, a weapon or a mental shield */
    /* stopped it */
    if (advptr->weapon == 0) {
      if (advptr->class == 8) {
        if (crpsptr->attkind != 1) {
          prfmsg(MENBLOC, crpsptr->name);
          outprf(advptr->station);
        } else {
          prfmsg(MENBLOC1, crpsptr->name);
          outprf(advptr->station);
        }
      } else {
        if (crpsptr->attkind != 1) {
          prfmsg(HANBLOC, crpsptr->name);
          outprf(advptr->station);
        } else {
          prfmsg(HANBLOC1, crpsptr->name);
          outprf(advptr->station);
        }
      }
      revive_or_ghost_player(advptr);
    } else {
      if (crpsptr->attkind != 1) {
        prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
        outprf(advptr->station);
      } else {
        prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
        outprf(advptr->station);
      }
      revive_or_ghost_player(advptr);
    }
  }
}

/*
Moves one monster (entry 44 of the monster table) from room to room.  A timer
routine calls it; the call number (the counter at 19:0006, 1 to 10, then
starting over) decides which of ten fixed pairs of rooms is used.  In each
step the monster is put in the first room and the players there are told
that it has just come in (the name, +0x00 of its table entry, is the text's
argument); the players of the second room are told that it went away, and
that room's monster count (+0x0E) is set to 0.
Original address: 8:0F23.
*/
STATIC void move_monster_44_between_rooms(void) {
  static int move44_step = 1; /* the call number */
  setmbk(vmb);                /* use the game texts */
  if (move44_step == 1) {
    /* step 1: in to room 25, away from room 21 */
    malptr = advrrms + 25;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTN, creeps[44].name);
    send_to_room(25);
    malptr = advrrms + 21;
    prfmsg(WENTSO, creeps[44].name);
    send_to_room(21);
    malptr->nlcrps = 0; /* no monsters left there (+0x0E) */
  } else if (move44_step == 2) {
    /* step 2: in to room 21, away from room 25 */
    malptr = advrrms + 21;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTS, creeps[44].name);
    send_to_room(21);
    malptr = advrrms + 25;
    prfmsg(WENTNO, creeps[44].name);
    send_to_room(25);
    malptr->nlcrps = 0;
  } else if (move44_step == 3) {
    /* step 3: in to room 10, away from room 21 */
    malptr = advrrms + 10;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTW, creeps[44].name);
    send_to_room(10);
    malptr = advrrms + 21;
    prfmsg(WENTEA, creeps[44].name);
    send_to_room(21);
    malptr->nlcrps = 0;
  } else if (move44_step == 4) {
    /* step 4: in to room 8, away from room 10 */
    malptr = advrrms + 8;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTW, creeps[44].name);
    send_to_room(8);
    malptr = advrrms + 10;
    prfmsg(WENTEA, creeps[44].name);
    send_to_room(10);
    malptr->nlcrps = 0;
  } else if (move44_step == 5) {
    /* step 5: in to room 16, away from room 8 */
    malptr = advrrms + 16;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTS, creeps[44].name);
    send_to_room(16);
    malptr = advrrms + 8;
    prfmsg(WENTNO, creeps[44].name);
    send_to_room(8);
    malptr->nlcrps = 0;
  } else if (move44_step == 6) {
    /* step 6: in to room 8, away from room 16 */
    malptr = advrrms + 8;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTN, creeps[44].name);
    send_to_room(8);
    malptr = advrrms + 16;
    prfmsg(WENTSO, creeps[44].name);
    send_to_room(16);
    malptr->nlcrps = 0;
  } else if (move44_step == 7) {
    /* step 7: in to room 9, away from room 8 */
    malptr = advrrms + 9;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTW, creeps[44].name);
    send_to_room(9);
    malptr = advrrms + 8;
    prfmsg(WENTEA, creeps[44].name);
    send_to_room(8);
    malptr->nlcrps = 0;
  } else if (move44_step == 8) {
    /* step 8: in to room 8, away from room 9 */
    malptr = advrrms + 8;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTE, creeps[44].name);
    send_to_room(8);
    malptr = advrrms + 9;
    prfmsg(WENTWE, creeps[44].name);
    send_to_room(9);
    malptr->nlcrps = 0;
  } else if (move44_step == 9) {
    /* step 9: in to room 10, away from room 8 */
    malptr = advrrms + 10;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTE, creeps[44].name);
    send_to_room(10);
    malptr = advrrms + 8;
    prfmsg(WENTWE, creeps[44].name);
    send_to_room(8);
    malptr->nlcrps = 0;
  } else if (move44_step == 10) {
    /* step 10: in to room 21, away from room 10 */
    malptr = advrrms + 21;
    put_room_monster(malptr, &creeps[44]);
    prfmsg(JUSENTE, creeps[44].name);
    send_to_room(21);
    malptr = advrrms + 10;
    prfmsg(WENTWE, creeps[44].name);
    send_to_room(10);
    malptr->nlcrps = 0;
  } else {
    /* past the last step: start over (the increment below makes it 1) */
    move44_step = 0;
  }
  /* next call: the next step */
  move44_step++;
}

/*
The same kind of move for entry 82 of the monster table, over twelve steps
(the counter at 19:0008, 1 to 12, then starting over).  Steps 2 and 7 repeat
steps 12 and 1 exactly.
Original address: 8:15CA.
*/
STATIC void move_monster_82_between_rooms(void) {
  static int move82_step = 1; /* the call number */
  setmbk(vmb);                /* use the game texts */
  if (move82_step == 1) {
    /* step 1: in to room 1, away from room 5 */
    malptr = advrrms + 1;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTW, creeps[82].name);
    send_to_room(1);
    malptr = advrrms + 5;
    prfmsg(WENTEA, creeps[82].name);
    send_to_room(5);
    malptr->nlcrps = 0; /* no monsters left there (+0x0E) */
  } else if (move82_step == 2) {
    /* step 2: in to room 5, away from room 1 */
    malptr = advrrms + 5;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTE, creeps[82].name);
    send_to_room(5);
    malptr = advrrms + 1;
    prfmsg(WENTWE, creeps[82].name);
    send_to_room(1);
    malptr->nlcrps = 0;
  } else if (move82_step == 3) {
    /* step 3: in to room 6, away from room 5 */
    malptr = advrrms + 6;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTS, creeps[82].name);
    send_to_room(6);
    malptr = advrrms + 5;
    prfmsg(WENTNO, creeps[82].name);
    send_to_room(5);
    malptr->nlcrps = 0;
  } else if (move82_step == 4) {
    /* step 4: in to room 7, away from room 6 */
    malptr = advrrms + 7;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTS, creeps[82].name);
    send_to_room(7);
    malptr = advrrms + 6;
    prfmsg(WENTNO, creeps[82].name);
    send_to_room(6);
    malptr->nlcrps = 0;
  } else if (move82_step == 5) {
    /* step 5: in to room 6, away from room 7 */
    malptr = advrrms + 6;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTN, creeps[82].name);
    send_to_room(6);
    malptr = advrrms + 7;
    prfmsg(WENTSO, creeps[82].name);
    send_to_room(7);
    malptr->nlcrps = 0;
  } else if (move82_step == 6) {
    /* step 6: in to room 5, away from room 6 */
    malptr = advrrms + 5;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTN, creeps[82].name);
    send_to_room(5);
    malptr = advrrms + 6;
    prfmsg(WENTSO, creeps[82].name);
    send_to_room(6);
    malptr->nlcrps = 0;
  } else if (move82_step == 7) {
    /* step 7: in to room 1, away from room 5 */
    malptr = advrrms + 1;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTW, creeps[82].name);
    send_to_room(1);
    malptr = advrrms + 5;
    prfmsg(WENTEA, creeps[82].name);
    send_to_room(5);
    malptr->nlcrps = 0;
  } else if (move82_step == 8) {
    /* step 8: in to room 37, away from room 1 */
    malptr = advrrms + 37;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTW, creeps[82].name);
    send_to_room(37);
    malptr = advrrms + 1;
    prfmsg(WENTEA, creeps[82].name);
    send_to_room(1);
    malptr->nlcrps = 0;
  } else if (move82_step == 9) {
    /* step 9: in to room 32, away from room 37 */
    malptr = advrrms + 32;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTS, creeps[82].name);
    send_to_room(32);
    malptr = advrrms + 37;
    prfmsg(WENTNO, creeps[82].name);
    send_to_room(37);
    malptr->nlcrps = 0;
  } else if (move82_step == 10) {
    /* step 10: in to room 37, away from room 32 */
    malptr = advrrms + 37;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTN, creeps[82].name);
    send_to_room(37);
    malptr = advrrms + 32;
    prfmsg(WENTSO, creeps[82].name);
    send_to_room(32);
    malptr->nlcrps = 0;
  } else if (move82_step == 11) {
    /* step 11: in to room 1, away from room 37 */
    malptr = advrrms + 1;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTE, creeps[82].name);
    send_to_room(1);
    malptr = advrrms + 37;
    prfmsg(WENTWE, creeps[82].name);
    send_to_room(37);
    malptr->nlcrps = 0;
  } else if (move82_step == 12) {
    /* step 12: in to room 5, away from room 1 */
    malptr = advrrms + 5;
    put_room_monster(malptr, &creeps[82]);
    prfmsg(JUSENTE, creeps[82].name);
    send_to_room(5);
    malptr = advrrms + 1;
    prfmsg(WENTWE, creeps[82].name);
    send_to_room(1);
    malptr->nlcrps = 0;
  } else {
    /* past the last step: start over (the increment below makes it 1) */
    move82_step = 0;
  }
  /* next call: the next step */
  move82_step++;
}

/*
Moves one monster (entry 224 of the monster table) between three rooms
(577, 573 and 580), one step per call.  Monster round 1 (8:0558) calls it
as its third maker; the call number (the counter at 19:000A, 1 to 6, then
starting over) decides the step.  In each step the monster is put in the
first room and the players there are told that it has just come in (the
name, +0x00 of its table entry, is the text's argument); the players of the
second room are told that it went away, and that room's monster count
(+0x0E) is set to 0.  Steps 3 and 6 repeat steps 1 and 2.
Original address: 8:1C81.
*/
STATIC void move_monster_224_between_rooms(void) {
  static int move224_step = 1; /* the call number */
  setmbk(vmb);                 /* use the game texts */
  if (move224_step == 1) {
    /* step 1: in to room 577, away from room 573 */
    malptr = advrrms + 577;
    put_room_monster(malptr, &creeps[224]);
    prfmsg(JUSENTS, creeps[224].name);
    send_to_room(577);
    malptr = advrrms + 573;
    prfmsg(WENTNO, creeps[224].name);
    send_to_room(573);
    malptr->nlcrps = 0; /* no monsters left there (+0x0E) */
  } else if (move224_step == 2) {
    /* step 2: in to room 573, away from room 577 */
    malptr = advrrms + 573;
    put_room_monster(malptr, &creeps[224]);
    prfmsg(JUSENTN, creeps[224].name);
    send_to_room(573);
    malptr = advrrms + 577;
    prfmsg(WENTSO, creeps[224].name);
    send_to_room(577);
    malptr->nlcrps = 0;
  } else if (move224_step == 3) {
    /* step 3: in to room 577, away from room 573 */
    malptr = advrrms + 577;
    put_room_monster(malptr, &creeps[224]);
    prfmsg(JUSENTS, creeps[224].name);
    send_to_room(577);
    malptr = advrrms + 573;
    prfmsg(WENTNO, creeps[224].name);
    send_to_room(573);
    malptr->nlcrps = 0;
  } else if (move224_step == 4) {
    /* step 4: in to room 580, away from room 577 */
    malptr = advrrms + 580;
    put_room_monster(malptr, &creeps[224]);
    prfmsg(JUSENTS, creeps[224].name);
    send_to_room(580);
    malptr = advrrms + 577;
    prfmsg(WENTNO, creeps[224].name);
    send_to_room(577);
    malptr->nlcrps = 0;
  } else if (move224_step == 5) {
    /* step 5: in to room 577, away from room 580 */
    malptr = advrrms + 577;
    put_room_monster(malptr, &creeps[224]);
    prfmsg(JUSENTN, creeps[224].name);
    send_to_room(577);
    malptr = advrrms + 580;
    prfmsg(WENTSO, creeps[224].name);
    send_to_room(580);
    malptr->nlcrps = 0;
  } else if (move224_step == 6) {
    /* step 6: in to room 573, away from room 577 */
    malptr = advrrms + 573;
    put_room_monster(malptr, &creeps[224]);
    prfmsg(JUSENTN, creeps[224].name);
    send_to_room(573);
    malptr = advrrms + 577;
    prfmsg(WENTSO, creeps[224].name);
    send_to_room(577);
    malptr->nlcrps = 0;
  } else {
    /* past the last step: start over */
    move224_step = 0;
  }
  /* next call: the next step */
  move224_step++;
}

/*
The attack of a monster with the spell-caster flag (bit 4 of +0x32) on the
player in the current record; plr is that same record. The monster is the one
the monster pointer holds. Two dice are thrown first: a (1-101) is held against
the player's skill and z (1-7) picks the spell. The strength s of the blow is
thrown by the monster's level (1d3, 1d6, 2d10, 2d15 or 3d20) plus its word at
+0x14, and then the player's armour class (AC) less 10 is added. A blow of no
strength is only reported. The player's skill turns the blow aside when it
beats a: the martial arts rank (martial_rank) for a player with no weapon, the
fighting rank (fight_rank) for one with a weapon, times 6 less the monster's
level; the attack is then over. Otherwise z decides: 1, 2 and 5 to 7 hit for s
hit points (hitpts) and revive or ghost the player, 3 blinds the player (blind
set to 4) and 4 stuns (stuntmr up by 2, the room is told). Last, the fight is
marked (monnum set to 1). A monster whose +0x26 is 1 has a proper name: its
texts (the ones numbered one higher) leave out the "The".
Original address: 8:1F71.
*/
STATIC void spell_caster_attacks_player(struct advent* plr) {
  int a = throw_dice(1, 101);
  int z = throw_dice(1, 7);
  int o;
  int s;

  setmbk(vmb);
  /* the strength of the blow grows with the monster's level (+0x0C): */
  /* 1d3, 1d6, 2d10, 2d15 and 3d20, plus its word at +0x14 */
  if (crpsptr->level < 5) {
    o = throw_dice(1, 3);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 5 && crpsptr->level < 10) {
    o = throw_dice(1, 6);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 10 && crpsptr->level < 15) {
    o = throw_dice(2, 10);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 15 && crpsptr->level < 20) {
    o = throw_dice(2, 15);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 20) {
    o = throw_dice(3, 20);
    s = o + crpsptr->damage;
  }
  /* the blow: s plus the player's armour class (AC) less 10 */
  s = advptr->AC + s - 10;
  /* a blow of no strength is only reported, and the attack is over */
  if (s <= 0) {
    if (crpsptr->attkind != 1) {
      prfmsg(ATTABS, crpsptr->name);
      outprf(advptr->station);
    } else {
      prfmsg(ATTABS1, crpsptr->name);
      outprf(advptr->station);
    }
    return;
  }
  /* bare hands (martial arts rank martial_rank) turn the blow aside */
  if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(HANBLOC, crpsptr->name);
      outprf(advptr->station);
    } else {
      prfmsg(HANBLOC1, crpsptr->name);
      outprf(advptr->station);
    }
    return;
  }
  /* the weapon (fighting rank fight_rank) turns the blow aside */
  if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
    } else {
      prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
    }
    outprf(advptr->station);
    return;
  }
  /* the spell: z = 1 and 2 hit for s, 3 blinds, 4 stuns, the rest burn */
  if (z == 1) {
    prfmsg(CSTMM, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    revive_or_ghost_player(advptr);
  } else if (z == 2) {
    prfmsg(CSTLIT, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    revive_or_ghost_player(advptr);
  } else if (z == 3) {
    prfmsg(CSTBLND, crpsptr->name);
    outprf(advptr->station);
    /* blind: the word blind is set to 4 */
    advptr->blind = 4;
  } else if (z == 4) {
    prfmsg(CSTSTUN, crpsptr->name);
    outprf(advptr->station);
    prfmsg(ISSTUN, advptr->tempnam);
    send_to_others_in_room(plr);
    /* stun: the word stuntmr goes up by 2 */
    advptr->stuntmr += 2;
  } else {
    prfmsg(CSTFIR, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    revive_or_ghost_player(advptr);
  }
  /* the fight is on (monnum) */
  advptr->monnum = 1;
}

/*
The attack of a monster with the flag bit 8 of +0x32 (the blows are named after
lightning, wind, wing and claw, so this is a dragon) on the player
in the current record; plr is that same record. The monster is the one the
monster pointer holds. Four dice are thrown first: a (1-101) is held against
the player's skill, b (1-1001) is the chance of a stunning blow, z (1-7) picks
the blow and d (1-20) is added to the monster's word at +0x14 for the strength
n; s, the hit points lost, is n plus the player's armour class (AC) less 10.
Blows 3 (the lightning), 4 (the wind) and 2 (the dragon's own, which also sets
mood1 to 1 and shows the room again) always land. For the other throws a blow
of no strength is only reported and the attack is over, and the player's skill
(the martial arts rank martial_rank with no weapon, the fighting rank
fight_rank with one, times 6 less the monster's level) can turn the blow aside,
which also ends the attack. Otherwise z = 1 is the wing and the rest the claw.
The lightning and the wind stun on a b of 500 or more, the wing and the claw on
950 or more, if hit points are left (stuntmr up by 2, the room is told). Last,
the player is revived or made a ghost, and the fight is marked (monnum set to
1). A monster whose +0x26 is 1 has a proper name: its texts (the ones numbered
one higher) leave out the "The".
Original address: 8:23E7.
*/
STATIC void dragon_attacks_player(struct advent* plr) {
  int n;
  int d;
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 1001);
  int z = throw_dice(1, 7);
  int s;

  d = throw_dice(1, 20);
  /* the strength: d plus the monster's word at +0x14, and the hit */
  /* points lost: that plus the player's armour class (AC) less 10 */
  n = d + crpsptr->damage;
  s = advptr->AC + n - 10;
  setmbk(vmb);
  /* z = 3: the lightning blow, 4: the wind; both stun on 500 or more */
  if (z == 3) {
    prfmsg(LIGHIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 500 && advptr->hitpts > 0) {
      /* stun: the word stuntmr goes up by 2 and the room is told
       */
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    revive_or_ghost_player(advptr);
  } else if (z == 4) {
    prfmsg(WINDHIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 500 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    revive_or_ghost_player(advptr);
  }
  /* z = 2: the dragon's own blow, no stun */
  else if (z == 2) {
    advptr->mood1 = 1;
    show_room_by_mood(advptr->advrroom, advptr);
    prfmsg(DRAHIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    revive_or_ghost_player(advptr);
  } else {
    /* a blow of no strength is only reported, and the attack is over */
    if (s <= 0) {
      prfmsg(ATTABS, crpsptr->name);
      outprf(advptr->station);
      return;
    }
    /* bare hands (martial arts rank martial_rank) turn the blow aside */
    if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
      if (crpsptr->attkind != 1) {
        prfmsg(HANBLOC, crpsptr->name);
        outprf(advptr->station);
      } else {
        prfmsg(HANBLOC1, crpsptr->name);
        outprf(advptr->station);
      }
      return;
    }
    /* the weapon (fighting rank fight_rank) turns the blow aside */
    if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
      if (crpsptr->attkind != 1) {
        prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
        outprf(advptr->station);
      } else {
        prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
        outprf(advptr->station);
      }
      return;
    }
    /* z = 1: the wing blow, any other throw: the claw; both stun on */
    /* 950 or more */
    if (z == 1) {
      prfmsg(WINGHIT);
      outprf(advptr->station);
      advptr->hitpts -= s;
      if (b >= 950 && advptr->hitpts > 0) {
        advptr->stuntmr += 2;
        prfmsg(STUNBYB);
        outprf(advptr->station);
        prfmsg(ISSTUN, advptr->tempnam);
        send_to_others_in_room(plr);
      }
      revive_or_ghost_player(advptr);
    } else {
      prfmsg(CLAWHIT);
      outprf(advptr->station);
      advptr->hitpts -= s;
      if (b >= 950 && advptr->hitpts > 0) {
        advptr->stuntmr += 2;
        prfmsg(STUNBYB);
        outprf(advptr->station);
        prfmsg(ISSTUN, advptr->tempnam);
        send_to_others_in_room(plr);
      }
      revive_or_ghost_player(advptr);
    }
  }
  /* the fight is on (monnum) */
  advptr->monnum = 1;
}

/*
The attack of monster number 108, which the seven blow texts show to be a
many-headed creature, on the player in the current record; plr is
that same record. Five dice are thrown first: a (1-101) is held against the
player's skill, b (1-1001) is the chance of a stunning blow, c (1-4) multiplies
the monster's level for the drain of blow 3, z (1-8) picks the head and d
(5d25) is added to the monster's word at +0x14 for the strength n; s, the hit
points lost, is n plus the player's armour class (AC) less 10. A blow of no
strength is only reported, and the player's skill (the martial arts rank
martial_rank with no weapon, the fighting rank fight_rank with one, times 6
less the monster's level) can turn the blow aside; either ends the attack.
Otherwise head z strikes: 1 and 2 only hit, 3 also adds c times the monster's
level to the word poison, 4 to 6 hit and stun on a b of 500 or more if hit
points are left (stuntmr up by 2, the room is told) and the rest only hit.
Last, the player is revived or made a ghost and the fight is marked (monnum set
to 1). A monster whose +0x26 is 1 has a proper name: its texts (the ones
numbered one higher) leave out the "The".
Original address: 8:2816.
*/
STATIC void hydra_attacks_player(struct advent* plr) {
  int n;
  int d;
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 1001);
  int c = throw_dice(1, 4);
  int z = throw_dice(1, 8);
  int s;

  d = throw_dice(5, 25);
  /* the strength: d plus the monster's word at +0x14, and the hit */
  /* points lost: that plus the player's armour class (AC) less 10 */
  n = d + crpsptr->damage;
  s = advptr->AC + n - 10;
  setmbk(vmb);
  /* a blow of no strength is only reported, and the attack is over */
  if (s <= 0) {
    prfmsg(ATTABS, crpsptr->name);
    outprf(advptr->station);
    return;
  }
  /* bare hands (martial arts rank martial_rank) turn the blow aside */
  if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(HANBLOC, crpsptr->name);
      outprf(advptr->station);
    } else {
      prfmsg(HANBLOC1, crpsptr->name);
      outprf(advptr->station);
    }
    return;
  }
  /* the weapon (fighting rank fight_rank) turns the blow aside */
  if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
      outprf(advptr->station);
    } else {
      prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
      outprf(advptr->station);
    }
    return;
  }
  /* the head that strikes: z = 1 to 7, and anything above 7 the last */
  if (z == 1) {
    prfmsg(HEAD1HIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    revive_or_ghost_player(advptr);
  } else if (z == 2) {
    prfmsg(HEAD2HIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    revive_or_ghost_player(advptr);
  } else if (z == 3) {
    prfmsg(HEAD3HIT);
    outprf(advptr->station);
    /* the word poison goes up by c times the monster's level */
    advptr->poison += c * crpsptr->level;
    advptr->hitpts -= s;
    revive_or_ghost_player(advptr);
  }
  /* heads 4 to 6 stun on a b of 500 or more */
  else if (z == 4) {
    prfmsg(HEAD4HIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 500 && advptr->hitpts > 0) {
      /* stun: the word stuntmr goes up by 2 and the room is told
       */
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    revive_or_ghost_player(advptr);
  } else if (z == 5) {
    prfmsg(HEAD5HIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 500 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    revive_or_ghost_player(advptr);
  } else if (z == 6) {
    prfmsg(HEAD6HIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 500 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    revive_or_ghost_player(advptr);
  } else {
    prfmsg(HEAD7HIT);
    outprf(advptr->station);
    advptr->hitpts -= s;
    revive_or_ghost_player(advptr);
  }
  /* the fight is on (monnum) */
  advptr->monnum = 1;
}

/*
The attack of a martial-arts monster on the player in the current record;
plr is that same record.  The monster is the one the monster pointer holds.
Its blows are named kick, jumpkick and punch, and their texts (and the
"absorbed" text) leave out the "The", as for a monster with a proper name.
Dice are thrown first: a (1-101) is held against the player's skill, b
(1-1001) is the chance of a stunning blow, z (1-5) picks the blow and d
(1-10) is added to the monster's word at +0x14 for the strength n; s, the
hit points lost, is n plus the player's armour class (AC) less 10.  A
blow of no strength is only reported and the attack is over, and the
player's skill (the martial arts rank martial_rank with no weapon, the fighting
rank fight_rank with one, times 6 less the monster's level) can turn the blow
aside, which also ends the attack (the text of that has a "The" version
too: a monster whose +0x26 is 1 has a proper name and gets the one that
leaves it out).  Otherwise z = 1 is the kick, 2 the jumpkick, 3 the punch,
and any other z a blow with the weapon the monster's word at +0x1E names
when that is set, else a punch.  Every blow takes s hit points (hitpts) and
stuns (stuntmr up by 2, the room is told) on a b of 950 or more if hit points
are left.  Last, the player is revived or made a ghost, and the fight is
marked (monnum set to 1).
Original address: 8:2C27.
*/
STATIC void martial_arts_monster_attack(struct advent* plr) {
  int n;
  int d;
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 1001);
  int z = throw_dice(1, 5);
  int s;

  d = throw_dice(1, 10);
  /* the strength: d plus the monster's word at +0x14, and the hit */
  /* points lost: that plus the player's armour class (AC) less 10 */
  n = d + crpsptr->damage;
  s = advptr->AC + n - 10;
  setmbk(vmb);
  /* a blow of no strength is only reported, and the attack is over */
  if (s <= 0) {
    prfmsg(ATTABS1, crpsptr->name);
    outprf(advptr->station);
    return;
  }
  /* bare hands (martial arts rank martial_rank) turn the blow aside */
  if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(HANBLOC, crpsptr->name);
      outprf(advptr->station);
    } else {
      prfmsg(HANBLOC1, crpsptr->name);
      outprf(advptr->station);
    }
    return;
  }
  /* the weapon (fighting rank fight_rank) turns the blow aside */
  if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
    } else {
      prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
    }
    outprf(advptr->station);
    return;
  }
  if (z == 1) {
    /* z = 1: the kick; the hit points go, then the stun test */
    prfmsg(NINKIK, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      /* stun: the word stuntmr goes up by 2 and the room is told
       */
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else if (z == 2) {
    /* z = 2: the jumpkick; the hit points go, then the stun test */
    prfmsg(NINJKIK, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else if (z == 3) {
    /* z = 3: the punch; the hit points go, then the stun test */
    prfmsg(NINPUN, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else {
    /* z = 4 or 5: the weapon blow (or a punch) */
    if (crpsptr->weapon > 0) {
      prfmsg(HITSW, crpsptr->name, wepons[crpsptr->weapon]);
    } else {
      prfmsg(NINPUN, crpsptr->name);
    }
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  }
  /* the fight is on (monnum) */
  advptr->monnum = 1;
}

/*
The attack of a bird-like monster (its blows are talons, wings and a beak)
on the player in the current record; plr is that same record.  The monster
is the one the monster pointer holds.  Dice are thrown first: a (1-101) is
held against the player's skill, b (1-1001) is the chance of a stunning
blow, z (1-5) picks the blow and d (1-10) is added to the monster's word at
+0x14 for the strength n; s, the hit points lost, is n plus the player's
armour class (AC) less 10.  A blow of no strength is only reported and
the attack is over, and the player's skill (the martial arts rank martial_rank
with no weapon, the fighting rank fight_rank with one, times 6 less the
monster's level) can turn the blow aside, which also ends the attack (the
text of that has a version without the "The" for a monster whose +0x26 is 1,
a proper name).  Otherwise z = 1 is the talons, 2 the wings, 3 the beak, and
any other z a blow with the weapon the monster's word at +0x1E names when
that is set, else the claws.  Every blow takes s hit points (hitpts) and
stuns (stuntmr up by 2, the room is told) on a b of 950 or more if hit points
are left.  Last, the player is revived or made a ghost, and the fight is
marked (monnum set to 1).
Original address: 8:3086.
*/
STATIC void bird_monster_attack(struct advent* plr) {
  int n;
  int d;
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 1001);
  int z = throw_dice(1, 5);
  int s;

  d = throw_dice(1, 10);
  /* the strength: d plus the monster's word at +0x14, and the hit */
  /* points lost: that plus the player's armour class (AC) less 10 */
  n = d + crpsptr->damage;
  s = advptr->AC + n - 10;
  setmbk(vmb);
  /* a blow of no strength is only reported, and the attack is over */
  if (s <= 0) {
    prfmsg(ATTABS, crpsptr->name);
    outprf(advptr->station);
    return;
  }
  /* bare hands (martial arts rank martial_rank) turn the blow aside */
  if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(HANBLOC, crpsptr->name);
      outprf(advptr->station);
    } else {
      prfmsg(HANBLOC1, crpsptr->name);
      outprf(advptr->station);
    }
    return;
  }
  /* the weapon (fighting rank fight_rank) turns the blow aside */
  if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
    } else {
      prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
    }
    outprf(advptr->station);
    return;
  }
  if (z == 1) {
    /* z = 1: the talons; the hit points go, then the stun test */
    prfmsg(SLASH, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      /* stun: the word stuntmr goes up by 2 and the room is told
       */
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else if (z == 2) {
    /* z = 2: the wings; the hit points go, then the stun test */
    prfmsg(PUMML, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else if (z == 3) {
    /* z = 3: the beak; the hit points go, then the stun test */
    prfmsg(GOUGE, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else {
    /* z = 4 or 5: the weapon blow (or the claws) */
    if (crpsptr->weapon > 0) {
      prfmsg(THITSW, crpsptr->name, wepons[crpsptr->weapon]);
    } else {
      prfmsg(MEDU1, crpsptr->name);
    }
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  }
  /* the fight is on (monnum) */
  advptr->monnum = 1;
}

/*
The attack of a poisonous monster (its blows are a bite, a leap and a slash) on
the player in the current record; plr is that same record. The monster is the
one the monster pointer holds. Dice are thrown first: a (1-101) is held against
the player's skill, b (1-1001) is the chance of a stunning blow, c (1-101) a
second chance, z (1-5) picks the blow and k (1-4) is a multiplier. The strength
of the blow is thrown by the monster's level (1d3, 1d6, 1d10, 2d15 or 3d20)
plus its word at +0x14, and the player's armour class (AC) less 10 is added. A
blow of no strength is only reported and the attack is over, and the player's
skill (the martial arts rank martial_rank with no weapon, the fighting rank
fight_rank with one, times 6 less the monster's level) can turn the blow aside,
which also ends the attack. Otherwise z picks one of four blows; every blow
takes s hit points (hitpts), stuns (stuntmr up by 2, the room is told) on a b
of 950 or more if hit points are left, and on a c of 95 or more poisons the
player ("You are poisoned!", the poison counter poison raised by k times the
monster's level). Last, the player is revived or made a ghost, and the fight is
marked (monnum set to 1). The blocked texts have a version without the "The"
for a monster whose +0x26 is 1, a proper name.
Original address: 8:34E5.
*/
STATIC void poisonous_monster_attack(struct advent* plr) {
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 1001);
  int c = throw_dice(1, 101);
  int z = throw_dice(1, 5);
  int k = throw_dice(1, 4);
  int o;
  int s;

  setmbk(vmb);
  /* the strength of the blow grows with the monster's level (+0x0C): */
  /* 1d3, 1d6, 1d10, 2d15 and 3d20, plus its word at +0x14 */
  if (crpsptr->level < 5) {
    o = throw_dice(1, 3);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 5 && crpsptr->level < 10) {
    o = throw_dice(1, 6);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 10 && crpsptr->level < 15) {
    o = throw_dice(1, 10);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 15 && crpsptr->level < 20) {
    o = throw_dice(2, 15);
    s = o + crpsptr->damage;
  }
  if (crpsptr->level >= 20) {
    o = throw_dice(3, 20);
    s = o + crpsptr->damage;
  }
  /* the blow: s plus the player's armour class (AC) less 10 */
  s = advptr->AC + s - 10;
  /* a blow of no strength is only reported, and the attack is over */
  if (s <= 0) {
    prfmsg(ATTABS, crpsptr->name);
    outprf(advptr->station);
    return;
  }
  /* bare hands (martial arts rank martial_rank) turn the blow aside */
  if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(HANBLOC, crpsptr->name);
      outprf(advptr->station);
    } else {
      prfmsg(HANBLOC1, crpsptr->name);
      outprf(advptr->station);
    }
    return;
  }
  /* the weapon (fighting rank fight_rank) turns the blow aside */
  if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
    } else {
      prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
    }
    outprf(advptr->station);
    return;
  }
  if (z == 1) {
    prfmsg(BITES, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      /* stun: the word stuntmr goes up by 2 and the room is told
       */
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* poison: c of 95 or more raises the counter poison by k */
    /* times the monster's level */
    if (c >= 95) {
      prfmsg(URDISEE);
      outprf(advptr->station);
      advptr->poison += k * crpsptr->level;
    }
    revive_or_ghost_player(advptr);
  } else if (z == 2) {
    prfmsg(MEDU1, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* poison: c of 95 or more raises the counter poison by k */
    /* times the monster's level */
    if (c >= 95) {
      prfmsg(URDISEE);
      outprf(advptr->station);
      advptr->poison += k * crpsptr->level;
    }
    revive_or_ghost_player(advptr);
  } else if (z == 3) {
    prfmsg(LEAPS, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* poison: c of 95 or more raises the counter poison by k */
    /* times the monster's level */
    if (c >= 95) {
      prfmsg(URDISEE);
      outprf(advptr->station);
      advptr->poison += k * crpsptr->level;
    }
    revive_or_ghost_player(advptr);
  } else {
    prfmsg(SLASH2, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* poison: c of 95 or more raises the counter poison by k */
    /* times the monster's level */
    if (c >= 95) {
      prfmsg(URDISEE);
      outprf(advptr->station);
      advptr->poison += k * crpsptr->level;
    }
    revive_or_ghost_player(advptr);
  }
  /* the fight is on (monnum) */
  advptr->monnum = 1;
}

/*
The attack of a giant on the player in the current record; plr is that
same record.  The monster is the one the monster pointer holds.  Its blows
are a stomp, a club blow and a fist (the third is any other z), and their
texts leave out nothing: they name no weapon.
Dice are thrown first: a (1-101) is held against the player's skill, b
(1-1001) is the chance of a stunning blow, z (1-5) picks the blow and d
(1-15) is added to the monster's word at +0x14 for the strength n; s, the
hit points lost, is n plus the player's armour class (AC) less 10.  A
blow of no strength is only reported and the attack is over, and the
player's skill (the martial arts rank martial_rank with no weapon, the fighting
rank fight_rank with one, times 6 less the monster's level) can turn the blow
aside, which also ends the attack (a monster whose +0x26 is 1 has a proper
name and gets the text that leaves out the "The").  Otherwise z = 1 is the
stomp, 2 the club blow and any other z the fist.  Every blow takes s hit
points (hitpts) and stuns (stuntmr up by 2, the room is told) on a b of 950
or more if hit points are left.  Last, the player is revived or made a
ghost, and the fight is marked (monnum set to 1).
Original address: 8:3B76.
*/
STATIC void giant_monster_attack(struct advent* plr) {
  int n;
  int d;
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 1001);
  int z = throw_dice(1, 5);
  int s;

  d = throw_dice(1, 15);
  /* the strength: d plus the monster's word at +0x14, and the hit */
  /* points lost: that plus the player's armour class (AC) less 10 */
  n = d + crpsptr->damage;
  s = advptr->AC + n - 10;
  setmbk(vmb);
  /* a blow of no strength is only reported, and the attack is over */
  if (s <= 0) {
    prfmsg(ATTABS, crpsptr->name);
    outprf(advptr->station);
    return;
  }
  /* bare hands (martial arts rank martial_rank) turn the blow aside */
  if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(HANBLOC, crpsptr->name);
    } else {
      prfmsg(HANBLOC1, crpsptr->name);
    }
    outprf(advptr->station);
    return;
  }
  /* the weapon (fighting rank fight_rank) turns the blow aside */
  if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
    } else {
      prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
    }
    outprf(advptr->station);
    return;
  }
  if (z == 1) {
    /* z = 1: the stomp; the hit points go, then the stun test */
    prfmsg(GISTEP, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      /* stun: the word stuntmr goes up by 2 and the room is told
       */
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else if (z == 2) {
    /* z = 2: the club blow; the hit points go, then the stun test */
    prfmsg(GICLUB, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else {
    /* z = 3, 4 or 5: the fist */
    prfmsg(GIFIST, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  }
  /* the fight is on (monnum) */
  advptr->monnum = 1;
}

/*
The attack of a wyrm on the player in the current record; plr is that same
record. The monster is the one the monster pointer holds. Its blows are a bite
with the fangs (WORM1), a smash with the tail (WORM2) and, for a high z, the
breath, an icestorm (WORM3). Dice are thrown first: a (1-101) is held against
the player's skill, b (1-1001) is the chance of a special effect, z (1-5) picks
the blow and d (15-40) is added to the monster's word at +0x14 for the strength
n; s, the hit points lost, is n plus the player's armour class (AC) less 10.
With z of 3 or more the breath comes first of all: the player's word mood2
is set to 1, the room is shown again by the mood, the icestorm is reported and
the hit points (hitpts) go; a b of 750 to 899 with hit points left stuns
(stuntmr up by 2, the room is told). Otherwise: a blow of no strength is only
reported and the attack is over, and the player's skill (the martial arts rank
martial_rank with no weapon, the fighting rank fight_rank with one, times 6
less the monster's level) can turn the blow aside, which also ends the attack
(a monster whose +0x26 is 1 has a proper name and gets the text that leaves out
the "The"). Then z = 1 is the fang bite and any other z the tail smash; each
takes s hit points, and a b of 750 to 899 stuns as above, while a b of 900 or
more with hit points left knocks the player off the plateau (OFFPLAT, into a
dark room "fell down from above") and, when the player's word feather is 0,
crushes: 1000 more hit points and a revive at once. Every blow ends with the
player revived or made a ghost, and the fight is marked (monnum set to 1).
Original address: 8:3F1C.
*/
STATIC void wyrm_monster_attack(struct advent* plr) {
  int n;
  int d;
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 1001);
  int z = throw_dice(1, 5);
  int s;

  d = throw_dice(15, 40);
  /* the strength: d plus the monster's word at +0x14, and the hit */
  /* points lost: that plus the player's armour class (AC) less 10 */
  n = d + crpsptr->damage;
  s = advptr->AC + n - 10;
  setmbk(vmb);
  if (z >= 3) {
    /* the breath: the word mood2 is set and the room shown */
    advptr->mood2 = 1;
    show_room_by_mood(advptr->advrroom, advptr);
    prfmsg(WORM3);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 750 && b < 900 && advptr->hitpts > 0) {
      /* stun: the word stuntmr goes up by 2 and the room is told
       */
      advptr->stuntmr += 2;
      prfmsg(OUTOFIT);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
  } else {
    /* a blow of no strength is only reported, and the attack is over */
    if (s <= 0) {
      prfmsg(ATTABS, crpsptr->name);
      outprf(advptr->station);
      return;
    }
    /* bare hands (martial arts rank martial_rank) turn the blow aside */
    if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
      if (crpsptr->attkind != 1) {
        prfmsg(HANBLOC, crpsptr->name);
      } else {
        prfmsg(HANBLOC1, crpsptr->name);
      }
      outprf(advptr->station);
      return;
    }
    /* the weapon (fighting rank fight_rank) turns the blow aside */
    if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
      if (crpsptr->attkind != 1) {
        prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
      } else {
        prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
      }
      outprf(advptr->station);
      return;
    }
    if (z == 1) {
      /* z = 1: the fang bite; the hit points go, then the tests */
      prfmsg(WORM1);
      outprf(advptr->station);
      advptr->hitpts -= s;
      if (b >= 750 && b < 900 && advptr->hitpts > 0) {
        advptr->stuntmr += 2;
        prfmsg(STUNBYB);
        outprf(advptr->station);
        prfmsg(ISSTUN, advptr->tempnam);
        send_to_others_in_room(plr);
      } else if (b >= 900 && advptr->hitpts > 0) {
        /* knocked off the plateau into a dark room */
        prfmsg(OFFPLAT);
        outprf(advptr->station);
        enter_room_dark_by_class(448, advptr, "fell down from above");
        prfmsg(OFFPLAT2, advptr->tempnam);
        send_to_room(451);
        if (advptr->feather == 0) {
          /* the crush: 1000 more hit points, and the revive */
          advptr->hitpts -= 1000;
          prfmsg(CRUSH);
          outprf(advptr->station);
          revive_or_ghost_player(advptr);
        }
      }
      revive_or_ghost_player(advptr);
    } else {
      /* z = 2: the tail smash; the same tests */
      prfmsg(WORM2);
      outprf(advptr->station);
      advptr->hitpts -= s;
      if (b >= 750 && b < 900 && advptr->hitpts > 0) {
        advptr->stuntmr += 2;
        prfmsg(STUNBYB);
        outprf(advptr->station);
        prfmsg(ISSTUN, advptr->tempnam);
        send_to_others_in_room(plr);
      } else if (b >= 900 && advptr->hitpts > 0) {
        prfmsg(OFFPLAT);
        outprf(advptr->station);
        enter_room_dark_by_class(448, advptr, "fell down from above");
        prfmsg(OFFPLAT2, advptr->tempnam);
        send_to_room(451);
        if (advptr->feather == 0) {
          advptr->hitpts -= 1000;
          prfmsg(CRUSH);
          outprf(advptr->station);
          revive_or_ghost_player(advptr);
        }
      }
      revive_or_ghost_player(advptr);
    }
  }
  /* the fight is on (monnum) */
  advptr->monnum = 1;
}

/*
The attack of a medusa on the player in the current record; plr is that same
record. The monster is the one the monster pointer holds. Its blows are two
bites (MEDU1, MEDU2) and the gaze (MEDU3), which turns the player to stone.
Dice are thrown first: a (1-101) is held against the player's skill, b (1-1001)
is the chance of a stunning blow, k (1-4) is a multiplier, z (1-5) picks the
blow and d (1-15) is added to the monster's word at +0x14 for the strength n;
s, the hit points lost, is n plus the player's armour class (AC) less 10. A
blow of no strength is only reported and the attack is over, and the player's
skill (the martial arts rank martial_rank with no weapon, the fighting rank
fight_rank with one, times 6 less the monster's level) can turn the blow aside,
which also ends the attack (a monster whose +0x26 is 1 has a proper name and
gets the text that leaves out the "The"). Otherwise z = 1 is the first bite, z
= 2 the second, and any other z the gaze. A bite takes s hit points (hitpts)
and stuns (stuntmr up by 2, the room is told) on a b of 950 or more if hit
points are left; the second bite also poisons on an a of 95 or more ("You are
poisoned!", the poison counter poison raised by k times the monster's level).
After a bite the player is revived or made a ghost and the fight is marked
(monnum set to 1). The gaze takes no hit points: a player whose word reflect
is 1 reflects it (the fight is marked) and any other is stoned (stone set to 1,
the room is told, the fight is marked 0).
Original address: 8:4456.
*/
STATIC void medusa_monster_attack(struct advent* plr) {
  int n;
  int d;
  int s;
  int a = throw_dice(1, 101);
  int b = throw_dice(1, 1001);
  int k = throw_dice(1, 4);
  int z = throw_dice(1, 5);

  d = throw_dice(1, 15);
  /* the strength: d plus the monster's word at +0x14, and the hit */
  /* points lost: that plus the player's armour class (AC) less 10 */
  n = d + crpsptr->damage;
  s = advptr->AC + n - 10;
  setmbk(vmb);
  /* a blow of no strength is only reported, and the attack is over */
  if (s <= 0) {
    prfmsg(ATTABS, crpsptr->name);
    outprf(advptr->station);
    return;
  }
  /* bare hands (martial arts rank martial_rank) turn the blow aside */
  if (advptr->weapon == 0 && advptr->martial_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(HANBLOC, crpsptr->name);
    } else {
      prfmsg(HANBLOC1, crpsptr->name);
    }
    outprf(advptr->station);
    return;
  }
  /* the weapon (fighting rank fight_rank) turns the blow aside */
  if (advptr->weapon > 0 && advptr->fight_rank * 6 - crpsptr->level > a) {
    if (crpsptr->attkind != 1) {
      prfmsg(WEPBLOC, crpsptr->name, wepons[advptr->weapon]);
    } else {
      prfmsg(WEPBLOC1, crpsptr->name, wepons[advptr->weapon]);
    }
    outprf(advptr->station);
    return;
  }
  if (z == 1) {
    /* z = 1: the first bite; the hit points go, then the stun test */
    prfmsg(MEDU1, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      /* stun: the word stuntmr goes up by 2 and the room is told
       */
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* the player may be dead: revive or make a ghost */
    revive_or_ghost_player(advptr);
    /* the fight is on (monnum) */
    advptr->monnum = 1;
  } else if (z == 2) {
    /* z = 2: the second bite; the same, and a poison test */
    prfmsg(MEDU2, crpsptr->name);
    outprf(advptr->station);
    advptr->hitpts -= s;
    if (b >= 950 && advptr->hitpts > 0) {
      advptr->stuntmr += 2;
      prfmsg(STUNBYB);
      outprf(advptr->station);
      prfmsg(ISSTUN, advptr->tempnam);
      send_to_others_in_room(plr);
    }
    /* poison: a of 95 or more raises the counter poison by k */
    /* times the monster's level */
    if (a >= 95) {
      prfmsg(URDISEE);
      outprf(advptr->station);
      advptr->poison += k * crpsptr->level;
    }
    revive_or_ghost_player(advptr);
    advptr->monnum = 1;
  } else {
    /* the gaze: reflected when the word reflect is 1, else stoned */
    prfmsg(MEDU3, crpsptr->name);
    outprf(advptr->station);
    if (advptr->reflect == 1) {
      prfmsg(REFLECT, crpsptr->name);
      outprf(advptr->station);
      advptr->monnum = 1;
    } else {
      /* stoned: stone is set to 1 and the room is told */
      advptr->stone = 1;
      prfmsg(STONED);
      outprf(advptr->station);
      prfmsg(STONED2, advptr->tempnam);
      send_to_others_in_room(plr);
      advptr->monnum = 0;
    }
  }
}

/*
Puts one of seven fixed monsters into a fixed room, one per call, and
shouts its challenge to the players in that room: five human fighters
(entries 125 to 129 of the monster table, rooms 113 to 117, each with a
shout of its own, CHALL1 to CHALL5), then a nightmare (entry 90, room 210,
a neigh) and a griffin (entry 89, room 218, a scream).  A timer routine
calls it; the call number (the counter at 19:000C, 1 to 7, then starting
over) decides the room.  A monster is put only if the room holds no
monster yet (+0x0E, the monster count of the room).
Original address: 8:4927.
*/
STATIC void put_challenger_monster(void) {
  static int challenge_no = 1; /* the call number */
  int room;

  setmbk(vmb); /* use the game texts */
  if (challenge_no == 1) {
    /* step 1: monster 125 into room 113 */
    room = 113;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[125]);
      prfmsg(CHALL1);
      send_to_room(room);
    }
  } else if (challenge_no == 2) {
    /* step 2: monster 126 into room 114 */
    room = 114;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[126]);
      prfmsg(CHALL2);
      send_to_room(room);
    }
  } else if (challenge_no == 3) {
    /* step 3: monster 127 into room 115 */
    room = 115;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[127]);
      prfmsg(CHALL3);
      send_to_room(room);
    }
  } else if (challenge_no == 4) {
    /* step 4: monster 128 into room 116 */
    room = 116;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[128]);
      prfmsg(CHALL4);
      send_to_room(room);
    }
  } else if (challenge_no == 5) {
    /* step 5: monster 129 into room 117 */
    room = 117;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[129]);
      prfmsg(CHALL5);
      send_to_room(room);
    }
  } else if (challenge_no == 6) {
    /* step 6: monster 90 into room 210 */
    room = 210;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[90]);
      prfmsg(CHALL6);
      send_to_room(room);
    }
  } else if (challenge_no == 7) {
    /* step 7: monster 89 into room 218 */
    room = 218;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[89]);
      prfmsg(CHALL7);
      send_to_room(room);
    }
    challenge_no = 0; /* start over */
  } else {
    challenge_no = 1;
  }
  challenge_no++;
}

/*
Tells the players in four neighbouring rooms (369, 367, 368 and 370), one
after the other, that something is happening, when room 370 holds exactly
one monster (+0x0E); the texts are the four steps of a flapping sound
(FLAPSE, FLAPS, FLAPSW and FLAPH).  A timer routine calls it.
Original address: 8:4C3E.
*/
STATIC void flap_sounds_near_room_370(void) {
  int room = 370;

  malptr = advrrms + room;
  setmbk(vmb); /* use the game texts */
  if (malptr->nlcrps == 1) {
    prfmsg(FLAPSE);
    send_to_room(369);
    prfmsg(FLAPS);
    send_to_room(367);
    prfmsg(FLAPSW);
    send_to_room(368);
    prfmsg(FLAPH);
    send_to_room(370);
  }
}

/*
The same kind of report for room 335: when it holds exactly one monster,
the four steps of a clanging sound (CLANGSW, CLANGW, CLANGNW and CLANGH)
are told to the rooms 331, 332, 333 and 335.
Original address: 8:4CDC.
*/
STATIC void clang_sounds_near_room_335(void) {
  int room = 335;

  malptr = advrrms + room;
  setmbk(vmb); /* use the game texts */
  if (malptr->nlcrps == 1) {
    prfmsg(CLANGSW);
    send_to_room(331);
    prfmsg(CLANGW);
    send_to_room(332);
    prfmsg(CLANGNW);
    send_to_room(333);
    prfmsg(CLANGH);
    send_to_room(335);
  }
}

/*
When room 451 holds exactly one monster (+0x0E), tells the eight rooms 443
to 450 the text ICESC, one after the other, and room 451 the text ICEHER.
Original address: 8:4D7A.
*/
STATIC void ice_scrape_sounds_near_451(void) {
  int room = 451;

  malptr = advrrms + room;
  setmbk(vmb); /* use the game texts */
  if (malptr->nlcrps == 1) {
    prfmsg(ICESC);
    send_to_room(443);
    prfmsg(ICESC);
    send_to_room(444);
    prfmsg(ICESC);
    send_to_room(445);
    prfmsg(ICESC);
    send_to_room(446);
    prfmsg(ICESC);
    send_to_room(447);
    prfmsg(ICESC);
    send_to_room(448);
    prfmsg(ICESC);
    send_to_room(449);
    prfmsg(ICESC);
    send_to_room(450);
    prfmsg(ICEHER);
    send_to_room(451);
  }
}

/*
When room 460 holds exactly one monster (+0x0E), tells room 370 one of four
texts (TOSUD1 to TOSUD4), by the call number (the counter at 19:000E, 1 to
4, then starting over).
Original address: 8:4E75.
*/
STATIC void prisoner_cries_to_room_370(void) {
  static int cry_no = 1; /* the call number */
  int room = 460;

  malptr = advrrms + room;
  setmbk(vmb); /* use the game texts */
  if (malptr->nlcrps == 1) {
    if (cry_no == 1) {
      prfmsg(TOSUD1);
      send_to_room(370);
    } else if (cry_no == 2) {
      prfmsg(TOSUD2);
      send_to_room(370);
    } else if (cry_no == 3) {
      prfmsg(TOSUD3);
      send_to_room(370);
    } else {
      prfmsg(TOSUD4);
      send_to_room(370);
      cry_no = 1;
    }
  }
  cry_no++;
}

/*
Wakes one of eleven fixed monsters in a fixed room, one per call: a
monster in a room of its own (the first seven) with a howl, a
hiss or the like that is sent to all the players in the rooms, and some
items dropped there; the last four steps only put monsters.  A timer
routine calls it; the call number (the counter at 19:0010, 1 to 11, then
starting over) decides the step.  Five item numbers are thrown first (a and
b from 0 to 26, c from 26 to 43, d from 0 to 60 and e from 43 to 60, indexes
into the item table).  A monster is put only if the room holds no monster
yet (+0x0E, the monster count of the room), and the items only if fewer than
a limit lie in the room (+0x0C, the item count of the room).  Steps in
order: giant (room 118), vampire (219), medusa (155), wyrm (451), dragon
(room 370, and a named monster in room 460), roc (487), hydra (585, and in
step 8 two more monsters, 258 and 259, in the same room), then single
monsters in rooms 274, 360 and 323.
Original address: 8:4F1A.
*/
STATIC void wake_monster_and_drop_items(void) {
  static int wake_step = 1; /* the call number */
  int b;
  int c;
  int e;
  int rm;
  int rm2;
  int a = throw_dice(0, 26);
  int d;

  b = throw_dice(0, 26);
  c = throw_dice(26, 43);
  d = throw_dice(0, 60);
  e = throw_dice(43, 60);
  setmbk(vmb); /* use the game texts */
  if (wake_step == 1) {
    /* step 1: giant, room 118, fewer than 6 items there */
    rm = 118;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[61]);
      prfmsg(WAKE1);
      send_output_to_all_in_rooms();
      /* room for more items (the count at +0x0C) */
      if (malptr->nlloots < 6) {
        put_room_item(malptr, &loots[a]);
        put_room_item(malptr, &loots[b]);
        put_room_item(malptr, &loots[c]);
        put_room_item(malptr, &loots[59]);
        put_room_item(malptr, &loots[105]);
      }
    }
  } else if (wake_step == 2) {
    /* step 2: vampire, room 219, fewer than 8 items */
    rm = 219;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[94]);
      prfmsg(WAKE2);
      send_output_to_all_in_rooms();
      /* room for more items (the count at +0x0C) */
      if (malptr->nlloots < 8) {
        put_room_item(malptr, &loots[a]);
        put_room_item(malptr, &loots[b]);
        put_room_item(malptr, &loots[d]);
        put_room_item(malptr, &loots[101]);
        put_room_item(malptr, &loots[94]);
      }
    }
  } else if (wake_step == 3) {
    /* step 3: medusa, room 155, fewer than 8 items */
    rm = 155;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[88]);
      prfmsg(WAKE3);
      send_output_to_all_in_rooms();
      /* room for more items (the count at +0x0C) */
      if (malptr->nlloots < 8) {
        put_room_item(malptr, &loots[a]);
        put_room_item(malptr, &loots[b]);
        put_room_item(malptr, &loots[d]);
        put_room_item(malptr, &loots[104]);
      }
    }
  } else if (wake_step == 4) {
    /* step 4: wyrm, room 451, fewer than 10 items */
    rm = 451;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[31]);
      prfmsg(WAKE4);
      send_output_to_all_in_rooms();
      /* room for more items (the count at +0x0C) */
      if (malptr->nlloots < 10) {
        put_room_item(malptr, &loots[a]);
        put_room_item(malptr, &loots[e]);
        put_room_item(malptr, &loots[c]);
        put_room_item(malptr, &loots[d]);
      }
    }
  } else if (wake_step == 5) {
    /* step 5: dragon in room 370, then a monster in room 460 */
    rm2 = 460;
    rm = 370;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[113]);
      prfmsg(WAKE5);
      send_output_to_all_in_rooms();
      /* room for more items (the count at +0x0C) */
      if (malptr->nlloots < 6) {
        put_room_item(malptr, &loots[c]);
        put_room_item(malptr, &loots[d]);
        put_room_item(malptr, &loots[e]);
        put_room_item(malptr, &loots[89]);
      }
    }
    malptr = advrrms + rm2;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[121]);
    }
  } else if (wake_step == 6) {
    /* step 6: roc, room 487, fewer than 10 items */
    rm = 487;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[66]);
      prfmsg(WAKE6);
      send_output_to_all_in_rooms();
      /* room for more items (the count at +0x0C) */
      if (malptr->nlloots < 10) {
        put_room_item(malptr, &loots[a]);
        put_room_item(malptr, &loots[d]);
        put_room_item(malptr, &loots[e]);
        put_room_item(malptr, &loots[69]);
      }
    }
  } else if (wake_step == 7) {
    /* step 7: hydra, room 585, fewer than 10 items */
    rm = 585;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[108]);
      prfmsg(WAKE7);
      send_output_to_all_in_rooms();
      /* room for more items (the count at +0x0C) */
      if (malptr->nlloots < 10) {
        put_room_item(malptr, &loots[d]);
        put_room_item(malptr, &loots[e]);
        put_room_item(malptr, &loots[c]);
        put_room_item(malptr, &loots[78]);
        put_room_item(malptr, &loots[76]);
        put_room_item(malptr, &loots[79]);
      }
    }
  } else if (wake_step == 8) {
    /* step 8: two more monsters (258, 259) in room 585 */
    rm = 585;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[258]);
      put_room_monster(malptr, &creeps[259]);
    }
  } else if (wake_step == 9) {
    /* step 9: a monster (260) in room 274 */
    rm = 274;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[260]);
    }
  } else if (wake_step == 10) {
    /* step 10: a monster (91) in room 360 */
    rm = 360;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[91]);
    }
  } else if (wake_step == 11) {
    /* step 11: a monster (135) in room 323, then start over */
    rm = 323;
    malptr = advrrms + rm;
    /* no monster there yet (+0x0E) */
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[135]);
    }
    wake_step = 0; /* start over */
  } else {
    wake_step = 1;
  }
  wake_step++;
}

/*
0012  The monster table: 603 records of 54 bytes, indexed by the monster
number.  Each record has the name (a far pointer into the literals that
follow the table), the word at +0x04 (0 or 1), the hit points (+0x06),
the hit point maximum (+0x08), the armour class (+0x0A, negative), the
level (+0x0C) and the experience it is worth (+0x0E, a long); then
the words +0x12 to +0x2E, the countdown +0x30 (0 in the table; the
monster timers 7:1549 and 7:1638 count it down), the flag bits +0x32
(written in hex) and the word +0x34.  The word at +0x18 is the
monster's own number; the record at index 161 holds the number
271 where its own index would be 161 (sic).  After the table come the
counter 7F44 of the routine 8:58B1 and the monster pointer 7F46 that
the routines set to the monster they are working on.
*/
struct creep creeps[603] = {
    /* 0 */ {"weasel", 0, 10, 10, -1, 1, 15L, 9, 1,  3,  0, 0,
             1,        0, 0,  0,  0,  2, 0,   0, 38, 65, 0, 0x0002L},
    /* 1 */ {"rat", 0, 5, 5, -1, 1, 25L, 6, 1,  3,  1, 0,
             1,     0, 0, 0, 0,  2, 0,   0, 38, 65, 0, 0x0002L},
    /* 2 */ {"cat", 0, 10, 10, -1, 1, 40L, 10, 1,  3,  2, 0,
             1,     0, 0,  0,  0,  2, 0,   0,  38, 65, 0, 0x0002L},
    /* 3 */ {"lynx", 0, 10, 10, -2, 1, 40L, 12, 1,  3,   3, 0,
             1,      0, 0,  0,  0,  2, 0,   0,  66, 102, 0, 0x0002L},
    /* 4 */ {"owl", 0, 8, 8, -1, 1, 20L, 9, 1,  3,   4, 0,
             1,     0, 0, 0, 0,  2, 0,   0, 66, 101, 0, 0x0002L},
    /* 5 */ {"snake", 0, 10, 10, -1, 1, 30L, 10, 1,  3,  5, 0,
             1,       0, 0,  0,  0,  0, 0,   0,  38, 65, 0, 0x0002L},
    /* 6 */ {"wolverine", 0, 12, 12, -2, 1, 50L, 11, 1,  3,   6, 0,
             1,           0, 0,  0,  0,  2, 0,   0,  66, 102, 0, 0x0002L},
    /* 7 */ {"panther", 0, 25, 25, -2, 1, 75L, 14, 3,  3,   7, 0,
             1,         0, 0,  0,  0,  2, 0,   0,  66, 102, 0, 0x0002L},
    /* 8 */ {"lion", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   8, 0,
             1,      0, 0,  0,  0,  2, 0,   0,  66, 102, 0, 0x0002L},
    /* 9 */ {"brigand", 0, 55, 55, -2, 2, 50L, 14, 10, 3,   9, 2,
             26,        1, 0,  0,  0,  0, 5,   0,  92, 111, 0, 0x0002L},
    /* 10 */ {"robber", 0, 55, 55, -2, 2, 55L, 14, 10, 3,   10, 2,
              26,       8, 0,  0,  0,  0, 12,  0,  92, 111, 0,  0x0002L},
    /* 11 */ {"orc", 0, 50, 50, -2, 3, 50L, 9, 7,  3,   11, 2,
              26,    2, 0,  0,  0,  0, 6,   0, 92, 111, 0,  0x0002L},
    /* 12 */ {"highwayman", 0, 55, 55, -4, 3, 75L, 14, 11,  3,   12, 2,
              26,           8, 0,  0,  0,  0, 4,   0,  121, 127, 0,  0x0002L},
    /* 13 */ {"kobold", 0, 65, 65, -3, 3, 75L, 17, 13,  3,   13, 2,
              26,       1, 0,  0,  0,  0, 5,   0,  121, 127, 0,  0x0002L},
    /* 14 */ {"zombie", 0, 100, 100, -2, 3, 40L, 9, 9,   3,   14, 0,
              1,        0, 0,   0,   0,  0, 0,   0, 128, 143, 0,  0x1002L},
    /* 15 */ {"troll", 0, 120, 120, -4, 3, 100L, 14, 14,  3,   15, 3,
              27,      5, 0,   0,   0,  0, 9,    0,  128, 143, 0,  0x0002L},
    /* 16 */ {"gnoll", 0, 60, 60, -3, 3, 100L, 11, 11,  3,   16, 2,
              26,      0, 0,  0,  0,  0, 0,    0,  128, 143, 0,  0x0002L},
    /* 17 */ {"lemure", 0, 60, 60, -2, 3, 100L, 9, 3,   3,   17, 0,
              1,        0, 0,  0,  0,  0, 0,    0, 128, 143, 0,  0x0002L},
    /* 18 */ {"piercer", 0, 70, 70, -3, 3, 100L, 9, 12,  3,   18, 0,
              1,         0, 0,  0,  0,  2, 0,    0, 128, 143, 0,  0x0002L},
    /* 19 */ {"wolf", 0, 20, 20, -3, 3, 100L, 15, 15,  3,   19, 0,
              1,      0, 0,  0,  0,  2, 0,    0,  128, 143, 0,  0x0002L},
    /* 20 */ {"troglodyte", 0,   120, 120,    -3, 3, 300L, 14, 11, 3,
              20,           4,   28,  0,      0,  0, 0,    0,  0,  0,
              128,          143, 0,   0x0002L},
    /* 21 */ {"hobgoblin", 0, 125, 125, -4, 4, 400L, 15, 11,  3,   21, 4,
              28,          5, 0,   0,   0,  0, 9,    0,  156, 170, 0,  0x0002L},
    /* 22 */ {"magician", 0, 150, 150, -3, 4, 400L, 18, 10,  3,   22, 2,
              26,         3, 0,   0,   0,  0, 7,    0,  156, 170, 0,  0x0006L},
    /* 23 */ {"ogre", 0,  240, 240, -5, 4, 550L, 15, 14,  3,   23, 5,
              29,     12, 0,   0,   0,  0, 17,   0,  156, 170, 0,  0x0002L},
    /* 24 */ {"gargoyle", 0, 135, 135, -6, 4, 350L, 15, 10,  3,   24, 3,
              27,         0, 0,   0,   0,  2, 0,    0,  156, 170, 0,  0x0002L},
    /* 25 */ {"babboon", 0, 70, 70, -3, 4, 350L, 12, 8,   3,   25, 0,
              1,         0, 0,  0,  0,  2, 0,    0,  156, 170, 0,  0x0002L},
    /* 26 */ {"tiger", 0, 150, 150, -4, 5, 500L, 14, 15,  3,   26, 0,
              1,       0, 0,   0,   0,  2, 0,    0,  156, 170, 0,  0x0002L},
    /* 27 */ {"bear", 0, 300, 300, -6, 5, 1900L, 16, 20,  3,   27, 0,
              1,      0, 0,   0,   0,  2, 0,     0,  156, 170, 0,  0x0002L},
    /* 28 */ {"python", 0, 140, 140, -3, 5, 400L, 15, 9,   3,   28, 0,
              1,        0, 0,   0,   0,  0, 0,    0,  156, 170, 0,  0x0002L},
    /* 29 */ {"monkey", 0, 240, 240, -3, 5, 600L, 15, 8,   3,   29, 0,
              1,        0, 0,   0,   0,  0, 0,    0,  156, 170, 0,  0x0002L},
    /* 30 */ {"cheetah", 0, 380, 380, -5, 5, 800L, 15, 15,  3,   30, 0,
              1,         0, 0,   0,   0,  2, 0,    0,  156, 170, 0,  0x0002L},
    /* 31 */ {"wyrm", 0, 5000, 5000, -25, 30, 150000L, 35, 70,  4, 31,     0, 1,
              0,      0, 0,    0,    0,   0,  0,       0,  451, 0, 0x0032L},
    /* 32 */ {"fireworm", 0, 1200, 1200, -8,  6,   12000L, 19,
              20,         3, 32,   0,    1,   0,   0,      0,
              0,          0, 0,    0,    361, 370, 0,      0x0002L},
    /* 33 */ {"dragonet", 0, 1225, 1225, -6,  7,   2500L, 19,
              20,         3, 33,   0,    1,   0,   0,     0,
              0,          2, 0,    0,    361, 370, 0,     0x0002L},
    /* 34 */ {"rockworm", 0, 1200, 1200, -6,  6,   1000L, 17,
              19,         3, 34,   0,    1,   0,   0,     0,
              0,          0, 0,    0,    361, 370, 0,     0x0002L},
    /* 35 */ {"imp", 0, 1200, 1200, -4, 6, 1800L, 20, 10,  4,   35, 0,
              1,     0, 0,    0,    0,  0, 0,     0,  361, 370, 0,  0x0006L},
    /* 36 */ {"wizard", 0, 1000, 1000, -8,  20,  2500L, 25,
              30,       3, 36,   2,    26,  3,   0,     0,
              0,        0, 7,    0,    361, 370, 0,     0x0006L},
    /* 37 */ {"wyvern", 0, 1000, 1000, -8, 20, 2000L, 25,  30,  3, 37,     0, 1,
              0,        0, 0,    0,    2,  0,  0,     361, 370, 0, 0x0002L},
    /* 38 */ {"daemon", 0, 1350, 1350, -9, 8, 2500L, 20, 25,  3,   38, 5,
              29,       0, 0,    0,    0,  0, 0,     0,  361, 370, 0,  0x0006L},
    /* 39 */ {"gorgon", 0, 1400, 1400, -10, 8, 3000L, 20,  30,  3, 39,     0, 1,
              0,        0, 0,    0,    3,   0, 0,     361, 370, 0, 0x0002L},
    /* 40 */ {"drake", 0, 1250, 1250, -9, 8, 5500L, 20, 25,  3,   40, 0,
              1,       0, 0,    0,    0,  0, 0,     0,  361, 370, 0,  0x0006L},
    /* 41 */ {"sorcerer", 0, 500, 500, -5, 7, 2000L, 20, 15, 4, 41, 2,
              26,         3, 0,   0,   0,  0, 7,     0,  1,  2, 0,  0x0006L},
    /* 42 */ {"devil", 0, 500, 500, -9, 8, 1000L, 21, 15,  4,   42, 0,
              1,       0, 0,   0,   0,  0, 0,     0,  465, 486, 0,  0x0006L},
    /* 43 */ {"Demiter", 0, 30000, 30000, -9, 8, 25L, 12, 55, 2,  43, 6,
              30,        1, 3,     3,     11, 1, 5,   1,  0,  36, 0,  0x0002L},
    /* 44 */ {"Cullen", 0,  30000, 30000, -9, 8, 30L, 12, 65, 1,  44, 6,
              30,       18, 1,     3,     1,  1, 23,  1,  0,  24, 0,  0x0002L},
    /* 45 */ {"Enoch", 0, 30000, 30000, -9, 8, 40L, 18, 45, 1,   45, 2,
              26,      8, 1,     5,     6,  1, 12,  1,  0,  247, 0,  0x0002L},
    /* 46 */ {"Hersit", 0, 30000, 30000, -9, 8, 100L, 11, 60, 1, 46, 6,
              30,       7, 2,     2,     1,  1, 11,   2,  1,  2, 0,  0x0002L},
    /* 47 */ {"Dathon", 0,  30000, 30000, -9, 8, 400L, 14, 60, 1, 47, 5,
              29,       10, 2,     3,     1,  1, 15,   1,  1,  2, 0,  0x0002L},
    /* 48 */ {"Tiyr", 0,  30000, 30000, -9, 8, 2000L, 18, 45, 1,  48, 2,
              26,     11, 1,     1,     6,  1, 16,    2,  0,  12, 0,  0x0002L},
    /* 49 */ {"Darkarm", 0, 30000, 30000, -9, 8,  2000L, 20,
              50,        1, 49,    6,     30, 11, 4,     4,
              3,         1, 16,    1,     0,  11, 0,     0x0002L},
    /* 50 */ {"Ashter", 0, 30000, 30000, -9, 8,  2000L, 20,
              50,       1, 50,    2,     26, 15, 2,     3,
              1,        1, 20,    2,     0,  31, 0,     0x0002L},
    /* 51 */ {"Mitron", 0, 30000, 30000, -8, 9,   2000L, 22,
              50,       1, 51,    2,     26, 3,   3,     3,
              1,        1, 7,     1,     0,  250, 0,     0x0002L},
    /* 52 */ {"archmage", 0, 300, 300, -9, 8, 2000L, 20, 30, 2, 52, 2,
              26,         3, 0,   0,   0,  0, 7,     0,  1,  2, 0,  0x0006L},
    /* 53 */ {"Lachius", 0, 30000, 30000, -11, 9,  2000L, 20,
              40,        1, 53,    6,     30,  13, 4,     2,
              9,         1, 18,    2,     0,   17, 0,     0x0002L},
    /* 54 */ {"Irlan", 0, 30000, 30000, -9, 9,   2000L, 20,
              45,      1, 54,    2,     26, 12,  5,     3,
              1,       1, 17,    2,     0,  489, 0,     0x0002L},
    /* 55 */ {"Rhania", 0, 30000, 30000, -9, 9, 2000L, 20, 50, 1,  55, 2,
              26,       0, 3,     3,     1,  1, 0,     2,  0,  14, 0,  0x0002L},
    /* 56 */ {"Marcellus", 0, 30000, 30000, -9, 9,  2000L, 22,
              50,          1, 56,    3,     27, 10, 1,     3,
              5,           1, 15,    1,     0,  13, 0,     0x0002L},
    /* 57 */ {"Palilon", 0, 30000, 30000, -9, 9,   2000L, 22,
              50,        1, 57,    3,     27, 3,   4,     2,
              1,         1, 7,     1,     0,  249, 0,     0x0002L},
    /* 58 */ {"Chadran", 0, 30000, 30000, -9, 20, 2000L, 20,
              50,        1, 58,    3,     27, 3,  4,     2,
              1,         1, 7,     1,     0,  22, 0,     0x0002L},
    /* 59 */ {"Draziek", 0, 20000, 20000, -9, 20, 2000L, 20,
              50,        1, 59,    6,     30, 3,  5,     1,
              1,         1, 7,     1,     0,  15, 0,     0x0002L},
    /* 60 */ {"Ydrell", 0, 30000, 30000, -8, 20, 2000L, 22,
              50,       1, 60,    2,     26, 3,  3,     3,
              1,        1, 7,     2,     0,  23, 0,     0x0002L},
    /* 61 */ {"giant", 0,  300, 300, -8, 9, 2000L, 20, 15, 3,   61, 6,
              30,      12, 0,   0,   0,  0, 17,    0,  0,  118, 0,  0x0032L},
    /* 62 */ {"Astoran", 0, 30000, 30000, -11, 20,  3000L, 25,
              50,        1, 62,    1,     1,   27,  13,    5,
              40,        1, 67,    1,     0,   296, 0,     0x0032L},
    /* 63 */ {"Taelin", 0, 30000, 30000, -12, 25,  4000L, 25,
              50,       1, 63,    2,     26,  32,  3,     3,
              41,       1, 87,    1,     0,   127, 0,     0x0032L},
    /* 64 */ {"lizard", 0, 1300, 1300, -18, 15, 5000L, 23, 35, 3, 64, 0,
              1,        0, 0,    0,    0,   2,  0,     0,  1,  2, 0,  0x0002L},
    /* 65 */ {"icetoad", 0, 730, 730, -14, 8, 800L, 15, 15, 3, 65, 0,
              1,         0, 0,   0,   0,   0, 0,    0,  1,  2, 0,  0x0002L},
    /* 66 */ {"roc", 1, 1000, 1000, -13, 20, 3500L, 18, 30, 3, 66, 0,
              95,    0, 0,    0,    0,   4,  0,     0,  1,  2, 0,  0x0032L},
    /* 67 */ {"wight", 0, 200, 200, -9, 7, 800L, 18, 25,  3,   67, 0,
              1,       0, 0,   0,   0,  0, 0,    0,  192, 219, 0,  0x1006L},
    /* 68 */ {"saurian", 0, 600, 600, -9, 7, 800L, 18, 35, 3, 68, 0,
              1,         0, 0,   0,   0,  0, 0,    0,  1,  2, 0,  0x0002L},
    /* 69 */ {"yeti", 0, 3000, 3000, -19, 16, 7500L, 23, 35, 3, 69, 0,
              1,      0, 0,    0,    0,   2,  0,     0,  1,  2, 0,  0x0002L},
    /* 70 */ {"goblin", 0, 30, 30, -2, 1, 120L, 8, 4,  3,  70, 6,
              30,       2, 0,  0,  0,  0, 6,    0, 38, 65, 0,  0x0002L},
    /* 71 */ {"buccaneer", 0,  40, 40, -3, 1, 125L, 10, 7,  3,  71, 3,
              27,          10, 0,  0,  0,  0, 15,   0,  38, 65, 0,  0x0002L},
    /* 72 */ {"pirate", 0, 35, 35, -2, 1, 100L, 10, 5,  3,  72, 3,
              27,       6, 0,  0,  0,  0, 10,   0,  38, 65, 0,  0x0002L},
    /* 73 */ {"seal", 0, 300, 300, -6, 6, 1000L, 20, 10, 3, 73, 0,
              1,      0, 0,   0,   0,  2, 0,     0,  1,  2, 0,  0x0002L},
    /* 74 */ {"seahag", 0, 1000, 1000, -8, 8, 2000L, 20, 25, 3, 74, 0,
              1,        0, 0,    0,    0,  0, 0,     0,  1,  2, 0,  0x0006L},
    /* 75 */ {"walrus", 0, 1000, 1000, -8, 8, 1000L, 20, 30, 3, 75, 0,
              1,        0, 0,    0,    0,  0, 0,     0,  1,  2, 0,  0x0002L},
    /* 76 */ {"crow", 0, 150, 150, -8, 15, 300L, 10, 10,  3,   76, 0,
              1,      0, 0,   0,   0,  4,  0,    0,  489, 515, 0,  0x0002L},
    /* 77 */ {"seagull", 0, 100, 100, -8, 15, 100L, 10, 10,  3,   77, 0,
              1,         0, 0,   0,   0,  4,  0,    0,  489, 515, 0,  0x0002L},
    /* 78 */ {"falcon", 0, 300, 300, -8, 15, 500L, 17, 17,  3,   78, 0,
              1,        0, 0,   0,   0,  4,  0,    0,  489, 515, 0,  0x0002L},
    /* 79 */ {"vulture", 0, 300, 300, -8, 15, 500L, 10, 12,  3,   79, 0,
              1,         0, 0,   0,   0,  4,  0,    0,  489, 515, 0,  0x0002L},
    /* 80 */ {"hawk", 0, 500, 500, -8, 15, 750L, 15, 20,  3,   80, 0,
              1,      0, 0,   0,   0,  4,  0,    0,  489, 515, 0,  0x0002L},
    /* 81 */ {"albatross", 0, 450, 450, -10, 15,  500L, 15,
              20,          3, 81,  0,   1,   0,   0,    0,
              0,           4, 0,   0,   489, 515, 0,    0x0002L},
    /* 82 */ {"Vermithrax", 0, 30000, 30000, -19, 18, 300L, 22,
              25,           1, 82,    9,     73,  3,  2,    5,
              10,           1, 7,     1,     0,   5,  0,    0x0006L},
    /* 83 */ {"mastodon", 0, 5000, 5000, -8, 15, 5000L, 25, 30, 3, 83, 0,
              1,          0, 0,    0,    0,  0,  0,     0,  1,  2, 0,  0x0002L},
    /* 84 */
    {"sabretooth",
     0,
     1000,
     1000,
     -8,
     15,
     5000L,
     25,
     30,
     3,
     84,
     0,
     1,
     0,
     0,
     0,
     0,
     2,
     0,
     0,
     1,
     2,
     0,
     0x0002L},
    /* 85 */ {"sloth", 0, 1000, 1000, -7, 13, 1800L, 25, 30, 3, 85, 0,
              1,       0, 0,    0,    0,  2,  0,     0,  1,  2, 0,  0x0002L},
    /* 86 */ {"caveman", 0, 1000, 1000, -6, 12, 2500L, 25, 30, 3, 86, 0,
              1,         0, 0,    0,    0,  0,  0,     0,  1,  2, 0,  0x0002L},
    /* 87 */ {"manticore", 0, 1000, 1000, -8, 20, 5000L, 25,
              30,          3, 87,   0,    1,  0,  0,     0,
              0,           3, 0,    0,    1,  2,  0,     0x0002L},
    /* 88 */ {"medusa", 1, 750, 750, -8, 20, 5500L, 25, 10, 4,   88, 0,
              102,      0, 0,   0,   0,  3,  0,     0,  0,  155, 0,  0x0032L},
    /* 89 */ {"griffin", 0, 500, 500, -8, 10, 3000L, 15, 5, 3,   89, 0,
              1,         0, 0,   0,   0,  2,  0,     0,  0, 218, 0,  0x0032L},
    /* 90 */ {"nightmare", 0, 400, 400, -8, 10, 3000L, 15, 5, 3,   90, 0,
              1,           0, 0,   0,   0,  2,  0,     0,  0, 210, 0,  0x0032L},
    /* 91 */ {"Mordred", 0, 500, 500, -11, 15, 2000L, 20, 20,  4, 91,     6, 30,
              10,        4, 4,   8,   1,   99, 1,     0,  360, 0, 0x0032L},
    /* 92 */ {"Amodeous", 0, 30000, 30000, -15, 8,   2000L, 20,
              30,         1, 92,    2,     26,  3,   1,     4,
              10,         1, 7,     1,     0,   171, 0,     0x0006L},
    /* 93 */ {"Zornast", 0, 30000, 30000, -15, 9,   2000L, 20,
              30,        1, 93,    2,     26,  1,   4,     2,
              10,        1, 5,     1,     0,   112, 0,     0x0006L},
    /* 94 */ {"vampire", 1, 1000, 1000, -11, 9,   10000L, 20,
              20,        4, 94,   9,    73,  0,   0,      0,
              0,         2, 0,    0,    0,   219, 0,      0x0032L},
    /* 95 */ {"Izikial", 0, 30000, 30000, -15, 9,   2000L, 20,
              30,        1, 95,    3,     27,  10,  1,     3,
              5,         1, 15,    2,     0,   251, 0,     0x0002L},
    /* 96 */ {"Marius", 0, 30000, 30000, -15, 9, 2000L, 22, 30, 1, 96, 4,
              28,       5, 1,     2,     1,   1, 9,     1,  1,  2, 0,  0x0002L},
    /* 97 */ {"ghast", 0, 150, 150, -6, 10, 200L, 10, 5,   3,   97, 3,
              27,      0, 0,   0,   0,  0,  0,    0,  192, 219, 0,  0x1002L},
    /* 98 */ {"ghost", 0, 100, 100, -5, 10, 250L, 10, 5,   3,   98, 2,
              26,      0, 0,   0,   0,  0,  0,    0,  192, 219, 0,  0x1002L},
    /* 99 */ {"lich", 1, 175, 175, -7, 15, 300L, 15, 8,   4,   99, 5,
              29,     3, 0,   0,   0,  0,  7,    0,  192, 219, 0,  0x1006L},
    /* 100 */ {"phantom", 0, 100, 100, -8, 10, 100L, 15,  6,   3, 100,    0, 1,
               0,         0, 0,   0,   0,  0,  0,    192, 219, 0, 0x1002L},
    /* 101 */ {"shadow", 1, 120, 120, -8, 9, 200L, 15, 5,   3,   101, 2,
               26,       0, 0,   0,   0,  0, 0,    0,  192, 219, 0,   0x1002L},
    /* 102 */ {"ghoul", 1, 120, 120, -8, 10, 300L, 15, 8,   3,   102, 6,
               30,      0, 0,   0,   0,  0,  0,    0,  192, 219, 0,   0x1002L},
    /* 103 */ {"mummy", 0, 100, 100, -8, 11, 350L, 15, 9,   3,   103, 0,
               1,       0, 0,   0,   0,  0,  0,    0,  192, 219, 0,   0x1002L},
    /* 104 */ {"slime", 0, 100, 100, -5, 5, 100L, 5, 2,   3,   104, 0,
               1,       0, 0,   0,   0,  0, 0,    0, 145, 148, 0,   0x0002L},
    /* 105 */ {"scorpion", 0, 70, 70, -5, 2, 150L, 5, 3,   3,   105, 0,
               1,          0, 0,  0,  0,  0, 0,    0, 145, 148, 0,   0x0002L},
    /* 106 */ {"witch", 0, 100, 100, -8, 3, 175L, 8, 5,   3,   106, 2,
               26,      0, 0,   0,   0,  0, 0,    0, 149, 155, 0,   0x0006L},
    /* 107 */ {"scum", 0, 100, 100, -6, 4, 180L, 5, 5,   3,   107, 0,
               1,      0, 0,   0,   0,  0, 0,    0, 149, 155, 0,   0x0002L},
    /* 108 */ {"hydra", 1, 1500, 1500, -17, 30,  30000L, 30,
               30,      4, 108,  0,    1,   0,   0,      0,
               0,       0, 0,    0,    1,   585, 0,      0x0032L},
    /* 109 */ {"sphinx", 0, 200, 200, -8, 8, 600L, 15, 9,   3,   109, 0,
               1,        0, 0,   0,   0,  2, 0,    0,  149, 155, 0,   0x0006L},
    /* 110 */ {"chimera", 0, 180, 180, -8, 8, 500L, 15, 7,   3,   110, 0,
               1,         0, 0,   0,   0,  3, 0,    0,  145, 148, 0,   0x0002L},
    /* 111 */ {"naga", 0, 200, 200, -8, 9, 600L, 15, 9,   3,   111, 0,
               1,      0, 0,   0,   0,  0, 0,    0,  149, 155, 0,   0x0002L},
    /* 112 */ {"golem", 1, 1000, 1000, -18, 25,  5000L, 25,
               30,      3, 112,  0,    97,  0,   0,     0,
               0,       0, 0,    0,    0,   330, 0,     0x0032L},
    /* 113 */ {"dragon", 1, 2000, 2000, -14, 25,  25000L, 30,
               70,       4, 113,  0,    84,  0,   0,      0,
               0,        0, 100,  0,    0,   370, 0,      0x003AL},
    /* 114 */ {"guard", 0, 2000, 2000, -8, 4, 500L, 17, 15, 1,  114, 6,
               30,      2, 0,    0,    0,  0, 6,    0,  0,  20, 0,   0x0002L},
    /* 115 */ {"statue", 0, 200, 200, -9, 14, 750L, 18, 16,  3,   115, 4,
               28,       8, 0,   0,   0,  0,  12,   0,  326, 330, 0,   0x0002L},
    /* 116 */ {"lavawyrm", 0, 250, 250, -10, 15,  1000L, 20,
               20,         3, 116, 0,   1,   0,   0,     0,
               0,          0, 0,   0,   326, 330, 0,     0x0002L},
    /* 117 */ {"firelich", 0, 300, 300, -11, 16,  1250L, 21,
               21,         3, 117, 0,   1,   0,   0,     0,
               0,          0, 0,   0,   326, 330, 0,     0x1006L},
    /* 118 */ {"elemental", 0, 350, 350, -12, 20,  1500L, 25,
               22,          3, 118, 0,   1,   0,   0,     0,
               0,           0, 0,   0,   326, 330, 0,     0x0006L},
    /* 119 */ {"harpy", 0, 600, 600, -13, 20, 1000L, 15,  20,  4, 119,    0, 1,
               0,       0, 0,   0,   4,   0,  0,     489, 515, 0, 0x0002L},
    /* 120 */ {"eagle", 0, 300, 300, -13, 20, 500L, 15, 17,  3,   120, 0,
               1,       0, 0,   0,   0,   4,  0,    0,  489, 515, 0,   0x0002L},
    /* 121 */ {"Deidra", 1, 18000, 18000, -14, 20,  15000L, 25,
               30,       1, 121,   11,    1,   1,   4,      1,
               14,       1, 5,     2,     0,   460, 0,      0x0036L},
    /* 122 */ {"Sareena", 1, 32000, 32000, -14, 20,  15000L, 25,
               30,        1, 122,   6,     30,  12,  4,      4,
               13,        1, 17,    2,     0,   148, 0,      0x0032L},
    /* 123 */ {"Sabreena", 1, 32000, 32000, -14, 25,  15000L, 30,
               30,         1, 123,   6,     30,  11,  4,      4,
               13,         1, 16,    2,     0,   156, 0,      0x0032L},
    /* 124 */ {"Konran", 1, 25000, 25000, -14, 25,  5000L, 30,
               30,       1, 124,   6,     30,  10,  4,     6,
               1,        1, 15,    1,     0,   461, 0,     0x0032L},
    /* 125 */ {"Iyoshi", 0, 50, 50, -5, 4, 100L, 18, 3, 3,   125, 2,
               26,       3, 4,  1,  4,  1, 7,    1,  0, 113, 0,   0x8032L},
    /* 126 */ {"Rhodan", 0, 90, 90, -5, 4, 100L, 18, 7, 3,   126, 1,
               1,        9, 1,  2,  4,  1, 12,   2,  0, 114, 0,   0x8032L},
    /* 127 */ {"Onoshita", 0, 90, 90, -5, 4, 100L, 18, 7, 3,   127, 1,
               1,          0, 4,  3,  4,  1, 0,    1,  0, 115, 0,   0x8032L},
    /* 128 */ {"Ishitara", 0, 100, 100, -6, 4, 100L, 18, 7, 3,   128, 1,
               1,          0, 1,   4,   4,  1, 0,    2,  0, 116, 0,   0x8032L},
    /* 129 */ {"Nakanita", 0, 100, 100, -6, 4, 100L, 18, 7, 3,   129, 1,
               1,          0, 5,   5,   4,  1, 0,    2,  0, 117, 0,   0x8032L},
    /* 130 */ {"cobra", 0, 80, 80, -5, 5, 200L, 15, 15,  3,   130, 0,
               1,       0, 0,  0,  0,  0, 0,    0,  145, 148, 0,   0x0002L},
    /* 131 */ {"worm", 0, 200, 200, -6, 5, 500L, 17, 18,  3,   131, 0,
               1,      0, 0,   0,   0,  0, 0,    0,  149, 155, 0,   0x0002L},
    /* 132 */ {"snakeman", 0, 200, 200, -8, 5, 200L, 17,  20,  3, 132,    0, 1,
               0,          0, 0,   0,   2,  0, 0,    149, 155, 0, 0x0002L},
    /* 133 */ {"slug", 0, 225, 225, -8, 5, 250L, 17, 25,  3,   133, 0,
               1,      0, 0,   0,   0,  0, 0,    0,  149, 155, 0,   0x0002L},
    /* 134 */ {"leech", 0, 200, 200, -8, 5, 1000L, 17, 19,  3,   134, 0,
               1,       0, 0,   0,   0,  0, 0,     0,  145, 148, 0,   0x0002L},
    /* 135 */ {"Lachisis", 0, 500, 500, -9, 15,  1000L, 15,
               20,         4, 135, 6,   30, 3,   2,     5,
               10,         1, 103, 2,   0,  320, 0,     0x0036L},
    /* 136 */ {"Aragon", 1, 30000, 30000, -9, 25,  1000L, 25,
               50,       1, 136,   3,     27, 31,  4,     2,
               1,        1, 86,    1,     1,  525, 0,     0x0032L},
    /* 137 */ {"Vulcan", 1, 30000, 30000, -9, 25, 1000L, 25,
               20,       1, 137,   7,     31, 17, 1,     3,
               3,        1, 22,    1,     1,  2,  0,     0x0032L},
    /* 138 */ {"Sebastipol", 1,  30000, 30000, -9,  25,
               1000L,        25, 40,    1,     138, 6,
               30,           12, 0,     4,     9,   1,
               17,           1,  0,     19,    0,   0x0032L},
    /* 139 */ {"Atobodai", 0, 250, 250, -8,  10,  1000L, 21,
               15,         3, 139, 4,   28,  3,   2,     3,
               4,          1, 7,   1,   427, 451, 0,     0x8002L},
    /* 140 */ {"Bemmi", 0, 150, 150, -7, 8, 525L, 18, 10,  3,   140, 3,
               27,      5, 3,   2,   4,  1, 9,    2,  427, 451, 0,   0x8002L},
    /* 141 */ {"Catisonu", 0, 250, 250, -8,  10,  850L, 18,
               15,         3, 141, 4,   28,  11,  1,    3,
               4,          1, 16,  1,   427, 451, 0,    0x8002L},
    /* 142 */ {"Delsai", 0, 500, 500, -11, 15, 1100L, 20,  18,  3, 142,    1, 0,
               0,        2, 5,   4,   1,   0,  1,     427, 451, 0, 0x8002L},
    /* 143 */ {"Ectua", 0, 150, 150, -7, 8, 400L, 18, 9,   3,   143, 3,
               27,      9, 3,   2,   4,  1, 12,   2,  427, 451, 0,   0x8002L},
    /* 144 */ {"Fuji", 0, 50, 50, -5, 4, 100L, 18, 3,   3,   144, 2,
               26,     1, 4,  1,  4,  1, 5,    2,  427, 451, 0,   0x8002L},
    /* 145 */ {"Gama", 0, 250, 250, -8, 10, 800L, 18, 15,  3,   145, 4,
               28,     1, 1,   3,   4,  1,  5,    1,  427, 451, 0,   0x8002L},
    /* 146 */ {"Husaki", 0, 350, 350, -9, 14, 1000L, 22,  14,  3, 146,    5, 29,
               3,        2, 4,   4,   1,  7,  1,     427, 451, 0, 0x8002L},
    /* 147 */ {"Itasui", 0, 550, 550, -11, 20, 1700L, 22,  20,  3, 147,    1, 0,
               0,        2, 6,   4,   1,   0,  2,     427, 451, 0, 0x8002L},
    /* 148 */ {"Jaki", 0, 150, 150, -7, 8, 400L, 18, 8,   3,   148, 3,
               27,     7, 3,   2,   4,  1, 11,   1,  427, 451, 0,   0x8002L},
    /* 149 */ {"Khama", 0, 50, 50, -5, 4, 100L, 18, 3,   3,   149, 2,
               26,      7, 4,  1,  4,  1, 11,   1,  427, 451, 0,   0x8002L},
    /* 150 */ {"Lomuto", 0, 250, 250, -8, 10, 750L, 18, 15,  3,   150, 4,
               28,       2, 1,   3,   4,  1,  6,    2,  427, 451, 0,   0x8002L},
    /* 151 */ {"Mia", 0, 150, 150, -7, 8, 400L, 18, 8,   3,   151, 3,
               27,    3, 1,   2,   4,  1, 5,    2,  427, 451, 0,   0x8002L},
    /* 152 */ {"Noboru", 0, 250, 250, -8, 10, 550L, 18, 15,  3,   152, 4,
               28,       2, 3,   3,   4,  1,  7,    1,  427, 451, 0,   0x8002L},
    /* 153 */ {"Okani", 0, 350, 350, -9, 14, 1000L, 22, 14,  3,   153, 5,
               29,      3, 1,   4,   4,  1,  7,     1,  427, 451, 0,   0x8002L},
    /* 154 */ {"Puzu", 0, 150, 150, -7, 8, 300L, 18, 8,   3,   154, 3,
               27,     7, 5,   2,   4,  1, 11,   2,  427, 451, 0,   0x8002L},
    /* 155 */ {"Quaroi", 0, 450, 450, -10, 18,  1400L, 20,
               17,       3, 155, 6,   30,  6,   1,     5,
               4,        1, 10,  1,   427, 451, 0,     0x8002L},
    /* 156 */ {"Rhitori", 0, 500, 500, -11, 20,  1500L, 22,
               20,        3, 156, 1,   0,   0,   2,     6,
               4,         1, 0,   2,   427, 451, 0,     0x8002L},
    /* 157 */ {"Satakai", 0, 50, 50, -5, 4, 100L, 18, 3,   3,   157, 2,
               26,        6, 4,  1,  4,  1, 10,   1,  427, 451, 0,   0x8002L},
    /* 158 */ {"Toritusa", 0, 150, 150, -7, 8, 330L, 18,  8,   3, 158,    3, 27,
               1,          4, 2,   4,   1,  5, 1,    427, 451, 0, 0x8002L},
    /* 159 */ {"Uni", 0,  150, 150, -7, 8, 400L, 18, 8,   3,   159, 3,
               27,    10, 2,   2,   4,  1, 15,   1,  427, 451, 0,   0x8002L},
    /* 160 */ {"Vyami", 0, 250, 250, -8, 10, 500L, 19, 15,  3,   160, 4,
               28,      2, 3,   3,   4,  1,  6,    2,  427, 451, 0,   0x8002L},
    /* 161 */ {"Walatasa", 0, 250, 250, -8,  10,  400L, 19,
               12,         3, 271, 5,   29,  3,   1,    3,
               4,          1, 7,   1,   427, 451, 0,    0x8002L},
    /* 162 */ {"Xako", 0, 550, 550, -11, 19, 1800L, 20, 18,  3,   162, 1,
               0,      0, 4,   5,   4,   1,  0,     2,  427, 451, 0,   0x8002L},
    /* 163 */ {"Yori", 0, 650, 650, -12, 25, 2000L, 25, 20,  3,   163, 1,
               0,      0, 2,   6,   4,   1,  0,     1,  427, 451, 0,   0x8002L},
    /* 164 */ {"Zumikama", 0, 150, 150, -7,  8,   300L, 18,
               8,          3, 164, 3,   27,  9,   2,    2,
               4,          1, 12,  1,   427, 451, 0,    0x8002L},
    /* 165 */ {"Tallos", 0, 450, 450, -10, 18,  1400L, 20,
               17,       3, 165, 2,   26,  8,   2,     5,
               10,       1, 12,  1,   336, 360, 0,     0x0006L},
    /* 166 */ {"Angela", 0, 500, 500, -11, 20,  1500L, 22,
               20,       3, 166, 6,   30,  3,   2,     6,
               8,        1, 7,   2,   336, 360, 0,     0x0002L},
    /* 167 */ {"Rotani", 0, 350, 350, -11, 24,  2100L, 28,
               3,        3, 167, 3,   27,  4,   4,     1,
               8,        1, 8,   1,   336, 360, 0,     0x0002L},
    /* 168 */ {"Torian", 0, 150, 150, -7, 8, 330L, 18, 8,   3,   168, 3,
               27,       8, 4,   2,   7,  1, 12,   1,  336, 360, 0,   0x0002L},
    /* 169 */ {"Ulnia", 0, 150, 150, -7, 8, 400L, 18, 8,   3,   169, 3,
               27,      1, 2,   2,   1,  1, 5,    1,  336, 360, 0,   0x0002L},
    /* 170 */ {"Veam", 0, 250, 250, -8, 10, 500L, 19, 15,  3,   170, 2,
               26,     2, 3,   3,   11, 1,  6,    2,  336, 360, 0,   0x0002L},
    /* 171 */ {"Walt", 0, 250, 250, -8, 10, 400L, 19, 12,  3,   171, 2,
               26,     2, 1,   3,   10, 1,  6,    1,  336, 360, 0,   0x0006L},
    /* 172 */ {"Dick", 0, 550, 550, -11, 19, 1800L, 20,  18,  3, 172,    6, 30,
               18,     4, 5,   8,   1,   23, 1,     336, 360, 0, 0x0002L},
    /* 173 */ {"Privel", 0, 650, 650, -12, 25,  2000L, 25,
               20,       3, 173, 7,   31,  3,   2,     6,
               7,        1, 7,   1,   336, 360, 0,     0x0002L},
    /* 174 */ {"Pusiun", 0,  150, 150, -7, 8, 300L, 18, 8,   3,   174, 3,
               27,       16, 5,   2,   9,  1, 21,   2,  336, 360, 0,   0x0002L},
    /* 175 */ {"Qurithian", 0, 450, 450, -10, 18,  1400L, 20,
               17,          3, 175, 6,   30,  17,  1,     5,
               7,           1, 22,  1,   336, 360, 0,     0x0002L},
    /* 176 */ {"Rhirrill", 0, 500, 500, -11, 20,  1500L, 22,
               20,         3, 176, 2,   26,  1,   2,     6,
               11,         1, 5,   2,   336, 360, 0,     0x0002L},
    /* 177 */ {"Stakkiol", 0, 50, 50, -5, 4, 100L, 18, 3,   3,   177, 4,
               28,         8, 4,  1,  7,  1, 12,   1,  336, 360, 0,   0x0002L},
    /* 178 */ {"Titiusan", 0, 150, 150, -7,  8,   330L, 18,
               8,          3, 178, 2,   26,  13,  4,    2,
               10,         1, 18,  1,   336, 360, 0,    0x0006L},
    /* 179 */ {"Snipe", 0, 150, 150, -7, 8, 400L, 18, 8,   3,   179, 3,
               27,      1, 2,   2,   11, 1, 5,    1,  336, 360, 0,   0x0002L},
    /* 180 */ {"Valliat", 0, 250, 250, -8, 10, 500L, 19,  15,  3, 180,    4, 28,
               18,        3, 3,   8,   1,  23, 2,    336, 360, 0, 0x0002L},
    /* 181 */ {"Watasak", 0, 250, 250, -8, 10, 400L, 19,  12,  3, 181,    1, 0,
               0,         1, 3,   4,   1,  0,  1,    336, 360, 0, 0x8002L},
    /* 182 */ {"Xemmos", 0, 550, 550, -11, 19,  1800L, 20,
               18,       3, 182, 6,   30,  10,  3,     5,
               9,        1, 15,  2,   336, 360, 0,     0x0002L},
    /* 183 */ {"Yiapth", 0, 650, 650, -12, 25,  2000L, 25,
               20,       3, 183, 6,   30,  8,   2,     6,
               1,        1, 12,  1,   336, 360, 0,     0x0002L},
    /* 184 */ {"Phaklor", 0, 150, 150, -7, 8, 300L, 18, 8,   3,   184, 2,
               26,        6, 5,   2,   10, 1, 10,   2,  336, 360, 0,   0x0006L},
    /* 185 */ {"Qir", 0, 450, 450, -10, 18, 1400L, 20, 17,  3,   185, 6,
               30,    6, 1,   5,   1,   1,  10,    1,  336, 360, 0,   0x0002L},
    /* 186 */ {"Rippor", 0, 500, 500, -11, 20, 1500L, 22,  20,  3, 186,    1, 0,
               0,        2, 6,   11,  1,   0,  2,     336, 360, 0, 0x0002L},
    /* 187 */ {"Staid", 0,  50, 50, -5, 4, 100L, 18, 3,   3,   187, 6,
               30,      18, 4,  1,  7,  1, 23,   1,  336, 360, 0,   0x0002L},
    /* 188 */ {"Oorill", 0, 150, 150, -7, 8, 330L, 18, 8,   3,   188, 3,
               27,       2, 4,   2,   8,  1, 6,    1,  336, 360, 0,   0x0002L},
    /* 189 */ {"Ussipic", 0, 150, 150, -7, 8, 400L, 18, 8,   3,   189, 3,
               27,        3, 2,   2,   8,  1, 7,    1,  336, 360, 0,   0x0002L},
    /* 190 */ {"Byiffon", 0, 250, 250, -8, 10, 500L, 19,  15,  3, 190,    4, 28,
               8,         3, 3,   7,   1,  12, 2,    336, 360, 0, 0x0002L},
    /* 191 */ {"Whahafen", 0, 250, 250, -8,  10,  400L, 19,
               12,         3, 191, 5,   29,  3,   1,    3,
               1,          1, 7,   1,   336, 360, 0,    0x0002L},
    /* 192 */ {"Akkossion", 0, 550, 550, -11, 19,  1800L, 20,
               18,          3, 192, 3,   27,  18,  4,     5,
               7,           1, 23,  2,   336, 360, 0,     0x0002L},
    /* 193 */ {"Klimbee", 0, 650, 650, -12, 25,  2000L, 25,
               20,        3, 193, 1,   0,   1,   2,     6,
               10,        1, 5,   1,   336, 360, 0,     0x0006L},
    /* 194 */ {"Pyros", 0,  150, 150, -7, 8, 300L, 18, 8,   3,   194, 2,
               26,      10, 5,   2,   10, 1, 15,   2,  336, 360, 0,   0x0006L},
    /* 195 */ {"Aroint", 0, 450, 450, -10, 18,  1400L, 20,
               17,       3, 195, 6,   30,  6,   1,     5,
               1,        1, 10,  1,   336, 360, 0,     0x0002L},
    /* 196 */ {"Fitor", 0, 500, 500, -11, 20, 1500L, 22,  20,  3, 196,    4, 28,
               4,       2, 6,   7,   1,   8,  2,     336, 360, 0, 0x0002L},
    /* 197 */ {"Sakios", 0, 50, 50, -5, 4, 1000L, 18, 3,   3,   197, 2,
               26,       7, 4,  1,  10, 1, 11,    1,  336, 360, 0,   0x0006L},
    /* 198 */ {"Tsusad", 0,  150, 150, -7, 8, 330L, 18, 8,   3,   198, 3,
               27,       18, 4,   2,   9,  1, 23,   1,  336, 360, 0,   0x0002L},
    /* 199 */ {"Wereth", 0,  150, 150, -7, 8, 400L, 18, 8,   3,   199, 3,
               27,       10, 2,   2,   8,  1, 15,   1,  336, 360, 0,   0x0002L},
    /* 200 */ {"Zmi", 0, 250, 250, -8, 10, 500L, 19, 15,  3,   200, 4,
               28,    3, 3,   3,   8,  1,  7,    2,  336, 360, 0,   0x0002L},
    /* 201 */ {"Asdad", 0, 250, 250, -8, 10, 400L, 19, 12,  3,   201, 1,
               0,       0, 1,   3,   4,  1,  0,    1,  336, 360, 0,   0x8002L},
    /* 202 */ {"Jakoz", 0, 550, 550, -11, 19, 1800L, 20,  18,  3, 202,    6, 30,
               8,       4, 5,   1,   1,   12, 2,     336, 360, 0, 0x0002L},
    /* 203 */ {"Ithenia", 0, 650, 650, -12, 25,  2000L, 25,
               20,        3, 203, 7,   31,  4,   2,     6,
               8,         1, 8,   2,   336, 360, 0,     0x0002L},
    /* 204 */ {"Argus", 0, 30000, 30000, -19, 28,  2000L, 20,
               50,      1, 204,   7,     31,  11,  1,     6,
               3,       1, 86,    1,     0,   335, 0,     0x0032L},
    /* 205 */ {"Qssiiti", 0, 750, 750, -10, 18,  1400L, 20,
               17,        4, 205, 6,   30,  6,   7,     5,
               15,        1, 10,  1,   465, 486, 0,     0x0006L},
    /* 206 */ {"Pporuu", 0, 500, 500, -11, 20, 1500L, 22,  20,  4, 206,    1, 0,
               0,        8, 6,   16,  1,   0,  2,     465, 486, 0, 0x0002L},
    /* 207 */ {"Sssstii", 0, 350, 350, -5,  4,   1100L, 18,
               3,         4, 207, 6,   30,  18,  9,     1,
               15,        1, 23,  1,   465, 486, 0,     0x0006L},
    /* 208 */ {"Ooriiio", 0, 450, 450, -7,  8,   1330L, 18,
               8,         4, 208, 3,   27,  1,   10,    2,
               16,        1, 5,   1,   465, 486, 0,     0x0002L},
    /* 209 */ {"Ussilii", 0, 350, 350, -7, 8, 1400L, 18,  8,   4, 209,    3, 27,
               3,         7, 2,   26,  1,  7, 1,     465, 486, 0, 0x0006L},
    /* 210 */ {"Iifuoxu", 0, 250, 250, -8,  10,  1500L, 19,
               15,        4, 210, 4,   28,  8,   8,     3,
               27,        1, 12,  2,   465, 486, 0,     0x0002L},
    /* 211 */ {"Waaenuu", 0, 250, 250, -8,  10,  1400L, 19,
               12,        4, 211, 5,   29,  3,   9,     3,
               15,        1, 7,   1,   465, 486, 0,     0x0006L},
    /* 212 */ {"Kkoionii", 0, 550, 550, -11, 19,  1800L, 20,
               18,         4, 212, 3,   27,  18,  10,    5,
               16,         1, 23,  2,   465, 486, 0,     0x0002L},
    /* 213 */ {"Ooimziee", 0, 650, 650, -12, 25,  2000L, 25,
               20,         4, 213, 1,   0,   2,   7,     6,
               15,         1, 6,   1,   465, 486, 0,     0x0006L},
    /* 214 */ {"Posiiuu", 0, 150, 150, -7,  8,   1300L, 18,
               8,         4, 214, 2,   26,  7,   8,     2,
               16,        1, 11,  2,   465, 486, 0,     0x0002L},
    /* 215 */ {"Aoinxxi", 0, 450, 450, -10, 18,  1400L, 20,
               17,        4, 215, 6,   30,  6,   9,     5,
               15,        1, 10,  1,   465, 486, 0,     0x0006L},
    /* 216 */ {"Iiitoruu", 0, 500, 500, -11, 20,  1500L, 22,
               20,         4, 216, 4,   28,  4,   10,    6,
               16,         1, 8,   2,   465, 486, 0,     0x0002L},
    /* 217 */ {"Saaazioi", 0, 250, 250, -5,  4,   1100L, 18,
               3,          4, 217, 2,   26,  7,   7,     1,
               15,         1, 11,  1,   465, 486, 0,     0x0006L},
    /* 218 */ {"Sssusaii", 0, 150, 150, -7,  8,   1330L, 18,
               8,          4, 218, 3,   27,  18,  8,     2,
               16,         1, 23,  1,   465, 486, 0,     0x0002L},
    /* 219 */ {"Weeereiiu", 0, 150, 150, -7,  8,   400L, 18,
               8,           4, 219, 3,   27,  10,  9,    2,
               15,          1, 15,  1,   465, 486, 0,    0x0006L},
    /* 220 */ {"Zzzmioou", 0, 250, 250, -8,  10,  1500L, 19,
               15,         4, 220, 4,   28,  16,  10,    3,
               16,         1, 23,  2,   465, 486, 0,     0x0002L},
    /* 221 */ {"Asssaii", 0, 250, 250, -8, 10, 1400L, 19,  12,  4, 221,    1, 0,
               0,         7, 3,   15,  1,  0,  1,     465, 486, 0, 0x0006L},
    /* 222 */ {"Jaozzzii", 0, 550, 550, -11, 19,  1800L, 20,
               18,         4, 222, 6,   30,  8,   8,     5,
               16,         1, 12,  2,   465, 486, 0,     0x0002L},
    /* 223 */ {"Ithhheiaa", 0, 650, 650, -12, 25,  2000L, 25,
               20,          4, 223, 7,   31,  4,   9,     6,
               15,          1, 8,   2,   465, 486, 0,     0x0006L},
    /* 224 */ {"Slade", 0, 30000, 30000, -21, 20, 10L, 22, 50, 1, 224, 7,
               31,      4, 10,    3,     19,  1,  15,  1,  1,  2, 0,   0x0002L},
    /* 225 */ {"Cright", 0, 30000, 30000, -21, 20, 10L, 22,
               50,       1, 225,   7,     31,  11, 11,  5,
               18,       1, 16,    1,     1,   2,  0,   0x0002L},
    /* 226 */ {"Rhock", 0, 30000, 30000, -21, 20, 10L, 22, 50, 1, 226, 7,
               31,      5, 11,    2,     17,  1,  9,   1,  1,  2, 0,   0x0002L},
    /* 227 */ {"Druss", 0, 30000, 30000, -21, 20, 10L, 22, 50, 1, 227, 7,
               31,      4, 12,    6,     17,  1,  17,  1,  1,  2, 0,   0x0002L},
    /* 228 */ {"Schale", 0, 30000, 30000, -21, 20, 10L, 22,
               50,       1, 228,   7,     31,  10, 11,  3,
               20,       1, 15,    1,     1,   2,  0,   0x0002L},
    /* 229 */ {"Belam", 0, 30000, 30000, -21, 20, 10L, 22,
               50,      1, 229,   7,     31,  12, 11,  3,
               21,      1, 17,    1,     1,   2,  0,   0x0002L},
    /* 230 */ {"Fatch", 0, 30000, 30000, -21, 20, 10L, 22,
               50,      1, 230,   7,     31,  10, 11,  3,
               17,      1, 7,     1,     1,   2,  0,   0x0002L},
    /* 231 */ {"Chryss", 0, 30000, 30000, -21, 20, 10L, 22,
               50,       2, 231,   2,     26,  1,  11,  2,
               22,       1, 5,     1,     1,   2,  0,   0x0002L},
    /* 232 */ {"Darkin", 0, 350, 350, -9,  15,  2500L, 25,
               12,       3, 232, 2,   26,  3,   12,    6,
               31,       1, 7,   1,   586, 598, 0,     0x0006L},
    /* 233 */ {"Gorakin", 0, 350, 350, -9,  15,  1500L, 15,
               10,        3, 233, 5,   29,  15,  12,    2,
               28,        1, 20,  1,   586, 598, 0,     0x0002L},
    /* 234 */ {"Zelbakin", 0, 550, 550, -9,  15,  2000L, 20,
               11,         3, 234, 6,   30,  16,  12,    3,
               28,         1, 21,  1,   586, 598, 0,     0x0002L},
    /* 235 */ {"Onasikin", 0, 350, 350, -9,  15,  1000L, 15,
               10,         3, 235, 2,   26,  1,   12,    5,
               31,         1, 5,   2,   586, 598, 0,     0x0006L},
    /* 236 */ {"Pharkin", 0, 250, 250, -9,  15,  2500L, 15,
               10,        3, 236, 2,   26,  1,   12,    1,
               30,        1, 5,   1,   586, 598, 0,     0x0002L},
    /* 237 */ {"Arlokin", 0, 550, 550, -9,  15,  1500L, 15,
               10,        3, 237, 4,   28,  10,  12,    5,
               34,        1, 15,  1,   586, 598, 0,     0x8002L},
    /* 238 */ {"Falakin", 0, 500, 500, -9,  15,  2210L, 20,
               10,        3, 238, 6,   30,  11,  12,    4,
               29,        1, 16,  1,   586, 598, 0,     0x0002L},
    /* 239 */ {"Zorikin", 0, 550, 550, -9,  15,  3100L, 20,
               11,        3, 239, 7,   31,  17,  12,    2,
               28,        1, 22,  1,   586, 598, 0,     0x0002L},
    /* 240 */ {"Shamkin", 0, 500, 500, -9,  15,  2500L, 25,
               10,        3, 240, 6,   30,  18,  12,    3,
               28,        1, 23,  1,   586, 598, 0,     0x0002L},
    /* 241 */ {"Breskin", 0, 350, 350, -9,  15,  1500L, 25,
               11,        3, 241, 5,   29,  19,  12,    5,
               28,        1, 24,  1,   586, 598, 0,     0x0002L},
    /* 242 */ {"Anixakin", 0, 450, 450, -9,  15,  1755L, 25,
               10,         3, 242, 2,   26,  0,   12,    6,
               34,         1, 7,   1,   586, 598, 0,     0x8002L},
    /* 243 */ {"Salskin", 0, 550, 550, -9,  15,  1200L, 15,
               7,         3, 243, 2,   26,  3,   12,    1,
               31,        1, 7,   1,   586, 598, 0,     0x0006L},
    /* 244 */ {"Kalakin", 0, 220, 220, -9,  15,  2200L, 20,
               12,        3, 244, 5,   29,  17,  12,    2,
               28,        1, 22,  1,   586, 598, 0,     0x0002L},
    /* 245 */ {"Swenkin", 0, 440, 440, -9,  15,  2900L, 15,
               9,         3, 245, 7,   31,  12,  12,    3,
               29,        1, 17,  1,   586, 598, 0,     0x0002L},
    /* 246 */ {"Regikin", 0, 550, 550, -9,  15,  3300L, 25,
               10,        3, 246, 1,   0,   0,   12,    4,
               34,        1, 0,   1,   586, 598, 0,     0x8002L},
    /* 247 */ {"Firnkin", 0, 250, 250, -9,  15,  1300L, 30,
               10,        3, 247, 2,   26,  1,   12,    3,
               30,        1, 5,   2,   586, 598, 0,     0x0002L},
    /* 248 */ {"Whaikin", 0, 550, 550, -9,  15,  2105L, 15,
               11,        3, 248, 6,   30,  14,  12,    6,
               28,        1, 19,  1,   586, 598, 0,     0x0002L},
    /* 249 */ {"Delfkin", 0, 376, 376, -9,  15,  2300L, 18,
               12,        3, 249, 7,   31,  10,  12,    2,
               28,        1, 15,  1,   586, 598, 0,     0x0002L},
    /* 250 */ {"Huokin", 0, 451, 451, -9,  15,  1100L, 23,
               10,       3, 250, 5,   29,  17,  12,    3,
               28,       1, 22,  2,   586, 598, 0,     0x0006L},
    /* 251 */ {"Lharlkin", 0, 550, 550, -9,  15,  1300L, 27,
               10,         3, 251, 1,   0,   3,   12,    1,
               34,         1, 0,   2,   586, 598, 0,     0x8002L},
    /* 252 */ {"Santkin", 0, 450, 450, -9,  15,  1400L, 25,
               10,        3, 252, 6,   30,  18,  12,    4,
               28,        1, 23,  1,   586, 598, 0,     0x0002L},
    /* 253 */ {"Palikin", 0, 450, 450, -9,  15,  1200L, 25,
               11,        3, 253, 2,   26,  1,   12,    6,
               31,        1, 5,   2,   586, 598, 0,     0x0006L},
    /* 254 */ {"Goskin", 0, 450, 450, -9,  15,  1800L, 25,
               11,       3, 254, 7,   31,  13,  12,    2,
               28,       1, 18,  1,   586, 598, 0,     0x0002L},
    /* 255 */ {"Lasakin", 0, 450, 450, -9,  15,  1530L, 25,
               9,         3, 255, 5,   29,  19,  12,    3,
               28,        1, 24,  1,   586, 598, 0,     0x0002L},
    /* 256 */ {"Quorkin", 0, 550, 550, -9,  15,  1500L, 25,
               11,        3, 256, 1,   0,   3,   12,    3,
               34,        1, 0,   2,   586, 598, 0,     0x8002L},
    /* 257 */ {"Shekin", 0,  550, 550, -9, 15, 900L, 25,  10,  3, 257,    6, 30,
               16,       12, 5,   28,  1,  21, 1,    586, 598, 0, 0x0002L},
    /* 258 */ {"Simbikin", 0, 600, 600, -15, 20,  12500L, 25,
               20,         3, 258, 7,   31,  24,  12,     2,
               32,         1, 64,  2,   0,   599, 0,      0x0036L},
    /* 259 */ {"Duskkin", 1, 1350, 1350, -15, 20,  15000L, 25,
               22,        3, 259,  8,    84,  25,  12,     2,
               33,        1, 65,   1,    0,   599, 0,      0x0036L},
    /* 260 */ {"lavalich", 1, 1000, 1000, -11, 16,  3300L, 15,
               20,         4, 260,  9,    73,  19,  0,     0,
               0,          0, 24,   0,    0,   274, 0,     0x1036L},
    /* 261 */ {"salamander", 0,   250, 250,    -10, 5, 1000L, 10, 5, 3,
               261,          0,   1,   0,      0,   0, 0,     0,  0, 0,
               252,          266, 0,   0x0002L},
    /* 262 */ {"firewight", 0, 250, 250, -5,  10,  1320L, 10,
               5,           3, 262, 0,   1,   0,   0,     0,
               0,           0, 0,   0,   252, 266, 0,     0x1002L},
    /* 263 */ {"lavaworm", 0, 250, 250, -5, 10, 800L, 10,  5,   3, 263,    0, 1,
               0,          0, 0,   0,   0,  0,  0,    252, 266, 0, 0x0002L},
    /* 264 */ {"riaska", 0, 350, 350, -5, 10, 1150L, 10,  5,   3, 264,    0, 1,
               0,        0, 0,   0,   0,  0,  0,     252, 266, 0, 0x0002L},
    /* 265 */ {"pyrosnake", 0, 250, 250, -5,  10,  1000L, 10,
               5,           3, 265, 0,   1,   0,   0,     0,
               0,           0, 0,   0,   252, 266, 0,     0x0002L},
    /* 266 */ {"lavatroll", 0, 300, 300, -5,  10,  1700L, 10,
               5,           3, 266, 5,   29,  17,  0,     0,
               0,           0, 22,  0,   252, 266, 0,     0x0002L},
    /* 267 */ {"deathknight", 1,   450, 450,    -5, 10, 2225L, 15, 15, 3,
               267,           6,   30,  16,     0,  0,  0,     0,  21, 0,
               252,           266, 0,   0x0002L},
    /* 268 */ {"eyepod", 1, 350, 350, -5, 10, 1520L, 10,  8,   3, 268,    0, 1,
               0,        0, 0,   0,   0,  0,  0,     252, 266, 0, 0x0006L},
    /* 269 */ {"airshark", 0, 250, 250, -5,  10,  1000L, 10,
               5,          3, 269, 0,   1,   0,   0,     0,
               0,          4, 0,   0,   252, 266, 0,     0x0002L},
    /* 270 */ {"hellhound", 0, 350, 350, -5,  10,  2000L, 10,
               6,           4, 270, 0,   1,   0,   0,     0,
               0,           2, 0,   0,   252, 266, 0,     0x0002L},
    /* 271 */ {"deathsteed", 0,   350, 350,    -5, 10, 1567L, 10, 5, 3,
               271,          0,   1,   0,      0,  0,  0,     0,  0, 0,
               252,          266, 0,   0x0002L},
    /* 272 */ {"fireimp", 0, 150, 150, -5, 10, 900L, 10,  5,   3, 272,    0, 1,
               0,         0, 0,   0,   0,  0,  0,    252, 266, 0, 0x0002L},
    /* 273 */ {"assassin", 1, 250, 250, -5,  10,  1000L, 10,
               5,          3, 273, 3,   27,  2,   0,     0,
               0,          0, 6,   0,   267, 279, 0,     0x0002L},
    /* 274 */ {"mage", 0, 250, 250, -5, 10, 1200L, 10, 6,   3,   274, 2,
               26,     3, 0,   0,   0,  0,  7,     0,  267, 279, 0,   0x0006L},
    /* 275 */ {"priest", 0, 450, 450, -5, 10, 2100L, 10,  5,   3, 275,    6, 30,
               11,       0, 0,   0,   0,  16, 0,     267, 279, 0, 0x0002L},
    /* 276 */ {"thief", 1, 250, 250, -5, 10, 1342L, 10, 5,   3,   276, 2,
               26,      2, 0,   0,   0,  0,  6,     0,  267, 279, 0,   0x0002L},
    /* 277 */ {"fighter", 0, 350, 350, -5,  10,  1520L, 10,
               12,        3, 277, 7,   31,  10,  0,     0,
               0,         0, 15,  0,   267, 279, 0,     0x0002L},
    /* 278 */ {"thamaturge", 0,   350, 350,    -5, 10, 1000L, 10, 7,  3,
               278,          6,   30,  12,     0,  0,  0,     0,  17, 0,
               267,          279, 0,   0x0006L},
    /* 279 */ {"firesprite", 0,   150, 150,    -5, 10, 500L, 10, 8, 3,
               279,          0,   1,   0,      0,  0,  0,    0,  0, 0,
               267,          279, 0,   0x0002L},
    /* 280 */ {"pixie", 0, 50, 50, -5, 10, 605L, 10, 2,   4,   280, 0,
               1,       0, 0,  0,  0,  0,  0,    0,  267, 279, 0,   0x0002L},
    /* 281 */ {"moltenman", 0, 250, 250, -5,  10,  1110L, 10,
               5,           3, 281, 0,   1,   0,   0,     0,
               0,           0, 0,   0,   267, 279, 0,     0x0002L},
    /* 282 */ {"bladesman", 0, 200, 200, -5,  10,  960L, 10,
               5,           3, 282, 5,   29,  10,  0,    0,
               0,           0, 15,  0,   267, 279, 0,    0x0002L},
    /* 283 */ {"ninja", 0, 250, 250, -5, 10, 1240L, 20, 10,  3,   283, 1,
               1,       0, 0,   0,   0,  0,  0,     0,  267, 279, 0,   0x8002L},
    /* 284 */ {"samurai", 0, 350, 350, -5,  10,  1310L, 10,
               5,         3, 284, 2,   26,  18,  0,     0,
               0,         0, 23,  0,   267, 279, 0,     0x0002L},
    /* 285 */ {"cutthroat", 0, 50, 50, -5, 10, 400L, 6, 8,   3,   285, 2,
               26,          2, 0,  0,  0,  0,  6,    0, 267, 279, 0,   0x0002L},
    /* 286 */ {"sailor", 0, 250, 250, -5, 10, 1000L, 10,  5,   3, 286,    3, 27,
               6,        0, 0,   0,   0,  10, 0,     267, 279, 0, 0x0002L},
    /* 287 */ {"paladin", 0, 450, 450, -5,  15,  1000L, 10,
               5,         4, 287, 7,   31,  17,  0,     0,
               0,         0, 22,  0,   267, 279, 0,     0x0002L},
    /* 288 */ {"soulstealer", 0,   250, 250,    -5, 10, 1000L, 10, 5, 3,
               288,           0,   1,   0,      0,  0,  0,     0,  0, 0,
               267,           279, 0,   0x1002L},
    /* 289 */ {"berserker", 0, 250, 250, -5,  10,  1000L, 10,
               5,           3, 289, 5,   29,  10,  0,     0,
               0,           0, 15,  0,   267, 279, 0,     0x0002L},
    /* 290 */ {"freebooter", 0,   150, 150,    -5, 10, 1000L, 10, 5,  3,
               290,          4,   28,  15,     0,  0,  0,     0,  20, 0,
               267,          279, 0,   0x0002L},
    /* 291 */ {"warrior", 0, 350, 350, -5,  10,  1000L, 10,
               7,         3, 291, 6,   30,  16,  0,     0,
               0,         0, 21,  0,   267, 279, 0,     0x0002L},
    /* 292 */ {"Galahad", 1, 250, 250, -9,  10,  1800L, 25,
               11,        3, 292, 7,   31,  13,  2,     2,
               35,        1, 18,  1,   308, 322, 0,     0x0002L},
    /* 293 */ {"Arthur", 1, 250, 250, -9, 10, 1800L, 25,  11,  3, 293,    7, 31,
               10,       2, 2,   35,  1,  15, 1,     308, 322, 0, 0x0002L},
    /* 294 */ {"Gwenivere", 1, 250, 250, -9,  10,  1800L, 25,
               11,          3, 294, 5,   29,  18,  2,     2,
               35,          1, 23,  2,   308, 322, 0,     0x0006L},
    /* 295 */ {"Gawain", 1, 250, 250, -9, 10, 1800L, 25,  11,  3, 295,    6, 30,
               14,       2, 2,   35,  1,  17, 1,     308, 322, 0, 0x0002L},
    /* 296 */ {"Perceval", 1, 250, 250, -9,  10,  1800L, 25,
               11,         3, 296, 7,   31,  16,  2,     2,
               35,         1, 21,  1,   308, 322, 0,     0x0002L},
    /* 297 */ {"Morgana", 1, 250, 250, -9,  10,  1800L, 25,
               11,        3, 297, 4,   28,  3,   2,     2,
               35,        1, 7,   2,   308, 322, 0,     0x0006L},
    /* 298 */ {"Lancelot", 1, 450, 450, -9,  10,  1800L, 25,
               11,         3, 298, 6,   30,  19,  2,     2,
               35,         1, 24,  1,   308, 322, 0,     0x0002L},
    /* 299 */ {"Uther", 1, 250, 250, -9, 10, 1800L, 25,  11,  3, 299,    7, 31,
               10,      2, 2,   35,  1,  15, 1,     308, 322, 0, 0x0002L},
    /* 300 */ {"Prithon", 1, 250, 250, -9,  10,  1800L, 25,
               11,        3, 300, 5,   29,  12,  2,     2,
               35,        1, 17,  1,   308, 322, 0,     0x0002L},
    /* 301 */ {"Nathan", 1, 250, 250, -9, 10, 1800L, 25,  11,  3, 301,    7, 31,
               17,       2, 2,   35,  1,  22, 1,     308, 322, 0, 0x0002L},
    /* 302 */ {"Conan", 1, 250, 250, -9, 10, 1800L, 25,  11,  3, 302,    1, 0,
               16,      2, 2,   35,  1,  21, 1,     308, 322, 0, 0x0002L},
    /* 303 */ {"Genghis", 1, 250, 250, -9,  10,  1800L, 25,
               11,        3, 303, 6,   30,  15,  2,     2,
               35,        1, 20,  1,   308, 322, 0,     0x0002L},
    /* 304 */ {"Christopher", 1,   250, 250,    -9, 10, 1800L, 25, 11, 3,
               304,           3,   27,  10,     2,  2,  35,    1,  15, 1,
               308,           322, 0,   0x0002L},
    /* 305 */ {"Solomon", 1, 250, 250, -9,  10,  1800L, 25,
               11,        3, 305, 7,   31,  19,  2,     2,
               35,        1, 24,  1,   308, 322, 0,     0x0002L},
    /* 306 */ {"Sheba", 1, 250, 250, -9, 10, 1800L, 25, 11,  3,   306, 2,
               26,      3, 2,   2,   35, 1,  7,     2,  308, 322, 0,   0x0006L},
    /* 307 */ {"Mystrial", 1, 250, 250, -9,  10,  1800L, 25,
               11,         3, 307, 4,   28,  1,   2,     2,
               35,         1, 5,   2,   308, 322, 0,     0x0006L},
    /* 308 */ {"Hercules", 1, 250, 250, -9,  10,  1800L, 25,
               11,         3, 308, 7,   31,  17,  2,     2,
               35,         1, 22,  1,   308, 322, 0,     0x0002L},
    /* 309 */ {"Joshua", 1, 250, 250, -9, 10, 1800L, 25,  11,  3, 309,    5, 29,
               10,       2, 2,   35,  1,  15, 1,     308, 322, 0, 0x0002L},
    /* 310 */ {"Romulus", 1, 250, 250, -9, 10, 1800L, 25,  11,  3, 310,    1, 0,
               13,        2, 2,   35,  1,  18, 1,     308, 322, 0, 0x0002L},
    /* 311 */ {"Callista", 1, 250, 250, -9,  10,  1800L, 25,
               11,         3, 311, 7,   31,  10,  2,     2,
               35,         1, 15,  2,   308, 322, 0,     0x0006L},
    /* 312 */ {"Augustus", 1, 250, 250, -9,  10,  1800L, 25,
               11,         3, 312, 6,   30,  16,  2,     2,
               35,         1, 21,  1,   308, 322, 0,     0x0002L},
    /* 313 */ {"Destrin", 1, 150, 150, -5,  10,  800L, 10,
               5,         3, 313, 4,   28,  16,  13,   3,
               25,        1, 21,  1,   188, 227, 0,    0x1002L},
    /* 314 */ {"Qistor", 1, 250, 250, -5, 12, 600L, 10, 5,   3,   314, 6,
               30,       3, 13,  3,   24, 1,  7,    1,  188, 227, 0,   0x1006L},
    /* 315 */ {"Lamastin", 1, 150, 150, -5,  12,  750L, 10,
               5,          3, 315, 5,   29,  16,  13,   3,
               25,         1, 21,  1,   188, 227, 0,    0x1002L},
    /* 316 */ {"Realan", 1,  250, 250, -5, 12, 400L, 10,  5,   3, 316,    6, 30,
               18,       13, 3,   26,  1,  23, 1,    188, 227, 0, 0x1002L},
    /* 317 */ {"Welada", 1, 150, 150, -5, 12, 900L, 10, 5,   3,   317, 3,
               27,       1, 13,  3,   24, 1,  5,    2,  188, 227, 0,   0x1006L},
    /* 318 */ {"Scinca", 1, 250, 250, -5,  12,  1120L, 10,
               5,        3, 318, 2,   26,  3,   13,    3,
               24,       1, 7,   2,   188, 227, 0,     0x1006L},
    /* 319 */ {"Espresin", 1, 150, 150, -5,  13,  420L, 10,
               5,          3, 319, 4,   28,  15,  13,   3,
               23,         1, 20,  1,   188, 227, 0,    0x1002L},
    /* 320 */ {"Acabar", 1,  250, 250, -5, 13, 500L, 10,  5,   3, 320,    6, 30,
               12,       13, 3,   25,  1,  17, 1,    188, 227, 0, 0x1002L},
    /* 321 */ {"Porita", 1, 150, 150, -5, 10, 600L, 10, 5,   3,   321, 2,
               26,       1, 13,  3,   24, 1,  5,    2,  188, 227, 0,   0x1006L},
    /* 322 */ {"Daqua", 1, 250, 250, -5, 13, 660L, 10, 5,   3,   322, 5,
               29,      2, 13,  3,   26, 1,  6,    1,  188, 227, 0,   0x1002L},
    /* 323 */ {"Sida", 1, 150, 150, -5, 10, 330L, 10, 5,   3,   323, 6,
               30,     7, 13,  3,   24, 1,  11,   2,  188, 227, 0,   0x1006L},
    /* 324 */ {"Balanx", 1,  250, 250, -5, 10, 550L, 10,  5,   3, 324,    3, 27,
               10,       13, 3,   23,  1,  15, 1,    188, 227, 0, 0x1002L},
    /* 325 */ {"Morantha", 1, 150, 150, -5,  10,  450L, 10,
               5,          3, 325, 3,   27,  1,   13,   3,
               24,         1, 5,   2,   188, 227, 0,    0x1006L},
    /* 326 */ {"Plia", 1,  250, 250, -5, 10, 390L, 10, 5,   3,   326, 6,
               30,     11, 13,  3,   25, 1,  16,   2,  188, 227, 0,   0x1002L},
    /* 327 */ {"Zalgora", 1, 150, 150, -5,  10,  500L, 10,
               5,         3, 327, 5,   29,  16,  13,   3,
               23,        1, 21,  2,   188, 227, 0,    0x1002L},
    /* 328 */ {"Dreax", 1, 250, 250, -5, 10, 300L, 10, 5,   3,   328, 1,
               0,       0, 13,  3,   27, 1,  0,    1,  188, 227, 0,   0x9002L},
    /* 329 */ {"Stanila", 1, 150, 150, -5,  10,  480L, 10,
               5,         3, 329, 6,   30,  17,  13,   3,
               25,        1, 22,  1,   188, 227, 0,    0x1002L},
    /* 330 */ {"Likarn", 1,  250, 250, -5, 10, 350L, 10,  5,   3, 330,    4, 28,
               10,       13, 3,   23,  1,  15, 1,    188, 227, 0, 0x1002L},
    /* 331 */ {"Illiana", 1, 150, 150, -5,  10,  460L, 10,
               5,         3, 331, 6,   30,  3,   13,   3,
               24,        1, 7,   2,   188, 227, 0,    0x1006L},
    /* 332 */ {"Plewan", 1, 250, 250, -5, 10, 970L, 10, 5,   3,   332, 4,
               28,       2, 13,  3,   26, 1,  6,    1,  188, 227, 0,   0x1002L},
    /* 333 */ {"Frestal", 1, 150, 150, -5,  10,  1000L, 10,
               5,         3, 333, 5,   29,  12,  13,    3,
               25,        1, 17,  2,   188, 227, 0,     0x1002L},
    /* 334 */ {"Stangor", 1, 250, 250, -5,  10,  450L, 10,
               5,         3, 334, 3,   27,  9,   13,   3,
               27,        1, 13,  1,   188, 227, 0,    0x9002L},
    /* 335 */ {"Knostak", 1, 150, 150, -5,  10,  700L, 10,
               5,         3, 335, 5,   29,  16,  13,   3,
               23,        1, 21,  1,   188, 227, 0,    0x1002L},
    /* 336 */ {"Swillta", 1, 250, 250, -5,  10,  900L, 10,
               5,         3, 336, 6,   30,  2,   13,   3,
               26,        1, 6,   2,   188, 227, 0,    0x1002L},
    /* 337 */ {"Rhubec", 1, 150, 150, -5, 10, 240L, 10, 5,   3,   337, 6,
               30,       1, 13,  3,   24, 1,  5,    1,  188, 227, 0,   0x1006L},
    /* 338 */ {"Qwesat", 1,  250, 250, -5, 10, 550L, 10,  5,   3, 338,    5, 29,
               11,       13, 3,   25,  1,  16, 1,    188, 227, 0, 0x1002L},
    /* 339 */ {"Khillan", 1, 150, 150, -5,  10,  800L, 10,
               5,         3, 339, 3,   27,  16,  13,   3,
               23,        1, 21,  1,   188, 227, 0,    0x1002L},
    /* 340 */ {"Dwoura", 1,  250, 250, -5, 10, 800L, 10,  5,   3, 340,    4, 28,
               12,       13, 3,   25,  1,  17, 2,    188, 227, 0, 0x1002L},
    /* 341 */ {"Nyall", 1,  150, 150, -5, 10, 800L, 10, 5,   3,   341, 5,
               29,      16, 13,  3,   23, 1,  21,   1,  188, 227, 0,   0x1002L},
    /* 342 */ {"Codsai", 1,  250, 250, -5, 10, 500L, 10,  5,   3, 342,    6, 30,
               14,       13, 3,   27,  1,  19, 1,    188, 227, 0, 0x9002L},
    /* 343 */ {"brawler", 0, 50, 50, -2, 1, 100L, 10, 5,  3,  343, 2,
               26,        5, 0,  0,  0,  0, 9,    0,  38, 65, 0,   0x8002L},
    /* 344 */ {"prowler", 0, 35, 35, -2, 1, 100L, 10, 5,  3,  344, 3,
               27,        2, 0,  0,  0,  0, 6,    0,  38, 65, 0,   0x0002L},
    /* 345 */ {"cutpurse", 0, 35, 35, -2, 1, 100L, 10, 5,  3,  345, 2,
               26,         3, 0,  0,  0,  0, 7,    0,  38, 65, 0,   0x0002L},
    /* 346 */ {"sneakthief", 0, 35, 35, -2, 1, 100L, 10, 5,  3,  346, 2,
               26,           1, 0,  0,  0,  0, 5,    0,  38, 65, 0,   0x0002L},
    /* 347 */ {"barbarian", 0, 45, 45, -5, 1, 100L, 10, 5,  3,  347, 4,
               28,          2, 0,  0,  0,  0, 6,    0,  38, 65, 0,   0x0002L},
    /* 348 */ {"ruffian", 0, 35, 35, -2, 1, 100L, 10, 5,  3,  348, 3,
               27,        5, 0,  0,  0,  0, 9,    0,  38, 65, 0,   0x0002L},
    /* 349 */ {"pimp", 0, 35, 35, -2, 1, 100L, 10, 5,  3,  349, 2,
               26,     7, 0,  0,  0,  0, 11,   0,  38, 65, 0,   0x0002L},
    /* 350 */ {"slaver", 0, 25, 25, -2, 1, 100L, 10, 5,  3,  350, 3,
               27,       6, 0,  0,  0,  0, 10,   0,  38, 65, 0,   0x0002L},
    /* 351 */ {"rogue", 0, 35, 35, -2, 1, 100L, 10, 5,  3,  351, 2,
               26,      1, 0,  0,  0,  0, 5,    0,  38, 65, 0,   0x0002L},
    /* 352 */ {"mercenary", 0, 55, 55, -2, 1, 100L, 10, 5,  3,  352, 3,
               27,          2, 0,  0,  0,  0, 6,    0,  38, 65, 0,   0x0002L},
    /* 353 */ {"Magog", 0,  150, 150, -5, 10, 550L, 10, 10,  3,   353, 3,
               27,      10, 13,  2,   42, 1,  15,   1,  227, 246, 0,   0x0002L},
    /* 354 */ {"Suriog", 0, 150, 150, -5, 10, 550L, 10, 10,  3,   354, 3,
               27,       5, 13,  2,   43, 1,  9,    2,  227, 246, 0,   0x0002L},
    /* 355 */ {"Restog", 0, 150, 150, -5, 10, 550L, 10, 10,  3,   355, 2,
               26,       3, 13,  2,   44, 1,  7,    1,  227, 246, 0,   0x0006L},
    /* 356 */ {"Awalog", 0,  150, 150, -5, 10, 550L, 10,  10,  3, 356,    4, 28,
               12,       13, 2,   45,  1,  17, 2,    227, 246, 0, 0x0002L},
    /* 357 */ {"Dewog", 0, 150, 150, -5, 10, 550L, 10, 10,  3,   357, 3,
               27,      2, 13,  2,   46, 1,  6,    1,  227, 246, 0,   0x8002L},
    /* 358 */ {"Gariog", 0,  250, 250, -5, 10, 550L, 10,  15,  3, 358,    5, 29,
               16,       13, 2,   47,  1,  21, 1,    227, 246, 0, 0x0002L},
    /* 359 */ {"Ogiog", 0,  200, 200, -5, 10, 550L, 10, 12,  3,   359, 3,
               27,      10, 13,  2,   48, 1,  15,   2,  227, 246, 0,   0x0002L},
    /* 360 */ {"Lerrog", 0,  150, 150, -5, 10, 550L, 10,  10,  3, 360,    3, 27,
               10,       13, 2,   42,  1,  15, 1,    227, 246, 0, 0x0002L},
    /* 361 */ {"Chaog", 0,  150, 150, -5, 10, 550L, 10, 10,  3,   361, 3,
               27,      11, 13,  2,   43, 1,  16,   2,  227, 246, 0,   0x0002L},
    /* 362 */ {"Stewog", 0, 150, 150, -5, 10, 550L, 10, 10,  3,   362, 4,
               28,       6, 13,  2,   44, 1,  10,   1,  227, 246, 0,   0x0006L},
    /* 363 */ {"Distog", 0, 150, 150, -5, 10, 550L, 10, 10,  3,   363, 3,
               27,       8, 13,  2,   45, 1,  12,   1,  227, 246, 0,   0x0002L},
    /* 364 */ {"Jikog", 0, 150, 150, -5, 10, 550L, 10, 10,  3,   364, 1,
               0,       0, 13,  2,   46, 1,  0,    2,  227, 246, 0,   0x8002L},
    /* 365 */ {"Kelog", 0,  250, 250, -5, 10, 550L, 10, 15,  3,   365, 5,
               29,      18, 13,  2,   47, 1,  23,   2,  227, 246, 0,   0x0002L},
    /* 366 */ {"Vosog", 0, 200, 200, -5, 10, 550L, 10, 12,  3,   366, 1,
               0,       0, 13,  2,   48, 1,  0,    1,  227, 246, 0,   0x0002L},
    /* 367 */ {"Zaphog", 0,  150, 150, -5, 10, 550L, 10,  10,  3, 367,    3, 27,
               10,       13, 2,   42,  1,  15, 1,    227, 246, 0, 0x0002L},
    /* 368 */ {"Treesog", 0, 150, 150, -5,  10,  550L, 10,
               10,        3, 368, 4,   28,  4,   13,   2,
               42,        1, 8,   1,   227, 246, 0,    0x0002L},
    /* 369 */ {"Iliog", 0,  150, 150, -5, 10, 550L, 10, 10,  3,   369, 3,
               27,      17, 13,  2,   42, 1,  22,   2,  227, 246, 0,   0x0002L},
    /* 370 */ {"Stretog", 0, 150, 150, -5,  10,  550L, 10,
               10,        3, 370, 5,   29,  10,  13,   2,
               42,        1, 15,  1,   227, 246, 0,    0x0002L},
    /* 371 */ {"Quaog", 0,  150, 150, -5, 10, 550L, 10, 10,  3,   371, 6,
               30,      15, 13,  2,   43, 1,  20,   2,  227, 246, 0,   0x0002L},
    /* 372 */ {"Millog", 1, 150, 150, -5, 10, 550L, 10, 10,  3,   372, 1,
               0,        1, 13,  2,   44, 1,  5,    1,  227, 246, 0,   0x0006L},
    /* 373 */ {"Tyorog", 1, 150, 150, -5, 10, 550L, 10, 10,  3,   373, 2,
               26,       3, 13,  2,   44, 1,  7,    2,  227, 246, 0,   0x0006L},
    /* 374 */ {"Algog", 0,  150, 150, -5, 10, 550L, 10, 10,  3,   374, 4,
               28,      10, 13,  2,   45, 1,  15,   1,  227, 246, 0,   0x0002L},
    /* 375 */ {"Minnog", 0, 150, 150, -5, 10, 550L, 10, 10,  3,   375, 3,
               27,       9, 13,  2,   45, 1,  13,   1,  227, 246, 0,   0x0002L},
    /* 376 */ {"Brucog", 0,  150, 150, -5, 10, 550L, 10,  10,  3, 376,    5, 29,
               11,       13, 2,   42,  1,  16, 2,    227, 246, 0, 0x0002L},
    /* 377 */ {"Dasilog", 0, 150, 150, -5,  10,  550L, 10,
               10,        3, 377, 3,   27,  10,  13,   2,
               42,        1, 15,  2,   227, 246, 0,    0x0002L},
    /* 378 */ {"Churlog", 0, 150, 150, -5,  10,  550L, 10,
               10,        3, 378, 4,   28,  13,  13,   2,
               43,        1, 18,  1,   227, 246, 0,    0x0002L},
    /* 379 */ {"Plifog", 0,  150, 150, -5, 10, 550L, 10,  10,  3, 379,    2, 26,
               10,       13, 2,   46,  1,  15, 2,    227, 246, 0, 0x8002L},
    /* 380 */ {"Dennog", 0,  150, 150, -5, 10, 550L, 10,  10,  3, 380,    3, 27,
               14,       13, 2,   46,  1,  19, 1,    227, 246, 0, 0x8002L},
    /* 381 */ {"Bhurfog", 0, 250, 250, -5,  10,  550L, 12,
               10,        3, 381, 6,   30,  17,  13,   2,
               47,        1, 22,  1,   227, 246, 0,    0x0002L},
    /* 382 */ {"Lhamog", 0, 200, 200, -5, 10, 550L, 10, 10,  3,   382, 1,
               0,        0, 13,  2,   48, 1,  0,    2,  227, 246, 0,   0x0002L},
    /* 383 */ {"Niallin", 1, 30000, 30000, -12, 25,  4000L, 25,
               50,        1, 383,   2,     26,  0,   3,     3,
               41,        1, 0,     1,     0,   143, 0,     0x0032L},
    /* 384 */ {"Blackjack", 0, 500, 500, -10, 15,  550L, 15,
               12,          3, 384, 3,   27,  10,  2,    2,
               49,          1, 15,  1,   630, 648, 0,    0x0002L},
    /* 385 */ {"Pegleg", 0, 500, 500, -10, 15, 550L, 15,  12,  3, 385,    4, 28,
               8,        3, 4,   49,  1,   12, 1,    630, 648, 0, 0x0002L},
    /* 386 */ {"Longjohn", 0, 500, 500, -10, 15,  550L, 15,
               12,         3, 386, 5,   29,  15,  1,    3,
               49,         1, 20,  1,   630, 648, 0,    0x0002L},
    /* 387 */ {"One-eye", 0, 500, 500, -10, 15,  550L, 15,
               12,        3, 387, 3,   27,  11,  2,    5,
               49,        1, 16,  1,   630, 648, 0,    0x0002L},
    /* 388 */ {"Scurvyjim", 0, 500, 500, -10, 15,  550L, 15,
               12,          3, 388, 3,   27,  9,   5,    2,
               49,          1, 13,  1,   630, 648, 0,    0x0002L},
    /* 389 */ {"Bigbadbob", 0, 500, 500, -10, 15,  550L, 15,
               12,          3, 389, 5,   29,  12,  1,    3,
               49,          1, 17,  1,   630, 648, 0,    0x0002L},
    /* 390 */ {"Rederic", 0, 500, 500, -10, 15,  550L, 15,
               12,        3, 390, 5,   29,  10,  3,    1,
               49,        1, 15,  1,   630, 648, 0,    0x0002L},
    /* 391 */ {"Sloppyjoe", 0, 500, 500, -10, 15,  550L, 15,
               12,          3, 391, 4,   28,  8,   4,    4,
               49,          1, 12,  1,   630, 648, 0,    0x0002L},
    /* 392 */ {"Blackbart", 0, 500, 500, -10, 15,  550L, 15,
               12,          3, 392, 3,   27,  10,  5,    5,
               49,          1, 15,  1,   630, 648, 0,    0x0002L},
    /* 393 */ {"Killercain", 0, 500, 500, -10, 15,  550L, 15,
               12,           3, 393, 5,   29,  18,  3,    1,
               49,           1, 23,  1,   630, 648, 0,    0x0002L},
    /* 394 */ {"Dirtydave", 0, 500, 500, -10, 15,  550L, 15,
               12,          3, 394, 4,   28,  16,  2,    5,
               49,          1, 21,  1,   630, 648, 0,    0x0002L},
    /* 395 */ {"Onetooth", 0, 750, 750, -12, 18,  550L, 20,
               15,         3, 395, 6,   30,  26,  2,    2,
               50,         1, 66,  1,   630, 648, 0,    0x0002L},
    /* 396 */ {"Billyboy", 0, 750, 750, -12, 18,  550L, 20,
               15,         3, 396, 7,   31,  10,  3,    3,
               50,         1, 15,  1,   630, 648, 0,    0x0002L},
    /* 397 */ {"Birdbrain", 0, 750, 750, -12, 18,  550L, 20,
               15,          3, 397, 6,   30,  17,  1,    4,
               50,          1, 22,  1,   630, 648, 0,    0x0002L},
    /* 398 */ {"Stinkysam", 0, 750, 750, -12, 18,  550L, 20,
               15,          3, 398, 7,   31,  16,  2,    3,
               50,          1, 21,  1,   630, 648, 0,    0x0002L},
    /* 399 */ {"Wierdo", 0, 750, 750, -12, 18, 550L, 20,  15,  3, 399,    6, 30,
               19,       1, 5,   50,  1,   24, 1,    630, 648, 0, 0x0002L},
    /* 400 */ {"Rumlover", 0, 750, 750, -12, 18,  550L, 20,
               15,         3, 400, 7,   31,  18,  3,    4,
               50,         1, 23,  1,   630, 648, 0,    0x0002L},
    /* 401 */ {"Garygold", 0, 750, 750, -12, 18,  550L, 20,
               15,         3, 401, 6,   30,  14,  2,    2,
               50,         1, 19,  1,   630, 648, 0,    0x0002L},
    /* 402 */ {"Widowmaker", 0, 750, 750, -12, 18,  550L, 20,
               15,           3, 402, 7,   31,  15,  5,    4,
               50,           1, 20,  1,   630, 648, 0,    0x0002L},
    /* 403 */ {"Thenoose", 0, 750, 750, -12, 18,  550L, 20,
               15,         3, 403, 6,   30,  18,  2,    1,
               50,         1, 23,  1,   630, 648, 0,    0x0002L},
    /* 404 */ {"Twofingers", 0, 750, 750, -12, 18,  550L, 20,
               15,           3, 404, 7,   31,  10,  3,    3,
               50,           1, 15,  1,   630, 648, 0,    0x0002L},
    /* 405 */ {"Mactheknife", 0,   750, 750,    -12, 18, 550L, 20, 15, 3,
               405,           6,   30,  16,     2,   4,  50,   1,  21, 1,
               630,           648, 0,   0x0002L},
    /* 406 */ {"Deadlydan", 0, 750, 750, -12, 18,  550L, 20,
               15,          3, 406, 7,   31,  11,  5,    1,
               50,          1, 16,  1,   630, 648, 0,    0x0002L},
    /* 407 */ {"Samsnitch", 0, 750, 750, -12, 18,  550L, 20,
               15,          3, 407, 6,   30,  10,  2,    3,
               50,          1, 15,  1,   630, 648, 0,    0x0002L},
    /* 408 */
    {"Denholm Hart",
     0,
     1500,
     1500,
     -10,
     25,
     1550L,
     25,
     20,
     3,
     408,
     12,
     74,
     25,
     3,
     3,
     51,
     1,
     65,
     1,
     630,
     648,
     0,
     0x0032L},
    /* 409 */ {"Grakin", 0,  250, 250, -9, 15, 500L, 15,  10,  3, 409,    5, 29,
               15,       12, 2,   28,  1,  20, 1,    560, 573, 0, 0x0002L},
    /* 410 */ {"Zeakin", 0,  250, 250, -9, 15, 200L, 20,  11,  3, 410,    6, 30,
               16,       12, 3,   28,  1,  21, 1,    560, 573, 0, 0x0002L},
    /* 411 */ {"Oikin", 0, 250, 250, -9, 15, 100L, 15, 10,  3,   411, 2,
               26,      1, 12,  5,   31, 1,  5,    2,  560, 573, 0,   0x0006L},
    /* 412 */ {"Parkin", 0, 250, 250, -9, 15, 500L, 15, 10,  3,   412, 2,
               26,       1, 12,  1,   30, 1,  5,    1,  560, 573, 0,   0x0002L},
    /* 413 */ {"Aokin", 0,  250, 250, -9, 15, 500L, 15, 10,  3,   413, 4,
               28,      10, 12,  5,   34, 1,  15,   1,  560, 573, 0,   0x8002L},
    /* 414 */ {"Flakin", 0,  300, 300, -9, 15, 210L, 20,  10,  3, 414,    6, 30,
               11,       12, 4,   29,  1,  16, 1,    560, 573, 0, 0x0002L},
    /* 415 */ {"Zokin", 0,  150, 150, -9, 15, 300L, 20, 11,  3,   415, 7,
               31,      17, 12,  2,   28, 1,  22,   1,  560, 573, 0,   0x0002L},
    /* 416 */ {"Samkin", 0,  200, 200, -9, 15, 500L, 25,  10,  3, 416,    6, 30,
               18,       12, 3,   28,  1,  23, 1,    560, 573, 0, 0x0002L},
    /* 417 */ {"Beskin", 0,  150, 150, -9, 15, 500L, 25,  11,  3, 417,    5, 29,
               19,       12, 5,   28,  1,  24, 1,    560, 573, 0, 0x0002L},
    /* 418 */ {"Anikin", 0, 150, 150, -9,  15,  1755L, 25,
               10,       3, 418, 2,   26,  0,   12,    6,
               34,       1, 7,   1,   560, 573, 0,     0x8002L},
    /* 419 */ {"Slakin", 0, 250, 250, -9, 15, 200L, 15, 7,   3,   419, 2,
               26,       3, 12,  1,   31, 1,  7,    1,  560, 573, 0,   0x0006L},
    /* 420 */ {"Klokin", 0,  220, 220, -9, 15, 200L, 20,  12,  3, 420,    5, 29,
               17,       12, 2,   28,  1,  22, 1,    560, 573, 0, 0x0002L},
    /* 421 */ {"Senkin", 0,  240, 240, -9, 15, 900L, 15,  9,   3, 421,    7, 31,
               12,       12, 3,   29,  1,  17, 1,    560, 573, 0, 0x0002L},
    /* 422 */ {"Rekin", 0, 250, 250, -9, 15, 300L, 25, 10,  3,   422, 1,
               0,       0, 12,  4,   34, 1,  0,    1,  560, 573, 0,   0x8002L},
    /* 423 */ {"Firkin", 0, 250, 250, -9, 15, 300L, 30, 10,  3,   423, 2,
               26,       1, 12,  3,   30, 1,  5,    2,  560, 573, 0,   0x0002L},
    /* 424 */ {"Whikin", 0,  250, 250, -9, 15, 105L, 15,  11,  3, 424,    6, 30,
               14,       12, 6,   28,  1,  19, 1,    560, 573, 0, 0x0002L},
    /* 425 */ {"Delkin", 0,  276, 276, -9, 15, 300L, 18,  12,  3, 425,    7, 31,
               10,       12, 2,   28,  1,  15, 1,    560, 573, 0, 0x0002L},
    /* 426 */ {"Hukin", 0,  251, 251, -9, 15, 200L, 23, 10,  3,   426, 5,
               29,      17, 12,  3,   28, 1,  22,   2,  560, 573, 0,   0x0006L},
    /* 427 */ {"Larlkin", 0,  250, 250, -9, 15, 300L, 27,  10,  3, 427,    1, 0,
               3,         12, 1,   34,  1,  0,  2,    560, 573, 0, 0x8002L},
    /* 428 */ {"Pelicol", 0, 350, 350, -7, 8,  525L, 18,  10,  3, 428,    5, 29,
               10,        2, 4,   1,   1,  15, 1,    371, 427, 0, 0x0002L},
    /* 429 */ {"Zerikcol", 0, 250, 250, -7,  8,   525L, 18,
               10,         3, 429, 6,   30,  16,  3,    2,
               9,          1, 21,  1,   371, 427, 0,    0x0002L},
    /* 430 */ {"Vincol", 0,  150, 150, -7, 8, 525L, 18, 10,  3,   430, 7,
               31,       18, 3,   4,   10, 1, 23,   2,  371, 427, 0,   0x0006L},
    /* 431 */ {"Damicol", 0, 350, 350, -7, 8, 525L, 18, 10,  3,   431, 4,
               28,        5, 0,   2,   11, 1, 9,    1,  371, 427, 0,   0x0002L},
    /* 432 */ {"Sincol", 0,  250, 250, -7, 8, 525L, 18, 10,  3,   432, 5,
               29,       16, 3,   2,   1,  1, 21,   2,  371, 427, 0,   0x0002L},
    /* 433 */ {"Kialcol", 0, 150, 150, -7, 8,  525L, 18,  10,  3, 433,    6, 30,
               10,        5, 2,   1,   1,  15, 1,    371, 427, 0, 0x0002L},
    /* 434 */ {"Qucol", 0,  350, 350, -7, 8, 525L, 18, 10,  3,   434, 3,
               27,      10, 2,   4,   9,  1, 15,   1,  371, 427, 0,   0x0002L},
    /* 435 */ {"Wercol", 0,  250, 250, -7, 8, 525L, 18, 10,  3,   435, 4,
               28,       17, 2,   2,   11, 1, 22,   2,  371, 427, 0,   0x0002L},
    /* 436 */ {"Azicol", 0, 150, 150, -7, 8, 525L, 18, 10,  3,   436, 5,
               29,       9, 4,   2,   10, 1, 13,   1,  371, 427, 0,   0x0006L},
    /* 437 */ {"Pliocol", 0, 350, 350, -7, 8,  525L, 18,  10,  3, 437,    6, 30,
               16,        3, 2,   1,   1,  21, 1,    371, 427, 0, 0x0002L},
    /* 438 */ {"Dyocol", 0,  250, 250, -7, 8, 525L, 18, 10,  3,   438, 7,
               31,       15, 0,   2,   9,  1, 20,   2,  371, 427, 0,   0x0002L},
    /* 439 */ {"Whycol", 0, 150, 150, -7, 8, 525L, 18, 10,  3,   439, 4,
               28,       2, 5,   2,   1,  1, 6,    1,  371, 427, 0,   0x0002L},
    /* 440 */ {"Mikcol", 0,  350, 350, -7, 8, 525L, 18, 10,  3,   440, 5,
               29,       11, 3,   2,   1,  1, 16,   1,  371, 427, 0,   0x0002L},
    /* 441 */ {"Eddcol", 0,  250, 250, -7, 8, 525L, 18, 10,  3,   441, 6,
               30,       10, 2,   4,   11, 1, 15,   2,  371, 427, 0,   0x0002L},
    /* 442 */ {"Sadicol", 0, 150, 150, -7, 8,  525L, 18,  10,  3, 442,    3, 27,
               16,        1, 2,   1,   1,  21, 1,    371, 427, 0, 0x0002L},
    /* 443 */ {"Dennicol", 0, 350, 350, -7,  8,   525L, 18,
               10,         3, 443, 4,   28,  18,  3,    2,
               1,          1, 23,  1,   371, 427, 0,    0x0002L},
    /* 444 */ {"Dariscol", 0, 250, 250, -7,  8,   525L, 18,
               10,         3, 444, 5,   29,  16,  4,    2,
               10,         1, 21,  2,   371, 427, 0,    0x0006L},
    /* 445 */ {"Jharlcol", 0, 150, 150, -7,  8,   525L, 18,
               10,         3, 445, 6,   30,  8,   0,    2,
               1,          1, 12,  2,   371, 427, 0,    0x0002L},
    /* 446 */ {"Nijcol", 0,  350, 350, -7, 8, 525L, 18, 10,  3,   446, 7,
               31,       10, 1,   2,   9,  1, 15,   1,  371, 427, 0,   0x0002L},
    /* 447 */ {"Vixcol", 0,  250, 250, -7, 8, 525L, 18, 10,  3,   447, 4,
               28,       13, 3,   2,   1,  1, 18,   2,  371, 427, 0,   0x0002L},
    /* 448 */ {"Klomcol", 0, 150, 150, -7, 8,  525L, 18,  10,  3, 448,    5, 29,
               10,        2, 4,   1,   1,  15, 1,    371, 427, 0, 0x0002L},
    /* 449 */ {"Azilcol", 0, 350, 350, -7, 8,  525L, 18,  10,  3, 449,    6, 30,
               16,        1, 2,   1,   1,  21, 1,    371, 427, 0, 0x0002L},
    /* 450 */ {"Niodcol", 0, 250, 250, -7, 8, 525L, 18, 10,  3,   450, 3,
               27,        3, 0,   2,   1,  1, 7,    2,  371, 427, 0,   0x0002L},
    /* 451 */ {"Fharilcol", 0, 150, 150, -7,  8,   525L, 18,
               10,          3, 451, 4,   28,  16,  3,    2,
               11,          1, 21,  2,   371, 427, 0,    0x0002L},
    /* 452 */ {"Xyicol", 0, 350, 350, -7, 8, 525L, 18, 10,  3,   452, 5,
               29,       5, 5,   2,   10, 1, 9,    2,  371, 427, 0,   0x0006L},
    /* 453 */ {"Jilcol", 0,  250, 250, -7, 8, 525L, 18, 10,  3,   453, 6,
               30,       16, 4,   2,   1,  1, 21,   1,  371, 427, 0,   0x0002L},
    /* 454 */ {"Dandcol", 0, 150, 150, -7, 8,  525L, 18,  10,  3, 454,    7, 31,
               16,        3, 2,   1,   1,  21, 1,    371, 427, 0, 0x0002L},
    /* 455 */ {"Feecol", 0,  350, 350, -7, 8, 525L, 18, 10,  3,   455, 4,
               28,       10, 2,   4,   1,  1, 15,   2,  371, 427, 0,   0x0002L},
    /* 456 */ {"Colicol", 0, 250, 250, -7, 8,  525L, 18,  10,  3, 456,    5, 29,
               18,        0, 2,   9,   1,  23, 1,    371, 427, 0, 0x0002L},
    /* 457 */ {"Milkcol", 0, 150, 150, -7, 8,  525L, 18,  10,  3, 457,    6, 30,
               11,        1, 2,   1,   1,  16, 1,    371, 427, 0, 0x0002L},
    /* 458 */ {"Eiricol", 0, 350, 350, -7, 8,  525L, 18,  10,  3, 458,    3, 27,
               16,        2, 2,   1,   1,  21, 1,    371, 427, 0, 0x0002L},
    /* 459 */ {"Tresacol", 0, 250, 250, -7, 8, 525L, 18,  10,  3, 459,    4, 28,
               5,          3, 2,   1,   1,  9, 2,    371, 427, 0, 0x0002L},
    /* 460 */ {"Yiddicol", 0, 150, 150, -7,  8,   525L, 18,
               10,         3, 460, 5,   29,  16,  4,    2,
               9,          1, 21,  1,   371, 427, 0,    0x0002L},
    /* 461 */ {"Umpicol", 0, 350, 350, -7, 8, 525L, 18, 10,  3,   461, 6,
               30,        2, 5,   2,   11, 1, 6,    2,  371, 427, 0,   0x0002L},
    /* 462 */ {"Isiscol", 0, 250, 250, -7, 8,  525L, 18,  10,  3, 462,    7, 31,
               10,        2, 4,   1,   1,  15, 1,    371, 427, 0, 0x0002L},
    /* 463 */ {"Oldsicol", 0, 150, 150, -7,  8,   525L, 18,
               10,         3, 463, 4,   28,  10,  3,    2,
               11,         1, 15,  2,   371, 427, 0,    0x0002L},
    /* 464 */ {"Pleecicol", 0, 350, 350, -7,  8,   525L, 18,
               10,          3, 464, 5,   29,  12,  4,    5,
               10,          1, 17,  1,   371, 427, 0,    0x0006L},
    /* 465 */ {"Aisancol", 0, 250, 250, -7,  8,   525L, 18,
               10,         3, 465, 6,   30,  16,  1,    2,
               1,          1, 21,  1,   371, 427, 0,    0x0002L},
    /* 466 */ {"Strumcol", 0, 150, 150, -7, 8, 525L, 18,  10,  3, 466,    3, 27,
               1,          2, 2,   1,   1,  5, 2,    371, 427, 0, 0x0002L},
    /* 467 */ {"Dalocol", 0, 350, 350, -7, 8, 525L, 18, 10,  3,   467, 4,
               28,        5, 2,   2,   1,  1, 9,    1,  371, 427, 0,   0x0002L},
    /* 468 */ {"Frediscol", 0, 250, 250, -7,  8,   525L, 18,
               10,          3, 468, 5,   29,  18,  1,    2,
               11,          1, 23,  1,   371, 427, 0,    0x0002L},
    /* 469 */ {"Gannecol", 0, 150, 150, -7,  8,   525L, 18,
               10,         3, 469, 6,   30,  10,  2,    4,
               1,          1, 15,  2,   371, 427, 0,    0x0002L},
    /* 470 */ {"Huicol", 0,  350, 350, -7, 8, 525L, 18, 10,  3,   470, 7,
               31,       16, 5,   2,   1,  1, 21,   1,  371, 427, 0,   0x0002L},
    /* 471 */ {"Jawicol", 0, 250, 250, -7, 8,  525L, 18,  10,  3, 471,    4, 28,
               10,        4, 2,   1,   1,  15, 2,    371, 427, 0, 0x0002L},
    /* 472 */ {"Zimmicol", 0, 150, 150, -7,  8,   525L, 18,
               10,         3, 472, 5,   29,  8,   3,    2,
               9,          1, 12,  2,   371, 427, 0,    0x0002L},
    /* 473 */ {"Lydiacol", 0, 350, 350, -7,  8,   525L, 18,
               10,         3, 473, 6,   30,  14,  2,    2,
               1,          1, 19,  1,   371, 427, 0,    0x0002L},
    /* 474 */ {"Plootcol", 0, 250, 250, -7,  8,   525L, 18,
               10,         3, 474, 3,   27,  16,  1,    2,
               1,          1, 21,  2,   371, 427, 0,    0x0002L},
    /* 475 */ {"Numicol", 0, 150, 150, -7, 8,  525L, 18,  10,  3, 475,    4, 28,
               18,        1, 2,   9,   1,  23, 2,    371, 427, 0, 0x0002L},
    /* 476 */ {"Qazipcol", 0, 350, 350, -7,  8,   525L, 18,
               10,         3, 476, 5,   29,  10,  2,    4,
               10,         1, 15,  2,   371, 427, 0,    0x0006L},
    /* 477 */ {"Whazicol", 0, 250, 250, -7,  8,   525L, 18,
               10,         3, 477, 6,   30,  17,  3,    2,
               1,          1, 22,  1,   371, 427, 0,    0x0002L},
    /* 478 */ {"Bevericol", 0, 150, 150, -7,  8,   525L, 18,
               10,          3, 478, 7,   31,  5,   2,    2,
               1,           1, 9,   1,   371, 427, 0,    0x0002L},
    /* 479 */ {"Fawicol", 0, 350, 350, -7, 8, 525L, 18, 10,  3,   479, 4,
               28,        2, 4,   2,   1,  1, 6,    1,  371, 427, 0,   0x0002L},
    /* 480 */ {"Mikwacol", 0, 250, 250, -7,  8,   525L, 18,
               10,         3, 480, 5,   29,  16,  5,    2,
               1,          1, 21,  2,   371, 427, 0,    0x0002L},
    /* 481 */ {"Vaelcol", 0, 150, 150, -7, 8,  525L, 18,  10,  3, 481,    6, 30,
               10,        1, 2,   9,   1,  15, 2,    371, 427, 0, 0x0002L},
    /* 482 */ {"Khausicol", 0, 350, 350, -7,  8,   525L, 18,
               10,          3, 482, 3,   27,  9,   0,    2,
               1,           1, 13,  1,   371, 427, 0,    0x0002L},
    /* 483 */ {"Hifficol", 0, 250, 250, -7,  8,   525L, 18,
               10,         3, 483, 4,   28,  10,  2,    4,
               11,         1, 15,  1,   371, 427, 0,    0x0002L},
    /* 484 */ {"Peelpicol", 0, 150, 150, -7,  8,   525L, 18,
               10,          3, 484, 5,   29,  18,  1,    2,
               10,          1, 23,  2,   371, 427, 0,    0x0006L},
    /* 485 */ {"Khannicol", 0, 350, 350, -7,  8,   525L, 18,
               10,          3, 485, 6,   30,  16,  2,    2,
               1,           1, 21,  2,   371, 427, 0,    0x0002L},
    /* 486 */ {"Sacol", 0,  250, 250, -7, 8, 525L, 18, 10,  3,   486, 7,
               31,      16, 1,   2,   11, 1, 21,   1,  371, 427, 0,   0x0002L},
    /* 487 */ {"Uricol", 0,  150, 150, -7, 8, 525L, 18, 10,  3,   487, 4,
               28,       10, 5,   2,   1,  1, 15,   2,  371, 427, 0,   0x0002L},
    /* 488 */ {"Polilcol", 0, 350, 350, -7, 8, 525L, 18,  10,  3, 488,    5, 29,
               3,          3, 2,   9,   1,  7, 1,    371, 427, 0, 0x0002L},
    /* 489 */ {"Breicol", 0, 250, 250, -7, 8,  525L, 18,  10,  3, 489,    6, 30,
               16,        4, 2,   1,   1,  21, 2,    371, 427, 0, 0x0002L},
    /* 490 */ {"Farricol", 0, 150, 150, -7,  8,   525L, 18,
               10,         3, 490, 4,   28,  10,  2,    4,
               9,          1, 15,  1,   371, 427, 0,    0x0002L},
    /* 491 */ {"Dallhiss", 1, 250, 250, -5,  10,  1000L, 10,
               5,          3, 491, 3,   27,  2,   14,    1,
               39,         1, 6,   1,   280, 308, 0,     0x0002L},
    /* 492 */ {"Pluchiss", 0, 250, 250, -5,  10,  1200L, 10,
               6,          3, 492, 2,   26,  3,   14,    2,
               39,         1, 7,   1,   280, 308, 0,     0x0006L},
    /* 493 */ {"Werhiss", 0, 450, 450, -5,  10,  2100L, 10,
               5,         3, 493, 6,   30,  11,  14,    3,
               39,        1, 16,  1,   280, 308, 0,     0x0002L},
    /* 494 */ {"Nalhiss", 1, 250, 250, -5,  10,  1342L, 10,
               5,         3, 494, 2,   26,  2,   14,    4,
               39,        1, 6,   1,   280, 308, 0,     0x0002L},
    /* 495 */ {"Chuchiss", 0, 350, 350, -5,  10,  1520L, 10,
               12,         3, 495, 7,   31,  10,  14,    3,
               39,         1, 15,  1,   280, 308, 0,     0x0002L},
    /* 496 */ {"Fachiss", 0, 350, 350, -5,  10,  1000L, 10,
               7,         3, 496, 6,   30,  12,  14,    2,
               39,        1, 17,  1,   280, 308, 0,     0x0006L},
    /* 497 */ {"Silhiss", 0,  150, 150, -5, 10, 500L, 10,  8,   3, 497,    1, 0,
               0,         14, 2,   39,  1,  0,  1,    280, 308, 0, 0x8002L},
    /* 498 */ {"Ryhiss", 0, 50, 50, -5, 10, 605L, 10, 2,   3,   498, 1,
               0,        0, 14, 3,  39, 1,  0,    1,  280, 308, 0,   0x8002L},
    /* 499 */ {"Thathiss", 0, 250, 250, -5,  10,  1110L, 10,
               5,          3, 499, 1,   0,   0,   14,    4,
               39,         1, 0,   1,   280, 308, 0,     0x8002L},
    /* 500 */ {"Slachiss", 0, 200, 200, -5,  10,  960L, 10,
               5,          3, 500, 5,   29,  10,  14,   3,
               39,         1, 15,  1,   280, 308, 0,    0x0002L},
    /* 501 */ {"Unghiss", 0, 250, 250, -5,  10,  1240L, 20,
               10,        3, 501, 1,   0,   0,   14,    4,
               39,        1, 0,   1,   280, 308, 0,     0x8002L},
    /* 502 */ {"Shishiss", 0, 350, 350, -5,  10,  1310L, 10,
               5,          3, 502, 2,   26,  18,  14,    1,
               39,         1, 23,  1,   280, 308, 0,     0x0002L},
    /* 503 */ {"Frilhiss", 0, 50, 50, -5, 10, 400L, 6, 8,   3,   503, 2,
               26,         2, 14, 3,  39, 1,  6,    1, 280, 308, 0,   0x0002L},
    /* 504 */ {"Kodhiss", 0, 250, 250, -5,  10,  1000L, 10,
               5,         3, 504, 3,   27,  6,   14,    2,
               39,        1, 10,  1,   280, 308, 0,     0x0002L},
    /* 505 */ {"Plishiss", 0, 450, 450, -5,  15,  1000L, 10,
               5,          3, 505, 7,   31,  17,  14,    2,
               39,         1, 22,  1,   280, 308, 0,     0x0002L},
    /* 506 */ {"Brohiss", 0, 250, 250, -5,  10,  1000L, 10,
               5,         3, 506, 1,   0,   0,   14,    3,
               39,        1, 0,   1,   280, 308, 0,     0x8002L},
    /* 507 */ {"Stryhiss", 0, 250, 250, -5,  10,  1000L, 10,
               5,          3, 507, 5,   29,  10,  14,    2,
               39,         1, 15,  1,   280, 308, 0,     0x0002L},
    /* 508 */ {"Ovinhiss", 0, 150, 150, -5,  10,  1000L, 10,
               5,          3, 508, 4,   28,  15,  14,    1,
               39,         1, 20,  1,   280, 308, 0,     0x0002L},
    /* 509 */ {"Alihiss", 0, 350, 350, -5,  10,  1000L, 10,
               7,         3, 509, 6,   30,  16,  14,    4,
               39,        1, 21,  1,   280, 308, 0,     0x0002L},
    /* 510 */ {"puma", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   510, 0,
               1,      0, 0,  0,  0,  2, 0,   0,  66, 102, 0,   0x0002L},
    /* 511 */ {"boar", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   511, 0,
               1,      0, 0,  0,  0,  2, 0,   0,  66, 102, 0,   0x0002L},
    /* 512 */ {"gorilla", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   512, 0,
               1,         0, 0,  0,  0,  2, 0,   0,  66, 102, 0,   0x0002L},
    /* 513 */ {"Sadismer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   513, 2,
               26,         1, 2,  3,  52, 1, 5,   1,  66, 111, 0,   0x0002L},
    /* 514 */ {"Dencamer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   514, 3,
               27,         2, 1,  3,  52, 1, 6,   1,  66, 111, 0,   0x0002L},
    /* 515 */ {"Leirhamer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   515, 2,
               26,          3, 1,  4,  52, 1, 7,   2,  66, 111, 0,   0x0002L},
    /* 516 */ {"Wisimer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   516, 2,
               26,        4, 3,  5,  52, 1, 8,   1,  66, 111, 0,   0x0002L},
    /* 517 */ {"Astomer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   517, 3,
               27,        5, 1,  2,  52, 1, 9,   2,  66, 111, 0,   0x0002L},
    /* 518 */ {"Orofmer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   518, 2,
               26,        6, 4,  1,  52, 1, 10,  1,  66, 111, 0,   0x0002L},
    /* 519 */ {"Quarmer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   519, 3,
               27,        7, 3,  1,  52, 1, 11,  1,  66, 111, 0,   0x0002L},
    /* 520 */ {"Plamer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   520, 2,
               26,       8, 1,  3,  52, 1, 12,  2,  66, 111, 0,   0x0002L},
    /* 521 */ {"Ilimer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   521, 2,
               26,       9, 2,  3,  52, 1, 13,  1,  66, 111, 0,   0x0002L},
    /* 522 */ {"Chaldmer", 0,  25, 25, -3, 1, 75L, 14, 3,  3,   522, 3,
               27,         10, 4,  1,  52, 1, 15,  1,  66, 111, 0,   0x0002L},
    /* 523 */ {"Kitomer", 0,  25, 25, -3, 1, 75L, 14, 3,  3,   523, 2,
               26,        11, 1,  2,  52, 1, 16,  2,  66, 111, 0,   0x0002L},
    /* 524 */ {"Strumer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   524, 2,
               26,        1, 3,  1,  52, 1, 5,   1,  66, 111, 0,   0x0002L},
    /* 525 */ {"Nielmer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   525, 3,
               27,        2, 1,  3,  52, 1, 6,   1,  66, 111, 0,   0x0002L},
    /* 526 */ {"Fruinmer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   526, 2,
               26,         3, 2,  3,  52, 1, 7,   2,  66, 111, 0,   0x0002L},
    /* 527 */ {"Yikamer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   527, 3,
               27,        4, 4,  1,  52, 1, 8,   1,  66, 111, 0,   0x0002L},
    /* 528 */ {"Dastemer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   528, 2,
               26,         5, 3,  1,  52, 1, 9,   2,  66, 111, 0,   0x0002L},
    /* 529 */ {"Lipomer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   529, 3,
               27,        6, 1,  2,  52, 1, 10,  1,  66, 111, 0,   0x0002L},
    /* 530 */ {"Xyntimer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   530, 2,
               26,         7, 1,  3,  52, 1, 11,  1,  66, 111, 0,   0x0002L},
    /* 531 */ {"Riosamer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   531, 3,
               27,         8, 2,  3,  52, 1, 12,  2,  66, 111, 0,   0x0002L},
    /* 532 */ {"Jhalmer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   532, 2,
               26,        9, 4,  1,  52, 1, 13,  1,  66, 111, 0,   0x0002L},
    /* 533 */ {"Bevamer", 0,  25, 25, -3, 1, 75L, 14, 3,  3,   533, 3,
               27,        10, 3,  1,  52, 1, 15,  2,  66, 111, 0,   0x0002L},
    /* 534 */ {"Ehlmer", 0,  25, 25, -3, 1, 75L, 14, 3,  3,   534, 2,
               26,       11, 1,  3,  52, 1, 16,  1,  66, 111, 0,   0x0002L},
    /* 535 */ {"Intomer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   535, 2,
               26,        1, 1,  2,  52, 1, 5,   1,  66, 111, 0,   0x0002L},
    /* 536 */ {"Swikmer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   536, 3,
               27,        2, 2,  3,  52, 1, 6,   2,  66, 111, 0,   0x0002L},
    /* 537 */ {"Nikomer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   537, 2,
               26,        3, 4,  1,  52, 1, 7,   1,  66, 111, 0,   0x0002L},
    /* 538 */ {"Khalimer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   538, 2,
               26,         4, 3,  1,  52, 1, 8,   2,  66, 111, 0,   0x0002L},
    /* 539 */ {"Bomdimer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   539, 3,
               27,         5, 1,  3,  52, 1, 9,   1,  66, 111, 0,   0x0002L},
    /* 540 */ {"Sudimer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   540, 2,
               26,        6, 2,  3,  52, 1, 10,  1,  66, 111, 0,   0x0002L},
    /* 541 */ {"Drewmer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   541, 3,
               27,        7, 1,  2,  52, 1, 11,  2,  66, 111, 0,   0x0002L},
    /* 542 */ {"Munimer", 0, 25, 25, -3, 1, 75L, 14, 3,  3,   542, 2,
               26,        8, 4,  1,  52, 1, 12,  1,  66, 111, 0,   0x0002L},
    /* 543 */ {"Alban", 0, 50, 50, -10, 8, 1400L, 20, 5,   3,   543, 2,
               26,      8, 2,  5,  10,  1, 12,    1,  128, 144, 0,   0x0006L},
    /* 544 */ {"Osoban", 0, 50, 50, -11, 9, 1500L, 12, 2,   3,   544, 6,
               30,       3, 2,  6,  8,   1, 7,     2,  128, 144, 0,   0x0002L},
    /* 545 */ {"Hyniban", 0, 50, 50, -11, 4, 2100L, 8, 3,   3,   545, 3,
               27,        4, 4,  1,  8,   1, 8,     1, 128, 144, 0,   0x0002L},
    /* 546 */ {"Whyuban", 0, 150, 150, -7, 8, 330L, 18, 8,   3,   546, 3,
               27,        8, 4,   2,   7,  1, 12,   1,  128, 144, 0,   0x0002L},
    /* 547 */ {"Stawban", 0, 150, 150, -7, 8, 400L, 18, 8,   3,   547, 3,
               27,        1, 2,   2,   1,  1, 5,    1,  128, 144, 0,   0x0002L},
    /* 548 */ {"Chaoban", 0, 50, 50, -8, 9, 500L, 19, 5,   3,   548, 2,
               26,        2, 3,  3,  11, 1, 6,    2,  128, 144, 0,   0x0002L},
    /* 549 */ {"Plonban", 0, 50, 50, -8, 9, 400L, 19, 2,   3,   549, 2,
               26,        2, 1,  3,  10, 1, 6,    1,  128, 144, 0,   0x0006L},
    /* 550 */ {"Miklban", 0, 50, 50, -11, 9,  1800L, 20,  8,   3, 550,    6, 30,
               18,        4, 5,  8,  1,   23, 1,     128, 144, 0, 0x0002L},
    /* 551 */ {"Quarmban", 0, 50, 50, -12, 5, 2000L, 5, 5,   3,   551, 7,
               31,         3, 2,  6,  7,   1, 7,     1, 128, 144, 0,   0x0002L},
    /* 552 */ {"Uriban", 0,  150, 150, -7, 8, 300L, 18, 8,   3,   552, 3,
               27,       16, 5,   2,   9,  1, 21,   2,  128, 144, 0,   0x0002L},
    /* 553 */ {"Ploaban", 0, 50, 50, -10, 8,  1400L, 20,  7,   3, 553,    6, 30,
               17,        1, 5,  7,  1,   22, 1,     128, 144, 0, 0x0002L},
    /* 554 */ {"Dalban", 0, 50, 50, -11, 5, 1500L, 22, 5,   3,   554, 2,
               26,       1, 2,  6,  11,  1, 5,     2,  128, 144, 0,   0x0002L},
    /* 555 */ {"Hijoban", 0, 50, 50, -5, 4, 100L, 18, 3,   3,   555, 4,
               28,        8, 4,  1,  7,  1, 12,   1,  128, 144, 0,   0x0002L},
    /* 556 */ {"Yilliban", 0, 150, 150, -7,  8,   330L, 18,
               8,          3, 556, 2,   26,  13,  4,    2,
               10,         1, 18,  1,   128, 144, 0,    0x0006L},
    /* 557 */ {"Ghoban", 0, 150, 150, -7, 8, 400L, 18, 8,   3,   557, 3,
               27,       1, 2,   2,   11, 1, 5,    1,  128, 144, 0,   0x0002L},
    /* 558 */ {"Zulban", 0,  50, 50, -8, 9, 500L, 19, 15,  3,   558, 4,
               28,       18, 3,  3,  8,  1, 23,   2,  128, 144, 0,   0x0002L},
    /* 559 */ {"Plosban", 0, 150, 150, -8, 9, 400L, 19, 2,   3,   559, 1,
               0,         0, 1,   3,   4,  1, 0,    1,  128, 144, 0,   0x8002L},
    /* 560 */ {"Eriban", 0, 150, 150, -11, 9,  180L, 20,  8,   3, 560,    6, 30,
               10,       3, 5,   9,   1,   15, 2,    128, 144, 0, 0x0002L},
    /* 561 */ {"Fresban", 0, 50, 50, -12, 5, 200L, 25, 5,   3,   561, 6,
               30,        8, 2,  6,  1,   1, 12,   1,  128, 144, 0,   0x0002L},
    /* 562 */ {"Redban", 0, 150, 150, -7, 8, 300L, 18, 8,   3,   562, 2,
               26,       6, 5,   2,   10, 1, 10,   2,  128, 144, 0,   0x0006L},
    /* 563 */ {"Jidiban", 0, 50, 50, -10, 8, 1400L, 20, 7,   3,   563, 6,
               30,        6, 1,  5,  1,   1, 10,    1,  157, 171, 0,   0x0002L},
    /* 564 */ {"Midoban", 0, 50, 50, -11, 5, 1500L, 22, 5,   3,   564, 1,
               0,         0, 2,  6,  11,  1, 0,     2,  157, 171, 0,   0x0002L},
    /* 565 */ {"Dewban", 0,  50, 50, -5, 4, 100L, 18, 3,   3,   565, 6,
               30,       18, 4,  1,  7,  1, 23,   1,  157, 171, 0,   0x0002L},
    /* 566 */ {"Lewaban", 0, 150, 150, -7, 8, 330L, 18, 8,   3,   566, 3,
               27,        2, 4,   2,   8,  1, 6,    1,  157, 171, 0,   0x0002L},
    /* 567 */ {"Cavenban", 0, 150, 150, -7, 8, 400L, 18,  8,   3, 567,    3, 27,
               3,          2, 2,   8,   1,  7, 1,    157, 171, 0, 0x0002L},
    /* 568 */ {"Yipban", 0, 150, 150, -8, 9, 500L, 19, 5,   3,   568, 4,
               28,       8, 3,   3,   7,  1, 12,   2,  157, 171, 0,   0x0002L},
    /* 569 */ {"Dexiban", 0, 50, 50, -8, 9, 400L, 19, 2,   3,   569, 5,
               29,        3, 1,  3,  1,  1, 7,    1,  157, 171, 0,   0x0002L},
    /* 570 */ {"Zaroban", 0, 100, 100, -11, 9,   1800L, 20,
               8,         3, 570, 3,   27,  18,  4,     5,
               7,         1, 23,  2,   157, 171, 0,     0x0002L},
    /* 571 */ {"Minuban", 0, 50, 50, -12, 5, 2000L, 25, 5,   3,   571, 1,
               0,         1, 2,  6,  10,  1, 5,     1,  157, 171, 0,   0x0006L},
    /* 572 */ {"Higiban", 0, 150, 150, -7, 8,  300L, 18,  8,   3, 572,    2, 26,
               10,        5, 2,   10,  1,  15, 2,    157, 171, 0, 0x0006L},
    /* 573 */ {"Daqiban", 0, 150, 150, -10, 8,   1400L, 20,
               7,         3, 573, 6,   30,  6,   1,     5,
               1,         1, 10,  1,   157, 171, 0,     0x0002L},
    /* 574 */ {"Nuniban", 0, 50, 50, -11, 9, 1500L, 22, 5,   3,   574, 4,
               28,        4, 2,  6,  7,   1, 8,     2,  157, 171, 0,   0x0002L},
    /* 575 */ {"Polbiban", 0, 50, 50, -5, 4, 1000L, 18, 3,   3,   575, 2,
               26,         7, 4,  1,  10, 1, 11,    1,  157, 171, 0,   0x0006L},
    /* 576 */ {"Frabban", 0, 150, 150, -7, 8,  330L, 18,  8,   3, 576,    3, 27,
               18,        4, 2,   9,   1,  23, 1,    157, 171, 0, 0x0002L},
    /* 577 */ {"Inoban", 0,  150, 150, -7, 8, 400L, 18, 8,   3,   577, 3,
               27,       10, 2,   2,   8,  1, 15,   1,  157, 171, 0,   0x0002L},
    /* 578 */ {"Etiban", 0, 150, 150, -8, 9, 500L, 19, 5,   3,   578, 4,
               28,       3, 3,   3,   8,  1, 7,    2,  157, 171, 0,   0x0002L},
    /* 579 */ {"Voreban", 0, 150, 150, -8, 9, 400L, 19, 2,   3,   579, 1,
               0,         0, 1,   3,   4,  1, 0,    1,  157, 171, 0,   0x8002L},
    /* 580 */ {"LLyban", 0, 150, 150, -11, 9,   1800L, 20,
               8,        3, 580, 6,   30,  8,   4,     5,
               1,        1, 12,  2,   157, 171, 0,     0x0002L},
    /* 581 */ {"Bernban", 0, 150, 150, -12, 5,   2000L, 25,
               5,         3, 581, 7,   31,  4,   2,     6,
               8,         1, 8,   2,   157, 171, 0,     0x0002L},
    /* 582 */ {"Greywing", 0, 550, 550, -8,  10,  500L, 19,
               15,         3, 582, 4,   28,  2,   15,   3,
               53,         1, 6,   1,   489, 516, 0,    0x0002L},
    /* 583 */ {"Blackwing", 0, 350, 350, -8,  10,  500L, 19,
               15,          3, 583, 5,   29,  10,  15,   1,
               53,          1, 15,  2,   489, 516, 0,    0x8002L},
    /* 584 */ {"Whitewing", 0, 450, 450, -8,  10,  500L, 19,
               15,          3, 584, 6,   30,  14,  15,   5,
               53,          1, 19,  1,   489, 516, 0,    0x0002L},
    /* 585 */ {"Bluewing", 0, 350, 350, -8,  10,  500L, 19,
               15,         3, 585, 7,   31,  18,  15,   2,
               53,         1, 23,  1,   489, 516, 0,    0x0006L},
    /* 586 */ {"Razorwing", 0, 350, 350, -8,  10,  500L, 19,
               15,          3, 586, 4,   28,  12,  15,   4,
               53,          1, 17,  1,   489, 516, 0,    0x0002L},
    /* 587 */ {"Goosewing", 0, 550, 550, -8,  10,  500L, 19,
               15,          3, 587, 5,   29,  17,  15,   3,
               53,          1, 22,  2,   489, 516, 0,    0x0002L},
    /* 588 */ {"Dreadwing", 0, 450, 450, -8,  10,  500L, 19,
               15,          3, 588, 6,   30,  8,   15,   1,
               53,          1, 12,  2,   489, 516, 0,    0x0002L},
    /* 589 */ {"Bloodwing", 0, 350, 350, -8,  10,  500L, 19,
               15,          3, 589, 7,   31,  2,   15,   2,
               53,          1, 6,   1,   489, 516, 0,    0x0002L},
    /* 590 */ {"Deathwing", 0, 350, 350, -8,  10,  500L, 19,
               15,          3, 590, 4,   28,  15,  15,   3,
               53,          1, 20,  2,   489, 516, 0,    0x0002L},
    /* 591 */ {"Powerwing", 0, 650, 650, -8,  10,  500L, 19,
               15,          3, 591, 5,   29,  3,   15,   4,
               53,          1, 7,   1,   489, 516, 0,    0x0006L},
    /* 592 */ {"Swordwing", 0, 350, 350, -8,  10,  500L, 19,
               15,          3, 592, 6,   30,  9,   15,   5,
               53,          1, 13,  2,   489, 516, 0,    0x0002L},
    /* 593 */ {"Steelwing", 0, 550, 550, -8,  10,  500L, 19,
               15,          3, 593, 7,   31,  13,  15,   1,
               53,          1, 18,  1,   489, 516, 0,    0x0002L},
    /* 594 */ {"Goldwing", 0, 350, 350, -8,  10,  500L, 19,
               15,         3, 594, 4,   28,  10,  15,   2,
               53,         1, 15,  2,   489, 516, 0,    0x0002L},
    /* 595 */ {"Silverwing", 0, 450, 450, -8,  10,  500L, 19,
               15,           3, 595, 5,   29,  16,  15,   3,
               53,           1, 21,  1,   489, 516, 0,    0x0006L},
    /* 596 */ {"Redwing", 0, 350, 350, -8,  10,  500L, 19,
               15,        3, 596, 6,   30,  17,  15,   4,
               53,        1, 22,  2,   489, 516, 0,    0x0002L},
    /* 597 */ {"Ironwing", 0, 550, 550, -8,  10,  500L, 19,
               15,         3, 597, 5,   29,  14,  15,   5,
               53,         1, 19,  1,   489, 516, 0,    0x0002L},
    /* 598 */ {"Hawkwing", 0, 350, 350, -8,  10,  500L, 19,
               15,         3, 598, 7,   31,  2,   15,   1,
               53,         1, 6,   2,   489, 516, 0,    0x0006L},
    /* 599 */ {"Ghostwing", 0, 450, 450, -8,  10,  500L, 19,
               15,          3, 599, 5,   29,  26,  15,   2,
               53,          1, 66,  1,   489, 516, 0,    0x1002L},
    /* 600 */ {"Azurewing", 0, 350, 350, -8,  10,  500L, 19,
               15,          3, 600, 4,   28,  15,  15,   3,
               53,          1, 20,  2,   489, 516, 0,    0x0002L},
    /* 601 */ {"Copperwing", 0, 650, 650, -8,  10,  500L, 19,
               15,           3, 601, 6,   30,  10,  15,   4,
               53,           1, 15,  1,   489, 516, 0,    0x8002L},
    /* 602 */ {"Finn", 0, 30000, 30000, -15, 8, 2000L, 20, 30,  1, 602,    1, 0,
               34,     1, 1,     54,    1,   7, 1,     0,  541, 0, 0x0002L}};

/*
Puts one of four fixed monsters into a fixed room, one per call, and
announces its coming to the players in that room: entries 115 to 118 of
the monster table, rooms 326 to 329, with the texts STATENT (a statue
enters with a loud creaking), LAVAENT (a lava wyrm erupts from the floor),
FIREENT (a fire lich appears in a blast of heat) and ELMENT (an elemental
appears).  A timer routine
calls it; the call number (the counter at 19:7F44, 1 to 4, then
starting over) decides the room.  A monster is put only if the room holds
no monster yet (+0x0E, the monster count of the room).
Original address: 8:58B1.
*/
STATIC void put_elemental_monster(void) {
  static int elemental_no = 1; /* the call number */
  int room;

  setmbk(vmb); /* use the game texts */
  if (elemental_no == 1) {
    /* step 1: monster 115 into room 326 */
    room = 326;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[115]);
      prfmsg(STATENT);
      send_to_room(room);
    }
  } else if (elemental_no == 2) {
    /* step 2: monster 116 into room 327 */
    room = 327;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[116]);
      prfmsg(LAVAENT);
      send_to_room(room);
    }
  } else if (elemental_no == 3) {
    /* step 3: monster 117 into room 328 */
    room = 328;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[117]);
      prfmsg(FIREENT);
      send_to_room(room);
    }
  } else if (elemental_no == 4) {
    /* step 4: monster 118 into room 329, then start over */
    room = 329;
    malptr = advrrms + room;
    if (malptr->nlcrps == 0) {
      put_room_monster(malptr, &creeps[118]);
      prfmsg(ELMENT);
      send_to_room(room);
    }
    elemental_no = 0; /* start over */
  } else {
    elemental_no = 1;
  }
  elemental_no++;
}

/*
The monster pointer (7F46), defined after the last function so that the
routines above see it as an external variable (the original reaches it
through its own segment).  It is a far pointer into the monster table that
the routines set to the monster they are working on.
*/
struct creep* crpsptr;

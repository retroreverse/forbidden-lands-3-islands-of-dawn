/***************************************************************************
 *                                                                         *
 *   DAWNCOMB.C                                                            *
 *                                                                         *
 *   The Islands of Dawn: the fighting.  The fight command, the blows      *
 *   with a hand weapon, a missile weapon and bare hands, the reports of   *
 *   how badly the monster is hurt, the skill points and experience that   *
 *   a fight earns, and the routine that puts a beaten monster back into   *
 *   the game.                                                             *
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
STATIC void strike_with_hand_weapon(char* what);
STATIC void shoot_monster_or_player(char* what);
STATIC void strike_with_bare_hands(char* what);
STATIC void report_swing_wound(void);
STATIC void report_shot_wound(void);
STATIC void add_hit_skill_points(void);
STATIC void add_miss_skill_points(void);

/*
6:0000  The fight command (the "attack", "fight", "hit", "kill", "punch",
"stab" and other entries of the DAWNCOMM command table).  A player types
the command and the name of whom to fight.  The routine first drops the
article words from the input, selects the game's message file and clears
a word of the player (help_state).  It then turns the player away with a
message when the fight cannot start.  With a name given, the player is
dead (ghost is 1), turned to stone (stone), stunned (stuntmr), asleep
(sleeptmr), too blind to see (blind over 1) or names himself.  With or
without a name, a quick action still running (qikkie) holds him back, a
light that has run out in a room numbered over 38 (night, torch the
torch and lantern the lantern counters, infratmr; a class 6 player is exempt)
leaves him in
the dark, and an esper (class 8) with less than 18 intelligence (iq)
cannot fight.  Without a name the player gets the "huh?" message.
Otherwise the blow is struck by one of three routines:
6:2925 for bare hands (no weapon and not an esper), 6:1985 for a missile
weapon (missile over 0; only the word "shoot" strikes with it) and 6:061D
for a hand weapon.  A player who carries more than he can (weight over
wtmax) is refused; a broken weapon (broken is 1) is reported by its name
(the weapon name table wepons); one who carries over three quarters of
his capacity loses 2 of the fatigue (stamina, not below 0).  A hiding
player (invtmr at 1 or more) comes out of hiding first and the name the
others see (+0x5A) becomes the real name (+0x1E) again.  The quick-action
counter (qikkie) is raised after the blow.
*/
/* Handle the fight command. */
void fight_command(void) /* the fight command                    */
{
  /* take the article words out of the input */
  drop_article_words();

  setmbk(vmb);
  advptr->help_state = 0;
  /* a name was given: turn the player away when he cannot fight */
  if (margc >= 2 && advptr->ghost == 1) {
    prfmsg(DEDNFIT);
    outprf(usrnum);
  }
  /* turned to stone */
  else if (margc >= 2 && advptr->stone > 0) {
    prfmsg(STANFIT);
    outprf(usrnum);
  }
  /* stunned */
  else if (margc >= 2 && advptr->stuntmr > 0) {
    prfmsg(OUTOFIT);
    outprf(usrnum);
  }
  /* asleep */
  else if (margc >= 2 && advptr->sleeptmr > 0) {
    prfmsg(SLEEP);
    outprf(usrnum);
  }
  /* too blind to see */
  else if (margc >= 2 && advptr->blind > 1) {
    prfmsg(TOODARK);
    outprf(usrnum);
  }
  /* the name typed is the player's own */
  else if (margc >= 2 && sameas(margv[1], advptr->secnam)) {
    prfmsg(NOTME);
    outprf(usrnum);
  }
  /* one quick action at a time */
  else if (advptr->qikkie > 0) {
    prfmsg(UNESECF);
    outprf(usrnum);
  }
  /* the light has run out far from the town: it is dark */
  else if (advptr->night == 1 && advptr->lantern < 1 && advptr->torch < 1 &&
           advptr->infratmr == 0 && advptr->advrroom > 38 &&
           advptr->class != 6) {
    prfmsg(TOODARK);
    outprf(usrnum);
  }
  /* an esper needs 18 intelligence to fight */
  else if (advptr->class == 8 && advptr->iq < 18) {
    prfmsg(NOESPF);
    outprf(usrnum);
  }
  /* start the blow with the weapon the player holds */
  else if (margc >= 2) {
    if (advptr->weapon == 0 && advptr->class != 8) {
      /* bare hands */
      if (advptr->invtmr >= 1) {
        advptr->invtmr = 0;
        strcpy(advptr->tempnam, advptr->secnam);
        prfmsg(CSEEU);
        outprf(advptr->station);
      }
      /* carrying more than he can: no fight */
      if (advptr->weight > advptr->wtmax) {
        prfmsg(TOOMWEI);
        outprf(usrnum);
        return;
      }
      /* a heavy load (over three quarters) tires him */
      if (advptr->weight > advptr->wtmax * 0.75) {
        advptr->stamina -= 2;
        if (advptr->stamina < 0) {
          advptr->stamina = 0;
        }
        strike_with_bare_hands(margv[1]);
      } else {
        strike_with_bare_hands(margv[1]);
      }
    } else if (advptr->missile > 0) {
      /* a missile weapon: only "shoot" strikes with it */
      if (!sameas(margv[0], "shoot")) {
        prfmsg(NOHANF);
        outprf(usrnum);
        return;
      }
      if (advptr->broken == 1) {
        prfmsg(ITSBROK, wepons[advptr->weapon]);
        outprf(usrnum);
        return;
      }
      if (advptr->invtmr >= 1 && advptr->missile > 2) {
        advptr->invtmr = 0;
        strcpy(advptr->tempnam, advptr->secnam);
        prfmsg(CSEEU);
        outprf(advptr->station);
        shoot_monster_or_player(margv[1]);
      } else {
        if (advptr->weight > advptr->wtmax * 0.75) {
          advptr->stamina -= 2;
          if (advptr->stamina < 0) {
            advptr->stamina = 0;
          }
          shoot_monster_or_player(margv[1]);
        } else {
          shoot_monster_or_player(margv[1]);
        }
      }
    } else {
      /* a hand weapon: the same checks, then its blow */
      if (advptr->invtmr >= 1) {
        advptr->invtmr = 0;
        strcpy(advptr->tempnam, advptr->secnam);
        prfmsg(CSEEU);
        outprf(advptr->station);
      }
      if (advptr->weight > advptr->wtmax) {
        prfmsg(TOOMWEI);
        outprf(usrnum);
        return;
      }
      if (advptr->broken == 1) {
        prfmsg(ITSBROK, wepons[advptr->weapon]);
        outprf(usrnum);
        return;
      }
      if (advptr->weight > advptr->wtmax * 0.75) {
        advptr->stamina -= 2;
        if (advptr->stamina < 0) {
          advptr->stamina = 0;
        }
        strike_with_hand_weapon(margv[1]);
      } else {
        strike_with_hand_weapon(margv[1]);
      }
    }
    advptr->qikkie++;
  }
  /* no name given */
  else {
    prfmsg(DOHUH);
    outprf(usrnum);
  }
}

/*
6:061D  The blow struck with a hand weapon (called by the fight command,
6:0000, with the name typed after it).  The dice: a is the weapon roll
(minhit to maxhit) plus one, b a die of 20, c the damage of a strong fighter
(strength str and its bonus strbon with a and the fighting rank fight_rank,
less 15), d the damage of a weaker one (a plus the fighting rank), e and f
dice of 101, g a die of 10001; z is the 10000 hit points of a sysop's
blow, ploc the room.  Against a monster of that name (crpsptr): a
sysop of class 6 kills it at once; a monster that cannot be reached is
refused; the weapon may snap in two (g from 55 to 60, broken set); a
monster of the word +0x16 under 3 may change a good player's alignment;
then the blow is tried against the fighting rank (fight_rank) and the
psionic rank (psionic_rank) and either hits (the monster may run away, be
stunned, die, or live and be reported through 6:3B25), is absorbed, or
misses.  A warrior (class 1) of level 10 to 19 strikes twice and from
level 20 three times: the routine calls itself while the counter blows
allows.  A dead monster leaves the items its table row names (+0x1C and
+0x28) and item 92.  Against a player (oadvtr): not a dead (ghost),
stone (stone) or god (god) one; the blow takes hit points (hitpts) and
a kill earns the dead player's level plus 50 experience (exp).  With a
monster and a player of that name there it asks for a more specific name.
*/
STATIC void
/* Strike with hand weapon. */
strike_with_hand_weapon(            /* strike the named monster or player   */
                        char* what) /*   the name typed after the command   */
{
  int a, b, c, d, e, x, f, g, z, ploc;

  /* roll the dice (see the head of the routine) */
  a = throw_dice(advptr->minhit, advptr->maxhit) + 1;
  b = throw_dice(1, 20);
  c = advptr->str + advptr->strbon + a + advptr->fight_rank - 15;
  d = a + advptr->fight_rank;
  e = throw_dice(1, 101);
  f = throw_dice(1, 101);
  g = throw_dice(1, 10001);
  z = 10000;
  /* the room the fight is in; oadvlptr is its room record */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);

  /* neither a monster nor a player of that name is here */
  if ((crpsptr = find_monster_here(margv[1])) == NULL &&
      !find_player_in_room(margv[1])) {
    prfmsg(NOTARD, what);
    outprf(usrnum);
  }
  /* a monster of that name stands here (and no player of that name) */
  else if ((crpsptr = find_monster_here(margv[1])) != NULL &&
           !find_player_in_room(margv[1])) {
    /* a word of the player counted up while it is above 0 (magicwep) */
    if (advptr->magicwep > 0) {
      advptr->wepcnt++;
    }
    /* a sysop of class 6 strikes the monster for 10000 hit points */
    if (haskey(syskey) && advptr->class == 6) {
      what = crpsptr->name;
      c = crpsptr->armitem;
      x = crpsptr->wepitem;
      crpsptr->hitpts -= z;
      /* the monster is dead: tell the room, then restore its hit
         points (+0x06 from +0x08) for the next of its kind */
      if (crpsptr->hitpts <= 0) {
        prfmsg(ITSGON, what);
        send_to_room(ploc);
        crpsptr->stunned = 0;
        crpsptr->hitpts = crpsptr->hitmax;
      }
      /* the room has space: the items the monster's row names
         (+0x1C and +0x28) and item 92 are left here */
      if (advlptr->nlloots < 15) {
        /* the table row names up to two items (+0x1C is c, +0x28
           is x): they are put down while the room has space for
           them, and item 92 last; every arm ends with the same
           item 92 */
        if (c > 1 && x > 1 && advlptr->nlloots < 13) {
          put_room_item(oadvlptr, &loots[c]);
          put_room_item(oadvlptr, &loots[x]);
          put_room_item(oadvlptr, &loots[92]);
        } else if (x > 1 && advlptr->nlloots < 14) {
          put_room_item(oadvlptr, &loots[x]);
          put_room_item(oadvlptr, &loots[92]);
        } else if (c > 1 && advlptr->nlloots < 14) {
          put_room_item(oadvlptr, &loots[c]);
          put_room_item(oadvlptr, &loots[92]);
        } else {
          put_room_item(oadvlptr, &loots[92]);
        }
      }
      /* take the monster out of the room */
      remove_current_room_monster(crpno);
      put_monster_back_in_game();
    }
    /* a monster of a kind that cannot be reached */
    else if (crpsptr->weapon == 4 || crpsptr->weapon == 8 ||
             crpsptr->weapon == 18 || crpsptr->weapon == 26 ||
             (crpsptr->attkind == 4 && advptr->class != 8)) {
      if (crpsptr->attkind == 1) {
        prfmsg(CNTRECH1, crpsptr->name);
      } else {
        prfmsg(CNTRECH, crpsptr->name);
      }
      outprf(usrnum);
    } else {
      /* a warrior counts his blows (blows) */
      if (advptr->class == 1) {
        advptr->blows++;
      }
      /* the weapon snaps in two */
      if (g >= 55 && g <= 60 && advptr->class != 8) {
        prfmsg(SNAPSN2, wepons[advptr->weapon]);
        outprf(usrnum);
        advptr->broken = 1;
      }
      /* a monster of the new word +0x16 under 3 turns a good
         player's alignment (align) */
      if (crpsptr->align < 3 && advptr->align < 3) {
        /* the alignment turns between 2 and 3 */
        if (advptr->align == 2) {
          advptr->align = 3;
        } else {
          advptr->align = 2;
        }
        prfmsg(CHGALI);
        outprf(usrnum);
      }
      /* the fighting rank (fight_rank) or the psionic rank
         (psionic_rank) times 5 plus 25 is over the dice e: the blow
         is tried */
      else if (advptr->fight_rank * 5 + 25 > e ||
               advptr->psionic_rank * 5 + 25 > e) {
        /* strength (str) and its bonus (strbon) over 15 give the
           full damage c; an esper (class 8) rolls 1 to 9 times his
           psionic rank (psionic_rank) instead */
        if (advptr->str + advptr->strbon > 15) {
          d = c;
        }
        if (advptr->class == 8) {
          d = throw_dice(1, 9) * advptr->psionic_rank;
        }
        if (d + crpsptr->AC > 0) {
          /* the blow hits */
          what = crpsptr->name;
          crpsptr->hitpts -= d;
          add_hit_skill_points();
          c = crpsptr->armitem;
          x = crpsptr->wepitem;
          /* a monster under a fifth of its hit points may
             run away */
          if (crpsptr->hitpts < crpsptr->hitmax / 5 && f >= 95 &&
              (!crpsptr->flagbits & 0x30)) {
            advptr->blows = 0;
            crpsptr->stunned = 0;
            crpsptr->hitpts = crpsptr->hitmax;
            /* item 91 is left in the room when the die e is
               over 75 */
            if (advlptr->nlloots < 15 && e > 75) {
              put_room_item(oadvlptr, &loots[91]);
            }
            remove_current_room_monster(crpno);
            show_room_again(advptr->advrroom, advptr);
            prfmsg(RUNAW, what);
            send_to_room(ploc);
            advptr->exp += crpsptr->exp / 4;
            advptr->qikkie = 0;
            put_monster_back_in_game();
          }
          /* a monster under a quarter of its hit points
             is stunned */
          else if (crpsptr->hitpts < crpsptr->hitmax / 4 &&
                   crpsptr->hitpts > 0 && e >= 95) {
            report_swing_wound();
            crpsptr->stunned += 2;
            prfmsg(ISSTUN, what);
            outprf(usrnum);
          }
          /* the monster is dead */
          else if (crpsptr->hitpts <= 0) {
            /* an esper earns skill points in the psionic
               total (psionic_exp), anyone else in the
               fighting total (fight_exp): 10 per monster
               level */
            if (advptr->class == 8) {
              advptr->psionic_exp += crpsptr->level * 10;
            }
            if (advptr->class != 8) {
              advptr->fight_exp += crpsptr->level * 10;
            }
            advptr->blows = 0;
            award_monster_experience();
            advptr->score += crpsptr->level;
            advptr->fight_exp += crpsptr->level;
            crpsptr->stunned = 0;
            crpsptr->hitpts = crpsptr->hitmax;
            advptr->qikkie = 0;
            /* the monster's row names its items (see the
               sysop's blow) */
            if (advlptr->nlloots < 15) {
              if (c > 1 && x > 1 && advlptr->nlloots < 13) {
                put_room_item(oadvlptr, &loots[c]);
                put_room_item(oadvlptr, &loots[x]);
                put_room_item(oadvlptr, &loots[92]);
              } else if (x > 1 && advlptr->nlloots < 14) {
                put_room_item(oadvlptr, &loots[x]);
                put_room_item(oadvlptr, &loots[92]);
              } else if (c > 1 && advlptr->nlloots < 14) {
                put_room_item(oadvlptr, &loots[c]);
                put_room_item(oadvlptr, &loots[92]);
              } else {
                put_room_item(oadvlptr, &loots[92]);
              }
            }
            remove_current_room_monster(crpno);
            show_room_again(advptr->advrroom, advptr);
            prfmsg(ITSGON, what);
            send_to_room(ploc);
            put_monster_back_in_game();
          }
          /* the monster lives: tell how badly it is hurt */
          else {
            report_swing_wound();
            /* a warrior (class 1) of level 10 to 19 strikes
               a second time */
            if (advptr->class == 1 && advptr->level >= 10 &&
                advptr->level < 20) {
              if (advptr->blows == 1) {
                strike_with_hand_weapon(margv[1]);
              } else {
                advptr->blows = 0;
                return;
              }
            }
            /* and from level 20 a third time */
            if (advptr->class == 1 && advptr->level >= 20) {
              if (advptr->blows <= 2) {
                strike_with_hand_weapon(margv[1]);
              } else {
                advptr->blows = 0;
              }
            }
          }
        } else {
          /* the blow is absorbed */
          if (crpsptr->attkind == 1) {
            if (b <= 10) {
              prfmsg(ABSORB1, crpsptr->name);
            } else {
              prfmsg(ABSORB2, crpsptr->name);
            }
          } else {
            if (b <= 10) {
              prfmsg(ABSORB3, crpsptr->name);
            } else {
              prfmsg(ABSORB4, crpsptr->name);
            }
          }
          outprf(usrnum);
          /* the warrior's second and third blows, as above */
          if (advptr->class == 1 && advptr->level >= 10 && advptr->level < 20) {
            if (advptr->blows == 1) {
              strike_with_hand_weapon(margv[1]);
            } else {
              advptr->blows = 0;
              return;
            }
          }
          if (advptr->class == 1 && advptr->level >= 20) {
            if (advptr->blows <= 2) {
              strike_with_hand_weapon(margv[1]);
            } else {
              advptr->blows = 0;
            }
          }
        }
      } else {
        /* the blow misses */
        prfmsg(UMISD);
        outprf(usrnum);
        add_miss_skill_points();
        /* the warrior's second and third blows, as above */
        if (advptr->class == 1 && advptr->level >= 10 && advptr->level < 20) {
          if (advptr->blows == 1) {
            strike_with_hand_weapon(margv[1]);
          } else {
            advptr->blows = 0;
            return;
          }
        }
        if (advptr->class == 1 && advptr->level >= 20) {
          if (advptr->blows <= 2) {
            strike_with_hand_weapon(margv[1]);
          } else {
            advptr->blows = 0;
          }
        }
      }
    }
  }
  /* no monster, but a player of that name is here */
  else if ((crpsptr = find_monster_here(margv[1])) == NULL &&
           find_player_in_room(margv[1])) {
    /* a player who is dead, turned to stone or a god */
    if (oadvtr->ghost > 0) {
      prfmsg(NOFDED);
      outprf(usrnum);
    } else if (oadvtr->stone > 0) {
      prfmsg(SEESTA, oadvtr->tempnam);
      outprf(usrnum);
    } else if (oadvtr->god == 1) {
      prfmsg(NOTGODD);
      outprf(usrnum);
    } else {
      /* the counter magicwep makes the word wepcnt count up */
      if (advptr->magicwep > 0) {
        advptr->wepcnt++;
      }
      /* a sysop of class 6 strikes the player for 10000 hit
         points */
      if (haskey(syskey) && advptr->class == 6) {
        what = oadvtr->tempnam;
        prfmsg(PLHITSU, advptr->tempnam, z);
        outprf(oadvtr->station);
        prfmsg(USLAPH, what, z);
        outprf(usrnum);
        add_hit_skill_points();
        oadvtr->hitpts -= z;
        /* the player is dead: revive him or make him a ghost, show
           the room again and tell the room */
        if (oadvtr->hitpts <= 0) {
          revive_or_ghost_target();
          show_room_again(advptr->advrroom, advptr);
          prfmsg(ITSGON, what);
          send_to_room(ploc);
        }
        if (advlptr->nlloots < 15) {
          put_room_item(oadvlptr, &loots[92]);
        }
      } else {
        /* the blow misses when the die b is over the roll a */
        if (b > a) {
          prfmsg(UMISD);
          outprf(usrnum);
          prfmsg(HEMISD, advptr->tempnam);
          outprf(oadvtr->station);
        }
        if (g >= 55 && g <= 60 && advptr->class != 8) {
          prfmsg(SNAPSN2, wepons[advptr->weapon]);
          outprf(usrnum);
          advptr->broken = 1;
        } else {
          /* strength over 15: the full damage c, not below 0 */
          if (advptr->str + advptr->strbon > 15) {
            what = oadvtr->tempnam;
            if (c <= 0) {
              c = 0;
            }
            prfmsg(PLHITSU, advptr->tempnam, c);
            outprf(oadvtr->station);
            prfmsg(USLAPH, what, c);
            outprf(usrnum);
            add_hit_skill_points();
            oadvtr->hitpts -= c;
            /* the killer earns the dead player's level plus
               50 experience points (exp) */
            if (oadvtr->hitpts <= 0) {
              advptr->exp += oadvtr->level + 50;
              show_room_again(advptr->advrroom, advptr);
              prfmsg(ITSGON, what);
              send_to_room(ploc);
              revive_or_ghost_target();
              /* outside the arena rooms 452 to 459 two
                 players of a good alignment (under 3)
                 change alignment on a kill */
              if ((advptr->advrroom < 452 || advptr->advrroom > 459) &&
                  oadvtr->align < 3 && advptr->align < 3) {
                if (advptr->align == 2) {
                  advptr->align = 3;
                } else {
                  advptr->align = 2;
                }
                prfmsg(CHGALI);
                outprf(usrnum);
              }
              /* the room has space: item 92 is left */
              if (advlptr->nlloots < 15) {
                put_room_item(oadvlptr, &loots[92]);
              }
            }
          } else {
            what = oadvtr->tempnam;
            /* weaker: the roll d (an esper's psionic roll),
               at least 1 */
            if (advptr->class == 8) {
              d = throw_dice(1, 9) * advptr->psionic_rank;
            }
            if (d <= 0) {
              d = 1;
            }
            prfmsg(PLHITSU, advptr->tempnam, d);
            outprf(oadvtr->station);
            prfmsg(USLAPH, what, d);
            outprf(usrnum);
            oadvtr->hitpts -= d;
          }
          /* the same death test again, after the blow of either
             kind */
          if (oadvtr->hitpts <= 0) {
            advptr->exp += oadvtr->level + 50;
            show_room_again(advptr->advrroom, advptr);
            prfmsg(ITSGON, what);
            send_to_room(ploc);
            revive_or_ghost_target();
            if ((advptr->advrroom < 452 || advptr->advrroom > 459) &&
                oadvtr->align < 3 && advptr->align < 3) {
              if (advptr->align == 2) {
                advptr->align = 3;
              } else {
                advptr->align = 2;
              }
              prfmsg(CHGALI);
              outprf(usrnum);
            }
            if (advlptr->nlloots < 15) {
              put_room_item(oadvlptr, &loots[92]);
            }
          }
        }
      }
    }
  }
  /* both a monster and a player of that name are here */
  else {
    prfmsg(PBSPED);
    outprf(usrnum);
  }
}

/*
6:1985  The shot fired with a bow (the archery twin of the hand-weapon
blow at 6:061D, with the name typed after the command).  The dice: a is
the weapon roll (minhit to maxhit) plus one, b a die of 20, c the damage of a
strong shooter (strength str and its bonus strbon with a and the archery
rank archery_rank, less 15), d the damage of a weaker one (a plus the archery
rank), e and f dice of 101, g a die of 10001; z is the 10000 hit points of
a sysop's shot, ploc the room.  Against a monster of that name
(crpsptr): a sysop of class 6 kills it at once; a monster of the
word +0x16 under 3 may change a good player's alignment; the bow may snap
(g from 55 to 60, broken set) and ends the shot; then the shot is tried
against the archery rank (archery_rank) and either hits (the monster may run
away, be stunned, die, or live and be reported through 6:3BDC), is
absorbed, or misses.  A dead monster leaves the items its table row names
(+0x1C and +0x28) and item 92.  Against a player (oadvtr): not a dead
(ghost), stone (stone) or god (god) one; the shot takes hit points
(hitpts) and a kill earns the dead player's level plus 50 experience
(exp).  With a monster and a player of that name there it asks for a
more specific name.  Unlike the hand-weapon blow there are no repeated
blows for a warrior.
*/
STATIC void
/* Shoot monster or player. */
shoot_monster_or_player(            /* shoot the named monster or player    */
                        char* what) /*   the name typed after the command   */
{
  int a, b, c, d, e, x, f, g, z, ploc;

  /* roll the dice (see the head of the routine) */
  a = throw_dice(advptr->minhit, advptr->maxhit) + 1;
  b = throw_dice(1, 20);
  c = advptr->str + advptr->strbon + a + advptr->archery_rank - 15;
  d = a + advptr->archery_rank;
  e = throw_dice(1, 101);
  f = throw_dice(1, 101);
  g = throw_dice(1, 10001);
  z = 10000;
  /* the room the fight is in; oadvlptr is its room record */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);

  /* neither a monster nor a player of that name is here */
  if ((crpsptr = find_monster_here(margv[1])) == NULL &&
      !find_player_in_room(margv[1])) {
    prfmsg(NOTARD, what);
    outprf(usrnum);
  }
  /* a monster of that name stands here (and no player of that name) */
  else if ((crpsptr = find_monster_here(margv[1])) != NULL &&
           !find_player_in_room(margv[1])) {
    /* a word of the player counted up while it is above 0 (magicwep) */
    if (advptr->magicwep > 0) {
      advptr->wepcnt++;
    }
    /* a sysop of class 6 shoots the monster for 10000 hit points */
    if (haskey(syskey) && advptr->class == 6) {
      what = crpsptr->name;
      c = crpsptr->armitem;
      x = crpsptr->wepitem;
      crpsptr->hitpts -= z;
      /* the monster is dead: tell the room, then restore its hit
         points (+0x06 from +0x08) for the next of its kind */
      if (crpsptr->hitpts <= 0) {
        prfmsg(ITSGON, what);
        send_to_room(ploc);
        crpsptr->hitpts = crpsptr->hitmax;
      }
      /* the room has space: the items the monster's row names
         (+0x1C and +0x28) and item 92 are left here */
      if (advlptr->nlloots < 15) {
        /* the table row names up to two items (+0x1C is c, +0x28
           is x): they are put down while the room has space for
           them, and item 92 last; every arm ends with the same
           item 92 */
        if (c > 1 && x > 1 && advlptr->nlloots < 13) {
          put_room_item(oadvlptr, &loots[c]);
          put_room_item(oadvlptr, &loots[x]);
          put_room_item(oadvlptr, &loots[92]);
        } else if (x > 1 && advlptr->nlloots < 14) {
          put_room_item(oadvlptr, &loots[x]);
          put_room_item(oadvlptr, &loots[92]);
        } else if (c > 1 && advlptr->nlloots < 14) {
          put_room_item(oadvlptr, &loots[c]);
          put_room_item(oadvlptr, &loots[92]);
        } else {
          put_room_item(oadvlptr, &loots[92]);
        }
      }
      /* take the monster out of the room */
      remove_current_room_monster(crpno);
      put_monster_back_in_game();
    } else {
      /* a monster of the new word +0x16 under 3 turns a good
         player's alignment (align) */
      if (crpsptr->align < 3 && advptr->align < 3) {
        /* the alignment turns between 2 and 3 */
        if (advptr->align == 2) {
          advptr->align = 3;
        } else {
          advptr->align = 2;
        }
        prfmsg(CHGALI);
        outprf(usrnum);
      }
      what = crpsptr->name;
      /* the bow snaps in two and the shot is lost */
      if (g >= 55 && g <= 60 && advptr->class != 8) {
        prfmsg(SNAPSN2, wepons[advptr->weapon]);
        outprf(usrnum);
        advptr->broken = 1;
      }
      /* the archery rank (archery_rank) times 5 plus 25 is over the
         die e: the shot is tried */
      else if (advptr->archery_rank * 5 + 25 > e) {
        /* strength (str) and its bonus (strbon) over 15 give the
           full damage c */
        if (advptr->str + advptr->strbon > 15) {
          d = c;
        }
        if (d + crpsptr->AC > 0) {
          /* the shot hits */
          crpsptr->hitpts -= d;
          add_hit_skill_points();
          c = crpsptr->armitem;
          x = crpsptr->wepitem;
          /* a monster under a fifth of its hit points may
             run away */
          if (crpsptr->hitpts < crpsptr->hitmax / 5 && f >= 95 &&
              (!crpsptr->flagbits & 0x30)) {
            crpsptr->stunned = 0;
            crpsptr->hitpts = crpsptr->hitmax;
            /* item 91 is left in the room when the die e is
               over 75 */
            if (advlptr->nlloots < 15 && e > 75) {
              put_room_item(oadvlptr, &loots[91]);
            }
            remove_current_room_monster(crpno);
            show_room_again(advptr->advrroom, advptr);
            prfmsg(RUNAW, what);
            send_to_room(ploc);
            advptr->exp += crpsptr->exp / 4;
            advptr->qikkie = 0;
            put_monster_back_in_game();
          }
          /* a monster under a quarter of its hit points
             is stunned */
          else if (crpsptr->hitpts < crpsptr->hitmax / 4 &&
                   crpsptr->hitpts > 0 && e >= 95) {
            report_shot_wound();
            crpsptr->stunned += 2;
            prfmsg(ISSTUN, what);
            outprf(usrnum);
          }
          /* the monster is dead */
          else if (crpsptr->hitpts <= 0) {
            /* an esper earns skill points in the psionic
               total (psionic_exp), anyone else in the word
               archery_exp: 10 per monster level */
            if (advptr->class == 8) {
              advptr->psionic_exp += crpsptr->level * 10;
            }
            if (advptr->class != 8) {
              advptr->archery_exp += crpsptr->level * 10;
            }
            award_monster_experience();
            advptr->score += crpsptr->level;
            advptr->fight_exp += crpsptr->level;
            crpsptr->stunned = 0;
            crpsptr->hitpts = crpsptr->hitmax;
            advptr->qikkie = 0;
            /* the monster's row names its items (see the
               sysop's shot) */
            if (advlptr->nlloots < 15) {
              if (c > 1 && x > 1 && advlptr->nlloots < 13) {
                put_room_item(oadvlptr, &loots[c]);
                put_room_item(oadvlptr, &loots[x]);
                put_room_item(oadvlptr, &loots[92]);
              } else if (x > 1 && advlptr->nlloots < 14) {
                put_room_item(oadvlptr, &loots[x]);
                put_room_item(oadvlptr, &loots[92]);
              } else if (c > 1 && advlptr->nlloots < 14) {
                put_room_item(oadvlptr, &loots[c]);
                put_room_item(oadvlptr, &loots[92]);
              } else {
                put_room_item(oadvlptr, &loots[92]);
              }
            }
            remove_current_room_monster(crpno);
            show_room_again(advptr->advrroom, advptr);
            prfmsg(ITSGON, what);
            send_to_room(ploc);
            put_monster_back_in_game();
          }
          /* the monster lives: tell how badly it is hurt */
          else {
            report_shot_wound();
          }
        } else {
          /* the shot does too little: the monster's word
             +0x26 picks the wording */
          if (crpsptr->attkind == 1) {
            prfmsg(SHOT1, crpsptr->name);
          } else {
            prfmsg(SHOT2, crpsptr->name);
          }
          outprf(usrnum);
        }
      } else {
        /* the shot misses */
        prfmsg(UMISD);
        outprf(usrnum);
        add_miss_skill_points();
      }
    }
  }
  /* no monster, but a player of that name is here */
  else if ((crpsptr = find_monster_here(margv[1])) == NULL &&
           find_player_in_room(margv[1])) {
    /* a player who is dead, turned to stone or a god */
    if (oadvtr->ghost > 0) {
      prfmsg(NOFDED);
      outprf(usrnum);
    } else if (oadvtr->stone > 0) {
      prfmsg(SEESTA, oadvtr->tempnam);
      outprf(usrnum);
    } else if (oadvtr->god == 1) {
      prfmsg(NOTGODD);
      outprf(usrnum);
    } else {
      /* the counter magicwep makes the word wepcnt count up */
      if (advptr->magicwep > 0) {
        advptr->wepcnt++;
      }
      /* a sysop of class 6 shoots the player for 10000 hit
         points */
      if (haskey(syskey) && advptr->class == 6) {
        what = oadvtr->tempnam;
        prfmsg(SHOOTU, advptr->tempnam, z);
        outprf(oadvtr->station);
        prfmsg(USHOT4, what, z);
        outprf(usrnum);
        add_hit_skill_points();
        oadvtr->hitpts -= z;
        /* the player is dead: revive him or make him a ghost, show
           the room again and tell the room */
        if (oadvtr->hitpts <= 0) {
          revive_or_ghost_target();
          show_room_again(advptr->advrroom, advptr);
          prfmsg(ITSGON, what);
          send_to_room(ploc);
        }
        if (advlptr->nlloots < 15) {
          put_room_item(oadvlptr, &loots[92]);
        }
      } else {
        /* the shot misses when the die b is over the roll a */
        if (b > a) {
          prfmsg(UMISD);
          outprf(usrnum);
          prfmsg(SHOTMIS, advptr->tempnam);
          outprf(oadvtr->station);
        } else {
          if (g >= 55 && g <= 60 && advptr->class != 8) {
            prfmsg(SNAPSN2, wepons[advptr->weapon]);
            outprf(usrnum);
            advptr->broken = 1;
          }
          /* strength over 15: the full damage c, not below 0 */
          if (advptr->str + advptr->strbon > 15) {
            what = oadvtr->tempnam;
            if (c <= 0) {
              c = 0;
            }
            prfmsg(SHOOTU, advptr->tempnam, c);
            outprf(oadvtr->station);
            prfmsg(USHOT4, what, c);
            outprf(usrnum);
            add_hit_skill_points();
            oadvtr->hitpts -= c;
            /* the killer earns the dead player's level plus
               50 experience points (exp) */
            if (oadvtr->hitpts <= 0) {
              advptr->exp += oadvtr->level + 50;
              show_room_again(advptr->advrroom, advptr);
              prfmsg(ITSGON, what);
              send_to_room(ploc);
              revive_or_ghost_target();
              /* outside the arena rooms 452 to 459 two
                 players of a good alignment (under 3)
                 change alignment on a kill */
              if ((advptr->advrroom < 452 || advptr->advrroom > 459) &&
                  oadvtr->align < 3 && advptr->align < 3) {
                if (advptr->align == 2) {
                  advptr->align = 3;
                } else {
                  advptr->align = 2;
                }
                prfmsg(CHGALI);
                outprf(usrnum);
              }
              /* the room has space: item 92 is left */
              if (advlptr->nlloots < 15) {
                put_room_item(oadvlptr, &loots[92]);
              }
            }
          } else {
            what = oadvtr->tempnam;
            /* weaker: the roll d, at least 1 */
            if (d <= 0) {
              d = 1;
            }
            prfmsg(SHOOTU, advptr->tempnam, d);
            outprf(oadvtr->station);
            prfmsg(USHOT4, what, d);
            outprf(usrnum);
            oadvtr->hitpts -= d;
          }
          /* the same death test again, after the shot of either
             kind */
          if (oadvtr->hitpts <= 0) {
            advptr->exp += oadvtr->level + 50;
            show_room_again(advptr->advrroom, advptr);
            prfmsg(ITSGON, what);
            send_to_room(ploc);
            revive_or_ghost_target();
            if ((advptr->advrroom < 452 || advptr->advrroom > 459) &&
                oadvtr->align < 3 && advptr->align < 3) {
              if (advptr->align == 2) {
                advptr->align = 3;
              } else {
                advptr->align = 2;
              }
              prfmsg(CHGALI);
              outprf(usrnum);
            }
            if (advlptr->nlloots < 15) {
              put_room_item(oadvlptr, &loots[92]);
            }
          }
        }
      }
    }
  }
  /* both a monster and a player of that name are here */
  else {
    prfmsg(PBSPED);
    outprf(usrnum);
  }
}

/*
6:2925  The blow struck with the bare hands, the martial arts blow (called
by the fight command, 6:0000, with the name typed after it; the twin of the
hand-weapon blow at 6:061D and the bow shot at 6:1985).  The dice: b a die
of 20 (later the first item a dead monster leaves), h a die of 6, e and f
dice of 101, z the 10000 hit points of a sysop's blow, ploc the room.  The
damage d is rolled from the martial arts rank (martial_rank: 1 to 5 for the
untrained, up to 30 to 75 from rank 14), plus a roll of the blow dice
(minhit to maxhit) when gloves are worn (glove), plus strength (str) and
its bonus (strbon) above 15.  Against a monster of that name
(crpsptr): a sysop of class 6 kills it at once; some kinds of
monster (+0x1E and +0x26) cannot be reached by bare hands unless the
command was "jumpkick" or "jk"; a strong monster may deflect the blow; a
monster of the word +0x16 under 3 may change a good player's alignment;
then the blow is tried against the martial arts rank and either hits (the
monster may run away, be stunned, die, or live and be reported through
6:3B25), is absorbed, or misses.  A dead monster leaves the items its table
row names (+0x1C and +0x28) and item 92.  Against a player (oadvtr): not
a dead (ghost), stone (stone) or god (god) one; the blow takes hit
points (hitpts) and a kill earns the dead player's level plus 50
experience (exp).  With a monster and a player of that name there it asks
for a more specific name.
*/
STATIC void
/* Strike with bare hands. */
strike_with_bare_hands(            /* strike the named monster or player   */
                       char* what) /*   the name typed after the command   */
{
  int b, d, h, e, x, f, z, ploc;

  /* roll the dice (see the head of the routine) */
  b = throw_dice(1, 20);
  h = throw_dice(1, 6);
  e = throw_dice(1, 101);
  f = throw_dice(1, 101);
  z = 10000;
  /* the room the fight is in; oadvlptr is its room record */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  /* the damage by martial arts rank (martial_rank), 15 ranks */
  if (advptr->martial_rank <= 0) {
    d = throw_dice(1, 5);
  }
  if (advptr->martial_rank == 1) {
    d = throw_dice(5, 10);
  }
  if (advptr->martial_rank == 2) {
    d = throw_dice(5, 15);
  }
  if (advptr->martial_rank == 3) {
    d = throw_dice(10, 20);
  }
  if (advptr->martial_rank == 4) {
    d = throw_dice(10, 25);
  }
  if (advptr->martial_rank == 5) {
    d = throw_dice(15, 30);
  }
  if (advptr->martial_rank == 6) {
    d = throw_dice(15, 35);
  }
  if (advptr->martial_rank == 7) {
    d = throw_dice(15, 40);
  }
  if (advptr->martial_rank == 8) {
    d = throw_dice(20, 45);
  }
  if (advptr->martial_rank == 9) {
    d = throw_dice(20, 50);
  }
  if (advptr->martial_rank == 10) {
    d = throw_dice(20, 55);
  }
  if (advptr->martial_rank == 11) {
    d = throw_dice(25, 60);
  }
  if (advptr->martial_rank == 12) {
    d = throw_dice(25, 65);
  }
  if (advptr->martial_rank == 13) {
    d = throw_dice(25, 70);
  }
  if (advptr->martial_rank >= 14) {
    d = throw_dice(30, 75);
  }
  setmbk(vmb);
  /* gloves worn (glove) add a roll of the blow dice */
  if (advptr->glove > 0) {
    d += throw_dice(advptr->minhit, advptr->maxhit);
  }
  /* strength (str) and its bonus (strbon) over 15 add to the damage */
  if (advptr->str + advptr->strbon - 15 > 0) {
    d += advptr->str + advptr->strbon - 15;
  }

  /* neither a monster nor a player of that name is here */
  if ((crpsptr = find_monster_here(margv[1])) == NULL &&
      !find_player_in_room(margv[1])) {
    prfmsg(NOTARD, what);
    outprf(usrnum);
  }
  /* a monster of that name stands here (and no player of that name) */
  else if ((crpsptr = find_monster_here(margv[1])) != NULL &&
           !find_player_in_room(margv[1])) {
    /* a word of the player counted up while it is above 0 (magicwep) */
    if (advptr->magicwep > 0) {
      advptr->wepcnt++;
    }
    /* a sysop of class 6 strikes the monster for 10000 hit points */
    if (haskey(syskey) && advptr->class == 6) {
      what = crpsptr->name;
      b = crpsptr->armitem;
      x = crpsptr->wepitem;
      crpsptr->hitpts -= z;
      /* the monster is dead: tell the room, then restore its hit
         points (+0x06 from +0x08) for the next of its kind */
      if (crpsptr->hitpts <= 0) {
        prfmsg(ITSGON, what);
        send_to_room(ploc);
        crpsptr->stunned = 0;
        crpsptr->hitpts = crpsptr->hitmax;
      }
      /* the room has space: the items the monster's row names
         (+0x1C and +0x28) and item 92 are left here */
      if (advlptr->nlloots < 15) {
        /* the table row names up to two items (+0x1C is b, +0x28
           is x): they are put down while the room has space for
           them, and item 92 last; every arm ends with the same
           item 92 */
        if (b > 1 && x > 1 && advlptr->nlloots < 13) {
          put_room_item(oadvlptr, &loots[b]);
          put_room_item(oadvlptr, &loots[x]);
          put_room_item(oadvlptr, &loots[92]);
        } else if (x > 1 && advlptr->nlloots < 14) {
          put_room_item(oadvlptr, &loots[x]);
          put_room_item(oadvlptr, &loots[92]);
        } else if (b > 1 && advlptr->nlloots < 14) {
          put_room_item(oadvlptr, &loots[b]);
          put_room_item(oadvlptr, &loots[92]);
        } else {
          put_room_item(oadvlptr, &loots[92]);
        }
      }
      /* take the monster out of the room */
      remove_current_room_monster(crpno);
      put_monster_back_in_game();
    }
    /* a monster of a kind that bare hands cannot reach, unless the
       command was jumpkick (kind +0x1E of 4 only) */
    else if ((!sameas(margv[0], "jumpkick") && !sameas(margv[0], "jk") &&
              crpsptr->weapon == 4) ||
             crpsptr->weapon == 8 || crpsptr->weapon == 18 ||
             crpsptr->weapon == 26 || crpsptr->attkind == 4) {
      if (crpsptr->attkind == 1) {
        prfmsg(CNTRECH1, crpsptr->name);
      } else {
        prfmsg(CNTRECH, crpsptr->name);
      }
      outprf(usrnum);
    }
    /* the monster's level less its armour class and the damage is
       over the die b: the blow is deflected, or simply misses */
    else if (crpsptr->level - crpsptr->AC - d > b) {
      if (h <= 3) {
        prfmsg(BOUNCE, crpsptr->name);
      } else {
        prfmsg(UMISD);
      }
      outprf(usrnum);
    } else {
      /* a monster of the new word +0x16 under 3 turns a good
         player's alignment (align) */
      if (crpsptr->align < 3 && advptr->align < 3) {
        /* the alignment turns between 2 and 3 */
        if (advptr->align == 2) {
          advptr->align = 3;
        } else {
          advptr->align = 2;
        }
        prfmsg(CHGALI);
        outprf(usrnum);
      }
      /* the damage does not get through the armour: absorbed.
         The wording depends on the monster's word +0x26 and on
         the die b; each message is sent with its own outprf, and
         the miss below repeats the same four messages */
      if (d + crpsptr->AC <= 0) {
        if (crpsptr->attkind == 1) {
          if (b <= 10) {
            prfmsg(ABSORB1, crpsptr->name);
            outprf(usrnum);
          } else {
            prfmsg(ABSORB2, crpsptr->name);
            outprf(usrnum);
          }
        } else {
          if (b <= 10) {
            prfmsg(ABSORB3, crpsptr->name);
            outprf(usrnum);
          } else {
            prfmsg(ABSORB4, crpsptr->name);
            outprf(usrnum);
          }
        }
      }
      /* the martial arts rank (martial_rank) times 5 plus 25 is over
         the die e: the blow is tried */
      else if (advptr->martial_rank * 5 + 25 > e) {
        /* the blow hits */
        what = crpsptr->name;
        crpsptr->hitpts -= d + crpsptr->AC;
        add_hit_skill_points();
        b = crpsptr->armitem;
        x = crpsptr->wepitem;
        /* a monster under a fifth of its hit points may run
           away */
        if (crpsptr->hitpts < crpsptr->hitmax / 5 && f >= 95 &&
            (!crpsptr->flagbits & 0x30)) {
          crpsptr->stunned = 0;
          crpsptr->hitpts = crpsptr->hitmax;
          /* item 91 is left in the room when the die e is
             over 75 */
          if (advlptr->nlloots < 15 && e > 75) {
            put_room_item(oadvlptr, &loots[91]);
          }
          remove_current_room_monster(crpno);
          show_room_again(advptr->advrroom, advptr);
          prfmsg(RUNAW, what);
          send_to_room(ploc);
          advptr->exp += crpsptr->exp / 4;
          advptr->qikkie = 0;
          put_monster_back_in_game();
        }
        /* a monster under a quarter of its hit points is
           stunned */
        else if (crpsptr->hitpts < crpsptr->hitmax / 4 && crpsptr->hitpts > 0 &&
                 e >= 95) {
          report_swing_wound();
          crpsptr->stunned += 2;
          prfmsg(ISSTUN, what);
          outprf(usrnum);
        }
        /* the monster is dead */
        else if (crpsptr->hitpts <= 0) {
          /* an esper earns skill points in the psionic total
             (psionic_exp), anyone else in the martial arts
             total (martial_exp): 10 per monster level */
          if (advptr->class == 8) {
            advptr->psionic_exp += crpsptr->level * 10;
          }
          if (advptr->class != 8) {
            advptr->martial_exp += crpsptr->level * 10;
          }
          award_monster_experience();
          advptr->score += crpsptr->level;
          advptr->martial_exp += crpsptr->level;
          crpsptr->stunned = 0;
          crpsptr->hitpts = crpsptr->hitmax;
          advptr->qikkie = 0;
          /* the monster's row names its items (see the
             sysop's blow) */
          if (advlptr->nlloots < 15) {
            if (b > 1 && x > 1 && advlptr->nlloots < 13) {
              put_room_item(oadvlptr, &loots[b]);
              put_room_item(oadvlptr, &loots[x]);
              put_room_item(oadvlptr, &loots[92]);
            } else if (x > 1 && advlptr->nlloots < 14) {
              put_room_item(oadvlptr, &loots[x]);
              put_room_item(oadvlptr, &loots[92]);
            } else if (b > 1 && advlptr->nlloots < 14) {
              put_room_item(oadvlptr, &loots[b]);
              put_room_item(oadvlptr, &loots[92]);
            } else {
              put_room_item(oadvlptr, &loots[92]);
            }
          }
          remove_current_room_monster(crpno);
          show_room_again(advptr->advrroom, advptr);
          prfmsg(ITSGON, what);
          send_to_room(ploc);
          put_monster_back_in_game();
        }
        /* the monster lives: tell how badly it is hurt */
        else {
          report_swing_wound();
        }
      } else {
        /* the blow misses: the same four messages as above */
        add_miss_skill_points();
        if (crpsptr->attkind == 1) {
          if (b <= 10) {
            prfmsg(ABSORB1, crpsptr->name);
            outprf(usrnum);
          } else {
            prfmsg(ABSORB2, crpsptr->name);
            outprf(usrnum);
          }
        } else {
          if (b <= 10) {
            prfmsg(ABSORB3, crpsptr->name);
            outprf(usrnum);
          } else {
            prfmsg(ABSORB4, crpsptr->name);
            outprf(usrnum);
          }
        }
      }
    }
  }
  /* no monster, but a player of that name is here */
  else if ((crpsptr = find_monster_here(margv[1])) == NULL &&
           find_player_in_room(margv[1])) {
    /* a player who is dead, turned to stone or a god */
    if (oadvtr->ghost > 0) {
      prfmsg(NOFDED);
      outprf(usrnum);
    } else if (oadvtr->stone > 0) {
      prfmsg(SEESTA, oadvtr->tempnam);
      outprf(usrnum);
    } else if (oadvtr->god == 1) {
      prfmsg(NOTGODD);
      outprf(usrnum);
    } else {
      /* the counter magicwep makes the word wepcnt count up */
      if (advptr->magicwep > 0) {
        advptr->wepcnt++;
      }
      /* a sysop of class 6 strikes the player for 10000 hit
         points */
      if (haskey(syskey) && advptr->class == 6) {
        what = oadvtr->tempnam;
        prfmsg(PLHITSU, advptr->tempnam, z);
        outprf(oadvtr->station);
        prfmsg(USLAPH, what, z);
        outprf(usrnum);
        oadvtr->hitpts -= z;
        /* the player is dead: revive him or make him a ghost,
           show the room again and tell the room */
        if (oadvtr->hitpts <= 0) {
          revive_or_ghost_target();
          show_room_again(advptr->advrroom, advptr);
          prfmsg(ITSGON, what);
          send_to_room(ploc);
        }
        if (advlptr->nlloots < 15) {
          put_room_item(oadvlptr, &loots[92]);
        }
      } else {
        /* the blow misses when the die b is over the damage d */
        if (b > d) {
          prfmsg(UMISD);
          outprf(usrnum);
          prfmsg(HEMISD, advptr->tempnam);
          outprf(oadvtr->station);
        } else {
          /* strength over 15: the full damage d */
          if (advptr->str + advptr->strbon > 15) {
            what = oadvtr->tempnam;
            prfmsg(PLHITSU, advptr->tempnam, d);
            outprf(oadvtr->station);
            prfmsg(USLAPH, what, d);
            outprf(usrnum);
            add_hit_skill_points();
            oadvtr->hitpts -= d;
            /* the killer earns the dead player's level plus
               50 experience points (exp) */
            if (oadvtr->hitpts <= 0) {
              advptr->exp += oadvtr->level + 50;
              show_room_again(advptr->advrroom, advptr);
              prfmsg(ITSGON, what);
              send_to_room(ploc);
              revive_or_ghost_target();
              /* outside the arena rooms 452 to 459 two
                 players of a good alignment (under 3)
                 change alignment on a kill */
              if ((advptr->advrroom < 452 || advptr->advrroom > 459) &&
                  oadvtr->align < 3 && advptr->align < 3) {
                if (advptr->align == 2) {
                  advptr->align = 3;
                } else {
                  advptr->align = 2;
                }
                prfmsg(CHGALI);
                outprf(usrnum);
              }
              /* the room has space: item 92 is left */
              if (advlptr->nlloots < 15) {
                put_room_item(oadvlptr, &loots[92]);
              }
            }
          } else {
            what = oadvtr->tempnam;
            /* weaker: the damage d, at least 1 */
            if (d <= 0) {
              d = 1;
            }
            prfmsg(PLHITSU, advptr->tempnam, d);
            outprf(oadvtr->station);
            prfmsg(USLAPH, what, d);
            outprf(usrnum);
            add_hit_skill_points();
            oadvtr->hitpts -= d;
          }
          /* the same death test again, after the blow of either
             kind */
          if (oadvtr->hitpts <= 0) {
            advptr->exp += oadvtr->level + 50;
            show_room_again(advptr->advrroom, advptr);
            prfmsg(ITSGON, what);
            send_to_room(ploc);
            revive_or_ghost_target();
            if ((advptr->advrroom < 452 || advptr->advrroom > 459) &&
                oadvtr->align < 3 && advptr->align < 3) {
              if (advptr->align == 2) {
                advptr->align = 3;
              } else {
                advptr->align = 2;
              }
              prfmsg(CHGALI);
              outprf(usrnum);
            }
            if (advlptr->nlloots < 15) {
              put_room_item(oadvlptr, &loots[92]);
            }
          }
        }
      }
    }
  }
  /* both a monster and a player of that name are here */
  else {
    prfmsg(PBSPED);
    outprf(usrnum);
  }
}

/*
6:3B25  The report of how badly the monster is hurt after a swing of a
weapon.  The monster met (crpsptr) has its hit point maximum at
+0x08 and its hit points now at +0x06.  The report follows the share of its
hit points that is gone: at most a quarter, at most half, at most three
quarters, still alive but worse, and a last message for a monster at 0 hit
points or less.  A monster that is not hurt at all gets a message of its
own.  The text goes out to the player at once.
*/
/* Describe the injury caused by a melee attack. */
STATIC void report_swing_wound(void) {
  int a, b;

  /* the monster's most (+0x08) and its present (+0x06) hit points */
  a = crpsptr->hitmax;
  b = crpsptr->hitpts;
  setmbk(vmb);
  if (b < a) {
    /* hurt: pick the message by the share that is gone */
    if (b >= (a - ((a) / 4))) {
      prfmsg(LSWING);
    } else if (b >= (a - ((a) / 2))) {
      prfmsg(MSWING);
    } else if (b >= (a - (((a) / 4) * 3))) {
      prfmsg(HSWING);
    } else if (b < (a - (((a) / 4) * 3)) && b > 0) {
      prfmsg(SSWING);
    } else {
      prfmsg(FSWING);
    }
  } else {
    /* not hurt at all */
    prfmsg(SWHND);
  }
  outprf(usrnum);
}

/*
6:3BDC  The same report after a shot (a ranged attack, as the message
names say): the shot messages in place
of the swing messages, and SHHND for a monster
that is not hurt.
*/
/* Describe the injury caused by a ranged attack. */
STATIC void report_shot_wound(void) {
  int a, b;

  /* the monster's most (+0x08) and its present (+0x06) hit points */
  a = crpsptr->hitmax;
  b = crpsptr->hitpts;
  setmbk(vmb);
  if (b < a) {
    /* hurt: pick the message by the share that is gone */
    if (b >= (a - ((a) / 4))) {
      prfmsg(LSHOT);
    } else if (b >= (a - ((a) / 2))) {
      prfmsg(MSHOT);
    } else if (b >= (a - (((a) / 4) * 3))) {
      prfmsg(HSHOT);
    } else if (b < (a - (((a) / 4) * 3)) && b > 0) {
      prfmsg(SSHOT);
    } else {
      prfmsg(FSHOT);
    }
  } else {
    /* not hurt at all */
    prfmsg(SHHND);
  }
  outprf(usrnum);
}

/*
6:3C93 The skill points a fight earns, after a blow hit (called by the fight
routines). The points go to one of the per-skill totals of the player: with
bare hands (weapon is 0) an esper (class is 8) adds 20 per psionic
rank (psionic_rank) to the psionic total (psionic_exp), anyone else adds 20 per
martial arts rank (martial_rank) to the martial arts total (martial_exp); with
a weapon the word missile picks the archery total (archery_exp, 20 per archery
rank archery_rank) when it is above 0, else the fighting total (fight_exp, 20
per fighting rank fight_rank). A player still at rank 0 of the skill gets 20
more.
*/
/* Award practice points for a successful attack. */
STATIC void add_hit_skill_points(void) {
  if (advptr->weapon == 0) {
    if (advptr->class == 8) {
      advptr->psionic_exp += advptr->psionic_rank * 20;
      if (advptr->psionic_rank == 0) {
        advptr->psionic_exp += 20;
      }
    } else {
      advptr->martial_exp += advptr->martial_rank * 20;
      if (advptr->martial_rank == 0) {
        advptr->martial_exp += 20;
      }
    }
  } else {
    if (advptr->missile > 0) {
      advptr->archery_exp += advptr->archery_rank * 20;
      if (advptr->archery_rank == 0) {
        advptr->archery_exp += 20;
      }
    } else {
      advptr->fight_exp += advptr->fight_rank * 20;
      if (advptr->fight_rank == 0) {
        advptr->fight_exp += 20;
      }
    }
  }
}

/*
6:3E1E  The same skill points when the blow missed: a flat 20 to the same
total (the psionic total for an esper with bare hands, else the martial arts
total with bare hands; with a weapon the archery total when missile is above 0,
else the fighting total).
*/
/* Award practice points for a missed attack. */
STATIC void add_miss_skill_points(void) {
  if (advptr->weapon == 0) {
    if (advptr->class == 8) {
      advptr->psionic_exp += 20;
    } else {
      advptr->martial_exp += 20;
    }
  } else {
    if (advptr->missile > 0) {
      advptr->archery_exp += 20;
    } else {
      advptr->fight_exp += 20;
    }
  }
}

/*
6:3EBA  The experience a dead monster is worth, added to the player's
points (exp).  A monster with a flag of 0x30 in +0x32 is worth its own
figure (+0x0E).  Any other is worth a random number between two bounds that
rise with its level (+0x0C): 1 to 100 for level 1, then 20 to 150 ... up to
1000 to 10000 for a monster above level 20.
*/
/* Award monster experience. */
void award_monster_experience(void) {
  /* a monster flagged 0x30 is worth its own figure */
  if (crpsptr->flagbits & 0x30) {
    advptr->exp += crpsptr->exp;
  } else if (crpsptr->level == 1) {
    /* level 1: 1 to 100 points */
    advptr->exp += throw_dice(1, 100);
  } else if (crpsptr->level == 2) {
    /* level 2: 20 to 150 points */
    advptr->exp += throw_dice(20, 150);
  } else if (crpsptr->level == 3) {
    /* level 3: 40 to 200 points */
    advptr->exp += throw_dice(40, 200);
  } else if (crpsptr->level == 4) {
    /* level 4: 50 to 250 points */
    advptr->exp += throw_dice(50, 250);
  } else if (crpsptr->level == 5) {
    /* level 5: 60 to 300 points */
    advptr->exp += throw_dice(60, 300);
  } else if (crpsptr->level == 6) {
    /* level 6: 70 to 350 points */
    advptr->exp += throw_dice(70, 350);
  } else if (crpsptr->level == 7) {
    /* level 7: 80 to 400 points */
    advptr->exp += throw_dice(80, 400);
  } else if (crpsptr->level == 8) {
    /* level 8: 90 to 450 points */
    advptr->exp += throw_dice(90, 450);
  } else if (crpsptr->level == 9) {
    /* level 9: 100 to 500 points */
    advptr->exp += throw_dice(100, 500);
  } else if (crpsptr->level == 10) {
    /* level 10: 100 to 700 points */
    advptr->exp += throw_dice(100, 700);
  } else if (crpsptr->level == 11) {
    /* level 11: 100 to 900 points */
    advptr->exp += throw_dice(100, 900);
  } else if (crpsptr->level == 12) {
    /* level 12: 100 to 1000 points */
    advptr->exp += throw_dice(100, 1000);
  } else if (crpsptr->level == 13) {
    /* level 13: 200 to 1200 points */
    advptr->exp += throw_dice(200, 1200);
  } else if (crpsptr->level == 14) {
    /* level 14: 400 to 1500 points */
    advptr->exp += throw_dice(400, 1500);
  } else if (crpsptr->level == 15) {
    /* level 15: 300 to 2000 points */
    advptr->exp += throw_dice(300, 2000);
  } else if (crpsptr->level == 16) {
    /* level 16: 400 to 2500 points */
    advptr->exp += throw_dice(400, 2500);
  } else if (crpsptr->level == 17) {
    /* level 17: 400 to 3000 points */
    advptr->exp += throw_dice(400, 3000);
  } else if (crpsptr->level == 18) {
    /* level 18: 500 to 3500 points */
    advptr->exp += throw_dice(500, 3500);
  } else if (crpsptr->level == 19) {
    /* level 19: 600 to 4000 points */
    advptr->exp += throw_dice(600, 4000);
  } else if (crpsptr->level == 20) {
    /* level 20: 800 to 5000 points */
    advptr->exp += throw_dice(800, 5000);
  } else {
    /* above level 20: 1000 to 10000 points */
    advptr->exp += throw_dice(1000, 10000);
  }
}

/*
6:4106  A monster that was taken out of its room (it ran away or died)
comes back to the game: the monster met
(crpsptr) is put into a room again and the room is told of its
arrival (FOEAPP).  Four dice are thrown first: a of 1 to 101 (below 50
picks the first change below, 50 or more the second), b of 2 to 7, c of 1 to
10 and d of 10 to 20.  A monster whose +0x2C word is 0 returns to the room
named by +0x2E.  Any other (when it does not carry the flag 0x30 in +0x32,
which keeps it out of the game) returns to a room thrown between +0x2C and
+0x2E; a room number from 500 to 502 is thrown again between 503 and 515.
The monster may get new values on the way: a word +0x1A above 1 becomes b
(and +0x1C b + 24), and a word +0x1E above 0 becomes c (+0x28 c + 4) for a
below 50, else d (+0x28 d + 5).  Room 296 and any room that already holds 4
monsters are refused, and the whole choice is made again (the routine calls
itself).
*/
/* Return the defeated creature to play. */
void put_monster_back_in_game(void) {
  int a, b, c, d, room;

  /* the four dice of the choice */
  a = throw_dice(1, 101);
  b = throw_dice(2, 7);
  c = throw_dice(1, 10);
  d = throw_dice(10, 20);
  setmbk(vmb); /* use the game texts */
  if (crpsptr->roomlo == 0 && !(crpsptr->flagbits & 0x30)) {
    /* back to its own room (+0x2E) */
    malptr = advrrms + crpsptr->roomhi;
    put_room_monster(malptr, &creeps[crpsptr->number]);
    prfmsg(FOEAPP);
    send_to_room(crpsptr->roomhi);
  } else if (!(crpsptr->flagbits & 0x30)) {
    /* back to a room thrown between +0x2C and +0x2E */
    room = throw_dice(crpsptr->roomlo, crpsptr->roomhi);
    if (room >= 500 && room <= 502) {
      room = throw_dice(503, 515);
    }
    /* the monster may get new values on the way */
    if (crpsptr->armor > 1) {
      crpsptr->armor = b;
      crpsptr->armitem = b + 24;
    }
    if (a < 50 && crpsptr->weapon > 0) {
      crpsptr->weapon = c;
      crpsptr->wepitem = c + 4;
    }
    if (a >= 50 && crpsptr->weapon > 0) {
      crpsptr->weapon = d;
      crpsptr->wepitem = d + 5;
    }
    /* put it there unless the room is 296 or already full */
    malptr = advrrms + room;
    if (room != 296 && malptr->nlcrps < 4) {
      put_room_monster(malptr, &creeps[crpsptr->number]);
      prfmsg(FOEAPP);
      send_to_room(room);
    } else {
      put_monster_back_in_game();
    }
  }
}

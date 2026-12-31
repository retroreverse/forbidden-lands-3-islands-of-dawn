/***************************************************************************
 *                                                                         *
 *   DAWNMAP.C                                                             *
 *                                                                         *
 *   The Islands of Dawn: the map and the room routines.  The routines     *
 *   that read the room file CPTDAWN.RMS into the room array, the          *
 *   commands that go with some rooms (the toll, hiding and coming out     *
 *   of hiding, the lamp, the search for a secret door) and the room       *
 *   routines of the quest givers and of the priest who forgives the       *
 *   damned.                                                               *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "dawn.h"
#include "cptdtxt.h"
#include "cptdrms.h"

/*
The file's own routines that no other file calls.
*/
STATIC char* read_room_file_line(void);

/* The longest line of the room file, and the number of rooms in it. */
#define LLENGTH 80
#define AREAS 651

/*
The variables with no value at start-up, written in the reverse of their
data-layout order (data segment 20, 0000-0053): the compiler places the
last one written at the lowest address.  They belong to the room-file
reader (9:002F): the line buffer it reads each line of the file into, and
the file's handle.
*/
static char rmbuf[80]; /* 0004  one line of the room file      */
static FILE* lcptr;    /* 0000  the room file, open while read */

/*
9:0000  Reads the next line of the room file into the line buffer: at most 80
characters, from the open file.  It returns what fgets returns, a null pointer
at the end of the file, and the caller does not look at it.
*/
/* Parse a single line of the room definitions. */
STATIC char* read_room_file_line(void) /* read one line of the room file */
{
  char* shoval;  /* value to display */

  shoval = fgets(&rmbuf[0], LLENGTH, lcptr);
  return (shoval);
}

/*
9:002F  Reads the room file and fills the room array (advrrms).  Called
with the file's name by the start-up code.  It opens the file (a missing
file stops the system with a message), allocates 651 room records of 100
bytes and clears them, then for each room reads seven lines: the room's
number ("Location#:", 0 to 650, else the system stops with a message), the
number of items and of monsters, the six item numbers (indexes into the item
table, loots) and the six monster numbers (indexes into the monster
table, creeps), and the six exits (north, south, east, west, up and
down; the line is in the order N S E W U D).  A blank line follows each room.
*/
/* Load world locations from the room file. */
void read_room_file(char* rmfil) /* read the room file into the rooms    */
{
  int areano;       /* the room number read from the file   */
  unsigned int siz; /* the size of the room array           */
  int i, stf, crp;  /* room counter, item and monster count */
  int north, east, south, west, up, down; /* the exits of the room     */
  int itmnum1, itmnum2, itmnum3, itmnum4, itmnum5, itmnum6; /* item numbers */
  int mnnum1, mnnum2, mnnum3, mnnum4, mnnum5, mnnum6; /* monster numbers  */

  /* no player: a stop here belongs to the system */
  usrnum = -1;
  if ((lcptr = fopen(rmfil, FOPRA)) == NULL) {
    catastro("CANNOT OPEN \"%s\"", rmfil);
  }
  /* the room array, 651 records of 100 bytes, cleared */
  advrrms = (struct advrroom*)alcmem(siz = AREAS * sizeof(struct advrroom));
  setmem(advrrms, siz, 0);
  for (i = 0; i < AREAS; i++) {
    /* the room number */
    read_room_file_line();
    sscanf(&rmbuf[0], "Location#: %d\n", &areano);
    if (areano >= AREAS || areano < 0) {
      fclose(lcptr);
      catastro("ROOM# %d NOT AVAILABLE IN \"%s\"!", areano, rmfil);
    }
    /* how many items lie in the room and how many monsters live there */
    read_room_file_line();
    sscanf(&rmbuf[0], "# of Itms: %d\n", &stf);
    advrrms[areano].nlloots = stf;
    read_room_file_line();
    sscanf(&rmbuf[0], "# of Mons: %d\n", &crp);
    advrrms[areano].nlcrps = crp;
    /* the six items: indexes into the item table */
    read_room_file_line();
    sscanf(&rmbuf[0], "Item Line: %d,%d,%d,%d,%d,%d\n", &itmnum1, &itmnum2,
           &itmnum3, &itmnum4, &itmnum5, &itmnum6);
    advrrms[areano].locloots[0] = &loots[itmnum1];
    advrrms[areano].locloots[1] = &loots[itmnum2];
    advrrms[areano].locloots[2] = &loots[itmnum3];
    advrrms[areano].locloots[3] = &loots[itmnum4];
    advrrms[areano].locloots[4] = &loots[itmnum5];
    advrrms[areano].locloots[5] = &loots[itmnum6];
    /* the six monsters: indexes into the monster table */
    read_room_file_line();
    sscanf(&rmbuf[0], "Mons Line: %d,%d,%d,%d,%d,%d\n", &mnnum1, &mnnum2,
           &mnnum3, &mnnum4, &mnnum5, &mnnum6);
    advrrms[areano].loccrps[0] = &creeps[mnnum1];
    advrrms[areano].loccrps[1] = &creeps[mnnum2];
    advrrms[areano].loccrps[2] = &creeps[mnnum3];
    advrrms[areano].loccrps[3] = &creeps[mnnum4];
    advrrms[areano].loccrps[4] = &creeps[mnnum5];
    advrrms[areano].loccrps[5] = &creeps[mnnum6];
    /* the exits, in the order N S E W U D */
    read_room_file_line();
    sscanf(&rmbuf[0], "N:%d S:%d E:%d W:%d U:%d D:%d\n", &north, &south, &east,
           &west, &up, &down);
    advrrms[areano].north = north;
    advrrms[areano].south = south;
    advrrms[areano].east = east;
    advrrms[areano].west = west;
    advrrms[areano].up = up;
    advrrms[areano].down = down;
    /* the blank line after the room */
    read_room_file_line();
  }
  fclose(lcptr);
}

/*
9:0466  The command of the two toll takers (rooms 112 and 171), typed with
the word "toll" or alone.  Alone, the toll taker names the price.  With the
word, a player carrying less than the toll (1000 gold in room 112, 5000 in
room 171) is turned away; otherwise the gold is taken, 10 (or 50) is taken
off the word weight, the flag toll is set to 1 (or 2: the toll paid
for that road), and the toll taker thanks him.  In any other room, or with
any other word, the "?" answer is given.
*/
/* Handle the pay toll command. */
void pay_toll_command(void) /* pay a toll                           */
{
  setmbk(vmb);
  if (advptr->advrroom == 112) {
    /* the first toll taker */
    /* alone: he names the price */
    if (margc == 1) {
      prf("Zornast: ");
      prfmsg(PAYTOL);
    }
    /* "toll": too poor is turned away, else the toll is paid */
    else if (sameas(margv[1], "toll")) {
      if (advptr->gold < 1000L) {
        prf("Zornast: ");
        prfmsg(SORNPAS);
      } else {
        advptr->gold -= 1000L;
        advptr->weight -= 10;
        advptr->toll = 1; /* the first toll is paid */
        prf("Zornast: ");
        prfmsg(THKPAS);
      }
    } else {
      prf("?\r");
    }
  } else if (advptr->advrroom == 171) {
    /* the second toll taker */
    /* alone: he names the price */
    if (margc == 1) {
      prf("Amodeous: ");
      prfmsg(PAYTOL);
    }
    /* "toll": too poor is turned away, else the toll is paid */
    else if (sameas(margv[1], "toll")) {
      if (advptr->gold < 5000L) {
        prf("Amodeous: ");
        prfmsg(SORNPAS);
      } else {
        advptr->gold -= 5000L;
        advptr->weight -= 50;
        advptr->toll = 2; /* the second toll is paid */
        prf("Amodeous: ");
        prfmsg(THKPAS);
      }
    } else {
      prf("?\r");
    }
  }
  /* any other room: the "?" answer */
  else {
    prf("?\r");
  }
  outprf(usrnum);
}

/*
9:063A The command to hide, used alone. It is refused for a dead player
(ghost), one who has acted within the turn (qikkie is 1), anyone but a class 5
player (the ranger), one in heavy armour (armor of 3 or more) or one already
hiding (invtmr of 2 or more); the demo cannot hide at all. Then a die of 101 is
thrown against 7 times the skill rank at thief_rank: a bigger throw fails (5
times the rank is added to the skill total at thief_exp and qikkie is set to
1); otherwise the player is told he is hidden, the text at +0x5A (the name the
others see) becomes "?", the hiding flag invtmr is set to 11 and the same 5
times the rank is added to the skill total. With a word after the command the
"?" answer is given.
*/
/* Handle the hide command. */
void hide_command(void) /* hide in the shadows                  */
{
  int roll = throw_dice(1, 101); /* the throw against the skill          */

  setmbk(vmb);
  /* alone: the refusals first, in this order */
  if (margc == 1) {
    if (advptr->ghost == 1) {
      prfmsg(IMPDED);
    } else if (advptr->qikkie == 1) {
      prfmsg(UNESECE);
    } else if (advptr->class != 5) {
      prfmsg(NORANG);
    } else if (advptr->armor >= 3) {
      prfmsg(NARMHI);
    } else if (advptr->invtmr >= 2) {
      prfmsg(ALRHID);
    }
    /* the demo cannot hide */
    else if (is_registered == 0) {
      prf("Sorry, but you can't hide in the demo version.\r");
    }
    /* a throw above 7 times the rank fails */
    else if (advptr->thief_rank * 7 < roll) {
      advptr->thief_exp += advptr->thief_rank * 5;
      advptr->qikkie = 1;
      prfmsg(FALHID);
    }
    /* the throw is good: the player is hidden */
    else {
      prfmsg(DINSHAD);
      outprf(usrnum);
      strcpy(advptr->tempnam, "?");
      advptr->invtmr = 11;
      advptr->qikkie = 1;
      advptr->thief_exp += advptr->thief_rank * 5;
      return;
    }
  }
  /* a word after the command: the "?" answer */
  else {
    prf("?\r");
  }
  outprf(usrnum);
}

/*
9:081A  The command to step out of hiding.  A player who is not hiding
(invtmr is 0) is told so; one who has hidden within the turn (qikkie is 1)
gets the "one moment please" text; otherwise he is told he is visible
again, invtmr is cleared and the name at +0x5A is made the name at +0x1E
again.
*/
/* Handle the unhide command. */
void unhide_command(void) /* come out of hiding                   */
{
  setmbk(vmb);
  if (advptr->invtmr == 0) {
    prfmsg(NOTHID);
    outprf(usrnum);
  } else if (advptr->qikkie == 1) {
    prfmsg(UNESECE);
    outprf(usrnum);
  } else {
    prfmsg(NOWVIS);
    outprf(usrnum);
    advptr->invtmr = 0;
    strcpy(advptr->tempnam, advptr->secnam);
  }
}

/*
9:08D3  The command to light a torch or a lantern.  The word after the
command is looked up in the pack first (the result is kept in lootptr)
and a dead player (ghost) is refused.  A torch sets the light counter at
torch to 20, a lantern the one at lantern to 120, unless either counter is
already above 1 (the player is already lit); a counter of -1 means the light
is burnt out, and the burnt-out text is shown.  Any other thing gets the
"what?" text.
*/
/* Handle the light command. */
void light_command(void) /* light a torch or a lantern           */
{
  drop_article_words();
  setmbk(vmb);
  /* nothing typed after the command */
  if (margc == 1) {
    prfmsg(DOHUH);
  }
  /* a thing the player does not carry */
  else if ((lootptr = find_item_in_my_pack(margv[1])) == NULL) {
    tell_dont_have_one();
  }
  /* a dead player cannot light anything */
  else if (advptr->ghost == 1) {
    prfmsg(NOCDED);
    outprf(usrnum);
  }
  /* the torch */
  else if (sameas(margv[1], "torch")) {
    /* already lit by either light */
    if (advptr->torch > 1 || advptr->lantern > 1) {
      prfmsg(ALRLIT);
      outprf(usrnum);
    }
    /* -1: the torch is burnt out */
    else if (advptr->torch == -1) {
      prfmsg(BURNTOR);
      outprf(usrnum);
    }
    /* the torch counter is set to 20 */
    else {
      prfmsg(TORLIT);
      outprf(usrnum);
      advptr->torch = 20;
    }
  }
  /* the lantern */
  else if (sameas(margv[1], "lantern")) {
    /* already lit by either light */
    if (advptr->lantern > 1 || advptr->torch > 1) {
      prfmsg(ALRLIT);
      outprf(usrnum);
    }
    /* -1: the lantern is out of oil */
    else if (advptr->lantern == -1) {
      prfmsg(BURNLAM);
      outprf(usrnum);
    }
    /* the lantern counter is set to 120 */
    else {
      prfmsg(LAMLIT);
      outprf(usrnum);
      advptr->lantern = 120;
    }
  }
  /* neither torch nor lantern */
  else {
    prfmsg(DOHUH);
    outprf(usrnum);
  }
}

/*
9:0A8A The search for a secret door, called by the search command (4:8F93). A
die of 101 is thrown. A class 5 player (the ranger) finds a door when the throw
is under 6 times the skill rank at thief_rank; anyone else when it is under 25
(an ability at iq under 11) or under 50. In one of the seven rooms with a
secret door (36, 73, 18, 23, 488, 489 and 600; the pairs lead to each other,
and room 600 leads to 601) the player is shown there as if he had walked in
(the room is entered with the text "appeared from the shadows."), is told he
found a door and slipped through, and the others in the room left are told he
vanished through a wall. A throw too high, or a room without a door, gives the
"nothing special" text.
*/
/* Search for secret door. */
void search_for_secret_door(void) /* slip through a secret passage        */
{
  int roll = throw_dice(1, 101); /* the throw against the chance         */

  setmbk(vmb);
  /* everyone but the ranger */
  if (advptr->class != 5) {
    /* a low ability: one throw in 25 finds a door */
    if (advptr->iq < 11) {
      if (roll < 25) {
        if (advptr->advrroom == 36) {
          /* the player walks into room 73 */
          enter_room_dark_by_class(73, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 36 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(36);
        } else if (advptr->advrroom == 73) {
          /* the player walks into room 36 */
          enter_room_dark_by_class(36, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 73 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(73);
        } else if (advptr->advrroom == 18) {
          /* the player walks into room 23 */
          enter_room_dark_by_class(23, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 18 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(18);
        } else if (advptr->advrroom == 23) {
          /* the player walks into room 18 */
          enter_room_dark_by_class(18, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 23 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(23);
        } else if (advptr->advrroom == 488) {
          /* the player walks into room 489 */
          enter_room_dark_by_class(489, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 488 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(488);
        } else if (advptr->advrroom == 489) {
          /* the player walks into room 488 */
          enter_room_dark_by_class(488, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 489 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(489);
        } else if (advptr->advrroom == 600) {
          /* the player walks into room 601 */
          enter_room_dark_by_class(601, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 600 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(600);
        } else {
          prfmsg(NOTSPE);
          outprf(usrnum);
        }
      } else {
        prfmsg(NOTSPE);
        outprf(usrnum);
      }
    }
    /* a high ability: one throw in 50 */
    else {
      if (roll < 50) {
        if (advptr->advrroom == 36) {
          /* the player walks into room 73 */
          enter_room_dark_by_class(73, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 36 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(36);
        } else if (advptr->advrroom == 73) {
          /* the player walks into room 36 */
          enter_room_dark_by_class(36, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 73 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(73);
        } else if (advptr->advrroom == 18) {
          /* the player walks into room 23 */
          enter_room_dark_by_class(23, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 18 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(18);
        } else if (advptr->advrroom == 23) {
          /* the player walks into room 18 */
          enter_room_dark_by_class(18, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 23 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(23);
        } else if (advptr->advrroom == 488) {
          /* the player walks into room 489 */
          enter_room_dark_by_class(489, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 488 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(488);
        } else if (advptr->advrroom == 489) {
          /* the player walks into room 488 */
          enter_room_dark_by_class(488, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 489 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(489);
        } else if (advptr->advrroom == 600) {
          /* the player walks into room 601 */
          enter_room_dark_by_class(601, advptr, "appeared from the shadows.\r");
          /* he is told he found the door */
          prfmsg(FNDSEC);
          outprf(usrnum);
          /* the others in room 600 see him vanish */
          prfmsg(JUSVAN, advptr->secnam);
          send_to_room(600);
        } else {
          prfmsg(NOTSPE);
          outprf(usrnum);
        }
      } else {
        prfmsg(NOTSPE);
        outprf(usrnum);
      }
    }
  }
  /* the ranger: the skill rank counts */
  else {
    if (advptr->thief_rank * 6 > roll) {
      if (advptr->advrroom == 36) {
        /* the player walks into room 73 */
        enter_room_dark_by_class(73, advptr, "appeared from the shadows.\r");
        /* he is told he found the door */
        prfmsg(FNDSEC);
        outprf(usrnum);
        /* the others in room 36 see him vanish */
        prfmsg(JUSVAN, advptr->secnam);
        send_to_room(36);
      } else if (advptr->advrroom == 73) {
        /* the player walks into room 36 */
        enter_room_dark_by_class(36, advptr, "appeared from the shadows.\r");
        /* he is told he found the door */
        prfmsg(FNDSEC);
        outprf(usrnum);
        /* the others in room 73 see him vanish */
        prfmsg(JUSVAN, advptr->secnam);
        send_to_room(73);
      } else if (advptr->advrroom == 18) {
        /* the player walks into room 23 */
        enter_room_dark_by_class(23, advptr, "appeared from the shadows.\r");
        /* he is told he found the door */
        prfmsg(FNDSEC);
        outprf(usrnum);
        /* the others in room 18 see him vanish */
        prfmsg(JUSVAN, advptr->secnam);
        send_to_room(18);
      } else if (advptr->advrroom == 23) {
        /* the player walks into room 18 */
        enter_room_dark_by_class(18, advptr, "appeared from the shadows.\r");
        /* he is told he found the door */
        prfmsg(FNDSEC);
        outprf(usrnum);
        /* the others in room 23 see him vanish */
        prfmsg(JUSVAN, advptr->secnam);
        send_to_room(23);
      } else if (advptr->advrroom == 488) {
        /* the player walks into room 489 */
        enter_room_dark_by_class(489, advptr, "appeared from the shadows.\r");
        /* he is told he found the door */
        prfmsg(FNDSEC);
        outprf(usrnum);
        /* the others in room 488 see him vanish */
        prfmsg(JUSVAN, advptr->secnam);
        send_to_room(488);
      } else if (advptr->advrroom == 489) {
        /* the player walks into room 488 */
        enter_room_dark_by_class(488, advptr, "appeared from the shadows.\r");
        /* he is told he found the door */
        prfmsg(FNDSEC);
        outprf(usrnum);
        /* the others in room 489 see him vanish */
        prfmsg(JUSVAN, advptr->secnam);
        send_to_room(489);
      } else if (advptr->advrroom == 600) {
        /* the player walks into room 601 */
        enter_room_dark_by_class(601, advptr, "appeared from the shadows.\r");
        /* he is told he found the door */
        prfmsg(FNDSEC);
        outprf(usrnum);
        /* the others in room 600 see him vanish */
        prfmsg(JUSVAN, advptr->secnam);
        send_to_room(600);
      } else {
        prfmsg(NOTSPE);
        outprf(usrnum);
      }
    } else {
      prfmsg(NOTSPE);
      outprf(usrnum);
    }
  }
}

/*
9:0F57  The room routine of the first quest giver, in room 127: the player
types his name, then a word.  It is the first of four quest-giver routines
(rooms 127, 19, 148 and 156) that share two quest counters in the player's
record: queststep the step of the quest chain (0 none; the givers set 1 and 3)
and questgive how many of the three items asked for have been handed over.  It
returns 1 when the first word is not his name (the command goes on), else 0.
 - his name alone, or "teach" alone: he asks what is wanted;
 - "<name> teach me": at step 0 the first hint (to seek out his brother to
   the north) is given and queststep becomes 3; at step 3 he says no more; at
   any other step the player is already on a quest;
 - "<name> take <item>", the item being one the player carries: at step 3
   the nugget (when questgive is 0), then the sash (when it is 1) and then the
   wire (when it is 2) are taken out of the pack in turn.  Each takes the
   item's value (+0x14 of the item record) off the word weight.  The
   wire, the last, ends the quest: both counters go back to 0 and a
   reward (item 87, the wakizashi) is put in the room.  At step 0 he
   repeats the first hint; at any other step the player is already on a
   quest; any other item is not wanted;
 - anything else: "I don't understand you".
*/
/* Handle the quest for the nugget, sash and wire. */
int quest_giver_nugget_sash_wire(void) /* room 127: nugget, sash and wire */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room he stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  if (margc >= 1 && sameas(margv[0], "Taelin")) {
    /* the name alone: he asks what is wanted */
    if (margc == 1) {
      prf("Taelin: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    }
    /* "teach" alone */
    else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Taelin: ");
      prfmsg(TEACHW);
      outprf(usrnum);
    }
    /* "teach me": the quest begins at step 0 */
    else if (margc == 3 && sameas(margv[1], "teach") &&
             sameas(margv[2], "me")) {
      if (advptr->queststep == 0) {
        prfmsg(TAEL1);
        outprf(usrnum);
        advptr->queststep = 3; /* on the quest               */
      } else if (advptr->queststep == 3) {
        prfmsg(TAEL2);
        outprf(usrnum);
      } else {
        prf("Taelin: ");
        prfmsg(ONQUEST);
        outprf(usrnum);
      }
    }
    /* "take <item>": an item from the pack is handed over */
    else if (margc == 3 && sameas(margv[1], "take") &&
             (lootptr = find_item_in_my_pack(margv[2])) != NULL) {
      /* the item "nugget" is handed over */
      if (sameas(lootptr->name, "nugget")) {
        /* the first item */
        /* the quest step is at queststep, the items given so
           far at questgive */
        if (advptr->queststep == 3) {
          if (advptr->questgive == 0) {
            /* the nugget: taken from the pack, its value
               off the word weight */
            prfmsg(TAEL3);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 1;
            advptr->weight -= lootptr->weight;
          } else {
            prf("Taelin: ");
            prfmsg(ALRGIV);
            outprf(usrnum);
          }
        }
        /* no quest yet: the first hint again (the text
           already begins with his name: sic) */
        else if (advptr->queststep == 0) {
          prf("Taelin: ");
          prfmsg(TAEL1);
          outprf(usrnum);
        } else {
          prf("Taelin: ");
          prfmsg(ONQUEST);
          outprf(usrnum);
        }
      }
      /* the item "sash" is handed over */
      else if (sameas(lootptr->name, "sash")) {
        /* the second item */
        if (advptr->queststep == 3) {
          if (advptr->questgive == 1) {
            /* the sash */
            prfmsg(TAEL4);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 2;
            advptr->weight -= lootptr->weight;
          } else if (advptr->questgive == 0) {
            prfmsg(TAEL5);
            outprf(usrnum);
          } else {
            prf("Taelin: ");
            prfmsg(ALRGIV);
            outprf(usrnum);
          }
        } else if (advptr->queststep == 0) {
          prf("Taelin: ");
          prfmsg(TAEL1);
          outprf(usrnum);
        } else {
          prf("Taelin: ");
          prfmsg(ONQUEST);
          outprf(usrnum);
        }
      }
      /* the item "wire" is handed over */
      else if (sameas(lootptr->name, "wire")) {
        /* the third and last item: the reward */
        if (advptr->queststep == 3) {
          if (advptr->questgive == 2) {
            /* the wire: the quest is over, the reward lies
               in the room */
            prfmsg(TAEL6);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 0;
            advptr->queststep = 0;
            advptr->weight -= lootptr->weight;
            put_room_item(oadvlptr, &loots[87]);
          } else if (advptr->questgive == 0) {
            prfmsg(TAEL7);
            outprf(usrnum);
          } else {
            prfmsg(TAEL8);
            outprf(usrnum);
          }
        } else if (advptr->queststep == 0) {
          prf("Taelin: ");
          prfmsg(TAEL1);
          outprf(usrnum);
        } else {
          prf("Taelin: ");
          prfmsg(ONQUEST);
          outprf(usrnum);
        }
      } else {
        prf("Taelin: ");
        prfmsg(NOUS4);
        outprf(usrnum);
      }
    } else {
      prf("Taelin: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  return (1);
}

/*
9:1438 The room routine of the second quest giver, in room 19 (the brother to
the north of the first, near a river). The same shape as the first, with only
the "teach me" part: at step 0 of queststep he sets the player on the path to
the next giver and queststep becomes 1; at step 1 he says he has already done
so; at any other step the player is already on a quest. It returns 1 when the
first word is not his name, else 0.
*/
/* Set the next stage of the quest. */
int quest_giver_sets_path(void) /* room 19: sets the path onward        */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room he stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only his own name is answered */
  if (margc >= 1 && sameas(margv[0], "Sebastipol")) {
    if (margc == 1) {
      prf("Sebastipol: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    } else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Sebastipol: ");
      prfmsg(TEACHW);
      outprf(usrnum);
    } else if (margc == 3 && sameas(margv[1], "teach") &&
               sameas(margv[2], "me")) {
      /* no quest yet: the path is set (queststep = 1) */
      if (advptr->queststep == 0) {
        prfmsg(SEBA1);
        outprf(usrnum);
        advptr->queststep = 1; /* the path is set            */
      }
      /* the path was set already */
      else if (advptr->queststep == 1) {
        prfmsg(SEBA2);
        outprf(usrnum);
      } else {
        prf("Sebastipol: ");
        prfmsg(ONQUEST);
        outprf(usrnum);
      }
    } else {
      prf("Sebastipol: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not his name: the command goes on to the next routine */
  return (1);
}

/*
9:1606  The room routine of the third quest giver, in room 148.  "teach me"
needs the step queststep to be 1 (set by the second giver): she then asks for
what the medusa carries (the wool); at a step above 1 the player is already
on a quest, at step 0 he is sent to another giver first.  "take <item>"
with the wool at step 1 takes it out of the pack, takes its value off the
word weight, sets questgive to 1 and puts a cloth (item 93) in the room for
the player to carry on to her twin.  At step 0 the answer is to speak to
another first, at any other step the player is already on a quest; any
other item is not wanted.  "take" alone asks "Take what?".  It returns 1
when the first word is not her name, else 0.
*/
/* Handle the exchange of wool for cloth. */
int quest_giver_wool_cloth(void) /* room 148: wool for a cloth           */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room she stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only her own name is answered */
  if (margc >= 1 && sameas(margv[0], "Sareena")) {
    if (margc == 1) {
      prf("Sareena: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    } else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Sareena: ");
      prfmsg(TEACHW);
      outprf(usrnum);
    }
    /* "take" alone */
    else if (margc == 2 && sameas(margv[1], "take")) {
      prf("Sareena: ");
      prfmsg(TAKWHA);
      outprf(usrnum);
    } else if (margc == 3 && sameas(margv[1], "teach") &&
               sameas(margv[2], "me")) {
      /* "teach me" at step 1 asks for the wool */
      if (advptr->queststep == 1) {
        prfmsg(SARE1);
        outprf(usrnum);
      } else if (advptr->queststep > 1) {
        prf("Sareena: ");
        prfmsg(ONQUEST);
        outprf(usrnum);
      } else {
        prf("Sareena: ");
        prfmsg(SPEK2A);
        outprf(usrnum);
      }
    }
    /* "take <item>": the item must be in the pack */
    else if (margc == 3 && sameas(margv[1], "take")) {
      if ((lootptr = find_item_in_my_pack(margv[2])) != NULL) {
        /* the wool at step 1 is the one she asks for */
        /* the item "wool" is handed over */
        if (sameas(lootptr->name, "wool")) {
          if (advptr->queststep != 1) {
            if (advptr->queststep == 0) {
              prf("Sareena: ");
              prfmsg(SPEK2A);
              outprf(usrnum);
            } else {
              prf("Sareena: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else {
            /* the wool is taken, the cloth for her twin
               is put in the room */
            prfmsg(SARE2);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 1;
            advptr->weight -= lootptr->weight;
            put_room_item(oadvlptr, &loots[93]);
          }
        } else {
          prf("Sareena: ");
          /* any other item is not wanted */
          prfmsg(NOUS4);
          outprf(usrnum);
        }

      } else {
        prf("Sareena: ");
        /* the item is not in the pack */
        prfmsg(NOTGET);
        outprf(usrnum);
      }
      return (0);
    } else {
      prf("Sareena: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not her name: the command goes on to the next routine */
  return (1);
}

/*
9:192C The room routine of the fourth quest giver, in room 156 (the twin of the
third). There is no "teach me": the two items are handed over with "take
<item>" and both need queststep to be 1. The cloth is taken when questgive is 1
and sets it to 2. The needle is taken when questgive is 2: it takes the
needle's value off the word weight, clears both counters and puts a vestment
(item 72, the reward for a spell-user) in the room. The needle with questgive
at 1 is answered "bring me a needle" (SABR2), at 0 "speak to another first". At
step 0 of queststep she also sends the player to another giver, at any other
step the player is already on a quest; any other item is not wanted. It returns
1 when the first word is not her name, else 0.
*/
/* Handle the cloth and needle quest. */
int quest_giver_cloth_needle(void) /* room 156: cloth and needle           */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room she stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only her own name is answered */
  if (margc >= 1 && sameas(margv[0], "Sabreena")) {
    if (margc == 1) {
      prf("Sabreena: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    } else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Sabreena: ");
      prfmsg(TEACHW);
      outprf(usrnum);
    }
    /* "take" alone */
    else if (margc == 2 && sameas(margv[1], "take")) {
      prf("Sabreena: ");
      prfmsg(TAKWHA);
      outprf(usrnum);
    }
    /* "take <item>": the item must be in the pack */
    else if (margc == 3 && sameas(margv[1], "take")) {
      if ((lootptr = find_item_in_my_pack(margv[2])) != NULL) {
        /* the cloth: needs step 1 and questgive = 1 (the cloth
           the third giver sent the player with) */
        /* the item "cloth" is handed over */
        if (sameas(lootptr->name, "cloth")) {
          if (advptr->queststep != 1) {
            if (advptr->queststep == 0) {
              prf("Sabreena: ");
              prfmsg(SPEK2A);
              outprf(usrnum);
            } else {
              prf("Sabreena: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 1 && advptr->questgive != 1) {
            prf("Sabreena: ");
            prfmsg(SPEK2A);
            outprf(usrnum);
          } else {
            /* the cloth is taken; questgive = 2, the
               needle is next */
            prfmsg(SABR1);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 2;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the needle: needs questgive = 2 */
        /* the item "needle" is handed over */
        else if (sameas(lootptr->name, "needle")) {
          if (advptr->queststep != 1) {
            if (advptr->queststep == 0) {
              prf("Sabreena: ");
              prfmsg(SPEK2A);
              outprf(usrnum);
            } else {
              prf("Sabreena: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 1 && advptr->questgive != 2) {
            if (advptr->questgive == 0) {
              prf("Sabreena: ");
              prfmsg(SPEK2A);
              outprf(usrnum);
            } else {
              prfmsg(SABR2);
              outprf(usrnum);
            }
          } else {
            /* the needle is taken, the quest is over:
               the reward is put in the room */
            prfmsg(SABR3);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->queststep = 0;
            advptr->questgive = 0;
            advptr->weight -= lootptr->weight;
            put_room_item(oadvlptr, &loots[72]);
          }
        } else {
          prf("Sabreena: ");
          /* any other item is not wanted */
          prfmsg(NOUS4);
          outprf(usrnum);
        }
      } else {
        prf("Sabreena: ");
        /* the item is not in the pack */
        prfmsg(NOTGET);
        outprf(usrnum);
      }
      return (0);
    } else {
      prf("Sabreena: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not her name: the command goes on to the next routine */
  return (1);
}

/*
9:1CEF  The room routine of the fifth quest giver, in room 335: the armour
smith, who forges armour for the player who brings him four things in turn.
Like the others it shares two quest counters of the player's record: queststep
the step of the quest chain (2 is the step his predecessor in room 461
sets) and questgive how many of the four items have been handed over (0 to 4).
It returns 1 when the first word is not his name (the command goes on), else
0.
 - his name alone, or "teach" alone: he asks what is wanted;
 - "take" alone: he asks what is to be taken;
 - "<name> teach me": at step 2 he sends the player for iron ore from the
   Well of Souls and questgive becomes 1; at any other step the player is told
   to speak to another first;
 - "<name> take <item>", the item being one the player carries: the iron ore
   (when questgive is 1), the coal (2), the wand (3) and the blood (4) are
   taken out of the pack in turn, each with the next errand in his answer and
   the count going up by one. Each takes the item's value (+0x14 of the item
   record) off the word weight. The blood, the last, ends the quest: both
   counters go back to 0 and the armour (item 88) is put in the room. An item
   out of turn is answered with the errand it should have been: the first at
   count 0 or 1 (and the count is set to 1), the next at 1, 2 or 3. At step 0
   he says to speak to another first; at any other step the player is already
   on a quest;
 - anything else: "I don't understand you".
*/
/* Process the armor smith encounter. */
int quest_giver_armor_smith(void) /* room 335: the armour smith          */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room he stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only his own name is answered */
  if (margc >= 1 && sameas(margv[0], "Argus")) {
    /* the name alone: he asks what is wanted */
    if (margc == 1) {
      prf("Argus: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    }
    /* "teach" alone */
    else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Argus: ");
      prfmsg(TEACHW);
      outprf(usrnum);
    }
    /* "take" alone */
    else if (margc == 2 && sameas(margv[1], "take")) {
      prf("Argus: ");
      prfmsg(TAKWHA);
      outprf(usrnum);
    }
    /* "teach me": at step 2 the first item is asked for */
    else if (margc == 3 && sameas(margv[1], "teach") &&
             sameas(margv[2], "me")) {
      if (advptr->queststep == 2) {
        prfmsg(ARGU1);
        outprf(usrnum);
        advptr->questgive = 1;
      } else {
        prf("Argus: ");
        prfmsg(SPEK2A);
        outprf(usrnum);
      }
    }
    /* "take <item>": an item from the pack is handed over */
    else if (margc == 3 && sameas(margv[1], "take")) {
      if ((lootptr = find_item_in_my_pack(margv[2])) != NULL) {
        /* the item "ore" is handed over */
        if (sameas(lootptr->name, "ore")) {
          /* not yet at the step of this item: no hand-over */
          if (advptr->queststep != 2) {
            if (advptr->queststep == 0) {
              prf("Argus: ");
              prfmsg(SPEK2A);
              outprf(usrnum);
            } else {
              prf("Argus: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          }
          /* at this step, but the item was given already */
          else if (advptr->queststep == 2 && advptr->questgive != 1) {
            if (advptr->questgive == 0) {
              prfmsg(ARGU1);
              outprf(usrnum);
              advptr->questgive = 1;
            } else {
              prf("Argus: ");
              prfmsg(ALRGIV);
              outprf(usrnum);
            }
          } else {
            prfmsg(ARGU2);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 2;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "coal" is handed over */
        else if (sameas(lootptr->name, "coal")) {
          /* not yet at the step of this item: no hand-over */
          if (advptr->queststep != 2) {
            if (advptr->queststep == 0) {
              prf("Argus: ");
              prfmsg(SPEK2A);
              outprf(usrnum);
            } else {
              prf("Argus: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          }
          /* at this step, but the item was given already */
          else if (advptr->queststep == 2 && advptr->questgive != 2) {
            if (advptr->questgive == 0) {
              prfmsg(ARGU1);
              outprf(usrnum);
              advptr->questgive = 1;
            } else if (advptr->questgive == 1) {
              prfmsg(ARGU3);
              outprf(usrnum);
            } else {
              prf("Argus: ");
              prfmsg(ALRGIV);
              outprf(usrnum);
            }
          } else {
            prfmsg(ARGU4);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 3;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "wand" is handed over */
        else if (sameas(lootptr->name, "wand")) {
          /* not yet at the step of this item: no hand-over */
          if (advptr->queststep != 2) {
            if (advptr->queststep == 0) {
              prf("Argus: ");
              prfmsg(SPEK2A);
              outprf(usrnum);
            } else {
              prf("Argus: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          }
          /* at this step, but the item was given already */
          else if (advptr->queststep == 2 && advptr->questgive != 3) {
            if (advptr->questgive == 0) {
              prfmsg(ARGU1);
              outprf(usrnum);
              advptr->questgive = 1;
            } else if (advptr->questgive == 1) {
              prfmsg(ARGU3);
              outprf(usrnum);
            } else if (advptr->questgive == 2) {
              prfmsg(ARGU5);
              outprf(usrnum);
            } else {
              prf("Argus: ");
              prfmsg(ALRGIV);
              outprf(usrnum);
            }
          } else {
            prfmsg(ARGU6);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 4;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "blood" is handed over */
        else if (sameas(lootptr->name, "blood")) {
          /* not yet at the step of this item: no hand-over */
          if (advptr->queststep != 2) {
            if (advptr->queststep == 0) {
              prf("Argus: ");
              prfmsg(SPEK2A);
              outprf(usrnum);
            } else {
              prf("Argus: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          }
          /* at this step, but the item was given already */
          else if (advptr->queststep == 2 && advptr->questgive != 4) {
            if (advptr->questgive == 0) {
              prfmsg(ARGU1);
              outprf(usrnum);
              advptr->questgive = 1;
            } else if (advptr->questgive == 1) {
              prfmsg(ARGU1);
              outprf(usrnum);
              advptr->questgive = 1;
            } else if (advptr->questgive == 2) {
              prfmsg(ARGU5);
              outprf(usrnum);
            } else {
              prfmsg(ARGU7);
              outprf(usrnum);
            }
          } else {
            /* the blood, the last item: the quest is over,
               the reward lies in the room */
            prfmsg(ARGU8);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->queststep = 0;
            advptr->questgive = 0;
            advptr->weight -= lootptr->weight;
            put_room_item(oadvlptr, &loots[88]);
          }
        } else {
          prf("Argus: ");
          /* any other item is not wanted */
          prfmsg(NOUS4);
          outprf(usrnum);
        }
      } else {
        prf("Argus: ");
        /* the item is not in the pack */
        prfmsg(NOTGET);
        outprf(usrnum);
      }
      return (0);
    } else {
      prf("Argus: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not his name: the command goes on to the next routine */
  return (1);
}

/*
9:2373  The room routine of the fourth quest giver, in room 461, who
sends the player to the armour smith.  The same shape as the second giver
(9:1438), with only the "teach me" part: at step 0 of queststep he names the
smith and queststep becomes 2; at step 2 he says he has told all he
knows; at any other step the player is already on a quest.  It returns 1
when the first word is not his name, else 0.
*/
/* Direct the player to the smith. */
int quest_giver_points_to_smith(void) /* room 461: sends to the smith      */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room he stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only his own name is answered */
  if (margc >= 1 && sameas(margv[0], "Konran")) {
    if (margc == 1) {
      prf("Konran: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    } else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Konran: ");
      prfmsg(TEACHW);
      outprf(usrnum);
    } else if (margc == 3 && sameas(margv[1], "teach") &&
               sameas(margv[2], "me")) {
      /* no quest yet: the smith is named (queststep = 2) */
      if (advptr->queststep == 0) {
        prfmsg(KONMSG);
        outprf(usrnum);
        advptr->queststep = 2; /* the smith is named        */
      }
      /* he has told all he knows */
      else if (advptr->queststep == 2) {
        prfmsg(KONR1);
        outprf(usrnum);
      } else {
        prf("Konran: ");
        prfmsg(ONQUEST);
        outprf(usrnum);
      }
    } else {
      prf("Konran: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not his name: the command goes on to the next routine */
  return (1);
}

/*
9:2541  The room routine of the priest in room 17, who forgives a
damned player.  "<name> forgive" alone gets a question back; "<name> forgive
me" needs a holy symbol in the pack (otherwise he asks for one).  When the
word damned (the damned flag, see 2:40CC) is 1 the flag is cleared, the
symbol (item 107) is removed from the pack and its value comes off the word
at weight; at 0 he says the soul is pure already; at any other value the
player is beyond redemption.  It returns 1 when the first word is not his
name, else 0.
*/
/* Handle absolution for a damned character. */
int priest_forgives_the_damned(void) /* room 17: the priest forgives        */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room he stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only his own name is answered */
  if (margc >= 1 && sameas(margv[0], "Lachius")) {
    if (margc == 1) {
      prf("Lachius: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    } else if (margc == 2 && sameas(margv[1], "forgive")) {
      prfmsg(LACH1);
      outprf(usrnum);
    } else if (margc == 3 && sameas(margv[1], "forgive") &&
               sameas(margv[2], "me")) {
      if ((lootptr = find_item_in_my_pack("symbol")) != NULL) {
        if (advptr->damned != 1) {
          if (advptr->damned == 0) {
            prfmsg(LACH2);
            outprf(usrnum);
          } else {
            prfmsg(LACH3);
            outprf(usrnum);
          }
        } else {
          prfmsg(LACH4);
          outprf(usrnum);
          /* the item leaves; its weight leaves the load */
          remove_my_pack_item(107);
          advptr->damned = 0;
          advptr->weight -= lootptr->weight;
        }
      } else {
        prfmsg(LACH5);
        outprf(usrnum);
      }
      return (0);
    } else {
      prf("Lachius: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not his name: the command goes on to the next routine */
  return (1);
}

/*
9:2745  The room routine of the quest giver in room 525, who
forges a weapon for the player who brings him four things in turn.  Like the
other givers he shares two quest counters of the player's record: queststep the
step of the quest chain (4 is the step this quest is on) and questgive how
many of the four items have been handed over (0 to 4).  He is the twin of
the one at 9:2D8A: only the name, the step, the items, the message numbers
and the weapon given differ.  It returns 1 when the first word is not his
name (the command goes on), else 0.
 - his name alone, or "teach" alone: he asks what is wanted;
 - "take" alone: he asks what is to be taken;
 - "<name> teach me": at step 0 he sets the first errand (heart) and queststep
   becomes 4; at the quest's step he repeats it; at any other step the
   player is told he is already on a quest;
 - "<name> take <item>", the item being one the player carries: the heart
   (questgive is 0 or 1), the ore (2), the beaker (3) and the ruby (4) are
   taken out of the pack in turn, each with the next errand in his answer and
   the count going up by one. Each takes the item's value (+0x14 of the item
   record) off the word weight. The ruby, the last, ends the quest: both
   counters go back to 0 and the weapon (item 86) is put in the room. An item
   out of turn is answered with the errand it should have been. At step 0 he
   says he must teach first; at any other step the player is already on a
   quest;
 - anything else: "I don't understand you".
*/
/* Process the weapon smith encounter. */
int quest_giver_weapon_smith(void) /* room 525: the weapon smith          */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room he stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only his own name is answered */
  if (margc >= 1 && sameas(margv[0], "Aragon")) {
    /* the name alone: he asks what is wanted */
    if (margc == 1) {
      prf("Aragon: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    }
    /* "teach" alone */
    else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Aragon: ");
      prfmsg(TEACHW);
      outprf(usrnum);
    }
    /* "take" alone */
    else if (margc == 2 && sameas(margv[1], "take")) {
      prf("Aragon: ");
      prfmsg(TAKWHA);
      outprf(usrnum);
    }
    /* "teach me": at step 0 the first item is asked for */
    else if (margc == 3 && sameas(margv[1], "teach") &&
             sameas(margv[2], "me")) {
      if (advptr->queststep == 0) {
        prfmsg(ARAG1);
        outprf(usrnum);
        advptr->queststep = 4;
      } else if (advptr->queststep == 4) {
        prfmsg(ARAG2);
        outprf(usrnum);
      } else {
        prf("Aragon: ");
        prfmsg(ONQUEST);
        outprf(usrnum);
      }
    }
    /* "take <item>": an item from the pack is handed over */
    else if (margc == 3 && sameas(margv[1], "take")) {
      if ((lootptr = find_item_in_my_pack(margv[2])) != NULL) {
        /* the item "heart" is handed over */
        if (sameas(lootptr->name, "heart")) {
          if (advptr->queststep != 4) {
            if (advptr->queststep == 0) {
              prf("Aragon: ");
              prfmsg(ARAG3);
              outprf(usrnum);
            } else {
              prf("Aragon: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 4 && advptr->questgive > 0) {
            prf("Aragon: ");
            prfmsg(ALRGIV);
            outprf(usrnum);
          } else {
            prfmsg(ARAG4);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 1;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "ore" is handed over */
        else if (sameas(lootptr->name, "ore")) {
          if (advptr->queststep != 4) {
            if (advptr->queststep == 0) {
              prf("Aragon: ");
              prfmsg(ARAG3);
              outprf(usrnum);
            } else {
              prf("Aragon: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 4 && advptr->questgive != 1) {
            if (advptr->questgive == 0) {
              prfmsg(ARAG1);
              outprf(usrnum);
            } else {
              prf("Aragon: ");
              prfmsg(ALRGIV);
              outprf(usrnum);
            }
          } else {
            prfmsg(ARAG5);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 2;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "beaker" is handed over */
        else if (sameas(lootptr->name, "beaker")) {
          if (advptr->queststep != 4) {
            if (advptr->queststep == 0) {
              prf("Aragon: ");
              prfmsg(ARAG3);
              outprf(usrnum);
            } else {
              prf("Aragon: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 4 && advptr->questgive != 2) {
            if (advptr->questgive == 0) {
              prfmsg(ARAG1);
              outprf(usrnum);
            } else if (advptr->questgive == 1) {
              prfmsg(ARAG6);
              outprf(usrnum);
            } else {
              prf("Aragon: ");
              prfmsg(ALRGIV);
              outprf(usrnum);
            }
          } else {
            prfmsg(ARAG7);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 3;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "ruby" is handed over */
        else if (sameas(lootptr->name, "ruby")) {
          if (advptr->queststep != 4) {
            if (advptr->queststep == 0) {
              prf("Aragon: ");
              prfmsg(ARAG3);
              outprf(usrnum);
            } else {
              prf("Aragon: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 4 && advptr->questgive != 3) {
            if (advptr->questgive == 0) {
              prfmsg(ARAG1);
              outprf(usrnum);
            } else if (advptr->questgive == 1) {
              prfmsg(ARAG6);
              outprf(usrnum);
            } else {
              prfmsg(ARAG8);
              outprf(usrnum);
            }
          } else {
            /* the last item: the quest is over, the
               weapon lies in the room */
            prfmsg(ARAG9);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->queststep = 0;
            advptr->questgive = 0;
            advptr->weight -= lootptr->weight;
            put_room_item(oadvlptr, &loots[86]);
          }
        } else {
          prf("Aragon: ");
          /* any other item is not wanted */
          prfmsg(NOUS4);
          outprf(usrnum);
        }
      } else {
        prf("Aragon: ");
        /* the item is not in the pack */
        prfmsg(NOTGET);
        outprf(usrnum);
      }
      return (0);
    } else {
      prf("Aragon: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not his name: the command goes on to the next routine */
  return (1);
}

/*
9:2D8A  The room routine of the quest giver in room 296, who
forges a weapon for the player who brings him four things in turn.  Like the
other givers he shares two quest counters of the player's record: queststep the
step of the quest chain (5 is the step this quest is on) and questgive how
many of the four items have been handed over (0 to 4).  He is the twin of
the one at 9:2745: only the name, the step, the items, the message numbers
and the weapon given differ.  It returns 1 when the first word is not his
name (the command goes on), else 0.
 - his name alone, or "teach" alone: he asks what is wanted;
 - "take" alone: he asks what is to be taken;
 - "<name> teach me": at step 0 he sets the first errand (feather) and
   queststep becomes 5; at the quest's step he repeats it; at any other step
   the player is told he is already on a quest;
 - "<name> take <item>", the item being one the player carries: the feather
   (questgive is 0 or 1), the nugget (2), the egg (3) and the ball (4) are
   taken out of the pack in turn, each with the next errand in his answer and
   the count going up by one. Each takes the item's value (+0x14 of the item
   record) off the word weight. The ball, the last, ends the quest: both
   counters go back to 0 and the weapon (item 67) is put in the room. An item
   out of turn is answered with the errand it should have been. At step 0 he
   says he must teach first; at any other step the player is already on a
   quest;
 - anything else: "I don't understand you".
*/
/* Process the staff maker encounter. */
int quest_giver_staff_maker(void) /* room 296: the staff maker          */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room he stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only his own name is answered */
  if (margc >= 1 && sameas(margv[0], "Astoran")) {
    /* the name alone: he asks what is wanted */
    if (margc == 1) {
      prf("Astoran: ");
      prfmsg(YESSPEAK);
      outprf(usrnum);
    }
    /* "teach" alone */
    else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Astoran: ");
      prfmsg(TEACHW);
      outprf(usrnum);
    }
    /* "take" alone */
    else if (margc == 2 && sameas(margv[1], "take")) {
      prf("Astoran: ");
      prfmsg(TAKWHA);
      outprf(usrnum);
    }
    /* "teach me": at step 0 the first item is asked for */
    else if (margc == 3 && sameas(margv[1], "teach") &&
             sameas(margv[2], "me")) {
      if (advptr->queststep == 0) {
        prfmsg(ASTOR1);
        outprf(usrnum);
        advptr->queststep = 5;
      } else if (advptr->queststep == 5) {
        prfmsg(ASTOR2);
        outprf(usrnum);
      } else {
        prf("Astoran: ");
        prfmsg(ONQUEST);
        outprf(usrnum);
      }
    }
    /* "take <item>": an item from the pack is handed over */
    else if (margc == 3 && sameas(margv[1], "take")) {
      if ((lootptr = find_item_in_my_pack(margv[2])) != NULL) {
        /* the item "feather" is handed over */
        if (sameas(lootptr->name, "feather")) {
          if (advptr->queststep != 5) {
            if (advptr->queststep == 0) {
              prf("Astoran: ");
              prfmsg(ARAG3);
              outprf(usrnum);
            } else {
              prf("Astoran: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 5 && advptr->questgive > 0) {
            prf("Astoran: ");
            prfmsg(ALRGIV);
            outprf(usrnum);
          } else {
            prfmsg(ASTOR3);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 1;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "nugget" is handed over */
        else if (sameas(lootptr->name, "nugget")) {
          if (advptr->queststep != 5) {
            if (advptr->queststep == 0) {
              prf("Astoran: ");
              prfmsg(ARAG3);
              outprf(usrnum);
            } else {
              prf("Astoran: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 5 && advptr->questgive != 1) {
            if (advptr->questgive == 0) {
              prfmsg(ASTOR1);
              outprf(usrnum);
            } else {
              prf("Astoran: ");
              prfmsg(ALRGIV);
              outprf(usrnum);
            }
          } else {
            prfmsg(ASTOR4);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 2;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "egg" is handed over */
        else if (sameas(lootptr->name, "egg")) {
          if (advptr->queststep != 5) {
            if (advptr->queststep == 0) {
              prf("Astoran: ");
              prfmsg(ARAG3);
              outprf(usrnum);
            } else {
              prf("Astoran: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 5 && advptr->questgive != 2) {
            if (advptr->questgive == 0) {
              prfmsg(ASTOR1);
              outprf(usrnum);
            } else if (advptr->questgive == 1) {
              prfmsg(ASTOR5);
              outprf(usrnum);
            } else {
              prf("Astoran: ");
              prfmsg(ALRGIV);
              outprf(usrnum);
            }
          } else {
            prfmsg(ASTOR6);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->questgive = 3;
            advptr->weight -= lootptr->weight;
          }
        }
        /* the item "ball" is handed over */
        else if (sameas(lootptr->name, "ball")) {
          if (advptr->queststep != 5) {
            if (advptr->queststep == 0) {
              prf("Astoran: ");
              prfmsg(ARAG3);
              outprf(usrnum);
            } else {
              prf("Astoran: ");
              prfmsg(ONQUEST);
              outprf(usrnum);
            }
          } else if (advptr->queststep == 5 && advptr->questgive != 3) {
            if (advptr->questgive == 0) {
              prfmsg(ASTOR1);
              outprf(usrnum);
            } else if (advptr->questgive == 1) {
              prfmsg(ASTOR5);
              outprf(usrnum);
            } else {
              prfmsg(ASTOR7);
              outprf(usrnum);
            }
          } else {
            /* the last item: the quest is over, the
               weapon lies in the room */
            prfmsg(ASTOR8);
            outprf(usrnum);
            /* the item leaves; its weight leaves the load */
            remove_my_pack_item(lootno);
            advptr->queststep = 0;
            advptr->questgive = 0;
            advptr->weight -= lootptr->weight;
            put_room_item(oadvlptr, &loots[67]);
          }
        } else {
          prf("Astoran: ");
          /* any other item is not wanted */
          prfmsg(NOUS4);
          outprf(usrnum);
        }
      } else {
        prf("Astoran: ");
        /* the item is not in the pack */
        prfmsg(NOTGET);
        outprf(usrnum);
      }
      return (0);
    } else {
      prf("Astoran: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not his name: the command goes on to the next routine */
  return (1);
}

/*
9:33CF  The room routine of a quest giver in room 460,
who wants a talisman.  Without a monster in the room (+0x0E of the room
record, the count of monsters) it prints "?" and returns 1.  When the first
word is not her name it returns 1 as well (the command goes on), else 0:
 - her name alone: she cries for help;
 - "<name> take" alone: she asks what is to be taken;
 - "<name> take talisman" with a talisman in the pack: she thanks the player,
   the talisman is taken out of the pack (its value, +0x14 of the item
   record, comes off the word weight), two gifts (items 77 and 75) are put
   in the room and the room has no monster any more; without one she asks
   for it again;
 - anything else: "I don't understand you".
*/
/* Handle the request for the talisman. */
int quest_giver_wants_talisman(void) /* room 460: wants a talisman         */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room she stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  /* no monster in the room: she is not there */
  if (oadvlptr->nlcrps == 0) {
    prf("?\r");
    outprf(usrnum);
    return (1);
  }
  /* only her own name is answered */
  if (margc >= 1 && sameas(margv[0], "Deidra")) {
    if (margc == 1) {
      prfmsg(DEID3);
      outprf(usrnum);
    } else if (margc == 2 && sameas(margv[1], "take")) {
      prf("Deidra: ");
      prfmsg(TAKWHA);
      outprf(usrnum);
    } else if (margc == 3 && sameas(margv[1], "take") &&
               sameas(margv[2], "talisman")) {
      if ((lootptr = find_item_in_my_pack("talisman")) != NULL) {
        prfmsg(DEID1);
        outprf(usrnum);
        remove_my_pack_item(lootno);
        advptr->weight -= lootptr->weight;
        /* the two gifts */
        put_room_item(oadvlptr, &loots[77]);
        put_room_item(oadvlptr, &loots[75]);
        oadvlptr->nlcrps = 0;
      } else {
        prfmsg(DEID2);
        outprf(usrnum);
      }
      return (0);
    } else {
      prf("Deidra: ");
      prfmsg(NOTGET);
      outprf(usrnum);
    }
    return (0);
  }
  /* not her name: the command goes on to the next routine */
  return (1);
}

/*
9:35FF  The room routine of a quest giver who only
answers: he sets no errand himself and takes nothing.
The only record field he reads is the player's quest step (queststep).  It
returns 1 when the first word is not his name (the command goes on), else 0.
 - his name alone: he asks what is wanted;
 - "teach" alone: he asks what is to be taught;
 - "<name> teach me": at step 0 the player is sent to seek his brother to the
   south, at step 3 he is told to bring the brother a nugget, a sash and a
   spool of wire (the errand of the giver at 9:0F57); at any other
   step the player is already on a quest;
 - anything else: "you can't get that".
*/
/* Direct the player to the brother. */
int quest_giver_points_to_brother(void) /* sends to his brother         */
{
  int ploc; /* the room of the player               */

  /* the room array entry of the room he stands in */
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  /* only his own name is answered */
  if (margc >= 1 && sameas(margv[0], "Niallin")) {
    /* the name alone: he asks what is wanted */
    if (margc == 1) {
      prf("Niallin: ");
      prfmsg(YESSPEAK);
    }
    /* "teach" alone */
    else if (margc == 2 && sameas(margv[1], "teach")) {
      prf("Niallin: ");
      prfmsg(TEACHW);
    }
    /* "teach me": the answer depends on the quest step */
    else if (margc == 3 && sameas(margv[1], "teach") &&
             sameas(margv[2], "me")) {
      if (advptr->queststep == 0) {
        prfmsg(NIAL1);
      } else if (advptr->queststep == 3) {
        prfmsg(NIAL2);
      } else {
        prf("Niallin: ");
        prfmsg(ONQUEST);
      }
    } else {
      prf("Niallin: ");
      prfmsg(NOTGET);
    }
    outprf(usrnum);
    return (0);
  }
  /* not his name: the command goes on to the next routine */
  return (1);
}

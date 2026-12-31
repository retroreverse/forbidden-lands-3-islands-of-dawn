/***************************************************************************
 *                                                                         *
 *   DAWNUTL.C                                                             *
 *                                                                         *
 *   The Islands of Dawn: the helpers every part of the game uses.  Room   *
 *   entry and the room description, the lists of what a player carries    *
 *   and keeps in the locker, the finding, taking and putting of the       *
 *   items and monsters of a room, a pack or a locker, the messages to     *
 *   the other players in a room, the default room routine, the wear       *
 *   command, the death and revival of a player, the skill ranks and the   *
 *   screens that show them, and the rest, climb, lock-picking and smash   *
 *   commands.                                                             *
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
STATIC void show_pack_screen(void);
STATIC void list_pack_items(struct advent* plr, int you);
STATIC void list_pack_with_spellbook(struct advent* plr, int you);
STATIC void list_other_pack_items(struct advent* plr, int you);
STATIC void show_locker(void);
STATIC void list_locker_items(struct advent* plr);
STATIC int target_carries_item(struct loot* itum);
STATIC struct loot* find_item_in_pack(struct advent* plr, char* stg);
STATIC struct loot* find_item_in_locker(struct advent* plr, char* stg);
STATIC struct loot* find_item_in_room(struct advrroom* room, char* stg);
STATIC struct creep* find_monster_in_room(struct advrroom* room, char* stg);
STATIC struct creep* find_monster_in_room_2(struct advrroom* room, char* stg);
STATIC void remove_pack_item(struct advent* plr, int lootino);
STATIC void remove_locker_item(struct advent* plr, int lootino);
STATIC void remove_room_item(struct advrroom* room, int lootino);
STATIC void remove_room_monster(struct advrroom* room, int crpino);
STATIC void put_pack_item(struct advent* plr, struct loot* itum, int value);
STATIC void put_locker_item(struct advent* plr, struct loot* itum, int value);
STATIC void put_current_room_monster(struct creep* crp);
STATIC void tell_room_is_him_her(char* stg);
STATIC void tell_player_message(int sendit);
STATIC void make_target_ghost(void);
STATIC void halve_player_skill_totals(void);
STATIC void set_fight_rank(void);
STATIC void set_thief_rank(void);
STATIC void set_martial_rank(void);
STATIC void set_archery_rank(void);
STATIC void set_all_skill_ranks(void);
STATIC void show_weapon_skill(void);
STATIC void show_prayer_skill(void);
STATIC void show_magic_skill(void);
STATIC void show_thief_skill(void);
STATIC void show_mental_skill(void);
STATIC void show_missile_skill(void);
STATIC void show_hand_skill(void);
STATIC void rest_one_turn(void);
STATIC void pick_chest_lock(char* word);

/*
A player comes into a room.  The room is made the player's current one
(advrroom) and the one he returns to (pgproom).  A player who is blind
(blind above 0) only hears that he is blind; a player in the dark (a
test of night, torch, lantern, infratmr, helm, the room above 38 but not
500, and the class not 6) only hears that it is dark.  Otherwise the
room's description is shown.  The description text takes three marker
characters: M when a monster stands in the room, P when another player
does, $ when items lie there, and a blank for each that does not apply
(a star when mood1 is 1, a tilde when mood2 is 1, both of the current
player's record).  After the description come the monsters, the other
players, and a message to the others that tells how the player came in,
unless the system user is invisible or invtmr is above 1.
This is the twin of enter_room (11:18B9), which lets the holder of the
sysop key see in the dark; here the player's class 6 does.
*/
/* Apply class restrictions when entering a dark room. */
void enter_room_dark_by_class(int room,           /*   the room entered           */
                              struct advent* plr, /*   the player's record */
                              char* enttxt) /*   how he came: "walked in" ... */
{
  char a = 'M';
  char b = 'P';
  char c = '$';
  char d = ' ';
  char e = ' ';
  char f = ' ';

  /* the player's room and the room he returns to */
  plr->advrroom = plr->pgproom = room;
  if (plr->blind > 0) {
    btuxmt(usrnum, "\f\rYou are blind.\r");
    return;
  }
  if (plr->night == 1 && plr->torch <= 0 && plr->lantern <= 0 &&
      plr->infratmr == 0 && plr->helm < 2 && plr->advrroom > 38 &&
      plr->advrroom != 500 && plr->class != 6) {
    btuxmt(usrnum, "\f\rIt is dark.\r");
    return;
  }
  if (other_player_in_room(plr) == 1) {
    /* another player is here: the 'P' marker shows */
    if (advptr->mood1 == 1) {
      d = '*';
      e = '*';
    }
    if (advptr->mood2 == 1) {
      d = '~';
      e = '~';
    }
    if (advrrms[plr->advrroom].nlcrps > 0) {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* monster and items here */
        prfmsg(locrou[room].longlook, a, b, c);
      } else {
        setmbk(vlmb);
        /* a monster here, no items */
        prfmsg(locrou[room].longlook, a, b, d);
      }
    } else {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* items here, no monster */
        prfmsg(locrou[room].longlook, d, b, c);
      } else {
        setmbk(vlmb);
        /* nothing here */
        prfmsg(locrou[room].longlook, d, b, e);
      }
    }
    /* then the monsters and the other players in the room */
    setmbk(vmb);
    list_visible_monsters(room);
    list_other_players_in_room(plr);
    outprf(plr->station);
    /* tell the others how he came in */
    if (!(usrptr->flags & INVISB) && advptr->invtmr <= 1) {
      prf("\r%s just %s.\r", plr->tempnam, enttxt);
      send_to_others_in_room(plr);
      /* (sic) a test that can never be true: it leaves no code;
         this one or the same test in the other half lets the
         compiler merge the room texts as the original does */
      if (0) {
      }
      advptr->agectr++;
    }
  } else {
    /* nobody else is here: the 'P' marker is the blank */
    if (advptr->mood1 == 1) {
      d = '*';
      e = '*';
      f = '*';
    }
    if (advptr->mood2 == 1) {
      d = '~';
      e = '~';
      f = '~';
    }
    if (advrrms[plr->advrroom].nlcrps > 0) {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* monster and items here */
        prfmsg(locrou[room].longlook, a, d, c);
      } else {
        setmbk(vlmb);
        /* a monster here, no items */
        prfmsg(locrou[room].longlook, a, d, e);
      }
    } else {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* items here, no monster */
        prfmsg(locrou[room].longlook, d, e, c);
      } else {
        setmbk(vlmb);
        /* nothing here */
        prfmsg(locrou[room].longlook, d, e, f);
      }
    }
    /* then the monsters and the other players in the room */
    setmbk(vmb);
    list_visible_monsters(room);
    list_other_players_in_room(plr);
    outprf(plr->station);
    /* tell the others how he came in */
    if (!(usrptr->flags & INVISB) && advptr->invtmr <= 1) {
      prf("\r%s just %s.\r", plr->tempnam, enttxt);
      send_to_others_in_room(plr);
      /* (sic) a test that can never be true: it leaves no code;
         this one or the same test in the other half lets the
         compiler merge the room texts as the original does */
      if (0) {
      }
      advptr->agectr++;
    }
  }
}

/*
Lists the monsters a player can see in a room.  The monsters the player
may see (the bit 2 of +0x32 of the monster) are gathered; each is named
after "M: ", one, two, or a comma separated list.  A monster's kind
(+0x16: 2, 3 or 4) puts a mark before its name: ^ for 2, * for 3 and - for 4.
(sic) The mark is taken from the room's monster at the same place in the
room's list, not from the visible one, so with an unseen monster in the
room a mark can belong to the wrong name.
*/
/* List visible monsters. */
void list_visible_monsters(int roomno) /*   the room */
{
  int i, ntcrps, nccrps;
  struct advrroom* crproom;  /* monster location */
  struct creep** loccrps;  /* monsters present in the room */
  struct creep* vscrps[6];  /* vscrps table */

  /* the monsters of the room */
  crproom = &advrrms[roomno];
  loccrps = crproom->loccrps;
  ntcrps = crproom->nlcrps;
  /* gather the monsters that can be seen */
  for (i = 0, nccrps = 0; i < ntcrps; i++) {
    if (loccrps[i]->flagbits & 2) {
      vscrps[nccrps] = loccrps[i];
      nccrps++;
    }
  }
  /* none, one, two or a longer list */
  switch (nccrps) {
    case 0:
      break;
    case 1:
      /* one monster: the mark of its kind, then the name */
      if (loccrps[0]->align == 2) {
        prf("M: ^%s\r\r", monster_name_buffer(vscrps[0]));
      } else if (loccrps[0]->align == 3) {
        prf("M: *%s\r\r", monster_name_buffer(vscrps[0]));
      } else if (loccrps[0]->align == 4) {
        prf("M: -%s\r\r", monster_name_buffer(vscrps[0]));
      } else {
        prf("M: %s\r\r", monster_name_buffer(vscrps[0]));
      }
      break;
    case 2:
      /* two monsters: nine pairs of marks, else no marks */
      /* kinds 2 and 2 */
      if (loccrps[0]->align == 2 && loccrps[1]->align == 2) {
        prf("M: ^%s, ^%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      /* kinds 3 and 2 */
      else if (loccrps[0]->align == 3 && loccrps[1]->align == 2) {
        prf("M: *%s, ^%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      /* kinds 4 and 2 */
      else if (loccrps[0]->align == 4 && loccrps[1]->align == 2) {
        prf("M: -%s, ^%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      /* kinds 2 and 3 */
      else if (loccrps[0]->align == 2 && loccrps[1]->align == 3) {
        prf("M: ^%s, *%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      /* kinds 2 and 4 */
      else if (loccrps[0]->align == 2 && loccrps[1]->align == 4) {
        prf("M: ^%s, -%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      /* kinds 3 and 3 */
      else if (loccrps[0]->align == 3 && loccrps[1]->align == 3) {
        prf("M: *%s, *%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      /* kinds 3 and 4 */
      else if (loccrps[0]->align == 3 && loccrps[1]->align == 4) {
        prf("M: *%s, -%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      /* kinds 4 and 3 */
      else if (loccrps[0]->align == 4 && loccrps[1]->align == 3) {
        prf("M: -%s, *%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      /* kinds 4 and 4 */
      else if (loccrps[0]->align == 4 && loccrps[1]->align == 4) {
        prf("M: -%s, -%s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      } else {
        prf("M: %s, %s\r\r", monster_name_buffer(vscrps[0]),
            monster_name_buffer(vscrps[1]));
      }
      break;
    default:
      /* three or more: all but the last, comma separated */
      prf("M: ");
      for (i = 0; i < nccrps - 1; i++) {
        if (loccrps[i]->align == 2) {
          prf("^");
        }
        if (loccrps[i]->align == 3) {
          prf("*");
        }
        if (loccrps[i]->align == 4) {
          prf("-");
        }
        prf("%s", monster_name_buffer(vscrps[i]));
        prf(", ");
      }
      /* the last one ends the line */
      if (loccrps[i]->align == 2) {
        prf("^%s\r\r", monster_name_buffer(vscrps[i]));
      } else if (loccrps[i]->align == 3) {
        prf("*%s\r\r", monster_name_buffer(vscrps[i]));
      } else if (loccrps[i]->align == 4) {
        prf("-%s\r\r", monster_name_buffer(vscrps[i]));
      } else {
        prf("%s\r\r", monster_name_buffer(vscrps[i]));
      }
  }
}

/*
The pack screen: "Pack Screen / You are carrying" and the list of what the
player carries.  A dead player carries nothing (the flag ghost is 1);
the classes 3 and 4 add their spellbook to the list.  The list ends the
line and the text is sent.  Called with the current player's record.
*/
/* Display the pack screen. */
STATIC void show_pack_screen(void) {
  setmbk(vmb);
  prfmsg(INURPAK);
  if (advptr->ghost == 1) {
    /* the dead need no worldly goods */
    prfmsg(NINPAC);
  } else if (advptr->class == 3 || advptr->class == 4) {
    list_pack_with_spellbook(advptr, 1);
  } else {
    list_pack_items(advptr, 1);
  }
  outprf(usrnum);
}

/*
Prints the things a player carries, with the article of each, as part of
a sentence that goes on.  The items are the player's list at gploots and
their number is the word nploots.  With nothing carried it says
" nothing"; one or two things are named after a blank; more than two are
named in turn, each followed by a comma.  When the second parameter is not
zero the gold of the current player (gold) follows as "and N gold
pieces".  The line is ended.
(sic) The gold printed is that of the current player, not of the player
passed in.
*/
/* List pack items. */
STATIC void list_pack_items(
    struct advent* plr, /*   the player whose things are listed */
    int you)            /*   not zero to add the gold           */
{
  struct loot** gploots;  /* carried item pointers */
  int nloots, i;  /* item count */

  gploots = plr->gploots;
  switch (nloots = plr->nploots) {
    case 0:
      prf(" nothing");
      break;
    case 1:
      prf(" %s", item_name_with_article(gploots[0]));
      break;
    case 2:
      prf(" %s, %s", item_name_with_article(gploots[0]),
          item_name_with_article(gploots[1]));
      break;
    default:
      for (i = 0; i < nloots; i++) {
        prf(" %s,", item_name_with_article(gploots[i]));
      }
  }
  if (you) {
    prf(" and %s gold pieces", l2as(advptr->gold));
  }
  prf("\r");
}

/*
Like the routine above, for a class that has a spellbook: the things are
listed, each followed by a comma, and the line ends with " your spellbook
and N gold pieces" when the second parameter is not zero, else with " and"
(when the player carries something) and " your spellbook.".
*/
/* List pack with spellbook. */
STATIC void list_pack_with_spellbook(
    struct advent* plr, /*   the player whose things are listed */
    int you)            /*   not zero to add the gold           */
{
  struct loot** gploots;  /* carried item pointers */
  int nloots, i;  /* item count */

  gploots = plr->gploots;
  switch (nloots = plr->nploots) {
    case 0:
      break;
    case 1:
      prf(" %s,", item_name_with_article(gploots[0]));
      break;
    case 2:
      prf(" %s, %s,", item_name_with_article(gploots[0]),
          item_name_with_article(gploots[1]));
      break;
    default:
      for (i = 0; i < nloots; i++) {
        prf(" %s,", item_name_with_article(gploots[i]));
      }
  }
  if (you) {
    prf(" your spellbook and %s gold pieces", l2as(advptr->gold));
  } else {
    if (plr->nploots) {
      prf(" and");
    }
    prf(" your spellbook.");
  }
  prf("\r");
}

/*
Like list_pack_items, for the OTHER player record (the one behind oadvtr,
the player the game is looking at besides the current one): the things
the player passed in carries, with the article of each, as part of a
sentence that goes on, each text without the leading blank and with a
trailing one.  When the second parameter is not zero the gold of that
other player follows as "and N gold pieces"; the line ends with a full
stop.
*/
/* List other pack items. */
STATIC void list_other_pack_items(
    struct advent* plr, /*   the player whose things are listed */
    int you)            /*   not zero to add the gold           */
{
  struct loot** gploots;  /* carried item pointers */
  int nloots, i;  /* item count */

  gploots = plr->gploots;
  switch (nloots = plr->nploots) {
    case 0:
      prf("nothing ");
      break;
    case 1:
      prf("%s ", item_name_with_article(gploots[0]));
      break;
    case 2:
      prf("%s, %s ", item_name_with_article(gploots[0]),
          item_name_with_article(gploots[1]));
      break;
    default:
      for (i = 0; i < nloots; i++) {
        prf("%s, ", item_name_with_article(gploots[i]));
      }
  }
  if (you) {
    prf("and %s gold pieces", l2as(oadvtr->gold));
  }
  prf(".\r");
}

/*
What a player keeps in his locker: "In your locker you see " and the
list.  A dead player (ghost is 1) sees nothing there; with no items in
the locker (the count at nlocker is 0) the text says so.  The text is sent.
Called with the current player's record.
*/
/* Display the locker. */
STATIC void show_locker(void) {
  setmbk(vmb);
  prfmsg(INURLO);
  if (advptr->ghost == 1) {
    prfmsg(NINPAC);
  } else if (advptr->nlocker == 0) {
    prfmsg(NOT1TH);
  } else {
    list_locker_items(advptr);
  }
  outprf(usrnum);
}

/*
Names the items in a player's locker: the count is at nlocker and the list
of items at +0x11E.  One item is named alone, two with "and" between, more
than two each followed by a comma.  The line ends with a full stop.
*/
/* List locker items. */
STATIC void list_locker_items(struct advent* plr) /*   the player */
{
  struct loot** locker;  /* stored possessions */
  int nitems, i;  /* number of items */

  locker = plr->locker;
  switch (nitems = plr->nlocker) {
    case 0:
      break;
    case 1:
      prf("%s", item_name_with_article(locker[0]));
      break;
    case 2:
      prf("%s and %s", item_name_with_article(locker[0]),
          item_name_with_article(locker[1]));
      break;
    default:
      for (i = 0; i < nitems; i++) {
        prf("%s, ", item_name_with_article(locker[i]));
      }
  }
  prf(".\r");
}

/*
Looks for a player in the same room as the current one whose name (+0x5A)
is the word typed.  Goes through the records of all the channels, using
oadvtr and othusn as the cursor.  Returns 1 when one is found (the
cursor then stays on him), else 0.
*/
/* Look up a player in the room. */
int find_player_in_room(char* stg) /*   the name typed                     */
{
  for (oadvtr = advarr, othusn = 0; othusn < nterms; oadvtr++, othusn++) {
    if (oadvtr->advrroom == advptr->advrroom) {
      if (sameas(stg, oadvtr->tempnam)) {
        return (1);
      }
    }
  }
  return (0);
}

/*
Is a player of that character name (+0x1E) anywhere in the game?  The
record is left in oadvtr, the second player pointer.  Returns 1 if
found.  Players with no room (-1) are not counted.
*/
/* Look up a player by name. */
int find_player_by_name(char* stg) /*   the name typed                     */
{
  for (oadvtr = advarr, othusn = 0; othusn < nterms; oadvtr++, othusn++) {
    if (oadvtr->advrroom != -1 && sameas(stg, oadvtr->secnam)) {
      return (1);
    }
  }
  return (0);
}

/*
Does the player in oadvtr carry that item?  Looks through his first
list of carried items (count nploots, items from gploots), with lootno as
the counter.  Nothing calls it.
*/
/* Check the target inventory for the specified item. */
STATIC int target_carries_item(struct loot* itum) /*   the item */
{
  for (lootno = 0; lootno < oadvtr->nploots; lootno++) {
    if (oadvtr->gploots[lootno] == itum) {
      return (1);
    }
  }
  return (0);
}

/*
Finds an item in a player's pack (the first list, nploots) by name.
Returns the item, or NULL.
*/
/* Look up an item in the pack. */
STATIC struct loot* find_item_in_pack(struct advent* plr, /*   the player */
                                      char* stg)          /*   the name typed          */
{
  for (lootno = 0; lootno < plr->nploots; lootno++) {
    if (sameas(stg, plr->gploots[lootno]->name)) {
      return (plr->gploots[lootno]);
    }
  }
  return (NULL);
}

/*
Finds an item in the pack of the current player by name.
*/
/* Look up an item in the active character's pack. */
struct loot* find_item_in_my_pack(char* stg) /*   the name typed */
{
  return (find_item_in_pack(advptr, stg));
}

/*
Finds an item in a player's second list (count nlocker, items from +0x11E,
the locker) by name.  Returns the item, or NULL.
*/
/* Look up an item in the locker. */
STATIC struct loot* find_item_in_locker(struct advent* plr, /*   the player */
                                        char* stg) /*   the name typed */
{
  for (lootno = 0; lootno < plr->nlocker; lootno++) {
    if (sameas(stg, plr->locker[lootno]->name)) {
      return (plr->locker[lootno]);
    }
  }
  return (NULL);
}

/*
Finds an item in the second list of the current player by name.
Nothing calls it.
*/
/* Look up an item in the active character's locker. */
struct loot* find_item_in_my_locker(char* stg) /*   the name typed */
{
  return (find_item_in_locker(advptr, stg));
}

/*
Finds an item lying in a room by name.  Returns the item, or NULL.
*/
/* Look up an item in the room. */
STATIC struct loot* find_item_in_room(struct advrroom* room, /*   the room */
                                      char* stg) /*   the name typed */
{
  for (lootno = 0; lootno < room->nlloots; lootno++) {
    if (sameas(stg, room->locloots[lootno]->name)) {
      return (room->locloots[lootno]);
    }
  }
  return (NULL);
}

/*
Finds a monster standing in a room by name.  Returns the monster, or NULL.
*/
/* Look up a monster in the room. */
STATIC struct creep* find_monster_in_room(
    struct advrroom* room, /*   the room                           */
    char* stg)             /*   the name typed                     */
{
  for (crpno = 0; crpno < room->nlcrps; crpno++) {
    if (sameas(stg, room->loccrps[crpno]->name)) {
      return (room->loccrps[crpno]);
    }
  }
  return (NULL);
}

/*
A second copy of the monster finder above, the same code word for word.
*/
/* Look up a monster in the room using the alternate search. */
STATIC struct creep* find_monster_in_room_2(
    struct advrroom* room, /*   the room                           */
    char* stg)             /*   the name typed                     */
{
  for (crpno = 0; crpno < room->nlcrps; crpno++) {
    if (sameas(stg, room->loccrps[crpno]->name)) {
      return (room->loccrps[crpno]);
    }
  }
  return (NULL);
}

/*
Finds an item lying in the current room by name.  Nothing calls it.
*/
/* Look up an item here. */
struct loot* find_item_here(char* stg) /*   the name typed */
{
  return (find_item_in_room(advlptr, stg));
}

/*
Finds a monster in the current room by name.
*/
/* Look up a monster here. */
struct creep* find_monster_here(char* stg) /*   the name typed */
{
  return (find_monster_in_room(advlptr, stg));
}

/*
Finds a monster in the current room by name, through the second copy of
the finder.  Nothing calls it.
*/
/* Look up a monster here using the alternate search. */
struct creep* find_monster_here_2(char* stg) /*   the name typed */
{
  return (find_monster_in_room_2(advlptr, stg));
}

/*
Takes an item out of a player's pack (the first list): the last item
moves into the gap, with its value (lootval).
*/
/* Remove an entry from pack item slots. */
STATIC void remove_pack_item(
    struct advent* plr, /*   the player                         */
    int lootino)        /*   the number of the item in the pack */
{
  if (--(plr->nploots) != lootino) {
    plr->gploots[lootino] = plr->gploots[plr->nploots];
    plr->lootval[lootino] = plr->lootval[plr->nploots];
  }
}

/*
Takes an item out of the first list of the current player.  The item
routines call it to use up the item they were given (lootno).
*/
/* Remove an entry from the active player pack item slots. */
void remove_my_pack_item(int lootino) /*   the number of the item in the pack */
{
  remove_pack_item(advptr, lootino);
}

/*
Takes an item out of a player's second list (nlocker): the last item
moves into the gap, with its value (lockval).
*/
/* Remove an entry from locker item slots. */
STATIC void remove_locker_item(
    struct advent* plr, /*   the player                         */
    int lootino)        /*   the number of the item in the list */
{
  if (--(plr->nlocker) != lootino) {
    plr->locker[lootino] = plr->locker[plr->nlocker];
    plr->lockval[lootino] = plr->lockval[plr->nlocker];
  }
}

/*
Takes an item out of the second list of the current player.  Nothing
calls it.
*/
/* Remove an entry from the active player locker item slots. */
void remove_my_locker_item(
    int lootino) /*   the number of the item in the list */
{
  remove_locker_item(advptr, lootino);
}

/*
Takes an item out of a room: the last item moves into the gap.
*/
/* Remove an entry from room item slots. */
STATIC void remove_room_item(
    struct advrroom* room, /*   the room                           */
    int lootino)           /*   the number of the item in the room */
{
  room->nlloots -= 1;
  if (room->nlloots != lootino) {
    room->locloots[lootino] = room->locloots[room->nlloots];
  }
}

/*
Takes a monster out of a room: the last monster moves into the gap.
*/
/* Remove an entry from room monster slots. */
STATIC void remove_room_monster(
    struct advrroom* room, /*   the room                           */
    int crpino)            /*   the number of the monster in it    */
{
  room->nlcrps -= 1;
  if (room->nlcrps != crpino) {
    room->loccrps[crpino] = room->loccrps[room->nlcrps];
  }
}

/*
Takes an item out of the current room.
*/
/* Remove an entry from the current room item slots. */
void remove_current_room_item(
    int lootino) /*   the number of the item in the room */
{
  remove_room_item(advlptr, lootino);
}

/*
Takes a monster out of the current room.
*/
/* Remove an entry from the current room monster slots. */
void remove_current_room_monster(
    int crpino) /*   the number of the monster in it    */
{
  remove_room_monster(advlptr, crpino);
}

/*
Puts an item into a player's pack (the first list) with the value kept
for it.
*/
/* Add an entry to pack item slots. */
STATIC void put_pack_item(struct advent* plr, /*   the player */
                          struct loot* itum,  /*   the item  */
                          int value) /*   the value kept for the item        */
{
  plr->lootval[plr->nploots] = value;
  plr->gploots[(plr->nploots)++] = itum;
}

/*
Puts an item into the pack of the current player.
*/
/* Add an entry to the active player pack item slots. */
void put_my_pack_item(struct loot* itum, /*   the item */
                      int value) /*   the value kept for the item        */
{
  put_pack_item(advptr, itum, value);
}

/*
Puts an item into a player's second list with the value kept for it.
*/
/* Add an entry to locker item slots. */
STATIC void put_locker_item(struct advent* plr, /*   the player */
                            struct loot* itum,  /*   the item  */
                            int value) /*   the value kept for the item */
{
  plr->lockval[plr->nlocker] = value;
  plr->locker[(plr->nlocker)++] = itum;
}

/*
Puts an item into the second list of the current player.  Nothing calls
it.
*/
/* Add an entry to the active player locker item slots. */
void put_my_locker_item(struct loot* itum, /*   the item */
                        int value) /*   the value kept for the item        */
{
  put_locker_item(advptr, itum, value);
}

/*
Puts an item into a room.
*/
/* Add an entry to room item slots. */
void put_room_item(struct advrroom* room, /*   the room */
                   struct loot* itum) /*   the item                           */
{
  room->locloots[(room->nlloots)++] = itum;
}

/*
Puts a monster into a room.
*/
/* Add an entry to room monster slots. */
void put_room_monster(struct advrroom* room, /*   the room */
                      struct creep* crp)     /*   the monster     */
{
  room->loccrps[(room->nlcrps)++] = crp;
}

/*
Puts an item into the current room.
*/
/* Add an entry to the current room item slots. */
void put_current_room_item(struct loot* itum) /*   the item */
{
  put_room_item(advlptr, itum);
}

/*
Puts a monster into the current room.  Nothing calls it.
*/
/* Add an entry to the current room monster slots. */
STATIC void put_current_room_monster(struct creep* crp) /*   the monster */
{
  put_room_monster(advlptr, crp);
}

/*
The default room routine, named by 618 of the 651 rooms of the room
table: does nothing and answers 1.
*/
/* Supply the default behavior for rooms without a special handler. */
int default_room_routine(void) { return (1); }

/*
Sends what is in the output buffer to every other player in the current
player's room, then clears it.
*/
/* Send the message to everyone else in the current room. */
void send_to_my_room_others(void) {
  int i, room;
  struct advent* extrgp;  /* additional gold */

  room = advptr->advrroom;
  if (room != -1) {
    for (extrgp = advarr, i = 0; i < nterms; extrgp++, i++) {
      if (i != usrnum && extrgp->advrroom == room) {
        outprf(i);
      }
    }
  }
  clrprf();
}

/*
Tells the others in the room "<name> is <text>" (the name at +0x5A), the
text taking the player's sex word (4:0000).
*/
/* Broadcast the room message with the possessive pronoun. */
void tell_room_is_his_her(char* stg) /*   the text, with a %s for the sex    */
{
  prf("\r%s is %s\r", advptr->tempnam,
      spr(stg, word_her_or_his((char*)advptr)));
  send_to_my_room_others();
}

/*
The same with the other sex word (4:0028).  Nothing calls it.
*/
/* Broadcast the room message with the object pronoun. */
STATIC void tell_room_is_him_her(
    char* stg) /*   the text, with a %s for the sex    */
{
  prf("\r%s is %s\r", advptr->tempnam,
      spr(stg, word_her_or_him((char*)advptr)));
  send_to_my_room_others();
}

/*
Sends what is in the output buffer to every player in a room, then
clears it.
*/
/* Deliver a message to occupants of the specified room. */
void send_to_room(int room) /*   the room                           */
{
  int a;
  struct advent* extrgp;  /* additional gold */

  for (extrgp = advarr, a = 0; a < nterms; extrgp++, a++) {
    if (extrgp->advrroom == room) {
      outprf(a);
    }
  }
  clrprf();
}

/*
Shows a message to the current player.  Nothing calls it.
*/
/* Send the selected catalog message to one player. */
STATIC void tell_player_message(int sendit) /*   the message number */
{
  prfmsg(sendit);
  outprf(usrnum);
}

/*
Sends the output buffer to the players in the rooms next to the current
one, north, south, east and west, when they are not the player's own
room.
*/
/* Relay the message to adjacent rooms. */
void send_to_next_rooms(void) {
  if (advlptr->north != -1 && advlptr->north != advptr->advrroom) {
    send_to_room(advlptr->north);
  }
  if (advlptr->south != -1 && advlptr->south != advptr->advrroom) {
    send_to_room(advlptr->south);
  }
  if (advlptr->east != -1 && advlptr->east != advptr->advrroom) {
    send_to_room(advlptr->east);
  }
  if (advlptr->west != -1 && advlptr->west != advptr->advrroom) {
    send_to_room(advlptr->west);
  }
  clrprf();
}

/*
The wear command.  The word after the command names an item in the
player's pack.  Nothing named, a god (class 6) and a dead player (the
word ghost is 1) are refused.  Then the item is put on, each kind in
its own place:
 - a ring or magic item (flag bit 0x20) goes into one of the slots at
   neck (items 47, 48, 50 and 59), bracelet (items 49 and 54) or helm
   (items 34 and 89); a player of class 8 may wear only the items 47, 48,
   50, 59 and 49 of these (the first part of the ladder, which repeats
   their bodies);
 - the cloaks 72 to 76 go into the slot at cloak, the gloves 25 and 69
   into the glove slot (glove) and set the blow dice (maxhit);
 - the armours 26 to 31, 84 and 88 are put on only by a player wearing
   no armour (armor is 1); each lowers the armour class (AC), and
   the items 30, 31, 84 and 88 are refused in the demo version (the flag
   is_registered is 0), the four demo-flag tests of this routine.
Anything else gets the text NOWERT.
*/
/* Handle the wear command. */
void wear_command(void) {
  drop_article_words();
  setmbk(vmb);
  if (margc == 1) {
    /* nothing named (sic: no outprf) */
    prfmsg(DOHUH);
  } else if ((lootptr = find_item_in_my_pack(margv[1])) == NULL) {
    tell_dont_have_one();
  }
  /* a god may not wear anything */
  else if (advptr->class == 6) {
    prfmsg(NOARMG);
    outprf(usrnum);
  }
  /* nor a dead player */
  else if (advptr->ghost == 1) {
    prfmsg(NOCDED);
    outprf(usrnum);
  }
  /* a class 8 player may wear only some of the rings and the like */
  else if ((lootptr->flags & 0x20) && advptr->class == 8) {
    if (lootptr == &loots[47]) {
      if (advptr->neck == 0) {
        /* the ring slot (neck) takes this ring's number */
        advptr->neck = 1;
        advptr->neckdes = lootptr->lootdes;
        prfmsg(TINGLE);
        outprf(usrnum);
        advptr->AC += (-2);
      } else {
        prfmsg(SOMNECK);
        outprf(usrnum);
      }
    } else if (lootptr == &loots[48]) {
      if (advptr->neck == 0) {
        /* the ring slot (neck) takes this ring's number */
        advptr->neck = 2;
        advptr->neckdes = lootptr->lootdes;
        prfmsg(LHEADD);
        outprf(usrnum);
        advptr->feather = 1;
      } else {
        prfmsg(SOMNECK);
        outprf(usrnum);
      }
    } else if (lootptr == &loots[50]) {
      if (advptr->neck == 0) {
        /* the ring slot (neck) takes this ring's number */
        advptr->neck = 3;
        advptr->neckdes = lootptr->lootdes;
        prfmsg(BIGMUS);
        outprf(usrnum);
        advptr->str++;
      } else {
        prfmsg(SOMNECK);
        outprf(usrnum);
      }
    } else if (lootptr == &loots[59]) {
      if (advptr->neck == 0) {
        /* the ring slot (neck) takes this ring's number */
        advptr->neck = 4;
        advptr->neckdes = lootptr->lootdes;
        prfmsg(ITCHSC);
        outprf(usrnum);
        advptr->iq += 2;
      } else {
        prfmsg(SOMNECK);
        outprf(usrnum);
      }
    } else if (lootptr == &loots[49]) {
      if (advptr->bracelet == 0) {
        /* the slot at bracelet takes this item's number */
        advptr->bracelet = 2;
        advptr->bracedes = lootptr->lootdes;
        prfmsg(TINGLE);
        outprf(usrnum);
        advptr->AC += (-4);
      } else {
        prfmsg(SOMARMS);
        outprf(usrnum);
      }
    } else {
      prfmsg(NOWERT);
      outprf(usrnum);
    }
  }
  /* the item in the second slot at helm */
  /* an item for the slot at helm */
  else if (lootptr == &loots[34] && advptr->helm == 0) {
    /* the slot at helm takes this item's number */
    advptr->helm = 1;
    advptr->AC += (-2);
    advptr->helmdes = lootptr->lootdes;
    prfmsg(WERHEL);
    outprf(usrnum);
  } else if (lootptr == &loots[47]) {
    if (advptr->neck == 0) {
      /* the ring slot (neck) takes this ring's number */
      advptr->neck = 1;
      advptr->neckdes = lootptr->lootdes;
      prfmsg(TINGLE);
      outprf(usrnum);
      advptr->AC += (-2);
    } else {
      prfmsg(SOMNECK);
      outprf(usrnum);
    }
  } else if (lootptr == &loots[48]) {
    if (advptr->neck == 0) {
      /* the ring slot (neck) takes this ring's number */
      advptr->neck = 2;
      advptr->neckdes = lootptr->lootdes;
      prfmsg(LHEADD);
      outprf(usrnum);
      advptr->feather = 1;
    } else {
      prfmsg(SOMNECK);
      outprf(usrnum);
    }
  } else if (lootptr == &loots[50]) {
    if (advptr->neck == 0) {
      /* the ring slot (neck) takes this ring's number */
      advptr->neck = 3;
      advptr->neckdes = lootptr->lootdes;
      prfmsg(BIGMUS);
      outprf(usrnum);
      advptr->str++;
    } else {
      prfmsg(SOMNECK);
      outprf(usrnum);
    }
  } else if (lootptr == &loots[59]) {
    if (advptr->neck == 0) {
      /* the ring slot (neck) takes this ring's number */
      advptr->neck = 4;
      advptr->neckdes = lootptr->lootdes;
      prfmsg(ITCHSC);
      outprf(usrnum);
      advptr->iq += 2;
    } else {
      prfmsg(SOMNECK);
      outprf(usrnum);
    }
  } else if (lootptr == &loots[49]) {
    if (advptr->bracelet == 0) {
      /* the slot at bracelet takes this item's number */
      advptr->bracelet = 2;
      advptr->bracedes = lootptr->lootdes;
      prfmsg(TINGLE);
      outprf(usrnum);
      advptr->AC += (-4);
    } else {
      prfmsg(SOMARMS);
      outprf(usrnum);
    }
  }
  /* a second item for the slot at helm */
  else if (lootptr == &loots[89] && advptr->helm == 0) {
    /* the slot at helm takes this item's number */
    advptr->helm = 2;
    advptr->AC += (-2);
    advptr->helmdes = lootptr->lootdes;
    prfmsg(ITCHEYE);
    outprf(usrnum);
  }
  /* the first cloak: the slot cloak set to 1 */
  else if (lootptr == &loots[72] && advptr->cloak == 0) {
    /* the cloak slot (cloak) takes this cloak's number */
    advptr->cloak = 1;
    advptr->AC += (-3);
    advptr->cloakdes = lootptr->lootdes;
    prfmsg(WERROB, cloak_names[advptr->cloak]);
    prfmsg(TINGLE);
    outprf(usrnum);
  }
  /* a cloak: the slot cloak set to 2 */
  else if (lootptr == &loots[73] && advptr->cloak == 0) {
    /* the cloak slot (cloak) takes this cloak's number */
    advptr->cloak = 2;
    advptr->AC += (-3);
    advptr->cloakdes = lootptr->lootdes;
    prfmsg(WERROB, cloak_names[advptr->cloak]);
    outprf(usrnum);
  }
  /* a cloak: the slot cloak set to 3 */
  else if (lootptr == &loots[74] && advptr->cloak == 0) {
    /* the cloak slot (cloak) takes this cloak's number */
    advptr->cloak = 3;
    advptr->AC += (-3);
    advptr->cloakdes = lootptr->lootdes;
    prfmsg(WERROB, cloak_names[advptr->cloak]);
    outprf(usrnum);
  }
  /* a cloak: the slot cloak set to 4 */
  else if (lootptr == &loots[75] && advptr->cloak == 0) {
    /* the cloak slot (cloak) takes this cloak's number */
    advptr->cloak = 4;
    advptr->AC += (-3);
    advptr->cloakdes = lootptr->lootdes;
    prfmsg(WERROB, cloak_names[advptr->cloak]);
    outprf(usrnum);
  }
  /* a cloak: the slot cloak set to 5 */
  else if (lootptr == &loots[76] && advptr->cloak == 0) {
    /* the cloak slot (cloak) takes this cloak's number */
    advptr->cloak = 5;
    advptr->AC += (-3);
    advptr->cloakdes = lootptr->lootdes;
    prfmsg(WERROB, cloak_names[advptr->cloak]);
    outprf(usrnum);
  }
  /* the first gloves: the blow dice (maxhit) become 10 */
  else if (lootptr == &loots[25] && advptr->glove == 0) {
    /* the glove slot (glove) takes this pair's number */
    advptr->glove = 1;
    advptr->maxhit = 10;
    advptr->glovedes = lootptr->lootdes;
    prfmsg(WERROB, glove_names[advptr->glove]);
    outprf(usrnum);
  }
  /* the second gloves: the blow dice (maxhit) become 30 */
  else if (lootptr == &loots[69] && advptr->glove == 0) {
    /* the glove slot (glove) takes this pair's number */
    advptr->glove = 2;
    advptr->maxhit = 30;
    advptr->glovedes = lootptr->lootdes;
    prfmsg(WERROB, glove_names[advptr->glove]);
    outprf(usrnum);
  }
  /* an item for the slot at bracelet */
  else if (lootptr == &loots[54] && advptr->bracelet == 0) {
    /* the slot at bracelet takes this item's number */
    advptr->bracelet = 1;
    advptr->AC += (-2);
    advptr->bracedes = lootptr->lootdes;
    prfmsg(WERBRA);
    outprf(usrnum);
  }
  /* armour 2, the armour class (AC) down 1 */
  else if (lootptr == &loots[26] && advptr->armor == 1) {
    /* the armour index (armor) changes from 1 */
    advptr->armor = 2;
    advptr->AC += (-1);
    advptr->armordes = lootptr->lootdes;
    prfmsg(WEREM, armours[advptr->armor]);
    outprf(usrnum);
  }
  /* armour 3, the armour class down 2 */
  else if (lootptr == &loots[27] && advptr->armor == 1) {
    /* the armour index (armor) changes from 1 */
    advptr->armor = 3;
    advptr->AC += (-2);
    advptr->armordes = lootptr->lootdes;
    prfmsg(WEREM, armours[advptr->armor]);
    outprf(usrnum);
  }
  /* armour 4, the armour class down 3 */
  else if (lootptr == &loots[28] && advptr->armor == 1) {
    /* the armour index (armor) changes from 1 */
    advptr->armor = 4;
    advptr->AC += (-3);
    advptr->armordes = lootptr->lootdes;
    prfmsg(WEREM, armours[advptr->armor]);
    outprf(usrnum);
  }
  /* armour 5, the armour class down 4 */
  else if (lootptr == &loots[29] && advptr->armor == 1) {
    /* the armour index (armor) changes from 1 */
    advptr->armor = 5;
    advptr->AC += (-4);
    advptr->armordes = lootptr->lootdes;
    prfmsg(WEREM, armours[advptr->armor]);
    outprf(usrnum);
  }
  /* armour 6, down 5: not in the demo version */
  else if (lootptr == &loots[30] && advptr->armor == 1) {
    if (is_registered == 0) {
      prf("Sorry, but you can't wear this in the demo version.\r");
      outprf(usrnum);
    } else {
      /* the armour index (armor) changes from 1 */
      advptr->armor = 6;
      advptr->AC += (-5);
      advptr->armordes = lootptr->lootdes;
      prfmsg(WEREM, armours[advptr->armor]);
      outprf(usrnum);
    }
  }
  /* armour 7, down 6: not in the demo version */
  else if (lootptr == &loots[31] && advptr->armor == 1) {
    if (is_registered == 0) {
      prf("Sorry, but you can't wear this in the demo version.\r");
      outprf(usrnum);
    } else {
      /* the armour index (armor) changes from 1 */
      advptr->armor = 7;
      advptr->AC += (-6);
      advptr->armordes = lootptr->lootdes;
      prfmsg(WEREM, armours[advptr->armor]);
      outprf(usrnum);
    }
  }
  /* armour 8, down 7: not in the demo version */
  else if (lootptr == &loots[84] && advptr->armor == 1) {
    if (is_registered == 0) {
      prf("Sorry, but you can't wear this in the demo version.\r");
      outprf(usrnum);
    } else {
      /* the armour index (armor) changes from 1 */
      advptr->armor = 8;
      advptr->AC += (-7);
      advptr->armordes = lootptr->lootdes;
      prfmsg(WEREM, armours[advptr->armor]);
      outprf(usrnum);
    }
  }
  /* armour 10, down 10: not in the demo version */
  else if (lootptr == &loots[88] && advptr->armor == 1) {
    if (is_registered == 0) {
      prf("Sorry, but you can't wear this in the demo version.\r");
      outprf(usrnum);
    } else {
      /* the armour index (armor) changes from 1 */
      advptr->armor = 10;
      advptr->AC += (-10);
      advptr->armordes = lootptr->lootdes;
      prfmsg(WEREM, armours[advptr->armor]);
      outprf(usrnum);
    }
  } else {
    prfmsg(NOWERT);
    outprf(usrnum);
  }
}

/*
2:2596  What happens to a player whose hit points ran out.  His hit point
maximum falls by 1 to 3 (never to 0), he is healed to that maximum, and one
ability and the constitution are reduced (the ability is picked by a die of
6; 5 and 6 both take the charisma).  An ability under 3 leaves him dead (a
ghost, 2:311C) and the others in the room are told so.  Otherwise he is saved
and the others are told; with a constitution under 14 he also loses his
pack, his gold and what he wore.  A saved player reappears in room 18,
confused, and is told so.
*/
/* Resolve death or revival for the active character. */
void revive_or_ghost_player(struct advent* plr) /*   the player who is dead */
{
  int a = throw_dice(1, 6); /* which ability is lost                */
  int c = throw_dice(1, 3); /* the hit points lost                  */
  char handel[16];          /* the name of the player               */

  setmbk(vmb);
  if (advptr->hitpts <= 0) {
    strcpy(handel, advptr->secnam);
    advptr->monnum = 0;
    /* the hit point maximum falls by 1 to 3, but not to 0 */
    advptr->hitmax -= c;
    if (advptr->hitmax <= 0) {
      advptr->hitmax = 1;
    }
    halve_player_skill_totals(); /* the skill experience is halved */
    advptr->queststep = 0;
    advptr->questgive = 0;
    advptr->monnum = 0;
    advptr->hitpts = advptr->hitmax;
    /* the timers of the spells run out */
    advptr->armtmr = 0;
    advptr->strtmr = 0;
    advptr->stuntmr = 0;
    advptr->sleeptmr = 0;
    advptr->poison = 0;
    advptr->minhit = 0;
    advptr->maxhit = 0;
    advptr->food = 60; /* the food level, food */
    advptr->resting = 0;
    strcpy(advptr->tempnam, advptr->secnam);
    if (a == 1) {
      /* the loss is the strength, str */
      advptr->str -= 1;
      advptr->con -= 2;
      if (advptr->str < 3 || advptr->dex < 3 || advptr->iq < 3 ||
          advptr->wis < 3 || advptr->con < 3 || advptr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_player_ghost();
        prfmsg(HDYFD, handel);
        send_to_others_in_room(plr);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_others_in_room(plr);
        if (advptr->con < 14) {
          /* pack, gold and clothes are lost */
          advptr->reflect = 0;
          advptr->nploots = 0;
          advptr->unk_0x1F8 = 0;
          advptr->wepcnt = 0;
          advptr->wepkind = 0;
          advptr->gold = 0;
          advptr->weapon = 0;
          advptr->armor = 1;
          advptr->shield = 0;
          advptr->glove = 0;
          advptr->bracelet = 0;
          advptr->neck = 0;
          advptr->weight = 0;
          if (advptr->class != 8) {
            advptr->AC = 10;
          }
          advptr->torch = 0;
          advptr->lantern = 0;
        }
        enter_room_dark_by_class(18, advptr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(advptr->station);
      }
    } else if (a == 2) {
      /* the loss is the dexterity, dex */
      advptr->dex -= 1;
      advptr->con -= 2;
      if (advptr->str < 3 || advptr->dex < 3 || advptr->iq < 3 ||
          advptr->wis < 3 || advptr->con < 3 || advptr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_player_ghost();
        prfmsg(HDYFD, handel);
        send_to_others_in_room(plr);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_others_in_room(plr);
        if (advptr->con < 14) {
          /* pack, gold and clothes are lost */
          advptr->reflect = 0;
          advptr->nploots = 0;
          advptr->unk_0x1F8 = 0;
          advptr->wepcnt = 0;
          advptr->wepkind = 0;
          advptr->gold = 0;
          advptr->weapon = 0;
          advptr->armor = 1;
          advptr->shield = 0;
          advptr->glove = 0;
          advptr->bracelet = 0;
          advptr->neck = 0;
          advptr->weight = 0;
          if (advptr->class != 8) {
            advptr->AC = 10;
          }
          advptr->torch = 0;
          advptr->lantern = 0;
        }
        enter_room_dark_by_class(18, advptr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(advptr->station);
      }
    } else if (a == 3) {
      /* the loss is the intelligence, iq */
      advptr->iq -= 1;
      advptr->con -= 2;
      if (advptr->str < 3 || advptr->dex < 3 || advptr->iq < 3 ||
          advptr->wis < 3 || advptr->con < 3 || advptr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_player_ghost();
        prfmsg(HDYFD, handel);
        send_to_others_in_room(plr);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_others_in_room(plr);
        if (advptr->con < 14) {
          /* pack, gold and clothes are lost */
          advptr->reflect = 0;
          advptr->nploots = 0;
          advptr->unk_0x1F8 = 0;
          advptr->wepcnt = 0;
          advptr->wepkind = 0;
          advptr->gold = 0;
          advptr->weapon = 0;
          advptr->armor = 1;
          advptr->shield = 0;
          advptr->glove = 0;
          advptr->bracelet = 0;
          advptr->neck = 0;
          advptr->weight = 0;
          if (advptr->class != 8) {
            advptr->AC = 10;
          }
          advptr->torch = 0;
          advptr->lantern = 0;
        }
        enter_room_dark_by_class(18, advptr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(advptr->station);
      }
    } else if (a == 4) {
      /* the loss is the wisdom, wis */
      advptr->wis -= 1;
      advptr->con -= 2;
      if (advptr->str < 3 || advptr->dex < 3 || advptr->iq < 3 ||
          advptr->wis < 3 || advptr->con < 3 || advptr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_player_ghost();
        prfmsg(HDYFD, handel);
        send_to_others_in_room(plr);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_others_in_room(plr);
        if (advptr->con < 14) {
          /* pack, gold and clothes are lost */
          advptr->reflect = 0;
          advptr->nploots = 0;
          advptr->unk_0x1F8 = 0;
          advptr->wepcnt = 0;
          advptr->wepkind = 0;
          advptr->gold = 0;
          advptr->weapon = 0;
          advptr->armor = 1;
          advptr->shield = 0;
          advptr->glove = 0;
          advptr->bracelet = 0;
          advptr->neck = 0;
          advptr->weight = 0;
          if (advptr->class != 8) {
            advptr->AC = 10;
          }
          advptr->torch = 0;
          advptr->lantern = 0;
        }
        enter_room_dark_by_class(18, advptr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(advptr->station);
      }
    } else {
      /* the loss is the charisma, cha */
      advptr->cha -= 1;
      advptr->con -= 2;
      if (advptr->str < 3 || advptr->dex < 3 || advptr->iq < 3 ||
          advptr->wis < 3 || advptr->con < 3 || advptr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_player_ghost();
        prfmsg(HDYFD, handel);
        send_to_others_in_room(plr);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_others_in_room(plr);
        if (advptr->con < 14) {
          /* pack, gold and clothes are lost */
          advptr->reflect = 0;
          advptr->nploots = 0;
          advptr->unk_0x1F8 = 0;
          advptr->wepcnt = 0;
          advptr->wepkind = 0;
          advptr->gold = 0;
          advptr->weapon = 0;
          advptr->armor = 1;
          advptr->shield = 0;
          advptr->glove = 0;
          advptr->bracelet = 0;
          advptr->neck = 0;
          advptr->weight = 0;
          if (advptr->class != 8) {
            advptr->AC = 10;
          }
          advptr->torch = 0;
          advptr->lantern = 0;
        }
        enter_room_dark_by_class(18, advptr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(advptr->station);
      }
    }
  }
}

/*
2:311C  The current player is dead: he is told, he becomes a ghost (the word
at ghost is 1) and the words at stone and blind are cleared.
*/
/* Turn the current character into a ghost. */
void make_player_ghost(void) {
  setmbk(vmb);
  prfmsg(UISDED);
  outprf(advptr->station);
  advptr->ghost = 1;
  advptr->stone = 0;
  advptr->blind = 0;
}

/*
2:318A  The second player is dead: the same as 2:311C for the target of a
blow or spell (oadvtr).  Nothing calls it.
*/
/* Turn the targeted character into a ghost. */
STATIC void make_target_ghost(void) {
  setmbk(vmb);
  prfmsg(UISDED);
  outprf(oadvtr->station);
  oadvtr->ghost = 1;
  oadvtr->stone = 0;
  oadvtr->blind = 0;
}

/*
2:31F8  What happens to the second player (the target of a blow or spell,
oadvtr) when his hit points ran out: the same as 2:2596 for the
current player, with the skill experience halved in line and the other
players of his room told by 2:1870.  His hit point maximum falls by 1 to 3
(never to 0), he is healed to that maximum, and one ability and the
constitution are reduced (the ability is picked by a die of 6; 5 and 6 both
take the charisma).  An ability under 3 leaves him dead (a ghost, 2:318A).
Otherwise he is saved; with a constitution under 14 he also loses his pack,
his gold and what he wore.  A saved player reappears in room 18, confused.
Nothing calls it.
*/
/* Resolve death or revival for the target. */
void revive_or_ghost_target(void) {
  int a = throw_dice(1, 6); /* which ability is lost                */
  int c = throw_dice(1, 3); /* the hit points lost                  */
  char handel[16];          /* the name of the player               */

  setmbk(vmb);
  if (oadvtr->hitpts <= 0) {
    strcpy(handel, oadvtr->secnam);
    oadvtr->monnum = 0;
    /* the hit point maximum falls by 1 to 3, but not to 0 */
    oadvtr->hitmax -= c;
    if (oadvtr->hitmax <= 0) {
      oadvtr->hitmax = 1;
    }
    oadvtr->queststep = 0;
    oadvtr->questgive = 0;
    oadvtr->monnum = 0;
    oadvtr->hitpts = oadvtr->hitmax;
    /* the timers of the spells run out */
    oadvtr->armtmr = 0;
    oadvtr->strtmr = 0;
    oadvtr->stuntmr = 0;
    oadvtr->sleeptmr = 0;
    oadvtr->poison = 0;
    oadvtr->minhit = 0;
    oadvtr->maxhit = 0;
    oadvtr->food = 60; /* the food level, food */
    oadvtr->resting = 0;
    /* the skill experience is halved */
    if (oadvtr->fight_rank > 1) {
      oadvtr->fight_exp /= 2;
    }
    if (oadvtr->thief_rank > 1) {
      oadvtr->thief_exp /= 2;
    }
    if (oadvtr->wizard_rank > 1) {
      oadvtr->wizard_exp /= 2;
    }
    if (oadvtr->martial_rank > 1) {
      oadvtr->martial_exp /= 2;
    }
    if (oadvtr->archery_rank > 1) {
      oadvtr->archery_exp /= 2;
    }
    if (oadvtr->priest_rank > 1) {
      oadvtr->priest_exp /= 2;
    }
    strcpy(oadvtr->tempnam, oadvtr->secnam);
    if (a == 1) {
      /* the loss is the strength, str */
      oadvtr->str -= 1;
      oadvtr->con -= 2;
      if (oadvtr->str < 3 || oadvtr->dex < 3 || oadvtr->iq < 3 ||
          oadvtr->wis < 3 || oadvtr->con < 3 || oadvtr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_target_ghost();
        prfmsg(HDYFD, handel);
        send_to_room(oadvtr->advrroom);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_room(oadvtr->advrroom);
        if (oadvtr->con < 14) {
          /* pack, gold and clothes are lost */
          oadvtr->reflect = 0;
          oadvtr->nploots = 0;
          oadvtr->unk_0x1F8 = 0;
          oadvtr->wepcnt = 0;
          oadvtr->wepkind = 0;
          oadvtr->gold = 0;
          oadvtr->weapon = 0;
          oadvtr->armor = 1;
          oadvtr->shield = 0;
          oadvtr->glove = 0;
          oadvtr->bracelet = 0;
          oadvtr->neck = 0;
          oadvtr->weight = 0;
          if (oadvtr->class != 8) {
            oadvtr->AC = 10;
          }
          oadvtr->torch = 0;
          oadvtr->lantern = 0;
        }
        enter_room_dark_by_class(18, oadvtr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(oadvtr->station);
      }
    } else if (a == 2) {
      /* the loss is the dexterity, dex */
      oadvtr->dex -= 1;
      oadvtr->con -= 2;
      if (oadvtr->str < 3 || oadvtr->dex < 3 || oadvtr->iq < 3 ||
          oadvtr->wis < 3 || oadvtr->con < 3 || oadvtr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_target_ghost();
        prfmsg(HDYFD, handel);
        send_to_room(oadvtr->advrroom);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_room(oadvtr->advrroom);
        if (oadvtr->con < 14) {
          /* pack, gold and clothes are lost */
          oadvtr->reflect = 0;
          oadvtr->nploots = 0;
          oadvtr->unk_0x1F8 = 0;
          oadvtr->wepcnt = 0;
          oadvtr->wepkind = 0;
          oadvtr->gold = 0;
          oadvtr->weapon = 0;
          oadvtr->armor = 1;
          oadvtr->shield = 0;
          oadvtr->glove = 0;
          oadvtr->bracelet = 0;
          oadvtr->neck = 0;
          oadvtr->weight = 0;
          if (oadvtr->class != 8) {
            oadvtr->AC = 10;
          }
          oadvtr->torch = 0;
          oadvtr->lantern = 0;
        }
        enter_room_dark_by_class(18, oadvtr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(oadvtr->station);
      }
    } else if (a == 3) {
      /* the loss is the intelligence, iq */
      oadvtr->iq -= 1;
      oadvtr->con -= 2;
      if (oadvtr->str < 3 || oadvtr->dex < 3 || oadvtr->iq < 3 ||
          oadvtr->wis < 3 || oadvtr->con < 3 || oadvtr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_target_ghost();
        prfmsg(HDYFD, handel);
        send_to_room(oadvtr->advrroom);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_room(oadvtr->advrroom);
        if (oadvtr->con < 14) {
          /* pack, gold and clothes are lost */
          oadvtr->reflect = 0;
          oadvtr->nploots = 0;
          oadvtr->unk_0x1F8 = 0;
          oadvtr->wepcnt = 0;
          oadvtr->wepkind = 0;
          oadvtr->gold = 0;
          oadvtr->weapon = 0;
          oadvtr->armor = 1;
          oadvtr->shield = 0;
          oadvtr->glove = 0;
          oadvtr->bracelet = 0;
          oadvtr->neck = 0;
          oadvtr->weight = 0;
          if (oadvtr->class != 8) {
            oadvtr->AC = 10;
          }
          oadvtr->torch = 0;
          oadvtr->lantern = 0;
        }
        enter_room_dark_by_class(18, oadvtr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(oadvtr->station);
      }
    } else if (a == 4) {
      /* the loss is the wisdom, wis */
      oadvtr->wis -= 1;
      oadvtr->con -= 2;
      if (oadvtr->str < 3 || oadvtr->dex < 3 || oadvtr->iq < 3 ||
          oadvtr->wis < 3 || oadvtr->con < 3 || oadvtr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_target_ghost();
        prfmsg(HDYFD, handel);
        send_to_room(oadvtr->advrroom);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_room(oadvtr->advrroom);
        if (oadvtr->con < 14) {
          /* pack, gold and clothes are lost */
          oadvtr->reflect = 0;
          oadvtr->nploots = 0;
          oadvtr->unk_0x1F8 = 0;
          oadvtr->wepcnt = 0;
          oadvtr->wepkind = 0;
          oadvtr->gold = 0;
          oadvtr->weapon = 0;
          oadvtr->armor = 1;
          oadvtr->shield = 0;
          oadvtr->glove = 0;
          oadvtr->bracelet = 0;
          oadvtr->neck = 0;
          oadvtr->weight = 0;
          if (oadvtr->class != 8) {
            oadvtr->AC = 10;
          }
          oadvtr->torch = 0;
          oadvtr->lantern = 0;
        }
        enter_room_dark_by_class(18, oadvtr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(oadvtr->station);
      }
    } else {
      /* the loss is the charisma, cha */
      oadvtr->cha -= 1;
      oadvtr->con -= 2;
      if (oadvtr->str < 3 || oadvtr->dex < 3 || oadvtr->iq < 3 ||
          oadvtr->wis < 3 || oadvtr->con < 3 || oadvtr->cha < 3) {
        /* an ability under 3: he stays dead */
        make_target_ghost();
        prfmsg(HDYFD, handel);
        send_to_room(oadvtr->advrroom);
        return;
      } else {
        /* saved: tell him and the others in the room */
        prfmsg(JUSDED, handel);
        send_to_room(oadvtr->advrroom);
        if (oadvtr->con < 14) {
          /* pack, gold and clothes are lost */
          oadvtr->reflect = 0;
          oadvtr->nploots = 0;
          oadvtr->unk_0x1F8 = 0;
          oadvtr->wepcnt = 0;
          oadvtr->wepkind = 0;
          oadvtr->gold = 0;
          oadvtr->weapon = 0;
          oadvtr->armor = 1;
          oadvtr->shield = 0;
          oadvtr->glove = 0;
          oadvtr->bracelet = 0;
          oadvtr->neck = 0;
          oadvtr->weight = 0;
          if (oadvtr->class != 8) {
            oadvtr->AC = 10;
          }
          oadvtr->torch = 0;
          oadvtr->lantern = 0;
        }
        enter_room_dark_by_class(18, oadvtr, "appeared, looking confused.");
        prfmsg(UDELSE);
        outprf(oadvtr->station);
      }
    }
  }
}

/*
2:3F2D  The skill experience of the current player is halved, for each
skill whose rank is above 1; then 2:668A runs.
*/
/* Halve player skill totals. */
STATIC void halve_player_skill_totals(void) {
  /* the fighting, thief, wizard, martial arts, archery, priest totals */
  if (advptr->fight_rank > 1) {
    advptr->fight_exp /= 2;
  }
  if (advptr->thief_rank > 1) {
    advptr->thief_exp /= 2;
  }
  if (advptr->wizard_rank > 1) {
    advptr->wizard_exp /= 2;
  }
  if (advptr->martial_rank > 1) {
    advptr->martial_exp /= 2;
  }
  if (advptr->archery_rank > 1) {
    advptr->archery_exp /= 2;
  }
  if (advptr->priest_rank > 1) {
    advptr->priest_exp /= 2;
  }
  set_all_skill_ranks();
}

/*
2:40CC  A player at damned equal to 5 is told that he is damned (message
802): his alignment (align) is set to 5 and the damned flag is cleared.
Nothing calls it.
*/
/* Notify the player of damnation. */
STATIC void tell_player_damned(void) {
  setmbk(vmb);
  if (advptr->damned == 5) {
    prfmsg(DAMNED);
    outprf(usrnum);
    /* the alignment is set to 5, the flag cleared */
    advptr->align = 5;
    advptr->damned = 0;
  }
}

/*
2:4138 The room is shown to a player again: the same as the room entry 2:0000
without the message to the others. The room is made the player's current one
(advrroom and pgproom) and its description is shown. A blind player (blind
above 0) only hears that he is blind, and one in the dark (the same test as
2:0000, made on the current player's room) only hears that it is dark. The
description text takes the marker characters M, P and $ (a blank for each that
does not apply); then come the monsters and the other players in the room, and
the player grows older by one.
*/
/* Display the room again. */
int show_room_again(int room, /*   the room to show                   */
                    struct advent* plr) /*   the player's record */
{
  char a = 'M';
  char b = 'P';
  char c = '$';
  char d = ' ';
  char e = ' ';
  char f = ' ';

  /* the player's room and the room he returns to */
  plr->advrroom = plr->pgproom = room;
  if (plr->blind > 0) {
    btuxmt(usrnum, "\f\rYou are blind.\r");
    return (0);
  }
  if (plr->night == 1 && plr->torch <= 0 && plr->lantern <= 0 &&
      plr->infratmr == 0 && plr->helm < 2 && advptr->advrroom > 38 &&
      advptr->advrroom != 500 && plr->class != 6) {
    btuxmt(usrnum, "\f\rIt is dark.\r");
    return (0);
  }
  if (other_player_in_room(plr)) {
    /* another player is here: the 'P' marker shows */
    if (advrrms[plr->advrroom].nlcrps > 0) {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* monster and items here */
        prfmsg(locrou[room].longlook, a, b, c);
      } else {
        setmbk(vlmb);
        /* a monster here, no items */
        prfmsg(locrou[room].longlook, a, b, d);
      }
    } else {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* items here, no monster */
        prfmsg(locrou[room].longlook, d, b, c);
      } else {
        setmbk(vlmb);
        /* nothing here */
        prfmsg(locrou[room].longlook, d, b, e);
      }
    }
    /* then the monsters and the other players in the room */
    setmbk(vmb);
    list_visible_monsters(room);
    list_other_players_in_room(plr);
    outprf(plr->station);
    advptr->agectr++;
    return (0);
  } else {
    /* nobody else is here: the 'P' marker is the blank */
    if (advrrms[plr->advrroom].nlcrps > 0) {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* monster and items here */
        prfmsg(locrou[room].longlook, a, d, c);
      } else {
        setmbk(vlmb);
        /* a monster here, no items */
        prfmsg(locrou[room].longlook, a, d, e);
      }
    } else {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* items here, no monster */
        prfmsg(locrou[room].longlook, d, e, c);
      } else {
        setmbk(vlmb);
        /* nothing here */
        prfmsg(locrou[room].longlook, d, e, f);
      }
    }
    /* then the monsters and the other players in the room */
    setmbk(vmb);
    list_visible_monsters(room);
    list_other_players_in_room(plr);
    outprf(plr->station);
    advptr->agectr++;
    return (0);
  }
}

/*
2:4419  The room is shown to a player again, the other form: the same as
2:4138 but with no test for the dark, and with the description of a room
chosen by the player's mood.  While the player's mood1 is 1 the text of
room 501 is shown instead of the room's own (and the blank markers become
stars); while mood2 is 1 the text of room 502 is shown (with tildes).
Nothing calls it.
*/
/* Display the room by mood. */
int show_room_by_mood(int room, /*   the room to show                   */
                      struct advent* plr) /*   the player's record */
{
  char a = 'M';
  char b = 'P';
  char c = '$';
  char d = ' ';
  char e = ' ';
  char f = ' ';

  /* the player's room and the room he returns to */
  plr->advrroom = plr->pgproom = room;
  if (plr->blind > 0) {
    btuxmt(usrnum, "\f\rYou are blind.\r");
    return (0);
  }
  if (other_player_in_room(plr)) {
    /* another player is here: the 'P' marker shows */
    /* mood1: the blanks become stars */
    if (advptr->mood1 == 1) {
      d = '*';
      e = '*';
    }
    /* mood2: the blanks become tildes */
    if (advptr->mood2 == 1) {
      d = '~';
      e = '~';
    }
    if (advrrms[plr->advrroom].nlcrps > 0) {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* monster and items here */
        if (advptr->mood1 == 1) {
          prfmsg(locrou[501].longlook, a, b, c);
        } else if (advptr->mood2 == 1) {
          prfmsg(locrou[502].longlook, a, b, c);
        } else {
          prfmsg(locrou[room].longlook, a, b, c);
        }
      } else {
        setmbk(vlmb);
        /* a monster here, no items */
        if (advptr->mood1 == 1) {
          prfmsg(locrou[501].longlook, a, b, d);
        } else if (advptr->mood2 == 1) {
          prfmsg(locrou[502].longlook, a, b, d);
        } else {
          prfmsg(locrou[room].longlook, a, b, d);
        }
      }
    } else {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* items here, no monster */
        if (advptr->mood1 == 1) {
          prfmsg(locrou[501].longlook, d, b, c);
        } else if (advptr->mood2 == 1) {
          prfmsg(locrou[502].longlook, d, b, c);
        } else {
          prfmsg(locrou[room].longlook, d, b, c);
        }
      } else {
        setmbk(vlmb);
        /* nothing here */
        if (advptr->mood1 == 1) {
          prfmsg(locrou[501].longlook, d, b, e);
        } else if (advptr->mood2 == 1) {
          prfmsg(locrou[502].longlook, d, b, e);
        } else {
          prfmsg(locrou[room].longlook, d, b, e);
        }
      }
    }
    /* then the monsters and the other players in the room */
    setmbk(vmb);
    list_visible_monsters(room);
    list_other_players_in_room(plr);
    outprf(plr->station);
    advptr->agectr++;
    return (0);
  } else {
    /* nobody else is here: the 'P' marker is the blank */
    /* mood1: the blanks become stars */
    if (advptr->mood1 == 1) {
      d = '*';
    }
    /* mood2: the blanks become tildes */
    if (advptr->mood2 == 1) {
      d = '~';
    }
    if (advrrms[plr->advrroom].nlcrps > 0) {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* monster and items here */
        if (advptr->mood1 == 1) {
          prfmsg(locrou[501].longlook, a, d, c);
        } else if (advptr->mood2 == 1) {
          prfmsg(locrou[502].longlook, a, d, c);
        } else {
          prfmsg(locrou[room].longlook, a, d, c);
        }
      } else {
        setmbk(vlmb);
        /* a monster here, no items */
        if (advptr->mood1 == 1) {
          prfmsg(locrou[501].longlook, a, d, e);
        } else if (advptr->mood2 == 1) {
          prfmsg(locrou[502].longlook, a, d, e);
        } else {
          prfmsg(locrou[room].longlook, a, d, e);
        }
      }
    } else {
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        /* items here, no monster */
        if (advptr->mood1 == 1) {
          prfmsg(locrou[501].longlook, d, e, c);
        } else if (advptr->mood2 == 1) {
          prfmsg(locrou[502].longlook, d, e, c);
        } else {
          prfmsg(locrou[room].longlook, d, e, c);
        }
      } else {
        setmbk(vlmb);
        /* nothing here */
        if (advptr->mood1 == 1) {
          prfmsg(locrou[501].longlook, d, e, f);
        } else if (advptr->mood2 == 1) {
          prfmsg(locrou[502].longlook, d, e, f);
        } else {
          prfmsg(locrou[room].longlook, d, e, f);
        }
      }
    }
    /* then the monsters and the other players in the room */
    setmbk(vmb);
    list_visible_monsters(room);
    list_other_players_in_room(plr);
    outprf(plr->station);
    advptr->agectr++;
    return (0);
  }
}

/*
2:48D8  The rank of the fighting skill (fight_rank) from its experience total
(fight_exp, a signed long).  The ranks 0 to 13 are the bands from 0, 500,
1000, 2000 and so on, each twice the one before, up to 4096000; more than
that is rank 14.  The six twins of the other skills follow in the file
and differ only in the two fields.  Nothing calls it.
*/
/* Derive the fight rank from skill points. */
STATIC void set_fight_rank(void) {
  /* under 500: rank 0 */
  if (advptr->fight_exp < 500L) {
    advptr->fight_rank = 0;
  }
  /* from 500 up to 1000: rank 1 */
  else if (advptr->fight_exp >= 500L && advptr->fight_exp < 1000L) {
    advptr->fight_rank = 1;
  }
  /* from 1000 up to 2000: rank 2 */
  else if (advptr->fight_exp >= 1000L && advptr->fight_exp < 2000L) {
    advptr->fight_rank = 2;
  }
  /* from 2000 up to 4000: rank 3 */
  else if (advptr->fight_exp >= 2000L && advptr->fight_exp < 4000L) {
    advptr->fight_rank = 3;
  }
  /* from 4000 up to 8000: rank 4 */
  else if (advptr->fight_exp >= 4000L && advptr->fight_exp < 8000L) {
    advptr->fight_rank = 4;
  }
  /* from 8000 up to 16000: rank 5 */
  else if (advptr->fight_exp >= 8000L && advptr->fight_exp < 16000L) {
    advptr->fight_rank = 5;
  }
  /* from 16000 up to 32000: rank 6 */
  else if (advptr->fight_exp >= 16000L && advptr->fight_exp < 32000L) {
    advptr->fight_rank = 6;
  }
  /* from 32000 up to 64000: rank 7 */
  else if (advptr->fight_exp >= 32000L && advptr->fight_exp < 64000L) {
    advptr->fight_rank = 7;
  }
  /* from 64000 up to 128000: rank 8 */
  else if (advptr->fight_exp >= 64000L && advptr->fight_exp < 128000L) {
    advptr->fight_rank = 8;
  }
  /* from 128000 up to 256000: rank 9 */
  else if (advptr->fight_exp >= 128000L && advptr->fight_exp < 256000L) {
    advptr->fight_rank = 9;
  }
  /* from 256000 up to 512000: rank 10 */
  else if (advptr->fight_exp >= 256000L && advptr->fight_exp < 512000L) {
    advptr->fight_rank = 10;
  }
  /* from 512000 up to 1024000: rank 11 */
  else if (advptr->fight_exp >= 512000L && advptr->fight_exp < 1024000L) {
    advptr->fight_rank = 11;
  }
  /* from 1024000 up to 2048000: rank 12 */
  else if (advptr->fight_exp >= 1024000L && advptr->fight_exp < 2048000L) {
    advptr->fight_rank = 12;
  }
  /* from 2048000 up to 4096000: rank 13 */
  else if (advptr->fight_exp >= 2048000L && advptr->fight_exp < 4096000L) {
    advptr->fight_rank = 13;
  }
  /* more than that: the top rank */
  else {
    advptr->fight_rank = 14;
  }
}

/*
2:4D16  The rank of the thief skill (thief_rank) from its experience total
(thief_exp, a signed long), by the same bands as 2:48D8: the ranks 0 to 13
are the bands from 0, 500, 1000, 2000 and so on, each twice the one
before, up to 4096000; more than that is rank 14.  Nothing calls it.
*/
/* Derive the thief rank from skill points. */
STATIC void set_thief_rank(void) {
  /* under 500: rank 0 */
  if (advptr->thief_exp < 500L) {
    advptr->thief_rank = 0;
  }
  /* from 500 up to 1000: rank 1 */
  else if (advptr->thief_exp >= 500L && advptr->thief_exp < 1000L) {
    advptr->thief_rank = 1;
  }
  /* from 1000 up to 2000: rank 2 */
  else if (advptr->thief_exp >= 1000L && advptr->thief_exp < 2000L) {
    advptr->thief_rank = 2;
  }
  /* from 2000 up to 4000: rank 3 */
  else if (advptr->thief_exp >= 2000L && advptr->thief_exp < 4000L) {
    advptr->thief_rank = 3;
  }
  /* from 4000 up to 8000: rank 4 */
  else if (advptr->thief_exp >= 4000L && advptr->thief_exp < 8000L) {
    advptr->thief_rank = 4;
  }
  /* from 8000 up to 16000: rank 5 */
  else if (advptr->thief_exp >= 8000L && advptr->thief_exp < 16000L) {
    advptr->thief_rank = 5;
  }
  /* from 16000 up to 32000: rank 6 */
  else if (advptr->thief_exp >= 16000L && advptr->thief_exp < 32000L) {
    advptr->thief_rank = 6;
  }
  /* from 32000 up to 64000: rank 7 */
  else if (advptr->thief_exp >= 32000L && advptr->thief_exp < 64000L) {
    advptr->thief_rank = 7;
  }
  /* from 64000 up to 128000: rank 8 */
  else if (advptr->thief_exp >= 64000L && advptr->thief_exp < 128000L) {
    advptr->thief_rank = 8;
  }
  /* from 128000 up to 256000: rank 9 */
  else if (advptr->thief_exp >= 128000L && advptr->thief_exp < 256000L) {
    advptr->thief_rank = 9;
  }
  /* from 256000 up to 512000: rank 10 */
  else if (advptr->thief_exp >= 256000L && advptr->thief_exp < 512000L) {
    advptr->thief_rank = 10;
  }
  /* from 512000 up to 1024000: rank 11 */
  else if (advptr->thief_exp >= 512000L && advptr->thief_exp < 1024000L) {
    advptr->thief_rank = 11;
  }
  /* from 1024000 up to 2048000: rank 12 */
  else if (advptr->thief_exp >= 1024000L && advptr->thief_exp < 2048000L) {
    advptr->thief_rank = 12;
  }
  /* from 2048000 up to 4096000: rank 13 */
  else if (advptr->thief_exp >= 2048000L && advptr->thief_exp < 4096000L) {
    advptr->thief_rank = 13;
  }
  /* more than that: the top rank */
  else {
    advptr->thief_rank = 14;
  }
}

/*
2:5154 The rank of the martial-arts skill (martial_rank) from its experience
total (martial_exp, a signed long), by the same bands as 2:48D8: the ranks 0 to
13 are the bands from 0, 500, 1000, 2000 and so on, each twice the one before,
up to 4096000; more than that is rank 14. Nothing calls it.
*/
/* Derive the martial rank from skill points. */
STATIC void set_martial_rank(void) {
  /* under 500: rank 0 */
  if (advptr->martial_exp < 500L) {
    advptr->martial_rank = 0;
  }
  /* from 500 up to 1000: rank 1 */
  else if (advptr->martial_exp >= 500L && advptr->martial_exp < 1000L) {
    advptr->martial_rank = 1;
  }
  /* from 1000 up to 2000: rank 2 */
  else if (advptr->martial_exp >= 1000L && advptr->martial_exp < 2000L) {
    advptr->martial_rank = 2;
  }
  /* from 2000 up to 4000: rank 3 */
  else if (advptr->martial_exp >= 2000L && advptr->martial_exp < 4000L) {
    advptr->martial_rank = 3;
  }
  /* from 4000 up to 8000: rank 4 */
  else if (advptr->martial_exp >= 4000L && advptr->martial_exp < 8000L) {
    advptr->martial_rank = 4;
  }
  /* from 8000 up to 16000: rank 5 */
  else if (advptr->martial_exp >= 8000L && advptr->martial_exp < 16000L) {
    advptr->martial_rank = 5;
  }
  /* from 16000 up to 32000: rank 6 */
  else if (advptr->martial_exp >= 16000L && advptr->martial_exp < 32000L) {
    advptr->martial_rank = 6;
  }
  /* from 32000 up to 64000: rank 7 */
  else if (advptr->martial_exp >= 32000L && advptr->martial_exp < 64000L) {
    advptr->martial_rank = 7;
  }
  /* from 64000 up to 128000: rank 8 */
  else if (advptr->martial_exp >= 64000L && advptr->martial_exp < 128000L) {
    advptr->martial_rank = 8;
  }
  /* from 128000 up to 256000: rank 9 */
  else if (advptr->martial_exp >= 128000L && advptr->martial_exp < 256000L) {
    advptr->martial_rank = 9;
  }
  /* from 256000 up to 512000: rank 10 */
  else if (advptr->martial_exp >= 256000L && advptr->martial_exp < 512000L) {
    advptr->martial_rank = 10;
  }
  /* from 512000 up to 1024000: rank 11 */
  else if (advptr->martial_exp >= 512000L && advptr->martial_exp < 1024000L) {
    advptr->martial_rank = 11;
  }
  /* from 1024000 up to 2048000: rank 12 */
  else if (advptr->martial_exp >= 1024000L && advptr->martial_exp < 2048000L) {
    advptr->martial_rank = 12;
  }
  /* from 2048000 up to 4096000: rank 13 */
  else if (advptr->martial_exp >= 2048000L && advptr->martial_exp < 4096000L) {
    advptr->martial_rank = 13;
  }
  /* more than that: the top rank */
  else {
    advptr->martial_rank = 14;
  }
}

/*
2:5592  The rank of the archery skill (archery_rank) from its experience total
(archery_exp, a signed long), by the same bands as 2:48D8: the ranks 0 to 13
are the bands from 0, 500, 1000, 2000 and so on, each twice the one
before, up to 4096000; more than that is rank 14.  Nothing calls it.
*/
/* Derive the archery rank from skill points. */
STATIC void set_archery_rank(void) {
  /* under 500: rank 0 */
  if (advptr->archery_exp < 500L) {
    advptr->archery_rank = 0;
  }
  /* from 500 up to 1000: rank 1 */
  else if (advptr->archery_exp >= 500L && advptr->archery_exp < 1000L) {
    advptr->archery_rank = 1;
  }
  /* from 1000 up to 2000: rank 2 */
  else if (advptr->archery_exp >= 1000L && advptr->archery_exp < 2000L) {
    advptr->archery_rank = 2;
  }
  /* from 2000 up to 4000: rank 3 */
  else if (advptr->archery_exp >= 2000L && advptr->archery_exp < 4000L) {
    advptr->archery_rank = 3;
  }
  /* from 4000 up to 8000: rank 4 */
  else if (advptr->archery_exp >= 4000L && advptr->archery_exp < 8000L) {
    advptr->archery_rank = 4;
  }
  /* from 8000 up to 16000: rank 5 */
  else if (advptr->archery_exp >= 8000L && advptr->archery_exp < 16000L) {
    advptr->archery_rank = 5;
  }
  /* from 16000 up to 32000: rank 6 */
  else if (advptr->archery_exp >= 16000L && advptr->archery_exp < 32000L) {
    advptr->archery_rank = 6;
  }
  /* from 32000 up to 64000: rank 7 */
  else if (advptr->archery_exp >= 32000L && advptr->archery_exp < 64000L) {
    advptr->archery_rank = 7;
  }
  /* from 64000 up to 128000: rank 8 */
  else if (advptr->archery_exp >= 64000L && advptr->archery_exp < 128000L) {
    advptr->archery_rank = 8;
  }
  /* from 128000 up to 256000: rank 9 */
  else if (advptr->archery_exp >= 128000L && advptr->archery_exp < 256000L) {
    advptr->archery_rank = 9;
  }
  /* from 256000 up to 512000: rank 10 */
  else if (advptr->archery_exp >= 256000L && advptr->archery_exp < 512000L) {
    advptr->archery_rank = 10;
  }
  /* from 512000 up to 1024000: rank 11 */
  else if (advptr->archery_exp >= 512000L && advptr->archery_exp < 1024000L) {
    advptr->archery_rank = 11;
  }
  /* from 1024000 up to 2048000: rank 12 */
  else if (advptr->archery_exp >= 1024000L && advptr->archery_exp < 2048000L) {
    advptr->archery_rank = 12;
  }
  /* from 2048000 up to 4096000: rank 13 */
  else if (advptr->archery_exp >= 2048000L && advptr->archery_exp < 4096000L) {
    advptr->archery_rank = 13;
  }
  /* more than that: the top rank */
  else {
    advptr->archery_rank = 14;
  }
}

/*
2:59D0  The rank of the wizard skill (wizard_rank) from its experience total
(wizard_exp, a signed long), by the same bands as 2:48D8: the ranks 0 to 13
are the bands from 0, 500, 1000, 2000 and so on, each twice the one
before, up to 4096000; more than that is rank 14.  Nothing calls it.
*/
/* Derive the wizard rank from skill points. */
STATIC void set_wizard_rank(void) {
  /* under 500: rank 0 */
  if (advptr->wizard_exp < 500L) {
    advptr->wizard_rank = 0;
  }
  /* from 500 up to 1000: rank 1 */
  else if (advptr->wizard_exp >= 500L && advptr->wizard_exp < 1000L) {
    advptr->wizard_rank = 1;
  }
  /* from 1000 up to 2000: rank 2 */
  else if (advptr->wizard_exp >= 1000L && advptr->wizard_exp < 2000L) {
    advptr->wizard_rank = 2;
  }
  /* from 2000 up to 4000: rank 3 */
  else if (advptr->wizard_exp >= 2000L && advptr->wizard_exp < 4000L) {
    advptr->wizard_rank = 3;
  }
  /* from 4000 up to 8000: rank 4 */
  else if (advptr->wizard_exp >= 4000L && advptr->wizard_exp < 8000L) {
    advptr->wizard_rank = 4;
  }
  /* from 8000 up to 16000: rank 5 */
  else if (advptr->wizard_exp >= 8000L && advptr->wizard_exp < 16000L) {
    advptr->wizard_rank = 5;
  }
  /* from 16000 up to 32000: rank 6 */
  else if (advptr->wizard_exp >= 16000L && advptr->wizard_exp < 32000L) {
    advptr->wizard_rank = 6;
  }
  /* from 32000 up to 64000: rank 7 */
  else if (advptr->wizard_exp >= 32000L && advptr->wizard_exp < 64000L) {
    advptr->wizard_rank = 7;
  }
  /* from 64000 up to 128000: rank 8 */
  else if (advptr->wizard_exp >= 64000L && advptr->wizard_exp < 128000L) {
    advptr->wizard_rank = 8;
  }
  /* from 128000 up to 256000: rank 9 */
  else if (advptr->wizard_exp >= 128000L && advptr->wizard_exp < 256000L) {
    advptr->wizard_rank = 9;
  }
  /* from 256000 up to 512000: rank 10 */
  else if (advptr->wizard_exp >= 256000L && advptr->wizard_exp < 512000L) {
    advptr->wizard_rank = 10;
  }
  /* from 512000 up to 1024000: rank 11 */
  else if (advptr->wizard_exp >= 512000L && advptr->wizard_exp < 1024000L) {
    advptr->wizard_rank = 11;
  }
  /* from 1024000 up to 2048000: rank 12 */
  else if (advptr->wizard_exp >= 1024000L && advptr->wizard_exp < 2048000L) {
    advptr->wizard_rank = 12;
  }
  /* from 2048000 up to 4096000: rank 13 */
  else if (advptr->wizard_exp >= 2048000L && advptr->wizard_exp < 4096000L) {
    advptr->wizard_rank = 13;
  }
  /* more than that: the top rank */
  else {
    advptr->wizard_rank = 14;
  }
}

/*
2:5E0E  The rank of the psionic skill (psionic_rank) from its experience total
(psionic_exp, a signed long), by the same bands as 2:48D8: the ranks 0 to 13
are the bands from 0, 500, 1000, 2000 and so on, each twice the one
before, up to 4096000; more than that is rank 14.  Nothing calls it.
*/
/* Derive the psionic rank from skill points. */
STATIC void set_psionic_rank(void) {
  /* under 500: rank 0 */
  if (advptr->psionic_exp < 500L) {
    advptr->psionic_rank = 0;
  }
  /* from 500 up to 1000: rank 1 */
  else if (advptr->psionic_exp >= 500L && advptr->psionic_exp < 1000L) {
    advptr->psionic_rank = 1;
  }
  /* from 1000 up to 2000: rank 2 */
  else if (advptr->psionic_exp >= 1000L && advptr->psionic_exp < 2000L) {
    advptr->psionic_rank = 2;
  }
  /* from 2000 up to 4000: rank 3 */
  else if (advptr->psionic_exp >= 2000L && advptr->psionic_exp < 4000L) {
    advptr->psionic_rank = 3;
  }
  /* from 4000 up to 8000: rank 4 */
  else if (advptr->psionic_exp >= 4000L && advptr->psionic_exp < 8000L) {
    advptr->psionic_rank = 4;
  }
  /* from 8000 up to 16000: rank 5 */
  else if (advptr->psionic_exp >= 8000L && advptr->psionic_exp < 16000L) {
    advptr->psionic_rank = 5;
  }
  /* from 16000 up to 32000: rank 6 */
  else if (advptr->psionic_exp >= 16000L && advptr->psionic_exp < 32000L) {
    advptr->psionic_rank = 6;
  }
  /* from 32000 up to 64000: rank 7 */
  else if (advptr->psionic_exp >= 32000L && advptr->psionic_exp < 64000L) {
    advptr->psionic_rank = 7;
  }
  /* from 64000 up to 128000: rank 8 */
  else if (advptr->psionic_exp >= 64000L && advptr->psionic_exp < 128000L) {
    advptr->psionic_rank = 8;
  }
  /* from 128000 up to 256000: rank 9 */
  else if (advptr->psionic_exp >= 128000L && advptr->psionic_exp < 256000L) {
    advptr->psionic_rank = 9;
  }
  /* from 256000 up to 512000: rank 10 */
  else if (advptr->psionic_exp >= 256000L && advptr->psionic_exp < 512000L) {
    advptr->psionic_rank = 10;
  }
  /* from 512000 up to 1024000: rank 11 */
  else if (advptr->psionic_exp >= 512000L && advptr->psionic_exp < 1024000L) {
    advptr->psionic_rank = 11;
  }
  /* from 1024000 up to 2048000: rank 12 */
  else if (advptr->psionic_exp >= 1024000L && advptr->psionic_exp < 2048000L) {
    advptr->psionic_rank = 12;
  }
  /* from 2048000 up to 4096000: rank 13 */
  else if (advptr->psionic_exp >= 2048000L && advptr->psionic_exp < 4096000L) {
    advptr->psionic_rank = 13;
  }
  /* more than that: the top rank */
  else {
    advptr->psionic_rank = 14;
  }
}

/*
2:624C  The rank of the priest skill (priest_rank) from its experience total
(priest_exp, a signed long), by the same bands as 2:48D8: the ranks 0 to 13
are the bands from 0, 500, 1000, 2000 and so on, each twice the one
before, up to 4096000; more than that is rank 14.  Nothing calls it.
*/
/* Derive the priest rank from skill points. */
STATIC void set_priest_rank(void) {
  /* under 500: rank 0 */
  if (advptr->priest_exp < 500L) {
    advptr->priest_rank = 0;
  }
  /* from 500 up to 1000: rank 1 */
  else if (advptr->priest_exp >= 500L && advptr->priest_exp < 1000L) {
    advptr->priest_rank = 1;
  }
  /* from 1000 up to 2000: rank 2 */
  else if (advptr->priest_exp >= 1000L && advptr->priest_exp < 2000L) {
    advptr->priest_rank = 2;
  }
  /* from 2000 up to 4000: rank 3 */
  else if (advptr->priest_exp >= 2000L && advptr->priest_exp < 4000L) {
    advptr->priest_rank = 3;
  }
  /* from 4000 up to 8000: rank 4 */
  else if (advptr->priest_exp >= 4000L && advptr->priest_exp < 8000L) {
    advptr->priest_rank = 4;
  }
  /* from 8000 up to 16000: rank 5 */
  else if (advptr->priest_exp >= 8000L && advptr->priest_exp < 16000L) {
    advptr->priest_rank = 5;
  }
  /* from 16000 up to 32000: rank 6 */
  else if (advptr->priest_exp >= 16000L && advptr->priest_exp < 32000L) {
    advptr->priest_rank = 6;
  }
  /* from 32000 up to 64000: rank 7 */
  else if (advptr->priest_exp >= 32000L && advptr->priest_exp < 64000L) {
    advptr->priest_rank = 7;
  }
  /* from 64000 up to 128000: rank 8 */
  else if (advptr->priest_exp >= 64000L && advptr->priest_exp < 128000L) {
    advptr->priest_rank = 8;
  }
  /* from 128000 up to 256000: rank 9 */
  else if (advptr->priest_exp >= 128000L && advptr->priest_exp < 256000L) {
    advptr->priest_rank = 9;
  }
  /* from 256000 up to 512000: rank 10 */
  else if (advptr->priest_exp >= 256000L && advptr->priest_exp < 512000L) {
    advptr->priest_rank = 10;
  }
  /* from 512000 up to 1024000: rank 11 */
  else if (advptr->priest_exp >= 512000L && advptr->priest_exp < 1024000L) {
    advptr->priest_rank = 11;
  }
  /* from 1024000 up to 2048000: rank 12 */
  else if (advptr->priest_exp >= 1024000L && advptr->priest_exp < 2048000L) {
    advptr->priest_rank = 12;
  }
  /* from 2048000 up to 4096000: rank 13 */
  else if (advptr->priest_exp >= 2048000L && advptr->priest_exp < 4096000L) {
    advptr->priest_rank = 13;
  }
  /* more than that: the top rank */
  else {
    advptr->priest_rank = 14;
  }
}

/*
2:668A  Recompute the six skill ranks from the skill totals, one after the
other, with the helpers above.  Called when the damage to a player's
skills has been applied (2:31F8).
*/
/* Refresh all skill titles after a change in points. */
STATIC void set_all_skill_ranks(void) {
  /* the ranks, in the order the original works them out */
  set_priest_rank();
  set_thief_rank();
  set_fight_rank();
  set_archery_rank();
  set_wizard_rank();
  set_martial_rank();
  set_psionic_rank();
}

/*
2:66AE  The "check" command (also typed "ck"): the player typed a word
that names one of his own records and the matching report is shown.
The words are
"skill" and "skills" (the seven skill rank names), "stats" and
"statistics", "health", "pack", "exp" and "experience", "gold" and
"locker" (only where the locker is, room 500), then the weapon skill
reports "weapon", "prayer", "magic", "thief", "mental", "missile" and
"hand", each of which can only be asked for in one of the two training
halls (room 15 and room 579; the report starts with the name of the
hall's master).  Any other word, or a hall report asked for elsewhere, gets the
"what?" message.
*/
/* Handle the check command. */
void check_command(void) {
  drop_filler_words();
  drop_article_words();
  setmbk(vmb);
  /* the skill ranks, as the seven rank names of the player */
  if (margc >= 2 && (sameas(margv[1], "skill") || sameas(margv[1], "skills"))) {
    set_all_skill_ranks();
    prfmsg(DSKILLS, fight_ranks[advptr->fight_rank],
           martial_ranks[advptr->martial_rank], thief_ranks[advptr->thief_rank],
           archery_ranks[advptr->archery_rank],
           wizard_ranks[advptr->wizard_rank], priest_ranks[advptr->priest_rank],
           psionic_ranks[advptr->psionic_rank]);
  }
  /* the statistics report (a command routine of DAWNCOMM) */
  else if (margc >= 2 &&
           (sameas(margv[1], "stats") || sameas(margv[1], "statistics"))) {
    show_statistics_screen();
    return;
  }
  /* the health report */
  else if (margc >= 2 && sameas(margv[1], "health")) {
    show_health_report();
    return;
  }
  /* what the player carries */
  else if (margc >= 2 && sameas(margv[1], "pack")) {
    show_pack_screen();
    return;
  }
  /* the experience report */
  else if (margc >= 2 &&
           (sameas(margv[1], "exp") || sameas(margv[1], "experience"))) {
    show_experience();
    return;
  }
  /* the gold report */
  else if (margc >= 2 && sameas(margv[1], "gold")) {
    say_gold_carried();
    return;
  }
  /* the locker, in the room (500) where it is kept */
  else if (margc >= 2 && sameas(margv[1], "locker")) {
    if (advptr->advrroom != 500) {
      prfmsg(NOLOCH);
    } else {
      show_locker();
      return;
    }
  }
  /* the weapon skill report, in one of the two halls */
  else if (margc >= 2 && sameas(margv[1], "weapon")) {
    if (advptr->advrroom == 15 || advptr->advrroom == 579) {
      if (advptr->advrroom == 15) {
        prf("Draziek: ");
        show_weapon_skill();
      } else {
        prf("Druss: ");
        show_weapon_skill();
      }
    } else {
      /* not in a hall: the "what?" message below */
      goto huh;
    }
  }
  /* the prayer skill report, in one of the two halls */
  else if (margc >= 2 && sameas(margv[1], "prayer")) {
    if (advptr->advrroom == 15 || advptr->advrroom == 579) {
      if (advptr->advrroom == 15) {
        prf("Draziek: ");
        show_prayer_skill();
      } else {
        prf("Druss: ");
        show_prayer_skill();
      }
    } else {
      /* not in a hall: the "what?" message below */
      goto huh;
    }
  }
  /* the magic skill report, in one of the two halls */
  else if (margc >= 2 && sameas(margv[1], "magic")) {
    if (advptr->advrroom == 15 || advptr->advrroom == 579) {
      if (advptr->advrroom == 15) {
        prf("Draziek: ");
        show_magic_skill();
      } else {
        prf("Druss: ");
        show_magic_skill();
      }
    } else {
      /* not in a hall: the "what?" message below */
      goto huh;
    }
  }
  /* the thief skill report, in one of the two halls */
  else if (margc >= 2 && sameas(margv[1], "thief")) {
    if (advptr->advrroom == 15 || advptr->advrroom == 579) {
      if (advptr->advrroom == 15) {
        prf("Draziek: ");
        show_thief_skill();
      } else {
        prf("Druss: ");
        show_thief_skill();
      }
    } else {
      /* not in a hall: the "what?" message below */
      goto huh;
    }
  }
  /* the mental skill report, in one of the two halls */
  else if (margc >= 2 && sameas(margv[1], "mental")) {
    if (advptr->advrroom == 15 || advptr->advrroom == 579) {
      if (advptr->advrroom == 15) {
        prf("Draziek: ");
        show_mental_skill();
      } else {
        prf("Druss: ");
        show_mental_skill();
      }
    } else {
      /* not in a hall: the "what?" message below */
      goto huh;
    }
  }
  /* the missile skill report, in one of the two halls */
  else if (margc >= 2 && sameas(margv[1], "missile")) {
    if (advptr->advrroom == 15 || advptr->advrroom == 579) {
      if (advptr->advrroom == 15) {
        prf("Draziek: ");
        show_missile_skill();
      } else {
        prf("Druss: ");
        show_missile_skill();
      }
    } else {
      /* not in a hall: the "what?" message below */
      goto huh;
    }
  }
  /* the hand-to-hand skill report, in one of the two halls */
  else if (margc >= 2 && sameas(margv[1], "hand")) {
    if (advptr->advrroom == 15 || advptr->advrroom == 579) {
      if (advptr->advrroom == 15) {
        prf("Draziek: ");
      } else {
        prf("Druss: ");
      }
      show_hand_skill();
    } else {
      /* not in a hall: the "what?" message below */
      goto huh;
    }
  }
  /* any other word */
  else {
    /* (sic) the arms above jump here by goto: BC lays out the
       original's jumps only this way */
  huh:
    prfmsg(DOHUH);
  }
  outprf(usrnum);
}

/*
2:6D98  The "climb" command: "down" or "up" moves the player between the
rooms that are joined by a climb (two of them over an
icewall).  Nothing is done for
a dead, blind, stunned or statue player; the word is a typed "down" or "up"
(margc must be 2) and the demo version cannot climb (only the registered
game can).  In a room that has a way, the player arrives in the room at its
other end (the others there see him come) and the others in the room he
left are told by send_to_room; in any other room there is nothing to climb.
*/
/* Handle the climb command. */
void climb_command(void) {
  setmbk(vmb);
  /* dead (ghost is 1) */
  if (advptr->ghost == 1) {
    prfmsg(URDED);
  }
  /* blind (blind, the blind counter) */
  else if (advptr->blind > 0) {
    prfmsg(URBLND);
  }
  /* stunned (stuntmr above 1) */
  else if (advptr->stuntmr > 1) {
    prfmsg(OUTOFIT);
  }
  /* a statue (stone) */
  else if (advptr->stone > 0) {
    prfmsg(IMPSTA);
  }
  /* climb down */
  else if (margc == 2 && sameas(margv[1], "down")) {
    /* the demo cannot climb */
    if (is_registered == 0) {
      prf("Sorry, only the registered game allows you to climb "
          "down here.\r");
    } else if (advptr->advrroom == 94) {
      /* he enters room 113; the room he left is told below */
      enter_room_dark_by_class(113, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(94);
      return;
    } else if (advptr->advrroom == 145) {
      /* he enters room 147; the room he left is told below */
      enter_room_dark_by_class(147, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(145);
      return;
    } else if (advptr->advrroom == 248) {
      /* he enters room 245; the room he left is told below */
      enter_room_dark_by_class(245, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(248);
      return;
    } else if (advptr->advrroom == 284) {
      /* he enters room 324; the room he left is told below */
      enter_room_dark_by_class(324, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(284);
      return;
    } else if (advptr->advrroom == 324) {
      /* he enters room 325; the room he left is told below */
      enter_room_dark_by_class(325, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(324);
      return;
    } else if (advptr->advrroom == 325) {
      /* he enters room 326; the room he left is told below */
      enter_room_dark_by_class(326, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(325);
      return;
    } else if (advptr->advrroom == 332) {
      /* he enters room 336; the room he left is told below */
      enter_room_dark_by_class(336, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(332);
      return;
    } else if (advptr->advrroom == 451) {
      /* he enters room 448; the room he left is told below */
      enter_room_dark_by_class(448, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(451);
      return;
    } else if (advptr->advrroom == 487) {
      /* he enters room 488; the room he left is told below */
      enter_room_dark_by_class(488, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(487);
      return;
    } else if (advptr->advrroom == 619) {
      /* he enters room 618; the room he left is told below */
      enter_room_dark_by_class(618, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(619);
      return;
    } else if (advptr->advrroom == 618) {
      /* he enters room 617; the room he left is told below */
      enter_room_dark_by_class(617, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      /* (sic) a test that can never be true: it leaves no
         code, but the compiler needs its jumps to merge the
         tails of the climb arms as the original does */
      if (0)
        ;
      send_to_room(618);
      return;
    } else if (advptr->advrroom == 617) {
      /* he enters room 616; the room he left is told below */
      enter_room_dark_by_class(616, advptr, "climbed down from above");
      prfmsg(JCLIMD, advptr->secnam);
      send_to_room(617);
      return;
    }
    /* nothing to climb down here */
    else {
      prfmsg(NOCLIMH);
    }
  }
  /* climb up */
  else if (margc == 2 && sameas(margv[1], "up")) {
    /* the demo cannot climb */
    if (is_registered == 0) {
      prf("Sorry, only the registered game allows you to climb "
          "up here.\r");
    } else if (advptr->advrroom == 113) {
      /* he enters room 94; the room he left is told below */
      enter_room_dark_by_class(94, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(113);
      return;
    } else if (advptr->advrroom == 147) {
      /* he enters room 145; the room he left is told below */
      enter_room_dark_by_class(145, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(147);
      return;
    } else if (advptr->advrroom == 245) {
      /* he enters room 248; the room he left is told below */
      enter_room_dark_by_class(248, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(245);
      return;
    } else if (advptr->advrroom == 324) {
      /* he enters room 284; the room he left is told below */
      enter_room_dark_by_class(284, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(324);
      return;
    } else if (advptr->advrroom == 325) {
      /* he enters room 324; the room he left is told below */
      enter_room_dark_by_class(324, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(325);
      return;
    } else if (advptr->advrroom == 326) {
      /* he enters room 325; the room he left is told below */
      enter_room_dark_by_class(325, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(326);
      return;
    } else if (advptr->advrroom == 336) {
      /* he enters room 332; the room he left is told below */
      enter_room_dark_by_class(332, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(336);
      return;
    } else if (advptr->advrroom == 384) {
      /* he enters room 429; the room he left is told below */
      enter_room_dark_by_class(429, advptr, "climbed over the icewall");
      prfmsg(CLIMOI, advptr->secnam);
      send_to_room(384);
      return;
    } else if (advptr->advrroom == 429) {
      /* he enters room 384; the room he left is told below */
      enter_room_dark_by_class(384, advptr, "climbed over the icewall");
      prfmsg(CLIMOI, advptr->secnam);
      send_to_room(429);
      return;
    } else if (advptr->advrroom == 448) {
      /* he enters room 451; the room he left is told below */
      enter_room_dark_by_class(451, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      /* (sic) the room told is 336, not 448 */
      send_to_room(336);
      return;
    } else if (advptr->advrroom == 488) {
      /* he enters room 487; the room he left is told below */
      enter_room_dark_by_class(487, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(488);
      return;
    } else if (advptr->advrroom == 616) {
      /* he enters room 617; the room he left is told below */
      enter_room_dark_by_class(617, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(616);
      return;
    } else if (advptr->advrroom == 617) {
      /* he enters room 618; the room he left is told below */
      enter_room_dark_by_class(618, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(617);
      return;
    } else if (advptr->advrroom == 618) {
      /* he enters room 619; the room he left is told below */
      enter_room_dark_by_class(619, advptr, "climbed up from below");
      prfmsg(JCLIMU, advptr->secnam);
      send_to_room(618);
      return;
    }
    /* nothing to climb up here */
    else {
      prfmsg(NOCLIMH);
    }
  }
  /* climb where? */
  else {
    prfmsg(KLIMW);
  }
  outprf(usrnum);
}

/*
2:76F2  The rest command (typed with no word): a player who is stunned,
a statue, dead or already resting (resting above 0) gets the reason; any
other player rests once, through 2:77A9, and the resting counter resting
goes up by 1.  A typed word gets "I don't understand."
*/
/* Handle the rest command. */
void rest_command(void) {
  setmbk(vmb);
  if (margc == 1) {
    /* stunned (stuntmr above 1) */
    if (advptr->stuntmr > 1) {
      prfmsg(OUTOFIT);
    }
    /* a statue (stone) */
    else if (advptr->stone > 0) {
      prfmsg(URSTONE);
    }
    /* dead (ghost above 0) */
    else if (advptr->ghost > 0) {
      prfmsg(URDED);
    }
    /* already resting: "One moment please..." */
    else if (advptr->resting > 0) {
      prfmsg(UNESECE);
    } else {
      rest_one_turn();
      advptr->resting++;
      return;
    }
  } else {
    prfmsg(DUH);
  }
  outprf(usrnum);
}

/*
2:77A9  One rest: the player gets 1 hit point (never above the hit point
maximum, hitmax; going over it also adds 1 to the counter stamina, capped
at stammax) and, while the counter poison is above 0, loses that counter
(after it is lowered by 1) from his hit points.  He is told he is rested
and shown his hit points (message 594 with a counter, 595 without).
*/
/* Apply one turn of recovery. */
STATIC void rest_one_turn(void) {
  setmbk(vmb);
  /* one hit point back, up to the maximum */
  advptr->hitpts++;
  if (advptr->hitpts > advptr->hitmax) {
    advptr->hitpts = advptr->hitmax;
    /* a full rest builds up stamina, up to stammax */
    advptr->stamina++;
    if (advptr->stamina > advptr->stammax) {
      advptr->stamina = advptr->stammax;
    }
  }
  /* the counter poison runs down and takes hit points with it */
  if (advptr->poison > 0) {
    advptr->poison--;
    advptr->hitpts -= advptr->poison;
    prfmsg(URREST);
    prfmsg(HEASCRN1, advptr->hitpts, advptr->hitmax);
  } else {
    prfmsg(URREST);
    prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
  }
  outprf(usrnum);
}

/*
2:790F The "picklock" command: the player tries to pick the lock of a chest, or
one of the rooms' locked ways. Nothing is done for a dead, blind, stunned or
statue player, for one who does not hold the lock pick (weapon 30), or for one
who has already tried (qikkie, the pick counter, above 0). "picklock chest"
(margc 2) is for a thief (class 5) or a sysop: the chest that lies in the room
is opened by pick_chest_lock. Anyone else who is not a thief or a sysop is told
so. Typed on its own, in one of eleven rooms, the command opens the way to the
next room (the player enters it by enter_room_dark_by_class, the others in the
room he left are told) and his skill total (thief_exp) grows by the skill rank
(thief_rank) and by 5 more. In any other room there is nothing to pick.
*/
/* Handle the picklock command. */
void picklock_command(void) {
  setmbk(vmb);
  /* dead (ghost is 1) */
  if (advptr->ghost == 1) {
    prfmsg(URDED);
  }
  /* blind (blind, the blind counter) */
  else if (advptr->blind > 0) {
    prfmsg(URBLND);
  }
  /* stunned (stuntmr above 1) */
  else if (advptr->stuntmr > 1) {
    prfmsg(OUTOFIT);
  }
  /* a statue (stone) */
  else if (advptr->stone > 0) {
    prfmsg(URSTONE);
  }
  /* the weapon (weapon) must be 30, the lock pick */
  else if (advptr->weapon != 30) {
    prfmsg(PLOCKW);
  }
  /* only one try at a time: the pick counter qikkie */
  else if (advptr->qikkie > 0) {
    prfmsg(UNESECF);
  }
  /* "picklock chest": a thief (class 5) or a sysop opens the chest */
  else if (margc == 2 && sameas(margv[1], "chest") &&
           (advptr->class == 5 || haskey(syskey))) {
    pick_chest_lock(margv[1]);
    advptr->qikkie++;
    return;
  }
  /* the other ways are for a thief or a sysop too */
  else if (advptr->class == 5 || haskey(syskey)) {
    advptr->qikkie++;
    advptr->thief_exp += advptr->thief_rank;
    /* in room 309 the way leads on to room 310 */
    if (advptr->advrroom == 309) {
      enter_room_dark_by_class(310, advptr, "entered from the east");
      prfmsg(SLIPDW, advptr->secnam);
      send_to_room(309);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 321 the way leads on to room 323 */
    else if (advptr->advrroom == 321) {
      enter_room_dark_by_class(323, advptr, "entered from the east");
      prfmsg(SLIPDW, advptr->secnam);
      send_to_room(321);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 154 the way leads on to room 155 */
    else if (advptr->advrroom == 154) {
      enter_room_dark_by_class(155, advptr, "entered from the north");
      prfmsg(SLIPDS, advptr->secnam);
      send_to_room(154);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 144 the way leads on to room 145 */
    else if (advptr->advrroom == 144) {
      enter_room_dark_by_class(145, advptr, "entered from the south");
      prfmsg(SLIPDN, advptr->secnam);
      send_to_room(144);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 218 the way leads on to room 219 */
    else if (advptr->advrroom == 218) {
      enter_room_dark_by_class(219, advptr, "entered from the east");
      prfmsg(SLIPDE, advptr->secnam);
      send_to_room(218);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 210 the way leads on to room 219 */
    else if (advptr->advrroom == 210) {
      enter_room_dark_by_class(219, advptr, "entered from the south");
      prfmsg(SLIPDN, advptr->secnam);
      send_to_room(210);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 359 the way leads on to room 360 */
    else if (advptr->advrroom == 359) {
      enter_room_dark_by_class(360, advptr, "entered from the west");
      prfmsg(SLIPDE, advptr->secnam);
      send_to_room(359);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 462 the way leads on to room 463 */
    else if (advptr->advrroom == 462) {
      enter_room_dark_by_class(463, advptr, "entered from the north");
      prfmsg(SLIPDS, advptr->secnam);
      send_to_room(462);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 595 the way leads on to room 596 */
    else if (advptr->advrroom == 595) {
      enter_room_dark_by_class(596, advptr, "entered from the west");
      prfmsg(SLIPDE, advptr->secnam);
      send_to_room(595);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 596 the way leads on to room 599 */
    else if (advptr->advrroom == 596) {
      enter_room_dark_by_class(599, advptr, "entered from the north");
      prfmsg(SLIPDS, advptr->secnam);
      send_to_room(596);
      advptr->thief_exp += 5;
      return;
    }
    /* in room 597 the way leads on to room 596 */
    else if (advptr->advrroom == 597) {
      enter_room_dark_by_class(596, advptr, "entered from the east");
      prfmsg(SLIPDW, advptr->secnam);
      send_to_room(597);
      advptr->thief_exp += 5;
      return;
    } else {
      prfmsg(PIKWT);
    }
  } else {
    prfmsg(URWRGCL);
  }
  outprf(usrnum);
}

/*
2:7E6B  Picks the lock of the chest that the word names (the item that
find_item_here finds in the room; none: message NOTING).  Four dice are
thrown first: a (1 to 100) and b (1 to 100), c (1 to 3) and d (1 to 999).
The click is heard and the skill total (thief_exp) grows by the skill rank
(thief_rank).  When the rank times 7 is below a the lock fights back: the total
grows by 5 more and, if d is below 50, by the rank again and a trap goes off
(message SETOFF), picked by b: below 5 he is turned to stone (stone is 1),
5 to 49 a counter poison is set (rank times c), 50 to 74 he is blinded
(blind is 4), above that the trap takes c times the rank off his hit
points and he may become a ghost; that is the end of it.  Otherwise the
chest opens (and is removed from the room) on the roll a: up to 10 it is
empty, 11 to 25 it holds gold (b picks how much by the room), 26 to 75 an
item, above 75 an item and gold.  The size of the find follows the room
number (bands 50-69, 70-151, 152-213, 214-599 and the rest).  A d above 900
makes the item number 90.  Gold goes into gold, and the gold also adds a
hundredth of itself to the word weight.
*/
/* Pick chest lock. */
STATIC void pick_chest_lock(char* word) {
  int a, b, c, d;

  /* the four dice of the try */
  a = throw_dice(1, 101);
  b = throw_dice(1, 101);
  c = throw_dice(1, 4);
  d = throw_dice(1, 1000);
  /* the chest is the item the word names in this room */
  setmbk(vmb);
  if ((lootptr = find_item_here(word)) != NULL) {
    /* the click is heard; the skill total grows by the rank */
    advptr->thief_exp += advptr->thief_rank;
    prf("Click!\r");
    outprf(usrnum);
    /* a good thief (rank times 7 below the roll) may set off a trap */
    if (advptr->thief_rank * 7 < a) {
      advptr->thief_exp += 5;
      if (d < 50) {
        advptr->thief_exp += advptr->thief_rank;
        prfmsg(SETOFF);
        outprf(usrnum);
        /* the trap's kind is the roll b: stone for a while */
        if (b < 5) {
          prfmsg(TRAP1);
          outprf(usrnum);
          advptr->stone = 1;
        }
        /* the counter poison runs down and costs hit points */
        else if (b >= 5 && b < 50) {
          prfmsg(TRAP2);
          outprf(usrnum);
          advptr->poison = advptr->thief_rank * c;
        }
        /* blind for 4 turns */
        else if (b >= 50 && b < 75) {
          prfmsg(TRAP3);
          outprf(usrnum);
          advptr->blind = 4;
        } else {
          /* the deadly one: hit points off, maybe a ghost */
          prfmsg(TRAP4);
          outprf(usrnum);
          advptr->hitpts -= c * advptr->thief_rank;
          revive_or_ghost_player(advptr);
          prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
          outprf(usrnum);
          remove_current_room_item(lootno);
          return;
        }
      }
    }
    /* a chest with nothing in it */
    if (a <= 10) {
      remove_current_room_item(lootno);
      prfmsg(NOTING);
      prfmsg(CHESTS);
    }
    /* gold only (the roll a is 11 to 25) */
    else if (a > 10 && a <= 25) {
      /* the rooms 50 to 69 */
      if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
        b = throw_dice(10, 100);
        throw_dice(0, 15);
      }
      /* the rooms 70 to 151 */
      else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
        b = throw_dice(50, 250);
        throw_dice(0, 19);
      }
      /* the rooms 152 to 213 */
      else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
        b = throw_dice(100, 800);
        throw_dice(0, 34);
      }
      /* the rooms 214 to 599 */
      else if (advptr->advrroom >= 214 && advptr->advrroom <= 599) {
        b = throw_dice(150, 3000);
        throw_dice(0, 60);
      }
      /* every other room */
      else {
        b = throw_dice(1, 50);
        throw_dice(1, 15);
      }
      remove_current_room_item(lootno);
      prfmsg(CHEST1, b);
      outprf(usrnum);
      /* the gold is his; weight grows by a hundredth of it */
      advptr->gold += b;
      advptr->weight += b * 0.01;
      return;
    }
    /* an item (the roll a is 26 to 75) */
    else if (a > 25 && a <= 75) {
      /* the rooms 50 to 69 */
      if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
        throw_dice(10, 100);
        a = throw_dice(0, 15);
      }
      /* the rooms 70 to 151 */
      else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
        throw_dice(50, 250);
        a = throw_dice(0, 19);
      }
      /* the rooms 152 to 213 */
      else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
        throw_dice(100, 800);
        a = throw_dice(0, 34);
      }
      /* the rooms 214 to 599 */
      else if (advptr->advrroom >= 214 && advptr->advrroom <= 599) {
        throw_dice(150, 3000);
        a = throw_dice(0, 60);
      }
      /* every other room */
      else {
        throw_dice(1, 50);
        a = throw_dice(1, 15);
      }
      /* item 62 is swapped for another one of 63 to 70 */
      if (a == 62) {
        a = throw_dice(63, 71);
      }
      remove_current_room_item(lootno);
      /* a high d (above 900) always gives item 90 */
      if (d > 900) {
        a = 90;
      }
      put_current_room_item(&loots[a]);
      prfmsg(CHEST2, &loots[a]);
    }
    /* an item and gold (the roll a is above 75) */
    else {
      /* the rooms 50 to 69 */
      if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
        b = throw_dice(10, 100);
        a = throw_dice(0, 15);
      }
      /* the rooms 70 to 151 */
      else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
        b = throw_dice(50, 250);
        a = throw_dice(0, 19);
      }
      /* the rooms 152 to 213 */
      else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
        b = throw_dice(100, 800);
        a = throw_dice(0, 34);
      }
      /* the rooms 214 to 599 */
      else if (advptr->advrroom >= 214 && advptr->advrroom <= 599) {
        b = throw_dice(150, 3000);
        a = throw_dice(0, 60);
      }
      /* every other room */
      else {
        b = throw_dice(1, 50);
        a = throw_dice(1, 15);
      }
      if (a == 62) {
        a = throw_dice(63, 71);
      }
      if (d > 900) {
        a = 90;
      }
      remove_current_room_item(lootno);
      put_current_room_item(&loots[a]);
      prfmsg(CHEST3, &loots[a], b);
      outprf(usrnum);
      /* and the gold, as above */
      advptr->gold += b;
      advptr->weight += b * 0.01;
      return;
    }
  }
  /* no such chest here */
  else {
    prfmsg(NOTING);
  }
  /* the shared end: what was said is sent to the player */
  outprf(usrnum);
}

/*
2:8573  The "smash" command: the player tries to break open a door or gate
(in one of seventeen rooms where the way can be smashed), or to smash open
a chest that lies in the room.  Nothing is done for a dead, blind or stunned
player.  Seven dice are rolled first: a (1 to 101), b (1 to 6), c (1 to 26),
d (1 to 101), e (1 to 4), f (1 to 101) and g (1 to 1000).
"smash door" or "smash gate" (margc 2): a weak player (str below 15 and
class below 8) always, a stronger one when a is below 10, hurts himself on the
door (b hit points, and stunned, stuntmr set to 2, when c is 5 or less) and is
revived or made a ghost; otherwise, in one of the rooms with a way that can
be smashed, he breaks through into the next room (the others in the room he
left are told).  In room 646 the door is too massive to move; in any other
room the answer is "Smash what?".
"smash chest" is the chest of pick_chest_lock opened by force: the roll f
(above 50) sets off a trap by the roll d (stone, a burning wound, blind or
deadly), and then the roll a gives nothing, gold, an item, or an item and
gold, by the room (rooms 50 to 599 give more gold and better items).
*/
/* Handle the smash command. */
void smash_command(void) {
  int a, b, c, d, e, f, g;

  /* the seven dice of the try */
  a = throw_dice(1, 101);
  b = throw_dice(1, 6);
  c = throw_dice(1, 26);
  d = throw_dice(1, 101);
  e = throw_dice(1, 4);
  f = throw_dice(1, 101);
  g = throw_dice(1, 1000);
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);
  /* dead (ghost is 1) */
  if (advptr->ghost == 1) {
    prfmsg(URDED);
  }
  /* blind (blind, the blind counter) */
  else if (advptr->blind > 0) {
    prfmsg(URBLND);
  }
  /* stunned (stuntmr above 1) */
  else if (advptr->stuntmr > 1) {
    prfmsg(OUTOFIT);
  }
  /* "smash door" or "smash gate" */
  else if (margc == 2 &&
           (sameas(margv[1], "door") || sameas(margv[1], "gate"))) {
    /* a weak player (str below 15, class below 8) bounces off */
    if (advptr->str < 15 && advptr->class < 8) {
      advptr->hitpts -= b;
      prfmsg(BOUNC);
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
      /* a roll of 5 or less also stuns him */
      if (c <= 5) {
        prfmsg(OUTOFIT);
        advptr->stuntmr = 2;
      }
      outprf(usrnum);
      revive_or_ghost_player(advptr);
      return;
    }
    /* a stronger one does so when the roll a is below 10 */
    else if (advptr->str >= 15 && a < 10 && advptr->class < 8) {
      advptr->hitpts -= b;
      prfmsg(BOUNC);
      prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
      /* a roll of 5 or less also stuns him */
      if (c <= 5) {
        prfmsg(OUTOFIT);
        advptr->stuntmr = 2;
      }
      outprf(usrnum);
      revive_or_ghost_player(advptr);
      return;
    }
    /* in room 144 the door gives way to room 145 */
    else if (advptr->advrroom == 144) {
      enter_room_dark_by_class(145, advptr, "smashed in from the south");
      prfmsg(SMASHDN, advptr->secnam);
      send_to_room(144);
      return;
    }
    /* in room 154 the door gives way to room 155 */
    else if (advptr->advrroom == 154) {
      enter_room_dark_by_class(155, advptr, "smashed in from the north");
      prfmsg(SMASHDS, advptr->secnam);
      send_to_room(154);
      return;
    }
    /* in room 309 the door gives way to room 310 */
    else if (advptr->advrroom == 309) {
      enter_room_dark_by_class(310, advptr, "smashed in from the east");
      prfmsg(SMASHDW, advptr->secnam);
      send_to_room(309);
      return;
    }
    /* in room 218 the door gives way to room 219 */
    else if (advptr->advrroom == 218) {
      enter_room_dark_by_class(219, advptr, "smashed in from the east");
      prfmsg(SMASHDW, advptr->secnam);
      send_to_room(218);
      return;
    }
    /* in room 210 the door gives way to room 219 */
    else if (advptr->advrroom == 210) {
      enter_room_dark_by_class(219, advptr, "smashed in from the south");
      prfmsg(SMASHDN, advptr->secnam);
      send_to_room(210);
      return;
    }
    /* in room 321 the door gives way to room 323 */
    else if (advptr->advrroom == 321) {
      enter_room_dark_by_class(323, advptr, "smashed in from the east");
      prfmsg(SMASHDW, advptr->secnam);
      send_to_room(321);
      return;
    }
    /* in room 359 the door gives way to room 360 */
    else if (advptr->advrroom == 359) {
      enter_room_dark_by_class(360, advptr, "smashed in from the west");
      prfmsg(SMASHDE, advptr->secnam);
      send_to_room(359);
      return;
    }
    /* in room 462 the door gives way to room 463 */
    else if (advptr->advrroom == 462) {
      enter_room_dark_by_class(463, advptr, "smashed in from the north");
      prfmsg(SMASHDS, advptr->secnam);
      send_to_room(462);
      return;
    }
    /* in room 595 the door gives way to room 596 */
    else if (advptr->advrroom == 595) {
      enter_room_dark_by_class(596, advptr, "smashed in from the west");
      prfmsg(SMASHDE, advptr->secnam);
      send_to_room(595);
      return;
    }
    /* in room 596 the door gives way to room 599 */
    else if (advptr->advrroom == 596) {
      enter_room_dark_by_class(599, advptr, "smashed in from the north");
      prfmsg(SMASHDS, advptr->secnam);
      send_to_room(596);
      return;
    }
    /* in room 597 the door gives way to room 596 */
    else if (advptr->advrroom == 597) {
      enter_room_dark_by_class(596, advptr, "smashed in from the east");
      prfmsg(SMASHDW, advptr->secnam);
      send_to_room(597);
      return;
    }
    /* in room 627 the door gives way to room 631 */
    else if (advptr->advrroom == 627) {
      enter_room_dark_by_class(631, advptr, "smashed in from the south");
      prfmsg(SMASHDN, advptr->secnam);
      send_to_room(627);
      return;
    }
    /* in room 631 the door gives way to room 630 */
    else if (advptr->advrroom == 631) {
      enter_room_dark_by_class(630, advptr, "smashed in from the west");
      prfmsg(SMASHDE, advptr->secnam);
      send_to_room(631);
      return;
    }
    /* in room 632 the door gives way to room 633 */
    else if (advptr->advrroom == 632) {
      enter_room_dark_by_class(633, advptr, "smashed in from the south");
      prfmsg(SMASHDN, advptr->secnam);
      send_to_room(632);
      return;
    }
    /* in room 635 the door gives way to room 636 */
    else if (advptr->advrroom == 635) {
      enter_room_dark_by_class(636, advptr, "smashed in from the south");
      prfmsg(SMASHDN, advptr->secnam);
      send_to_room(635);
      return;
    }
    /* in room 636 the door gives way to room 637 */
    else if (advptr->advrroom == 636) {
      enter_room_dark_by_class(637, advptr, "smashed in from the east");
      prfmsg(SMASHDW, advptr->secnam);
      send_to_room(636);
      return;
    }
    /* in room 637 the door gives way to room 638 */
    else if (advptr->advrroom == 637) {
      enter_room_dark_by_class(638, advptr, "smashed in from the east");
      prfmsg(SMASHDW, advptr->secnam);
      send_to_room(637);
      return;
    }
    /* the massive door of room 646 is immovable */
    else if (advptr->advrroom == 646) {
      prfmsg(DOORWM);
    }
    /* any other room: "Smash what?" */
    else {
      prfmsg(SMASHW);
    }
  }
  /* "smash" and a word that names an item in this room */
  else if (margc >= 2 && (lootptr = find_item_here(margv[1])) != NULL) {
    /* only a chest can be smashed open */
    if (sameas(margv[1], "chest")) {
      /* a trap goes off when the roll f is above 50 */
      if (f > 50) {
        prfmsg(SETOFF);
        outprf(usrnum);
        /* the trap's kind is the roll d: stone for a while */
        if (d < 5) {
          prfmsg(TRAP1);
          outprf(usrnum);
          advptr->stone = 1;
        }
        /* the counter poison runs down and costs hit points */
        else if (d >= 5 && d < 50) {
          prfmsg(TRAP2);
          outprf(usrnum);
          advptr->poison = advptr->level * e;
        }
        /* blind for 4 turns */
        else if (d >= 50 && d < 75) {
          prfmsg(TRAP3);
          outprf(usrnum);
          advptr->blind = 4;
        } else {
          /* the deadly one: hit points off, maybe a ghost */
          prfmsg(TRAP4);
          outprf(usrnum);
          advptr->hitpts -= e * advptr->level;
          revive_or_ghost_player(advptr);
          prfmsg(HEASCRN, advptr->hitpts, advptr->hitmax);
          outprf(usrnum);
          remove_current_room_item(lootno);
          return;
        }
      }
      /* an empty chest (it dissolves into mist) */
      if (a <= 10) {
        remove_current_room_item(lootno);
        prfmsg(NOTING);
        prfmsg(CHESTS);
      }
      /* gold only (the roll a is 11 to 25) */
      else if (a > 10 && a <= 25) {
        /* the rooms 50 to 69 */
        if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
          d = throw_dice(10, 100);
          throw_dice(0, 15);
        }
        /* the rooms 70 to 151 */
        else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
          d = throw_dice(50, 250);
          throw_dice(0, 19);
        }
        /* the rooms 152 to 213 */
        else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
          d = throw_dice(100, 800);
          throw_dice(0, 34);
        }
        /* the rooms 214 to 599 */
        else if (advptr->advrroom >= 214 && advptr->advrroom <= 599) {
          d = throw_dice(150, 3000);
          throw_dice(0, 60);
        }
        /* every other room */
        else {
          d = throw_dice(1, 50);
          throw_dice(1, 15);
        }
        remove_current_room_item(lootno);
        prfmsg(CHEST1, d);
        outprf(usrnum);
        /* the gold is his; weight grows by a hundredth of it */
        advptr->gold += d;
        advptr->weight += d * 0.01;
        return;
      }
      /* an item (the roll a is 26 to 75) */
      else if (a > 25 && a <= 75) {
        /* the rooms 50 to 69 */
        if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
          throw_dice(10, 100);
          a = throw_dice(0, 15);
        }
        /* the rooms 70 to 151 */
        else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
          throw_dice(50, 250);
          a = throw_dice(0, 19);
        }
        /* the rooms 152 to 213 */
        else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
          throw_dice(100, 800);
          a = throw_dice(0, 34);
        }
        /* the rooms 214 to 599 */
        else if (advptr->advrroom >= 214 && advptr->advrroom <= 599) {
          throw_dice(150, 3000);
          a = throw_dice(0, 60);
        }
        /* every other room */
        else {
          throw_dice(1, 50);
          a = throw_dice(1, 15);
        }
        /* item 62 is swapped for another one of 63 to 70 */
        if (a == 62) {
          a = throw_dice(63, 71);
        }
        remove_current_room_item(lootno);
        /* a high g (above 900) always gives item 90 */
        if (g > 900) {
          a = 90;
        }
        put_current_room_item(&loots[a]);
        prfmsg(CHEST2, &loots[a]);
      }
      /* an item and gold (the roll a is above 75) */
      else {
        /* the rooms 50 to 69 */
        if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
          d = throw_dice(10, 100);
          a = throw_dice(0, 15);
        }
        /* the rooms 70 to 151 */
        else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
          d = throw_dice(50, 250);
          a = throw_dice(0, 19);
        }
        /* the rooms 152 to 213 */
        else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
          d = throw_dice(100, 800);
          a = throw_dice(0, 34);
        }
        /* the rooms 214 to 599 */
        else if (advptr->advrroom >= 214 && advptr->advrroom <= 599) {
          d = throw_dice(150, 3000);
          a = throw_dice(0, 60);
        }
        /* every other room */
        else {
          d = throw_dice(1, 50);
          a = throw_dice(1, 15);
        }
        if (a == 62) {
          a = throw_dice(63, 71);
        }
        if (g > 900) {
          a = 90;
        }
        remove_current_room_item(lootno);
        put_current_room_item(&loots[a]);
        prfmsg(CHEST3, &loots[a], d);
        outprf(usrnum);
        /* and the gold, as above */
        advptr->gold += d;
        advptr->weight += d * 0.01;
        return;
      }
    }
    /* an item that is not a chest */
    else {
      prfmsg(NOTING);
    }
  }
  /* "smash" and a word that names nothing here */
  else if (margc >= 2 && (lootptr = find_item_here(margv[1])) == NULL) {
    prfmsg(NOTING);
  } else {
    prfmsg(SMASHW);
  }
  /* the shared end: what was said is sent to the player */
  outprf(usrnum);
}

/*
2:9406  The report of the first weapon skill: what the player's skill
total (fight_exp, a signed long) means.  The total runs through 56 bands,
from none (the message NOWEPSK), under 250, then 250 to 400 and so on up
past 4096000, and the message of the band the total is in is printed
(FIGSK01 to FIGSK56).  Called by "check" with the word "weapon".
*/
/* Display the weapon skill. */
STATIC void show_weapon_skill(void) {
  setmbk(vmb);
  /* nothing learned yet */
  if (advptr->fight_exp == 0L) {
    prfmsg(NOWEPSK);
  }
  /* from nothing up to 250 */
  if (advptr->fight_exp > 0L && advptr->fight_exp < 250L) {
    prfmsg(FIGSK01);
  }
  /* from 250 up to 400 */
  if (advptr->fight_exp >= 250L && advptr->fight_exp < 400L) {
    prfmsg(FIGSK02);
  }
  /* from 400 up to 500 */
  if (advptr->fight_exp >= 400L && advptr->fight_exp < 500L) {
    prfmsg(FIGSK03);
  }
  /* from 500 up to 625 */
  if (advptr->fight_exp >= 500L && advptr->fight_exp < 625L) {
    prfmsg(FIGSK04);
  }
  /* from 625 up to 750 */
  if (advptr->fight_exp >= 625L && advptr->fight_exp < 750L) {
    prfmsg(FIGSK05);
  }
  /* from 750 up to 875 */
  if (advptr->fight_exp >= 750L && advptr->fight_exp < 875L) {
    prfmsg(FIGSK06);
  }
  /* from 875 up to 1000 */
  if (advptr->fight_exp >= 875L && advptr->fight_exp < 1000L) {
    prfmsg(FIGSK07);
  }
  /* from 1000 up to 1250 */
  if (advptr->fight_exp >= 1000L && advptr->fight_exp < 1250L) {
    prfmsg(FIGSK08);
  }
  /* from 1250 up to 1500 */
  if (advptr->fight_exp >= 1250L && advptr->fight_exp < 1500L) {
    prfmsg(FIGSK09);
  }
  /* from 1500 up to 1750 */
  if (advptr->fight_exp >= 1500L && advptr->fight_exp < 1750L) {
    prfmsg(FIGSK10);
  }
  /* from 1750 up to 2000 */
  if (advptr->fight_exp >= 1750L && advptr->fight_exp < 2000L) {
    prfmsg(FIGSK11);
  }
  /* from 2000 up to 2500 */
  if (advptr->fight_exp >= 2000L && advptr->fight_exp < 2500L) {
    prfmsg(FIGSK12);
  }
  /* from 2500 up to 3000 */
  if (advptr->fight_exp >= 2500L && advptr->fight_exp < 3000L) {
    prfmsg(FIGSK13);
  }
  /* from 3000 up to 3500 */
  if (advptr->fight_exp >= 3000L && advptr->fight_exp < 3500L) {
    prfmsg(FIGSK14);
  }
  /* from 3500 up to 4000 */
  if (advptr->fight_exp >= 3500L && advptr->fight_exp < 4000L) {
    prfmsg(FIGSK15);
  }
  /* from 4000 up to 5000 */
  if (advptr->fight_exp >= 4000L && advptr->fight_exp < 5000L) {
    prfmsg(FIGSK16);
  }
  /* from 5000 up to 6000 */
  if (advptr->fight_exp >= 5000L && advptr->fight_exp < 6000L) {
    prfmsg(FIGSK17);
  }
  /* from 6000 up to 7000 */
  if (advptr->fight_exp >= 6000L && advptr->fight_exp < 7000L) {
    prfmsg(FIGSK18);
  }
  /* from 7000 up to 8000 */
  if (advptr->fight_exp >= 7000L && advptr->fight_exp < 8000L) {
    prfmsg(FIGSK19);
  }
  /* from 8000 up to 10000 */
  if (advptr->fight_exp >= 8000L && advptr->fight_exp < 10000L) {
    prfmsg(FIGSK20);
  }
  /* from 10000 up to 12000 */
  if (advptr->fight_exp >= 10000L && advptr->fight_exp < 12000L) {
    prfmsg(FIGSK21);
  }
  /* from 12000 up to 14000 */
  if (advptr->fight_exp >= 12000L && advptr->fight_exp < 14000L) {
    prfmsg(FIGSK22);
  }
  /* from 14000 up to 16000 */
  if (advptr->fight_exp >= 14000L && advptr->fight_exp < 16000L) {
    prfmsg(FIGSK23);
  }
  /* from 16000 up to 20000 */
  if (advptr->fight_exp >= 16000L && advptr->fight_exp < 20000L) {
    prfmsg(FIGSK24);
  }
  /* from 20000 up to 24000 */
  if (advptr->fight_exp >= 20000L && advptr->fight_exp < 24000L) {
    prfmsg(FIGSK25);
  }
  /* from 24000 up to 28000 */
  if (advptr->fight_exp >= 24000L && advptr->fight_exp < 28000L) {
    prfmsg(FIGSK26);
  }
  /* from 28000 up to 32000 */
  if (advptr->fight_exp >= 28000L && advptr->fight_exp < 32000L) {
    prfmsg(FIGSK27);
  }
  /* from 32000 up to 40000 */
  if (advptr->fight_exp >= 32000L && advptr->fight_exp < 40000L) {
    prfmsg(FIGSK28);
  }
  /* from 40000 up to 48000 */
  if (advptr->fight_exp >= 40000L && advptr->fight_exp < 48000L) {
    prfmsg(FIGSK29);
  }
  /* from 48000 up to 56000 */
  if (advptr->fight_exp >= 48000L && advptr->fight_exp < 56000L) {
    prfmsg(FIGSK30);
  }
  /* from 56000 up to 64000 */
  if (advptr->fight_exp >= 56000L && advptr->fight_exp < 64000L) {
    prfmsg(FIGSK31);
  }
  /* from 64000 up to 80000 */
  if (advptr->fight_exp >= 64000L && advptr->fight_exp < 80000L) {
    prfmsg(FIGSK32);
  }
  /* from 80000 up to 96000 */
  if (advptr->fight_exp >= 80000L && advptr->fight_exp < 96000L) {
    prfmsg(FIGSK33);
  }
  /* from 96000 up to 112000 */
  if (advptr->fight_exp >= 96000L && advptr->fight_exp < 112000L) {
    prfmsg(FIGSK34);
  }
  /* from 112000 up to 128000 */
  if (advptr->fight_exp >= 112000L && advptr->fight_exp < 128000L) {
    prfmsg(FIGSK35);
  }
  /* from 128000 up to 160000 */
  if (advptr->fight_exp >= 128000L && advptr->fight_exp < 160000L) {
    prfmsg(FIGSK36);
  }
  /* from 160000 up to 192000 */
  if (advptr->fight_exp >= 160000L && advptr->fight_exp < 192000L) {
    prfmsg(FIGSK37);
  }
  /* from 192000 up to 224000 */
  if (advptr->fight_exp >= 192000L && advptr->fight_exp < 224000L) {
    prfmsg(FIGSK38);
  }
  /* from 224000 up to 256000 */
  if (advptr->fight_exp >= 224000L && advptr->fight_exp < 256000L) {
    prfmsg(FIGSK39);
  }
  /* from 256000 up to 320000 */
  if (advptr->fight_exp >= 256000L && advptr->fight_exp < 320000L) {
    prfmsg(FIGSK40);
  }
  /* from 320000 up to 384000 */
  if (advptr->fight_exp >= 320000L && advptr->fight_exp < 384000L) {
    prfmsg(FIGSK41);
  }
  /* from 384000 up to 448000 */
  if (advptr->fight_exp >= 384000L && advptr->fight_exp < 448000L) {
    prfmsg(FIGSK42);
  }
  /* from 448000 up to 512000 */
  if (advptr->fight_exp >= 448000L && advptr->fight_exp < 512000L) {
    prfmsg(FIGSK43);
  }
  /* from 512000 up to 640000 */
  if (advptr->fight_exp >= 512000L && advptr->fight_exp < 640000L) {
    prfmsg(FIGSK44);
  }
  /* from 640000 up to 768000 */
  if (advptr->fight_exp >= 640000L && advptr->fight_exp < 768000L) {
    prfmsg(FIGSK45);
  }
  /* from 768000 up to 896000 */
  if (advptr->fight_exp >= 768000L && advptr->fight_exp < 896000L) {
    prfmsg(FIGSK46);
  }
  /* from 896000 up to 1024000 */
  if (advptr->fight_exp >= 896000L && advptr->fight_exp < 1024000L) {
    prfmsg(FIGSK47);
  }
  /* from 1024000 up to 1280000 */
  if (advptr->fight_exp >= 1024000L && advptr->fight_exp < 1280000L) {
    prfmsg(FIGSK48);
  }
  /* from 1280000 up to 1536000 */
  if (advptr->fight_exp >= 1280000L && advptr->fight_exp < 1536000L) {
    prfmsg(FIGSK49);
  }
  /* from 1536000 up to 1792000 */
  if (advptr->fight_exp >= 1536000L && advptr->fight_exp < 1792000L) {
    prfmsg(FIGSK50);
  }
  /* from 1792000 up to 2048000 */
  if (advptr->fight_exp >= 1792000L && advptr->fight_exp < 2048000L) {
    prfmsg(FIGSK51);
  }
  /* from 2048000 up to 2560000 */
  if (advptr->fight_exp >= 2048000L && advptr->fight_exp < 2560000L) {
    prfmsg(FIGSK52);
  }
  /* from 2560000 up to 3072000 */
  if (advptr->fight_exp >= 2560000L && advptr->fight_exp < 3072000L) {
    prfmsg(FIGSK53);
  }
  /* from 3072000 up to 3584000 */
  if (advptr->fight_exp >= 3072000L && advptr->fight_exp < 3584000L) {
    prfmsg(FIGSK54);
  }
  /* from 3584000 up to 4096000 */
  if (advptr->fight_exp >= 3584000L && advptr->fight_exp < 4096000L) {
    prfmsg(FIGSK55);
  }
  /* 4096000 and more */
  if (advptr->fight_exp >= 4096000L) {
    prfmsg(FIGSK56);
  }
}

/*
2:A2CE  The report of the magic skill: what the player's skill
total (wizard_exp, a signed long) means.  The total runs through 56 bands,
from none (the message NOMAGSK), under 250, then 250 to 400 and so on up
past 4096000, and the message of the band the total is in is printed
(MAGSK01 to MAGSK56).  Called by "check" with the word "magic".
*/
/* Display the magic skill. */
STATIC void show_magic_skill(void) {
  setmbk(vmb);
  /* nothing learned yet */
  if (advptr->wizard_exp == 0L) {
    prfmsg(NOMAGSK);
  }
  /* from nothing up to 250 */
  if (advptr->wizard_exp > 0L && advptr->wizard_exp < 250L) {
    prfmsg(MAGSK01);
  }
  /* from 250 up to 400 */
  if (advptr->wizard_exp >= 250L && advptr->wizard_exp < 400L) {
    prfmsg(MAGSK02);
  }
  /* from 400 up to 500 */
  if (advptr->wizard_exp >= 400L && advptr->wizard_exp < 500L) {
    prfmsg(MAGSK03);
  }
  /* from 500 up to 625 */
  if (advptr->wizard_exp >= 500L && advptr->wizard_exp < 625L) {
    prfmsg(MAGSK04);
  }
  /* from 625 up to 750 */
  if (advptr->wizard_exp >= 625L && advptr->wizard_exp < 750L) {
    prfmsg(MAGSK05);
  }
  /* from 750 up to 875 */
  if (advptr->wizard_exp >= 750L && advptr->wizard_exp < 875L) {
    prfmsg(MAGSK06);
  }
  /* from 875 up to 1000 */
  if (advptr->wizard_exp >= 875L && advptr->wizard_exp < 1000L) {
    prfmsg(MAGSK07);
  }
  /* from 1000 up to 1250 */
  if (advptr->wizard_exp >= 1000L && advptr->wizard_exp < 1250L) {
    prfmsg(MAGSK08);
  }
  /* from 1250 up to 1500 */
  if (advptr->wizard_exp >= 1250L && advptr->wizard_exp < 1500L) {
    prfmsg(MAGSK09);
  }
  /* from 1500 up to 1750 */
  if (advptr->wizard_exp >= 1500L && advptr->wizard_exp < 1750L) {
    prfmsg(MAGSK10);
  }
  /* from 1750 up to 2000 */
  if (advptr->wizard_exp >= 1750L && advptr->wizard_exp < 2000L) {
    prfmsg(MAGSK11);
  }
  /* from 2000 up to 2500 */
  if (advptr->wizard_exp >= 2000L && advptr->wizard_exp < 2500L) {
    prfmsg(MAGSK12);
  }
  /* from 2500 up to 3000 */
  if (advptr->wizard_exp >= 2500L && advptr->wizard_exp < 3000L) {
    prfmsg(MAGSK13);
  }
  /* from 3000 up to 3500 */
  if (advptr->wizard_exp >= 3000L && advptr->wizard_exp < 3500L) {
    prfmsg(MAGSK14);
  }
  /* from 3500 up to 4000 */
  if (advptr->wizard_exp >= 3500L && advptr->wizard_exp < 4000L) {
    prfmsg(MAGSK15);
  }
  /* from 4000 up to 5000 */
  if (advptr->wizard_exp >= 4000L && advptr->wizard_exp < 5000L) {
    prfmsg(MAGSK16);
  }
  /* from 5000 up to 6000 */
  if (advptr->wizard_exp >= 5000L && advptr->wizard_exp < 6000L) {
    prfmsg(MAGSK17);
  }
  /* from 6000 up to 7000 */
  if (advptr->wizard_exp >= 6000L && advptr->wizard_exp < 7000L) {
    prfmsg(MAGSK18);
  }
  /* from 7000 up to 8000 */
  if (advptr->wizard_exp >= 7000L && advptr->wizard_exp < 8000L) {
    prfmsg(MAGSK19);
  }
  /* from 8000 up to 10000 */
  if (advptr->wizard_exp >= 8000L && advptr->wizard_exp < 10000L) {
    prfmsg(MAGSK20);
  }
  /* from 10000 up to 12000 */
  if (advptr->wizard_exp >= 10000L && advptr->wizard_exp < 12000L) {
    prfmsg(MAGSK21);
  }
  /* from 12000 up to 14000 */
  if (advptr->wizard_exp >= 12000L && advptr->wizard_exp < 14000L) {
    prfmsg(MAGSK22);
  }
  /* from 14000 up to 16000 */
  if (advptr->wizard_exp >= 14000L && advptr->wizard_exp < 16000L) {
    prfmsg(MAGSK23);
  }
  /* from 16000 up to 20000 */
  if (advptr->wizard_exp >= 16000L && advptr->wizard_exp < 20000L) {
    prfmsg(MAGSK24);
  }
  /* from 20000 up to 24000 */
  if (advptr->wizard_exp >= 20000L && advptr->wizard_exp < 24000L) {
    prfmsg(MAGSK25);
  }
  /* from 24000 up to 28000 */
  if (advptr->wizard_exp >= 24000L && advptr->wizard_exp < 28000L) {
    prfmsg(MAGSK26);
  }
  /* from 28000 up to 32000 */
  if (advptr->wizard_exp >= 28000L && advptr->wizard_exp < 32000L) {
    prfmsg(MAGSK27);
  }
  /* from 32000 up to 40000 */
  if (advptr->wizard_exp >= 32000L && advptr->wizard_exp < 40000L) {
    prfmsg(MAGSK28);
  }
  /* from 40000 up to 48000 */
  if (advptr->wizard_exp >= 40000L && advptr->wizard_exp < 48000L) {
    prfmsg(MAGSK29);
  }
  /* from 48000 up to 56000 */
  if (advptr->wizard_exp >= 48000L && advptr->wizard_exp < 56000L) {
    prfmsg(MAGSK30);
  }
  /* from 56000 up to 64000 */
  if (advptr->wizard_exp >= 56000L && advptr->wizard_exp < 64000L) {
    prfmsg(MAGSK31);
  }
  /* from 64000 up to 80000 */
  if (advptr->wizard_exp >= 64000L && advptr->wizard_exp < 80000L) {
    prfmsg(MAGSK32);
  }
  /* from 80000 up to 96000 */
  if (advptr->wizard_exp >= 80000L && advptr->wizard_exp < 96000L) {
    prfmsg(MAGSK33);
  }
  /* from 96000 up to 112000 */
  if (advptr->wizard_exp >= 96000L && advptr->wizard_exp < 112000L) {
    prfmsg(MAGSK34);
  }
  /* from 112000 up to 128000 */
  if (advptr->wizard_exp >= 112000L && advptr->wizard_exp < 128000L) {
    prfmsg(MAGSK35);
  }
  /* from 128000 up to 160000 */
  if (advptr->wizard_exp >= 128000L && advptr->wizard_exp < 160000L) {
    prfmsg(MAGSK36);
  }
  /* from 160000 up to 192000 */
  if (advptr->wizard_exp >= 160000L && advptr->wizard_exp < 192000L) {
    prfmsg(MAGSK37);
  }
  /* from 192000 up to 224000 */
  if (advptr->wizard_exp >= 192000L && advptr->wizard_exp < 224000L) {
    prfmsg(MAGSK38);
  }
  /* from 224000 up to 256000 */
  if (advptr->wizard_exp >= 224000L && advptr->wizard_exp < 256000L) {
    prfmsg(MAGSK39);
  }
  /* from 256000 up to 320000 */
  if (advptr->wizard_exp >= 256000L && advptr->wizard_exp < 320000L) {
    prfmsg(MAGSK40);
  }
  /* from 320000 up to 384000 */
  if (advptr->wizard_exp >= 320000L && advptr->wizard_exp < 384000L) {
    prfmsg(MAGSK41);
  }
  /* from 384000 up to 448000 */
  if (advptr->wizard_exp >= 384000L && advptr->wizard_exp < 448000L) {
    prfmsg(MAGSK42);
  }
  /* from 448000 up to 512000 */
  if (advptr->wizard_exp >= 448000L && advptr->wizard_exp < 512000L) {
    prfmsg(MAGSK43);
  }
  /* from 512000 up to 640000 */
  if (advptr->wizard_exp >= 512000L && advptr->wizard_exp < 640000L) {
    prfmsg(MAGSK44);
  }
  /* from 640000 up to 768000 */
  if (advptr->wizard_exp >= 640000L && advptr->wizard_exp < 768000L) {
    prfmsg(MAGSK45);
  }
  /* from 768000 up to 896000 */
  if (advptr->wizard_exp >= 768000L && advptr->wizard_exp < 896000L) {
    prfmsg(MAGSK46);
  }
  /* from 896000 up to 1024000 */
  if (advptr->wizard_exp >= 896000L && advptr->wizard_exp < 1024000L) {
    prfmsg(MAGSK47);
  }
  /* from 1024000 up to 1280000 */
  if (advptr->wizard_exp >= 1024000L && advptr->wizard_exp < 1280000L) {
    prfmsg(MAGSK48);
  }
  /* from 1280000 up to 1536000 */
  if (advptr->wizard_exp >= 1280000L && advptr->wizard_exp < 1536000L) {
    prfmsg(MAGSK49);
  }
  /* from 1536000 up to 1792000 */
  if (advptr->wizard_exp >= 1536000L && advptr->wizard_exp < 1792000L) {
    prfmsg(MAGSK50);
  }
  /* from 1792000 up to 2048000 */
  if (advptr->wizard_exp >= 1792000L && advptr->wizard_exp < 2048000L) {
    prfmsg(MAGSK51);
  }
  /* from 2048000 up to 2560000 */
  if (advptr->wizard_exp >= 2048000L && advptr->wizard_exp < 2560000L) {
    prfmsg(MAGSK52);
  }
  /* from 2560000 up to 3072000 */
  if (advptr->wizard_exp >= 2560000L && advptr->wizard_exp < 3072000L) {
    prfmsg(MAGSK53);
  }
  /* from 3072000 up to 3584000 */
  if (advptr->wizard_exp >= 3072000L && advptr->wizard_exp < 3584000L) {
    prfmsg(MAGSK54);
  }
  /* from 3584000 up to 4096000 */
  if (advptr->wizard_exp >= 3584000L && advptr->wizard_exp < 4096000L) {
    prfmsg(MAGSK55);
  }
  /* 4096000 and more */
  if (advptr->wizard_exp >= 4096000L) {
    prfmsg(MAGSK56);
  }
}

/*
2:B196  The report of the prayer skill: what the player's skill
total (priest_exp, a signed long) means.  The total runs through 56 bands,
from none (the message NOPRASK), under 250, then 250 to 400 and so on up
past 4096000, and the message of the band the total is in is printed
(PRISK01 to PRISK56).  Called by "check" with the word "prayer".
*/
/* Display the prayer skill. */
STATIC void show_prayer_skill(void) {
  setmbk(vmb);
  /* nothing learned yet */
  if (advptr->priest_exp == 0L) {
    prfmsg(NOPRASK);
  }
  /* from nothing up to 250 */
  if (advptr->priest_exp > 0L && advptr->priest_exp < 250L) {
    prfmsg(PRISK01);
  }
  /* from 250 up to 400 */
  if (advptr->priest_exp >= 250L && advptr->priest_exp < 400L) {
    prfmsg(PRISK02);
  }
  /* from 400 up to 500 */
  if (advptr->priest_exp >= 400L && advptr->priest_exp < 500L) {
    prfmsg(PRISK03);
  }
  /* from 500 up to 625 */
  if (advptr->priest_exp >= 500L && advptr->priest_exp < 625L) {
    prfmsg(PRISK04);
  }
  /* from 625 up to 750 */
  if (advptr->priest_exp >= 625L && advptr->priest_exp < 750L) {
    prfmsg(PRISK05);
  }
  /* from 750 up to 875 */
  if (advptr->priest_exp >= 750L && advptr->priest_exp < 875L) {
    prfmsg(PRISK06);
  }
  /* from 875 up to 1000 */
  if (advptr->priest_exp >= 875L && advptr->priest_exp < 1000L) {
    prfmsg(PRISK07);
  }
  /* from 1000 up to 1250 */
  if (advptr->priest_exp >= 1000L && advptr->priest_exp < 1250L) {
    prfmsg(PRISK08);
  }
  /* from 1250 up to 1500 */
  if (advptr->priest_exp >= 1250L && advptr->priest_exp < 1500L) {
    prfmsg(PRISK09);
  }
  /* from 1500 up to 1750 */
  if (advptr->priest_exp >= 1500L && advptr->priest_exp < 1750L) {
    prfmsg(PRISK10);
  }
  /* from 1750 up to 2000 */
  if (advptr->priest_exp >= 1750L && advptr->priest_exp < 2000L) {
    prfmsg(PRISK11);
  }
  /* from 2000 up to 2500 */
  if (advptr->priest_exp >= 2000L && advptr->priest_exp < 2500L) {
    prfmsg(PRISK12);
  }
  /* from 2500 up to 3000 */
  if (advptr->priest_exp >= 2500L && advptr->priest_exp < 3000L) {
    prfmsg(PRISK13);
  }
  /* from 3000 up to 3500 */
  if (advptr->priest_exp >= 3000L && advptr->priest_exp < 3500L) {
    prfmsg(PRISK14);
  }
  /* from 3500 up to 4000 */
  if (advptr->priest_exp >= 3500L && advptr->priest_exp < 4000L) {
    prfmsg(PRISK15);
  }
  /* from 4000 up to 5000 */
  if (advptr->priest_exp >= 4000L && advptr->priest_exp < 5000L) {
    prfmsg(PRISK16);
  }
  /* from 5000 up to 6000 */
  if (advptr->priest_exp >= 5000L && advptr->priest_exp < 6000L) {
    prfmsg(PRISK17);
  }
  /* from 6000 up to 7000 */
  if (advptr->priest_exp >= 6000L && advptr->priest_exp < 7000L) {
    prfmsg(PRISK18);
  }
  /* from 7000 up to 8000 */
  if (advptr->priest_exp >= 7000L && advptr->priest_exp < 8000L) {
    prfmsg(PRISK19);
  }
  /* from 8000 up to 10000 */
  if (advptr->priest_exp >= 8000L && advptr->priest_exp < 10000L) {
    prfmsg(PRISK20);
  }
  /* from 10000 up to 12000 */
  if (advptr->priest_exp >= 10000L && advptr->priest_exp < 12000L) {
    prfmsg(PRISK21);
  }
  /* from 12000 up to 14000 */
  if (advptr->priest_exp >= 12000L && advptr->priest_exp < 14000L) {
    prfmsg(PRISK22);
  }
  /* from 14000 up to 16000 */
  if (advptr->priest_exp >= 14000L && advptr->priest_exp < 16000L) {
    prfmsg(PRISK23);
  }
  /* from 16000 up to 20000 */
  if (advptr->priest_exp >= 16000L && advptr->priest_exp < 20000L) {
    prfmsg(PRISK24);
  }
  /* from 20000 up to 24000 */
  if (advptr->priest_exp >= 20000L && advptr->priest_exp < 24000L) {
    prfmsg(PRISK25);
  }
  /* from 24000 up to 28000 */
  if (advptr->priest_exp >= 24000L && advptr->priest_exp < 28000L) {
    prfmsg(PRISK26);
  }
  /* from 28000 up to 32000 */
  if (advptr->priest_exp >= 28000L && advptr->priest_exp < 32000L) {
    prfmsg(PRISK27);
  }
  /* from 32000 up to 40000 */
  if (advptr->priest_exp >= 32000L && advptr->priest_exp < 40000L) {
    prfmsg(PRISK28);
  }
  /* from 40000 up to 48000 */
  if (advptr->priest_exp >= 40000L && advptr->priest_exp < 48000L) {
    prfmsg(PRISK29);
  }
  /* from 48000 up to 56000 */
  if (advptr->priest_exp >= 48000L && advptr->priest_exp < 56000L) {
    prfmsg(PRISK30);
  }
  /* from 56000 up to 64000 */
  if (advptr->priest_exp >= 56000L && advptr->priest_exp < 64000L) {
    prfmsg(PRISK31);
  }
  /* from 64000 up to 80000 */
  if (advptr->priest_exp >= 64000L && advptr->priest_exp < 80000L) {
    prfmsg(PRISK32);
  }
  /* from 80000 up to 96000 */
  if (advptr->priest_exp >= 80000L && advptr->priest_exp < 96000L) {
    prfmsg(PRISK33);
  }
  /* from 96000 up to 112000 */
  if (advptr->priest_exp >= 96000L && advptr->priest_exp < 112000L) {
    prfmsg(PRISK34);
  }
  /* from 112000 up to 128000 */
  if (advptr->priest_exp >= 112000L && advptr->priest_exp < 128000L) {
    prfmsg(PRISK35);
  }
  /* from 128000 up to 160000 */
  if (advptr->priest_exp >= 128000L && advptr->priest_exp < 160000L) {
    prfmsg(PRISK36);
  }
  /* from 160000 up to 192000 */
  if (advptr->priest_exp >= 160000L && advptr->priest_exp < 192000L) {
    prfmsg(PRISK37);
  }
  /* from 192000 up to 224000 */
  if (advptr->priest_exp >= 192000L && advptr->priest_exp < 224000L) {
    prfmsg(PRISK38);
  }
  /* from 224000 up to 256000 */
  if (advptr->priest_exp >= 224000L && advptr->priest_exp < 256000L) {
    prfmsg(PRISK39);
  }
  /* from 256000 up to 320000 */
  if (advptr->priest_exp >= 256000L && advptr->priest_exp < 320000L) {
    prfmsg(PRISK40);
  }
  /* from 320000 up to 384000 */
  if (advptr->priest_exp >= 320000L && advptr->priest_exp < 384000L) {
    prfmsg(PRISK41);
  }
  /* from 384000 up to 448000 */
  if (advptr->priest_exp >= 384000L && advptr->priest_exp < 448000L) {
    prfmsg(PRISK42);
  }
  /* from 448000 up to 512000 */
  if (advptr->priest_exp >= 448000L && advptr->priest_exp < 512000L) {
    prfmsg(PRISK43);
  }
  /* from 512000 up to 640000 */
  if (advptr->priest_exp >= 512000L && advptr->priest_exp < 640000L) {
    prfmsg(PRISK44);
  }
  /* from 640000 up to 768000 */
  if (advptr->priest_exp >= 640000L && advptr->priest_exp < 768000L) {
    prfmsg(PRISK45);
  }
  /* from 768000 up to 896000 */
  if (advptr->priest_exp >= 768000L && advptr->priest_exp < 896000L) {
    prfmsg(PRISK46);
  }
  /* from 896000 up to 1024000 */
  if (advptr->priest_exp >= 896000L && advptr->priest_exp < 1024000L) {
    prfmsg(PRISK47);
  }
  /* from 1024000 up to 1280000 */
  if (advptr->priest_exp >= 1024000L && advptr->priest_exp < 1280000L) {
    prfmsg(PRISK48);
  }
  /* from 1280000 up to 1536000 */
  if (advptr->priest_exp >= 1280000L && advptr->priest_exp < 1536000L) {
    prfmsg(PRISK49);
  }
  /* from 1536000 up to 1792000 */
  if (advptr->priest_exp >= 1536000L && advptr->priest_exp < 1792000L) {
    prfmsg(PRISK50);
  }
  /* from 1792000 up to 2048000 */
  if (advptr->priest_exp >= 1792000L && advptr->priest_exp < 2048000L) {
    prfmsg(PRISK51);
  }
  /* from 2048000 up to 2560000 */
  if (advptr->priest_exp >= 2048000L && advptr->priest_exp < 2560000L) {
    prfmsg(PRISK52);
  }
  /* from 2560000 up to 3072000 */
  if (advptr->priest_exp >= 2560000L && advptr->priest_exp < 3072000L) {
    prfmsg(PRISK53);
  }
  /* from 3072000 up to 3584000 */
  if (advptr->priest_exp >= 3072000L && advptr->priest_exp < 3584000L) {
    prfmsg(PRISK54);
  }
  /* from 3584000 up to 4096000 */
  if (advptr->priest_exp >= 3584000L && advptr->priest_exp < 4096000L) {
    prfmsg(PRISK55);
  }
  /* 4096000 and more */
  if (advptr->priest_exp >= 4096000L) {
    prfmsg(PRISK56);
  }
}

/*
2:C05E  The report of the hand-to-hand skill: what the player's skill
total (martial_exp, a signed long) means.  The total runs through 56 bands,
from none (the message NOHANSK), under 250, then 250 to 400 and so on up
past 4096000, and the message of the band the total is in is printed
(HANSK01 to HANSK56).  Called by "check" with the word "hand".
*/
/* Display the hand skill. */
STATIC void show_hand_skill(void) {
  setmbk(vmb);
  /* nothing learned yet */
  if (advptr->martial_exp == 0L) {
    prfmsg(NOHANSK);
  }
  /* from nothing up to 250 */
  if (advptr->martial_exp > 0L && advptr->martial_exp < 250L) {
    prfmsg(HANSK01);
  }
  /* from 250 up to 400 */
  if (advptr->martial_exp >= 250L && advptr->martial_exp < 400L) {
    prfmsg(HANSK02);
  }
  /* from 400 up to 500 */
  if (advptr->martial_exp >= 400L && advptr->martial_exp < 500L) {
    prfmsg(HANSK03);
  }
  /* from 500 up to 625 */
  if (advptr->martial_exp >= 500L && advptr->martial_exp < 625L) {
    prfmsg(HANSK04);
  }
  /* from 625 up to 750 */
  if (advptr->martial_exp >= 625L && advptr->martial_exp < 750L) {
    prfmsg(HANSK05);
  }
  /* from 750 up to 875 */
  if (advptr->martial_exp >= 750L && advptr->martial_exp < 875L) {
    prfmsg(HANSK06);
  }
  /* from 875 up to 1000 */
  if (advptr->martial_exp >= 875L && advptr->martial_exp < 1000L) {
    prfmsg(HANSK07);
  }
  /* from 1000 up to 1250 */
  if (advptr->martial_exp >= 1000L && advptr->martial_exp < 1250L) {
    prfmsg(HANSK08);
  }
  /* from 1250 up to 1500 */
  if (advptr->martial_exp >= 1250L && advptr->martial_exp < 1500L) {
    prfmsg(HANSK09);
  }
  /* from 1500 up to 1750 */
  if (advptr->martial_exp >= 1500L && advptr->martial_exp < 1750L) {
    prfmsg(HANSK10);
  }
  /* from 1750 up to 2000 */
  if (advptr->martial_exp >= 1750L && advptr->martial_exp < 2000L) {
    prfmsg(HANSK11);
  }
  /* from 2000 up to 2500 */
  if (advptr->martial_exp >= 2000L && advptr->martial_exp < 2500L) {
    prfmsg(HANSK12);
  }
  /* from 2500 up to 3000 */
  if (advptr->martial_exp >= 2500L && advptr->martial_exp < 3000L) {
    prfmsg(HANSK13);
  }
  /* from 3000 up to 3500 */
  if (advptr->martial_exp >= 3000L && advptr->martial_exp < 3500L) {
    prfmsg(HANSK14);
  }
  /* from 3500 up to 4000 */
  if (advptr->martial_exp >= 3500L && advptr->martial_exp < 4000L) {
    prfmsg(HANSK15);
  }
  /* from 4000 up to 5000 */
  if (advptr->martial_exp >= 4000L && advptr->martial_exp < 5000L) {
    prfmsg(HANSK16);
  }
  /* from 5000 up to 6000 */
  if (advptr->martial_exp >= 5000L && advptr->martial_exp < 6000L) {
    prfmsg(HANSK17);
  }
  /* from 6000 up to 7000 */
  if (advptr->martial_exp >= 6000L && advptr->martial_exp < 7000L) {
    prfmsg(HANSK18);
  }
  /* from 7000 up to 8000 */
  if (advptr->martial_exp >= 7000L && advptr->martial_exp < 8000L) {
    prfmsg(HANSK19);
  }
  /* from 8000 up to 10000 */
  if (advptr->martial_exp >= 8000L && advptr->martial_exp < 10000L) {
    prfmsg(HANSK20);
  }
  /* from 10000 up to 12000 */
  if (advptr->martial_exp >= 10000L && advptr->martial_exp < 12000L) {
    prfmsg(HANSK21);
  }
  /* from 12000 up to 14000 */
  if (advptr->martial_exp >= 12000L && advptr->martial_exp < 14000L) {
    prfmsg(HANSK22);
  }
  /* from 14000 up to 16000 */
  if (advptr->martial_exp >= 14000L && advptr->martial_exp < 16000L) {
    prfmsg(HANSK23);
  }
  /* from 16000 up to 20000 */
  if (advptr->martial_exp >= 16000L && advptr->martial_exp < 20000L) {
    prfmsg(HANSK24);
  }
  /* from 20000 up to 24000 */
  if (advptr->martial_exp >= 20000L && advptr->martial_exp < 24000L) {
    prfmsg(HANSK25);
  }
  /* from 24000 up to 28000 */
  if (advptr->martial_exp >= 24000L && advptr->martial_exp < 28000L) {
    prfmsg(HANSK26);
  }
  /* from 28000 up to 32000 */
  if (advptr->martial_exp >= 28000L && advptr->martial_exp < 32000L) {
    prfmsg(HANSK27);
  }
  /* from 32000 up to 40000 */
  if (advptr->martial_exp >= 32000L && advptr->martial_exp < 40000L) {
    prfmsg(HANSK28);
  }
  /* from 40000 up to 48000 */
  if (advptr->martial_exp >= 40000L && advptr->martial_exp < 48000L) {
    prfmsg(HANSK29);
  }
  /* from 48000 up to 56000 */
  if (advptr->martial_exp >= 48000L && advptr->martial_exp < 56000L) {
    prfmsg(HANSK30);
  }
  /* from 56000 up to 64000 */
  if (advptr->martial_exp >= 56000L && advptr->martial_exp < 64000L) {
    prfmsg(HANSK31);
  }
  /* from 64000 up to 80000 */
  if (advptr->martial_exp >= 64000L && advptr->martial_exp < 80000L) {
    prfmsg(HANSK32);
  }
  /* from 80000 up to 96000 */
  if (advptr->martial_exp >= 80000L && advptr->martial_exp < 96000L) {
    prfmsg(HANSK33);
  }
  /* from 96000 up to 112000 */
  if (advptr->martial_exp >= 96000L && advptr->martial_exp < 112000L) {
    prfmsg(HANSK34);
  }
  /* from 112000 up to 128000 */
  if (advptr->martial_exp >= 112000L && advptr->martial_exp < 128000L) {
    prfmsg(HANSK35);
  }
  /* from 128000 up to 160000 */
  if (advptr->martial_exp >= 128000L && advptr->martial_exp < 160000L) {
    prfmsg(HANSK36);
  }
  /* from 160000 up to 192000 */
  if (advptr->martial_exp >= 160000L && advptr->martial_exp < 192000L) {
    prfmsg(HANSK37);
  }
  /* from 192000 up to 224000 */
  if (advptr->martial_exp >= 192000L && advptr->martial_exp < 224000L) {
    prfmsg(HANSK38);
  }
  /* from 224000 up to 256000 */
  if (advptr->martial_exp >= 224000L && advptr->martial_exp < 256000L) {
    prfmsg(HANSK39);
  }
  /* from 256000 up to 320000 */
  if (advptr->martial_exp >= 256000L && advptr->martial_exp < 320000L) {
    prfmsg(HANSK40);
  }
  /* from 320000 up to 384000 */
  if (advptr->martial_exp >= 320000L && advptr->martial_exp < 384000L) {
    prfmsg(HANSK41);
  }
  /* from 384000 up to 448000 */
  if (advptr->martial_exp >= 384000L && advptr->martial_exp < 448000L) {
    prfmsg(HANSK42);
  }
  /* from 448000 up to 512000 */
  if (advptr->martial_exp >= 448000L && advptr->martial_exp < 512000L) {
    prfmsg(HANSK43);
  }
  /* from 512000 up to 640000 */
  if (advptr->martial_exp >= 512000L && advptr->martial_exp < 640000L) {
    prfmsg(HANSK44);
  }
  /* from 640000 up to 768000 */
  if (advptr->martial_exp >= 640000L && advptr->martial_exp < 768000L) {
    prfmsg(HANSK45);
  }
  /* from 768000 up to 896000 */
  if (advptr->martial_exp >= 768000L && advptr->martial_exp < 896000L) {
    prfmsg(HANSK46);
  }
  /* from 896000 up to 1024000 */
  if (advptr->martial_exp >= 896000L && advptr->martial_exp < 1024000L) {
    prfmsg(HANSK47);
  }
  /* from 1024000 up to 1280000 */
  if (advptr->martial_exp >= 1024000L && advptr->martial_exp < 1280000L) {
    prfmsg(HANSK48);
  }
  /* from 1280000 up to 1536000 */
  if (advptr->martial_exp >= 1280000L && advptr->martial_exp < 1536000L) {
    prfmsg(HANSK49);
  }
  /* from 1536000 up to 1792000 */
  if (advptr->martial_exp >= 1536000L && advptr->martial_exp < 1792000L) {
    prfmsg(HANSK50);
  }
  /* from 1792000 up to 2048000 */
  if (advptr->martial_exp >= 1792000L && advptr->martial_exp < 2048000L) {
    prfmsg(HANSK51);
  }
  /* from 2048000 up to 2560000 */
  if (advptr->martial_exp >= 2048000L && advptr->martial_exp < 2560000L) {
    prfmsg(HANSK52);
  }
  /* from 2560000 up to 3072000 */
  if (advptr->martial_exp >= 2560000L && advptr->martial_exp < 3072000L) {
    prfmsg(HANSK53);
  }
  /* from 3072000 up to 3584000 */
  if (advptr->martial_exp >= 3072000L && advptr->martial_exp < 3584000L) {
    prfmsg(HANSK54);
  }
  /* from 3584000 up to 4096000 */
  if (advptr->martial_exp >= 3584000L && advptr->martial_exp < 4096000L) {
    prfmsg(HANSK55);
  }
  /* 4096000 and more */
  if (advptr->martial_exp >= 4096000L) {
    prfmsg(HANSK56);
  }
}

/*
2:CF26  The report of the thief skill: what the player's skill
total (thief_exp, a signed long) means.  The total runs through 56 bands,
from none (the message NOTHESK), under 250, then 250 to 400 and so on up
past 4096000, and the message of the band the total is in is printed
(THESK01 to THESK56).  Called by "check" with the word "thief".
*/
/* Display the thief skill. */
STATIC void show_thief_skill(void) {
  setmbk(vmb);
  /* nothing learned yet */
  if (advptr->thief_exp == 0L) {
    prfmsg(NOTHESK);
  }
  /* from nothing up to 250 */
  if (advptr->thief_exp > 0L && advptr->thief_exp < 250L) {
    prfmsg(THESK01);
  }
  /* from 250 up to 400 */
  if (advptr->thief_exp >= 250L && advptr->thief_exp < 400L) {
    prfmsg(THESK02);
  }
  /* from 400 up to 500 */
  if (advptr->thief_exp >= 400L && advptr->thief_exp < 500L) {
    prfmsg(THESK03);
  }
  /* from 500 up to 625 */
  if (advptr->thief_exp >= 500L && advptr->thief_exp < 625L) {
    prfmsg(THESK04);
  }
  /* from 625 up to 750 */
  if (advptr->thief_exp >= 625L && advptr->thief_exp < 750L) {
    prfmsg(THESK05);
  }
  /* from 750 up to 875 */
  if (advptr->thief_exp >= 750L && advptr->thief_exp < 875L) {
    prfmsg(THESK06);
  }
  /* from 875 up to 1000 */
  if (advptr->thief_exp >= 875L && advptr->thief_exp < 1000L) {
    prfmsg(THESK07);
  }
  /* from 1000 up to 1250 */
  if (advptr->thief_exp >= 1000L && advptr->thief_exp < 1250L) {
    prfmsg(THESK08);
  }
  /* from 1250 up to 1500 */
  if (advptr->thief_exp >= 1250L && advptr->thief_exp < 1500L) {
    prfmsg(THESK09);
  }
  /* from 1500 up to 1750 */
  if (advptr->thief_exp >= 1500L && advptr->thief_exp < 1750L) {
    prfmsg(THESK10);
  }
  /* from 1750 up to 2000 */
  if (advptr->thief_exp >= 1750L && advptr->thief_exp < 2000L) {
    prfmsg(THESK11);
  }
  /* from 2000 up to 2500 */
  if (advptr->thief_exp >= 2000L && advptr->thief_exp < 2500L) {
    prfmsg(THESK12);
  }
  /* from 2500 up to 3000 */
  if (advptr->thief_exp >= 2500L && advptr->thief_exp < 3000L) {
    prfmsg(THESK13);
  }
  /* from 3000 up to 3500 */
  if (advptr->thief_exp >= 3000L && advptr->thief_exp < 3500L) {
    prfmsg(THESK14);
  }
  /* from 3500 up to 4000 */
  if (advptr->thief_exp >= 3500L && advptr->thief_exp < 4000L) {
    prfmsg(THESK15);
  }
  /* from 4000 up to 5000 */
  if (advptr->thief_exp >= 4000L && advptr->thief_exp < 5000L) {
    prfmsg(THESK16);
  }
  /* from 5000 up to 6000 */
  if (advptr->thief_exp >= 5000L && advptr->thief_exp < 6000L) {
    prfmsg(THESK17);
  }
  /* from 6000 up to 7000 */
  if (advptr->thief_exp >= 6000L && advptr->thief_exp < 7000L) {
    prfmsg(THESK18);
  }
  /* from 7000 up to 8000 */
  if (advptr->thief_exp >= 7000L && advptr->thief_exp < 8000L) {
    prfmsg(THESK19);
  }
  /* from 8000 up to 10000 */
  if (advptr->thief_exp >= 8000L && advptr->thief_exp < 10000L) {
    prfmsg(THESK20);
  }
  /* from 10000 up to 12000 */
  if (advptr->thief_exp >= 10000L && advptr->thief_exp < 12000L) {
    prfmsg(THESK21);
  }
  /* from 12000 up to 14000 */
  if (advptr->thief_exp >= 12000L && advptr->thief_exp < 14000L) {
    prfmsg(THESK22);
  }
  /* from 14000 up to 16000 */
  if (advptr->thief_exp >= 14000L && advptr->thief_exp < 16000L) {
    prfmsg(THESK23);
  }
  /* from 16000 up to 20000 */
  if (advptr->thief_exp >= 16000L && advptr->thief_exp < 20000L) {
    prfmsg(THESK24);
  }
  /* from 20000 up to 24000 */
  if (advptr->thief_exp >= 20000L && advptr->thief_exp < 24000L) {
    prfmsg(THESK25);
  }
  /* from 24000 up to 28000 */
  if (advptr->thief_exp >= 24000L && advptr->thief_exp < 28000L) {
    prfmsg(THESK26);
  }
  /* from 28000 up to 32000 */
  if (advptr->thief_exp >= 28000L && advptr->thief_exp < 32000L) {
    prfmsg(THESK27);
  }
  /* from 32000 up to 40000 */
  if (advptr->thief_exp >= 32000L && advptr->thief_exp < 40000L) {
    prfmsg(THESK28);
  }
  /* from 40000 up to 48000 */
  if (advptr->thief_exp >= 40000L && advptr->thief_exp < 48000L) {
    prfmsg(THESK29);
  }
  /* from 48000 up to 56000 */
  if (advptr->thief_exp >= 48000L && advptr->thief_exp < 56000L) {
    prfmsg(THESK30);
  }
  /* from 56000 up to 64000 */
  if (advptr->thief_exp >= 56000L && advptr->thief_exp < 64000L) {
    prfmsg(THESK31);
  }
  /* from 64000 up to 80000 */
  if (advptr->thief_exp >= 64000L && advptr->thief_exp < 80000L) {
    prfmsg(THESK32);
  }
  /* from 80000 up to 96000 */
  if (advptr->thief_exp >= 80000L && advptr->thief_exp < 96000L) {
    prfmsg(THESK33);
  }
  /* from 96000 up to 112000 */
  if (advptr->thief_exp >= 96000L && advptr->thief_exp < 112000L) {
    prfmsg(THESK34);
  }
  /* from 112000 up to 128000 */
  if (advptr->thief_exp >= 112000L && advptr->thief_exp < 128000L) {
    prfmsg(THESK35);
  }
  /* from 128000 up to 160000 */
  if (advptr->thief_exp >= 128000L && advptr->thief_exp < 160000L) {
    prfmsg(THESK36);
  }
  /* from 160000 up to 192000 */
  if (advptr->thief_exp >= 160000L && advptr->thief_exp < 192000L) {
    prfmsg(THESK37);
  }
  /* from 192000 up to 224000 */
  if (advptr->thief_exp >= 192000L && advptr->thief_exp < 224000L) {
    prfmsg(THESK38);
  }
  /* from 224000 up to 256000 */
  if (advptr->thief_exp >= 224000L && advptr->thief_exp < 256000L) {
    prfmsg(THESK39);
  }
  /* from 256000 up to 320000 */
  if (advptr->thief_exp >= 256000L && advptr->thief_exp < 320000L) {
    prfmsg(THESK40);
  }
  /* from 320000 up to 384000 */
  if (advptr->thief_exp >= 320000L && advptr->thief_exp < 384000L) {
    prfmsg(THESK41);
  }
  /* from 384000 up to 448000 */
  if (advptr->thief_exp >= 384000L && advptr->thief_exp < 448000L) {
    prfmsg(THESK42);
  }
  /* from 448000 up to 512000 */
  if (advptr->thief_exp >= 448000L && advptr->thief_exp < 512000L) {
    prfmsg(THESK43);
  }
  /* from 512000 up to 640000 */
  if (advptr->thief_exp >= 512000L && advptr->thief_exp < 640000L) {
    prfmsg(THESK44);
  }
  /* from 640000 up to 768000 */
  if (advptr->thief_exp >= 640000L && advptr->thief_exp < 768000L) {
    prfmsg(THESK45);
  }
  /* from 768000 up to 896000 */
  if (advptr->thief_exp >= 768000L && advptr->thief_exp < 896000L) {
    prfmsg(THESK46);
  }
  /* from 896000 up to 1024000 */
  if (advptr->thief_exp >= 896000L && advptr->thief_exp < 1024000L) {
    prfmsg(THESK47);
  }
  /* from 1024000 up to 1280000 */
  if (advptr->thief_exp >= 1024000L && advptr->thief_exp < 1280000L) {
    prfmsg(THESK48);
  }
  /* from 1280000 up to 1536000 */
  if (advptr->thief_exp >= 1280000L && advptr->thief_exp < 1536000L) {
    prfmsg(THESK49);
  }
  /* from 1536000 up to 1792000 */
  if (advptr->thief_exp >= 1536000L && advptr->thief_exp < 1792000L) {
    prfmsg(THESK50);
  }
  /* from 1792000 up to 2048000 */
  if (advptr->thief_exp >= 1792000L && advptr->thief_exp < 2048000L) {
    prfmsg(THESK51);
  }
  /* from 2048000 up to 2560000 */
  if (advptr->thief_exp >= 2048000L && advptr->thief_exp < 2560000L) {
    prfmsg(THESK52);
  }
  /* from 2560000 up to 3072000 */
  if (advptr->thief_exp >= 2560000L && advptr->thief_exp < 3072000L) {
    prfmsg(THESK53);
  }
  /* from 3072000 up to 3584000 */
  if (advptr->thief_exp >= 3072000L && advptr->thief_exp < 3584000L) {
    prfmsg(THESK54);
  }
  /* from 3584000 up to 4096000 */
  if (advptr->thief_exp >= 3584000L && advptr->thief_exp < 4096000L) {
    prfmsg(THESK55);
  }
  /* 4096000 and more */
  if (advptr->thief_exp >= 4096000L) {
    prfmsg(THESK56);
  }
}

/*
2:DDEE  The report of the mental skill: what the player's skill
total (psionic_exp, a signed long) means.  The total runs through 56 bands,
from none (the message NOMENSK), under 250, then 250 to 400 and so on up
past 4096000, and the message of the band the total is in is printed
(MENSK01 to MENSK56).  Called by "check" with the word "mental".
*/
/* Display the mental skill. */
STATIC void show_mental_skill(void) {
  setmbk(vmb);
  /* nothing learned yet */
  if (advptr->psionic_exp == 0L) {
    prfmsg(NOMENSK);
  }
  /* from nothing up to 250 */
  if (advptr->psionic_exp > 0L && advptr->psionic_exp < 250L) {
    prfmsg(MENSK01);
  }
  /* from 250 up to 400 */
  if (advptr->psionic_exp >= 250L && advptr->psionic_exp < 400L) {
    prfmsg(MENSK02);
  }
  /* from 400 up to 500 */
  if (advptr->psionic_exp >= 400L && advptr->psionic_exp < 500L) {
    prfmsg(MENSK03);
  }
  /* from 500 up to 625 */
  if (advptr->psionic_exp >= 500L && advptr->psionic_exp < 625L) {
    prfmsg(MENSK04);
  }
  /* from 625 up to 750 */
  if (advptr->psionic_exp >= 625L && advptr->psionic_exp < 750L) {
    prfmsg(MENSK05);
  }
  /* from 750 up to 875 */
  if (advptr->psionic_exp >= 750L && advptr->psionic_exp < 875L) {
    prfmsg(MENSK06);
  }
  /* from 875 up to 1000 */
  if (advptr->psionic_exp >= 875L && advptr->psionic_exp < 1000L) {
    prfmsg(MENSK07);
  }
  /* from 1000 up to 1250 */
  if (advptr->psionic_exp >= 1000L && advptr->psionic_exp < 1250L) {
    prfmsg(MENSK08);
  }
  /* from 1250 up to 1500 */
  if (advptr->psionic_exp >= 1250L && advptr->psionic_exp < 1500L) {
    prfmsg(MENSK09);
  }
  /* from 1500 up to 1750 */
  if (advptr->psionic_exp >= 1500L && advptr->psionic_exp < 1750L) {
    prfmsg(MENSK10);
  }
  /* from 1750 up to 2000 */
  if (advptr->psionic_exp >= 1750L && advptr->psionic_exp < 2000L) {
    prfmsg(MENSK11);
  }
  /* from 2000 up to 2500 */
  if (advptr->psionic_exp >= 2000L && advptr->psionic_exp < 2500L) {
    prfmsg(MENSK12);
  }
  /* from 2500 up to 3000 */
  if (advptr->psionic_exp >= 2500L && advptr->psionic_exp < 3000L) {
    prfmsg(MENSK13);
  }
  /* from 3000 up to 3500 */
  if (advptr->psionic_exp >= 3000L && advptr->psionic_exp < 3500L) {
    prfmsg(MENSK14);
  }
  /* from 3500 up to 4000 */
  if (advptr->psionic_exp >= 3500L && advptr->psionic_exp < 4000L) {
    prfmsg(MENSK15);
  }
  /* from 4000 up to 5000 */
  if (advptr->psionic_exp >= 4000L && advptr->psionic_exp < 5000L) {
    prfmsg(MENSK16);
  }
  /* from 5000 up to 6000 */
  if (advptr->psionic_exp >= 5000L && advptr->psionic_exp < 6000L) {
    prfmsg(MENSK17);
  }
  /* from 6000 up to 7000 */
  if (advptr->psionic_exp >= 6000L && advptr->psionic_exp < 7000L) {
    prfmsg(MENSK18);
  }
  /* from 7000 up to 8000 */
  if (advptr->psionic_exp >= 7000L && advptr->psionic_exp < 8000L) {
    prfmsg(MENSK19);
  }
  /* from 8000 up to 10000 */
  if (advptr->psionic_exp >= 8000L && advptr->psionic_exp < 10000L) {
    prfmsg(MENSK20);
  }
  /* from 10000 up to 12000 */
  if (advptr->psionic_exp >= 10000L && advptr->psionic_exp < 12000L) {
    prfmsg(MENSK21);
  }
  /* from 12000 up to 14000 */
  if (advptr->psionic_exp >= 12000L && advptr->psionic_exp < 14000L) {
    prfmsg(MENSK22);
  }
  /* from 14000 up to 16000 */
  if (advptr->psionic_exp >= 14000L && advptr->psionic_exp < 16000L) {
    prfmsg(MENSK23);
  }
  /* from 16000 up to 20000 */
  if (advptr->psionic_exp >= 16000L && advptr->psionic_exp < 20000L) {
    prfmsg(MENSK24);
  }
  /* from 20000 up to 24000 */
  if (advptr->psionic_exp >= 20000L && advptr->psionic_exp < 24000L) {
    prfmsg(MENSK25);
  }
  /* from 24000 up to 28000 */
  if (advptr->psionic_exp >= 24000L && advptr->psionic_exp < 28000L) {
    prfmsg(MENSK26);
  }
  /* from 28000 up to 32000 */
  if (advptr->psionic_exp >= 28000L && advptr->psionic_exp < 32000L) {
    prfmsg(MENSK27);
  }
  /* from 32000 up to 40000 */
  if (advptr->psionic_exp >= 32000L && advptr->psionic_exp < 40000L) {
    prfmsg(MENSK28);
  }
  /* from 40000 up to 48000 */
  if (advptr->psionic_exp >= 40000L && advptr->psionic_exp < 48000L) {
    prfmsg(MENSK29);
  }
  /* from 48000 up to 56000 */
  if (advptr->psionic_exp >= 48000L && advptr->psionic_exp < 56000L) {
    prfmsg(MENSK30);
  }
  /* from 56000 up to 64000 */
  if (advptr->psionic_exp >= 56000L && advptr->psionic_exp < 64000L) {
    prfmsg(MENSK31);
  }
  /* from 64000 up to 80000 */
  if (advptr->psionic_exp >= 64000L && advptr->psionic_exp < 80000L) {
    prfmsg(MENSK32);
  }
  /* from 80000 up to 96000 */
  if (advptr->psionic_exp >= 80000L && advptr->psionic_exp < 96000L) {
    prfmsg(MENSK33);
  }
  /* from 96000 up to 112000 */
  if (advptr->psionic_exp >= 96000L && advptr->psionic_exp < 112000L) {
    prfmsg(MENSK34);
  }
  /* from 112000 up to 128000 */
  if (advptr->psionic_exp >= 112000L && advptr->psionic_exp < 128000L) {
    prfmsg(MENSK35);
  }
  /* from 128000 up to 160000 */
  if (advptr->psionic_exp >= 128000L && advptr->psionic_exp < 160000L) {
    prfmsg(MENSK36);
  }
  /* from 160000 up to 192000 */
  if (advptr->psionic_exp >= 160000L && advptr->psionic_exp < 192000L) {
    prfmsg(MENSK37);
  }
  /* from 192000 up to 224000 */
  if (advptr->psionic_exp >= 192000L && advptr->psionic_exp < 224000L) {
    prfmsg(MENSK38);
  }
  /* from 224000 up to 256000 */
  if (advptr->psionic_exp >= 224000L && advptr->psionic_exp < 256000L) {
    prfmsg(MENSK39);
  }
  /* from 256000 up to 320000 */
  if (advptr->psionic_exp >= 256000L && advptr->psionic_exp < 320000L) {
    prfmsg(MENSK40);
  }
  /* from 320000 up to 384000 */
  if (advptr->psionic_exp >= 320000L && advptr->psionic_exp < 384000L) {
    prfmsg(MENSK41);
  }
  /* from 384000 up to 448000 */
  if (advptr->psionic_exp >= 384000L && advptr->psionic_exp < 448000L) {
    prfmsg(MENSK42);
  }
  /* from 448000 up to 512000 */
  if (advptr->psionic_exp >= 448000L && advptr->psionic_exp < 512000L) {
    prfmsg(MENSK43);
  }
  /* from 512000 up to 640000 */
  if (advptr->psionic_exp >= 512000L && advptr->psionic_exp < 640000L) {
    prfmsg(MENSK44);
  }
  /* from 640000 up to 768000 */
  if (advptr->psionic_exp >= 640000L && advptr->psionic_exp < 768000L) {
    prfmsg(MENSK45);
  }
  /* from 768000 up to 896000 */
  if (advptr->psionic_exp >= 768000L && advptr->psionic_exp < 896000L) {
    prfmsg(MENSK46);
  }
  /* from 896000 up to 1024000 */
  if (advptr->psionic_exp >= 896000L && advptr->psionic_exp < 1024000L) {
    prfmsg(MENSK47);
  }
  /* from 1024000 up to 1280000 */
  if (advptr->psionic_exp >= 1024000L && advptr->psionic_exp < 1280000L) {
    prfmsg(MENSK48);
  }
  /* from 1280000 up to 1536000 */
  if (advptr->psionic_exp >= 1280000L && advptr->psionic_exp < 1536000L) {
    prfmsg(MENSK49);
  }
  /* from 1536000 up to 1792000 */
  if (advptr->psionic_exp >= 1536000L && advptr->psionic_exp < 1792000L) {
    prfmsg(MENSK50);
  }
  /* from 1792000 up to 2048000 */
  if (advptr->psionic_exp >= 1792000L && advptr->psionic_exp < 2048000L) {
    prfmsg(MENSK51);
  }
  /* from 2048000 up to 2560000 */
  if (advptr->psionic_exp >= 2048000L && advptr->psionic_exp < 2560000L) {
    prfmsg(MENSK52);
  }
  /* from 2560000 up to 3072000 */
  if (advptr->psionic_exp >= 2560000L && advptr->psionic_exp < 3072000L) {
    prfmsg(MENSK53);
  }
  /* from 3072000 up to 3584000 */
  if (advptr->psionic_exp >= 3072000L && advptr->psionic_exp < 3584000L) {
    prfmsg(MENSK54);
  }
  /* from 3584000 up to 4096000 */
  if (advptr->psionic_exp >= 3584000L && advptr->psionic_exp < 4096000L) {
    prfmsg(MENSK55);
  }
  /* 4096000 and more */
  if (advptr->psionic_exp >= 4096000L) {
    prfmsg(MENSK56);
  }
}

/*
2:ECB6  The report of the missile skill: what the player's skill
total (archery_exp, a signed long) means.  The total runs through 56 bands,
from none (the message NOMISSK), under 250, then 250 to 400 and so on up
past 4096000, and the message of the band the total is in is printed
(MISSK01 to MISSK56).  Called by "check" with the word "missile".
*/
/* Display the missile skill. */
STATIC void show_missile_skill(void) {
  setmbk(vmb);
  /* nothing learned yet */
  if (advptr->archery_exp == 0L) {
    prfmsg(NOMISSK);
  }
  /* from nothing up to 250 */
  if (advptr->archery_exp > 0L && advptr->archery_exp < 250L) {
    prfmsg(MISSK01);
  }
  /* from 250 up to 400 */
  if (advptr->archery_exp >= 250L && advptr->archery_exp < 400L) {
    prfmsg(MISSK02);
  }
  /* from 400 up to 500 */
  if (advptr->archery_exp >= 400L && advptr->archery_exp < 500L) {
    prfmsg(MISSK03);
  }
  /* from 500 up to 625 */
  if (advptr->archery_exp >= 500L && advptr->archery_exp < 625L) {
    prfmsg(MISSK04);
  }
  /* from 625 up to 750 */
  if (advptr->archery_exp >= 625L && advptr->archery_exp < 750L) {
    prfmsg(MISSK05);
  }
  /* from 750 up to 875 */
  if (advptr->archery_exp >= 750L && advptr->archery_exp < 875L) {
    prfmsg(MISSK06);
  }
  /* from 875 up to 1000 */
  if (advptr->archery_exp >= 875L && advptr->archery_exp < 1000L) {
    prfmsg(MISSK07);
  }
  /* from 1000 up to 1250 */
  if (advptr->archery_exp >= 1000L && advptr->archery_exp < 1250L) {
    prfmsg(MISSK08);
  }
  /* from 1250 up to 1500 */
  if (advptr->archery_exp >= 1250L && advptr->archery_exp < 1500L) {
    prfmsg(MISSK09);
  }
  /* from 1500 up to 1750 */
  if (advptr->archery_exp >= 1500L && advptr->archery_exp < 1750L) {
    prfmsg(MISSK10);
  }
  /* from 1750 up to 2000 */
  if (advptr->archery_exp >= 1750L && advptr->archery_exp < 2000L) {
    prfmsg(MISSK11);
  }
  /* from 2000 up to 2500 */
  if (advptr->archery_exp >= 2000L && advptr->archery_exp < 2500L) {
    prfmsg(MISSK12);
  }
  /* from 2500 up to 3000 */
  if (advptr->archery_exp >= 2500L && advptr->archery_exp < 3000L) {
    prfmsg(MISSK13);
  }
  /* from 3000 up to 3500 */
  if (advptr->archery_exp >= 3000L && advptr->archery_exp < 3500L) {
    prfmsg(MISSK14);
  }
  /* from 3500 up to 4000 */
  if (advptr->archery_exp >= 3500L && advptr->archery_exp < 4000L) {
    prfmsg(MISSK15);
  }
  /* from 4000 up to 5000 */
  if (advptr->archery_exp >= 4000L && advptr->archery_exp < 5000L) {
    prfmsg(MISSK16);
  }
  /* from 5000 up to 6000 */
  if (advptr->archery_exp >= 5000L && advptr->archery_exp < 6000L) {
    prfmsg(MISSK17);
  }
  /* from 6000 up to 7000 */
  if (advptr->archery_exp >= 6000L && advptr->archery_exp < 7000L) {
    prfmsg(MISSK18);
  }
  /* from 7000 up to 8000 */
  if (advptr->archery_exp >= 7000L && advptr->archery_exp < 8000L) {
    prfmsg(MISSK19);
  }
  /* from 8000 up to 10000 */
  if (advptr->archery_exp >= 8000L && advptr->archery_exp < 10000L) {
    prfmsg(MISSK20);
  }
  /* from 10000 up to 12000 */
  if (advptr->archery_exp >= 10000L && advptr->archery_exp < 12000L) {
    prfmsg(MISSK21);
  }
  /* from 12000 up to 14000 */
  if (advptr->archery_exp >= 12000L && advptr->archery_exp < 14000L) {
    prfmsg(MISSK22);
  }
  /* from 14000 up to 16000 */
  if (advptr->archery_exp >= 14000L && advptr->archery_exp < 16000L) {
    prfmsg(MISSK23);
  }
  /* from 16000 up to 20000 */
  if (advptr->archery_exp >= 16000L && advptr->archery_exp < 20000L) {
    prfmsg(MISSK24);
  }
  /* from 20000 up to 24000 */
  if (advptr->archery_exp >= 20000L && advptr->archery_exp < 24000L) {
    prfmsg(MISSK25);
  }
  /* from 24000 up to 28000 */
  if (advptr->archery_exp >= 24000L && advptr->archery_exp < 28000L) {
    prfmsg(MISSK26);
  }
  /* from 28000 up to 32000 */
  if (advptr->archery_exp >= 28000L && advptr->archery_exp < 32000L) {
    prfmsg(MISSK27);
  }
  /* from 32000 up to 40000 */
  if (advptr->archery_exp >= 32000L && advptr->archery_exp < 40000L) {
    prfmsg(MISSK28);
  }
  /* from 40000 up to 48000 */
  if (advptr->archery_exp >= 40000L && advptr->archery_exp < 48000L) {
    prfmsg(MISSK29);
  }
  /* from 48000 up to 56000 */
  if (advptr->archery_exp >= 48000L && advptr->archery_exp < 56000L) {
    prfmsg(MISSK30);
  }
  /* from 56000 up to 64000 */
  if (advptr->archery_exp >= 56000L && advptr->archery_exp < 64000L) {
    prfmsg(MISSK31);
  }
  /* from 64000 up to 80000 */
  if (advptr->archery_exp >= 64000L && advptr->archery_exp < 80000L) {
    prfmsg(MISSK32);
  }
  /* from 80000 up to 96000 */
  if (advptr->archery_exp >= 80000L && advptr->archery_exp < 96000L) {
    prfmsg(MISSK33);
  }
  /* from 96000 up to 112000 */
  if (advptr->archery_exp >= 96000L && advptr->archery_exp < 112000L) {
    prfmsg(MISSK34);
  }
  /* from 112000 up to 128000 */
  if (advptr->archery_exp >= 112000L && advptr->archery_exp < 128000L) {
    prfmsg(MISSK35);
  }
  /* from 128000 up to 160000 */
  if (advptr->archery_exp >= 128000L && advptr->archery_exp < 160000L) {
    prfmsg(MISSK36);
  }
  /* from 160000 up to 192000 */
  if (advptr->archery_exp >= 160000L && advptr->archery_exp < 192000L) {
    prfmsg(MISSK37);
  }
  /* from 192000 up to 224000 */
  if (advptr->archery_exp >= 192000L && advptr->archery_exp < 224000L) {
    prfmsg(MISSK38);
  }
  /* from 224000 up to 256000 */
  if (advptr->archery_exp >= 224000L && advptr->archery_exp < 256000L) {
    prfmsg(MISSK39);
  }
  /* from 256000 up to 320000 */
  if (advptr->archery_exp >= 256000L && advptr->archery_exp < 320000L) {
    prfmsg(MISSK40);
  }
  /* from 320000 up to 384000 */
  if (advptr->archery_exp >= 320000L && advptr->archery_exp < 384000L) {
    prfmsg(MISSK41);
  }
  /* from 384000 up to 448000 */
  if (advptr->archery_exp >= 384000L && advptr->archery_exp < 448000L) {
    prfmsg(MISSK42);
  }
  /* from 448000 up to 512000 */
  if (advptr->archery_exp >= 448000L && advptr->archery_exp < 512000L) {
    prfmsg(MISSK43);
  }
  /* from 512000 up to 640000 */
  if (advptr->archery_exp >= 512000L && advptr->archery_exp < 640000L) {
    prfmsg(MISSK44);
  }
  /* from 640000 up to 768000 */
  if (advptr->archery_exp >= 640000L && advptr->archery_exp < 768000L) {
    prfmsg(MISSK45);
  }
  /* from 768000 up to 896000 */
  if (advptr->archery_exp >= 768000L && advptr->archery_exp < 896000L) {
    prfmsg(MISSK46);
  }
  /* from 896000 up to 1024000 */
  if (advptr->archery_exp >= 896000L && advptr->archery_exp < 1024000L) {
    prfmsg(MISSK47);
  }
  /* from 1024000 up to 1280000 */
  if (advptr->archery_exp >= 1024000L && advptr->archery_exp < 1280000L) {
    prfmsg(MISSK48);
  }
  /* from 1280000 up to 1536000 */
  if (advptr->archery_exp >= 1280000L && advptr->archery_exp < 1536000L) {
    prfmsg(MISSK49);
  }
  /* from 1536000 up to 1792000 */
  if (advptr->archery_exp >= 1536000L && advptr->archery_exp < 1792000L) {
    prfmsg(MISSK50);
  }
  /* from 1792000 up to 2048000 */
  if (advptr->archery_exp >= 1792000L && advptr->archery_exp < 2048000L) {
    prfmsg(MISSK51);
  }
  /* from 2048000 up to 2560000 */
  if (advptr->archery_exp >= 2048000L && advptr->archery_exp < 2560000L) {
    prfmsg(MISSK52);
  }
  /* from 2560000 up to 3072000 */
  if (advptr->archery_exp >= 2560000L && advptr->archery_exp < 3072000L) {
    prfmsg(MISSK53);
  }
  /* from 3072000 up to 3584000 */
  if (advptr->archery_exp >= 3072000L && advptr->archery_exp < 3584000L) {
    prfmsg(MISSK54);
  }
  /* from 3584000 up to 4096000 */
  if (advptr->archery_exp >= 3584000L && advptr->archery_exp < 4096000L) {
    prfmsg(MISSK55);
  }
  /* 4096000 and more */
  if (advptr->archery_exp >= 4096000L) {
    prfmsg(MISSK56);
  }
}

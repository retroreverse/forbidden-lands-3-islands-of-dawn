/***************************************************************************
 *                                                                         *
 *   DAWNMINE.C                                                            *
 *                                                                         *
 *   The Islands of Dawn: the other commands.  The commands that use       *
 *   things up (rub, drink, eat, the potions and the jump kick), the       *
 *   checks of a typed character name, the game entry, the item and        *
 *   monster descriptions, the sysop's and the registered-only commands,   *
 *   and the small helpers (the dice).  Some commands only work on a       *
 *   registered system.                                                    *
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
STATIC int check_name_text(char* stg);
STATIC int check_name_letters_only(void);
STATIC int random_below(int hi);
STATIC long random_below_long(long hi);
STATIC void sysop_set_gold(void);
STATIC void sysop_set_level(void);
STATIC void turn_undead_monster(char* what);
STATIC void show_ability_points(void);

/*
The variables that the routines of this file keep between calls, in
data-layout order (data segment 23, 0000-0149; the texts begin at 014A).
The first four are the "static" variables of the two routines that build
a name of an item (11:14F0) and of a monster (11:1563): four rotating
buffers of 40 bytes each and the number of the buffer used last.  They
are initialised to 0 so that they stay among the initialised variables,
in the order the routines use them.  The last
two are the file's variables with no value at start-up, so the compiler
places them behind the rest in the reverse of the order they are written
in: the last one written has the lowest address.  They hold the memory
for one 30-byte user-id per channel (11:0E82).
*/
char item_name_buffers[4][40] = {{0}};    /* 0000 */
int item_name_last = 0;                   /* 00A0 */
char monster_name_buffers[4][40] = {{0}}; /* 00A2 */
int monster_name_last = 0;                /* 0142 */

/* The user-id of one channel in that memory. */
struct extradv {
  char uidnam[30];  /* account name */
};

/* 0146  A far pointer to 30 bytes for each channel, got from alcmem and
   cleared at start-up (11:0E82). */
struct extradv* pplscn;  /* player scan position */

/* 0144  The size of that memory in bytes, nterms times 30 (11:0E82). */
int pplamt;  /* number of players */

/*
The command "rub <thing>".  The thing must be in the player's pack
(find_item_in_my_pack looks it up by the first word typed; the result is
kept in lootptr) and have the rub bit (RUBBED, 0x40 of the flags,
+0x1A); its own routine (+0x1C) then does the work.  A player turned to stone
(stone), a dead one (ghost) and the demo cannot do it.  In the rooms 452
to 459 the rub is a use of the key: the key is gone (KEYGONE), the room
the player remembers (keyroom) is cleared, the item is used up and its
weight is taken off the load (weight).  With no object the player is asked
why he rubs; a thing he does not carry gets the shared "You don't have
one!" answer.  The first call takes the filler words out of the line.
*/
/* Apply the effect of rubbing the selected item. */
void rub_item(void) {
  /* strip the filler words, then use the game texts */
  drop_article_words();
  setmbk(vmb);
  /* no object: ask why; a thing not carried: say so */
  if (margc == 1) {
    prfmsg(WHYDO);
    outprf(usrnum);
  } else if ((lootptr = find_item_in_my_pack(margv[1])) == NULL) {
    tell_dont_have_one();
  }
  /* stone (stone) and dead (ghost) cannot do it, nor can the demo */
  else if (advptr->stone > 0) {
    prfmsg(STANOND);
    outprf(usrnum);
  } else if (advptr->ghost > 0) {
    prfmsg(DEDNOND);
    outprf(usrnum);
  } else if (is_registered == 0) {
    prf("Sorry, but only the registered game allows this action.\r");
    outprf(usrnum);
  } else {
    /* only a thing with the rub bit runs its own routine */
    if (lootptr->flags & RUBBED) {
      /* rooms 452 to 459: the rub spends the item and its price */
      if (advptr->advrroom >= 452 && advptr->advrroom <= 459) {
        prfmsg(KEYGONE);
        outprf(usrnum);
        advptr->keyroom = 0;
        remove_my_pack_item(lootno);
        advptr->weight -= lootptr->weight;
      } else {
        (*(lootptr->lootrou))();
      }
    } else {
      prfmsg(NOCANOD);
      outprf(usrnum);
    }
  }
}

/*
The command "drink <thing>".  The thing must be in the pack and have the
drink bit (DRANK, 0x80 of the flags, +0x1A); its own routine (+0x1C) then
does the work (the potion routines below) and the item's weight (+0x14) is
taken off the load (weight).  Turned to stone (stone) or dead
(ghost), the player cannot drink.
*/
/* Apply the effect of drinking the selected item. */
void drink_item(void) {
  drop_article_words();
  setmbk(vmb);
  if (margc == 1) {
    prfmsg(DOHUH);
    outprf(usrnum);
  } else if (advptr->stone > 0) {
    prfmsg(STANOND);
    outprf(usrnum);
  } else if (advptr->ghost > 0) {
    prfmsg(DEDNOND);
    outprf(usrnum);
  } else if ((lootptr = find_item_in_my_pack(margv[1])) == NULL) {
    tell_dont_have_one();
  } else {
    /* only a thing with the drink bit runs its own routine */
    if (lootptr->flags & DRANK) {
      (*(lootptr->lootrou))();
      advptr->weight -= lootptr->weight;
    } else {
      prfmsg(NOCANOD);
      outprf(usrnum);
    }
  }
}

/*
The command "eat <thing>".  Like the drink command, for a thing with the
food bit (FOOD, 0x800 of the flags, +0x1A).
*/
/* Apply the effect of eating the selected item. */
void eat_item(void) {
  drop_article_words();
  setmbk(vmb);
  if (margc == 1) {
    prfmsg(DOHUH);
    outprf(usrnum);
  } else if (advptr->stone > 0) {
    prfmsg(STANOND);
    outprf(usrnum);
  } else if (advptr->ghost > 0) {
    prfmsg(DEDNOND);
    outprf(usrnum);
  } else if ((lootptr = find_item_in_my_pack(margv[1])) == NULL) {
    tell_dont_have_one();
  } else {
    /* only a thing with the food bit runs its own routine */
    if (lootptr->flags & FOOD) {
      (*(lootptr->lootrou))();
      advptr->weight -= lootptr->weight;
    } else {
      prfmsg(NOCANOD);
      outprf(usrnum);
    }
  }
}

/*
The player does not carry the thing he named.
*/
/* Report that the player lacks the requested item. */
void tell_dont_have_one(void) { btuxmt(usrnum, "You don't have one!\r"); }

/*
The healing item, an item routine: the hit points (hitpts) are set to the
maximum (hitmax) when they are below it, the player is told and the item
is used up (remove_my_pack_item, for the item number kept in lootno).
*/
/* Apply the item effect to restore hit points. */
void item_restore_hit_points(void) {
  setmbk(vmb);
  /* heal to the maximum */
  if (advptr->hitpts < advptr->hitmax) {
    advptr->hitpts = advptr->hitmax;
  }
  prfmsg(YEROK);
  outprf(usrnum);
  remove_my_pack_item(lootno);
}

/*
The cure potion: a poisoned player (the counter poison above 0) is cured
and told so (UISCUR); anyone else is told he is fine.  The item is used up.
*/
/* Apply the item effect to cure poison. */
void item_cure_poison(void) {
  setmbk(vmb);
  if (advptr->poison > 0) {
    /* clear the poison counter (poison) */
    advptr->poison = 0;
    prfmsg(UISCUR);
    outprf(usrnum);
    remove_my_pack_item(lootno);
  } else {
    prfmsg(YEROK);
    outprf(usrnum);
    remove_my_pack_item(lootno);
  }
}

/*
The strength potion: the first ability score (str) goes up by one unless
it is already 17; the item is used up.
*/
/* Apply the item effect to raise strength. */
void item_raise_strength(void) {
  setmbk(vmb);
  if (advptr->str >= 17) {
    prfmsg(URDIZZ);
    outprf(usrnum);
  } else {
    prfmsg(BIGSTRNG);
    outprf(usrnum);
    advptr->str += 1;
  }
  remove_my_pack_item(lootno);
}

/*
The dexterity potion: the second ability score (dex) goes up by one
unless it is already 17; the item is used up.
*/
/* Apply the item effect to raise dexterity. */
void item_raise_dexterity(void) {
  setmbk(vmb);
  if (advptr->dex >= 17) {
    prfmsg(URDIZZ);
    outprf(usrnum);
  } else {
    prfmsg(SWIFAG);
    outprf(usrnum);
    advptr->dex += 1;
  }
  remove_my_pack_item(lootno);
}

/*
The intelligence potion: the third ability score (iq) goes up by one
unless it is already 17; the item is used up.
*/
/* Apply the item effect to raise intelligence. */
void item_raise_intelligence(void) {
  setmbk(vmb);
  if (advptr->iq >= 17) {
    prfmsg(URDIZZ);
    outprf(usrnum);
  } else {
    prfmsg(SEECLR);
    outprf(usrnum);
    advptr->iq += 1;
  }
  remove_my_pack_item(lootno);
}

/*
The constitution potion: the ability score at con goes up by one unless
it is already 18 (the player is told FLINVG either way).  Then the saved
hit point maximum (hitsav) rises by 4 when it is not above ten times the
level (level); it becomes the maximum (hitmax) and fills the hit points
(hitpts) and the spell points (spts from sptmax).  The item is used up.
*/
/* Apply the item effect to raise constitution. */
void item_raise_constitution(void) {
  setmbk(vmb);
  if (advptr->con >= 18) {
    /* the score is at the limit: no rise, the hit points still do */
    prfmsg(FLINVG);
    outprf(usrnum);
    if (advptr->hitsav > advptr->level * 10) {
      /* above ten per level: the maximum stays as it is */
      advptr->hitmax = advptr->hitsav;
      advptr->hitpts = advptr->hitmax;
      advptr->spts = advptr->sptmax;
    } else {
      /* up by 4, then the maximum and the points are filled */
      advptr->hitsav += 4;
      advptr->hitmax = advptr->hitsav;
      advptr->hitpts = advptr->hitmax;
      advptr->spts = advptr->sptmax;
    }
    /* use up the item */
    remove_my_pack_item(lootno);
  } else {
    /* one point of the ability score, and the same rise */
    prfmsg(FLINVG);
    outprf(usrnum);
    advptr->con += 1;
    if (advptr->hitsav > advptr->level * 10) {
      advptr->hitmax = advptr->hitsav;
      advptr->hitpts = advptr->hitmax;
      advptr->spts = advptr->sptmax;
    } else {
      /* up by 4, then the maximum and the points are filled */
      advptr->hitsav += 4;
      advptr->hitmax = advptr->hitsav;
      advptr->hitpts = advptr->hitmax;
      advptr->spts = advptr->sptmax;
    }
    /* use up the item */
    remove_my_pack_item(lootno);
  }
}

/*
The wisdom potion: the fourth ability score (wis) goes up by one unless
it is already 17; the item is used up.
*/
/* Apply the item effect to raise wisdom. */
void item_raise_wisdom(void) {
  setmbk(vmb);
  if (advptr->wis >= 17) {
    prfmsg(URDIZZ);
    outprf(usrnum);
  } else {
    prfmsg(SEELIF);
    outprf(usrnum);
    advptr->wis += 1;
  }
  remove_my_pack_item(lootno);
}

/*
The rum (TASRUM, the first of three strong drinks): the number drunk
goes up by 3 (the drink's strength, a drunkenness counter);
the item is used up.
*/
/* Apply the effects of drinking rum. */
void item_drink_rum(void) {
  setmbk(vmb);
  prfmsg(TASRUM);
  outprf(usrnum);
  advptr->drunk += 3;
  remove_my_pack_item(lootno);
}

/*
The gin (TASGIN): drunk goes up by 4; the item is used up.
*/
/* Apply the effects of drinking gin. */
void item_drink_gin(void) {
  setmbk(vmb);
  prfmsg(TASGIN);
  outprf(usrnum);
  advptr->drunk += 4;
  remove_my_pack_item(lootno);
}

/*
The mead (TASMEAD): drunk goes up by 2; the item is used up.
*/
/* Apply the effects of drinking mead. */
void item_drink_mead(void) {
  setmbk(vmb);
  prfmsg(TASMEAD);
  outprf(usrnum);
  advptr->drunk += 2;
  remove_my_pack_item(lootno);
}

/*
The lemonade (TASLEM, "so sweet that it makes you slightly nauseous"): the
player is told and the item is used up; nothing else changes.
*/
/* Apply the effects of drinking lemonade. */
void item_drink_lemonade(void) {
  setmbk(vmb);
  prfmsg(TASLEM);
  outprf(usrnum);
  remove_my_pack_item(lootno);
}

/*
The potion of spell points: the spell points (spts) are set to the
maximum (sptmax) when they are below it; the item is used up.
*/
/* Apply the item effect to restore spell points. */
void item_restore_spell_points(void) {
  setmbk(vmb);
  /* restore to the maximum */
  if (advptr->spts < advptr->sptmax) {
    advptr->spts = advptr->sptmax;
  }
  prfmsg(SPTSRES);
  outprf(usrnum);
  remove_my_pack_item(lootno);
}

/*
The potion that makes the drinker middle-aged: the age counter (agectr) is
set to 10000 and the age group (age) to 3; the item is used up.
*/
/* Apply the item effect to make middle aged. */
void item_make_middle_aged(void) {
  setmbk(vmb);
  advptr->agectr = 10000L;
  advptr->age = 3;
  prfmsg(LHEADD);
  outprf(usrnum);
  remove_my_pack_item(lootno);
}

/*
The ration: the food level (food) is set to 120; the item is used up.
*/
/* Apply the item effect to ration food. */
void item_ration_food(void) {
  setmbk(vmb);
  advptr->food = 120;
  prfmsg(TASRAT);
  outprf(usrnum);
  remove_my_pack_item(lootno);
}

/*
The command "jumpkick <thing>" (also jk and kick): the martial arts rank
(martial_rank) must be at least 1 (PULMUS, "you pulled a muscle", if not) and
the endurance (stamina) above 0 (NOENDUR if not); then one point of endurance
is used and the fight routine of the combat file runs. A line of other than two
words only gets the huh answer (DOHUH).
*/
/* Handle the jumpkick command. */
void jumpkick_command(void) {
  drop_article_words();
  setmbk(vmb);
  if (margc == 2) {
    if (advptr->martial_rank < 1) {
      prfmsg(PULMUS);
      outprf(usrnum);
    } else if (advptr->stamina == 0) {
      prfmsg(NOENDUR);
      outprf(usrnum);
    } else {
      advptr->stamina -= 1;
      fight_command();
    }
  } else {
    prfmsg(DOHUH);
  }
}

/*
The command "shoot <thing>": like the jump kick, but the word missile
(a missile weapon, CANTSHO "you cannot shoot without a missile weapon") must
not be 0 and the endurance (stamina) must be above 0 (NOENDUR), but this
command does not use any up.
*/
/* Handle the shoot command. */
void shoot_command(void) {
  drop_article_words();
  setmbk(vmb);
  if (margc == 2) {
    if (advptr->missile == 0) {
      prfmsg(CANTSHO);
      outprf(usrnum);
    } else if (advptr->stamina == 0) {
      prfmsg(NOENDUR);
      outprf(usrnum);
    } else {
      fight_command();
    }
  } else {
    prfmsg(DOHUH);
  }
}

/*
The check of a typed character name and the first question (nmode is 0
when the question "Is that right?" is to be asked).  A name the checks of
check_name_text refuse, or the reserved names (Sysop, in both cases; only
the holder of the system key may use them) asks for the name again.
Otherwise the name has been kept as the character name (+0x1E) and the
user is asked to confirm it (the state ISITOK).
*/
/* Validate the character name entered at the prompt. */
void check_typed_name(int nmode) {
  setmbk(vmb);
  if (margc != 0) {
    if (sameto(input, "Sysop") || sameto(input, "sysop")) {
      /* the reserved names: only the holder of the key */
      if (!haskey(syskey)) {
        prfmsg(usrptr->substt = GETNAME);
      } else if (check_name_text(input)) {
        /* a good name: ask "is that right?" unless nmode */
        if (nmode == 0) {
          prfmsg(usrptr->substt = ISITOK, advptr->secnam);
        } else {
          prfmsg(usrptr->substt = GETNAME);
        }
      }
    } else {
      /* any other name: the same checks, and a refusal asks again */
      if (!check_name_text(input)) {
        prfmsg(usrptr->substt = GETNAME);
      } else if (nmode == 0) {
        prfmsg(usrptr->substt = ISITOK, advptr->secnam);
      } else {
        prfmsg(usrptr->substt = GETNAME);
      }
    }
  } else {
    prfmsg(usrptr->substt = GETNAME);
  }
}

/*
Answer is yes: true when the user typed one word that starts with Y.
*/
/* Recognize an affirmative reply. */
int answer_is_yes(void) {
  if (margc > 1) {
    return (0);
  }
  return (toupper(*margv[0]) == 'Y');
}

/*
Loads the player's character record into the record of the current user.
True when the record is there and its name (+0x1E) is not the placeholder
"abcdef".
*/
/* Load character record. */
int load_character_record(void) {
  makhdl(advptr->secnam);
  setbtv(vbb);
  if (obtbtv(advptr, usaptr->userid, 0, 5)) {
    if (!sameas(advptr->secnam, "abcdef")) {
      return (1);
    }
  }
  return (0);
}

/*
Checks a typed character name (the argument): letters in capitals, single
spaces only, at least 3 characters, no profanity (pfnlvl 0) and no space
or punctuation first.  A name that fails is asked for again (GETNAME).  A
good name is kept as the character's name (+0x5A and +0x1E).  True when
the name is good.
*/
/* Validate the proposed character name. */
STATIC int check_name_text(char* stg) {
  char* inpptr;       /* the character being looked at */
  int space = 0, len; /* the last character was a space; the length */

  setmbk(vmb);
  rstrin();
  len = strlen(stg);
  for (inpptr = stg; issupc(*inpptr); inpptr++) {
    if (*inpptr == ' ') {
      if (space) {
        break;
      }
      space = 1;
    } else {
      space = 0;
    }
  }
  if (*inpptr != '\0' || isspace(stg[0]) || ispunct(stg[0])) {
    prfmsg(GETNAME);
  } else if (len < 3 || pfnlvl != 0) {
    prfmsg(GETNAME);
  } else {
    /* a good name: the character's name and the name others see */
    strcpy(advptr->tempnam, input);
    strcpy(advptr->secnam, advptr->tempnam);
    return (1);
  }
  return (0);
}

/*
Checks that the name typed in (the input line) holds letters only.  True
when it does (nothing in the module calls it).
*/
/* Test that every character in the name is a letter. */
STATIC int check_name_letters_only(void) {
  char* ipptr; /* the place in the typed line being looked at */

  for (ipptr = input; isalpha(*ipptr); ipptr++) {
  }
  if (*ipptr != '\0') {
    return (0);
  }
  return (1);
}

/*
Start-up: gets the memory for one 30-byte user-id for each channel and
clears it.
*/
/* Allocate storage for account names by channel. */
void alloc_channel_user_ids(void) {
  pplscn = (struct extradv*)alcmem(pplamt = nterms * sizeof(struct extradv));
  setmem(pplscn, pplamt, 0);
}

/*
Sends the text collected so far to every other player in the same room as
this one, then clears the output.  Nothing is sent if the player is in no
room (-1).
*/
/* Send to others in room. */
void send_to_others_in_room(struct advent* gp) {
  int i, room;           /* channel being looked at; the room */
  struct advent* extrgp; /* the record of that channel */

  room = gp->advrroom;
  if (room != -1) {
    /* every other player in the same room hears it */
    for (extrgp = advarr, i = 0; i < nterms; extrgp++, i++) {
      if (extrgp->advrroom == room && extrgp != gp) {
        outprf(i);
      }
    }
  }
  clrprf();
}

/*
Takes the little words "to", "at", "in", "through", "into" and "from" out
of the typed command, so that "rub lamp" and "rub on lamp" read alike.
Each such word is blanked in the line and cut out of both word lists
(margv and margn); the words behind it move up one place and the word
count (margc) goes down.
*/
/* Strip filler words before matching the command. */
void drop_filler_words(void) {
  int i; /* the word being looked at */

  for (i = 0; i < margc - 1; i++) {
    if (sameas(margv[i], "to") || sameas(margv[i], "at") ||
        sameas(margv[i], "in") || sameas(margv[i], "through") ||
        sameas(margv[i], "into") || sameas(margv[i], "from")) {
      /* blank the word, then move the later words up */
      *margn[i] = ' ';
      margc--;
      movmem(&margv[i + 1], &margv[i], (margc - i) * sizeof(char*));
      movmem(&margn[i + 1], &margn[i], (margc - i) * sizeof(char*));
    }
  }
}

/*
Takes the articles "a", "the" and "an" out of the typed command in the
same way.
*/
/* Strip articles from the parsed command. */
void drop_article_words(void) {
  int i; /* the word being looked at */

  for (i = 0; i < margc - 1; i++) {
    if (sameas(margv[i], "a") || sameas(margv[i], "the") ||
        sameas(margv[i], "an")) {
      /* blank the word, then move the later words up */
      *margn[i] = ' ';
      margc--;
      movmem(&margv[i + 1], &margv[i], (margc - i) * sizeof(char*));
      movmem(&margn[i + 1], &margn[i], (margc - i) * sizeof(char*));
    }
  }
}

/*
Takes the given word out of the typed command in the same way.
*/
/* Remove the specified word from the input. */
void drop_given_word(char* word) {
  int i; /* the word being looked at */

  for (i = 0; i < margc - 1; i++) {
    if (sameas(margv[i], word)) {
      /* blank the word, then move the later words up */
      *margn[i] = ' ';
      margc--;
      movmem(&margv[i + 1], &margv[i], (margc - i) * sizeof(char*));
      movmem(&margn[i + 1], &margn[i], (margc - i) * sizeof(char*));
    }
  }
}

/*
Tells the others in the room that the player has gone ("<name> just
<how>!") and takes the player out of the room: the room is kept as the
second room number (pgproom) and the player's room (advrroom) becomes -1.
Nothing is said when the system user is invisible (INVISB) or the
current player's word invtmr is above 1.
*/
/* Leave room with message. */
void leave_room_with_message(struct advent* gp, char* rmvtxt) {
  if (!(usrptr->flags & INVISB) && advptr->invtmr <= 1) {
    prf("%s just %s!\r", gp->tempnam, rmvtxt);
    send_to_others_in_room(gp);
  }
  gp->pgproom = gp->advrroom;
  gp->advrroom = -1;
}

/*
Lists the things lying in a room that can be seen: "There is nothing on
the ground.", one thing, two things, or a list with "and" before the
last; then, for some rooms, a line about a sign, a slate or a board.
*/
/* List items in room. */
void list_items_in_room(int roomno) {
  int i, ntloots, ncloots;   /* counter; items in room; items seen */
  struct advrroom* lootroom; /* the room */
  struct loot** locloots;    /* the items lying in it */
  struct loot* vsloots[15];  /* the items that can be seen */

  lootroom = &advrrms[roomno];
  locloots = lootroom->locloots;
  ntloots = lootroom->nlloots;
  /* collect the items that can be seen */
  for (i = 0, ncloots = 0; i < ntloots; i++) {
    if (locloots[i]->flags & SAWIT) {
      vsloots[ncloots] = locloots[i];
      ncloots++;
    }
  }
  switch (ncloots) {
    case 0:
      prfmsg(NOHERE);
      break;
    case 1:
      prfmsg(GRND1, item_name_with_article(vsloots[0]));
      break;
    case 2:
      prfmsg(GRND2, item_name_with_article(vsloots[0]),
             item_name_with_article(vsloots[1]));
      break;
    default:
      prfmsg(GRND3);
      for (i = 0; i < ncloots - 1; i++) {
        prf("%s, ", item_name_with_article(vsloots[i]));
      }
      prf("and %s here.\r", item_name_with_article(vsloots[i]));
  }
  /* the rooms with a sign, a slate or a board (texts SIGN1 to SIGN8) */
  if (roomno == 4) {
    prfmsg(SIGN1);
  }
  if (roomno == 11 || roomno == 575) {
    prfmsg(SIGN2);
  }
  if (roomno == 12 || roomno == 247 || roomno == 574) {
    prfmsg(SIGN3);
  }
  if (roomno == 16) {
    prfmsg(SIGN4);
  }
  if (roomno == 561) {
    prfmsg(SIGN5);
  }
  if (roomno == 23 || roomno == 250 || roomno == 578) {
    prfmsg(SIGN6);
  }
  if (roomno == 36 || roomno == 584) {
    prfmsg(SIGN7);
  }
  if (roomno == 541) {
    prfmsg(SIGN8);
  }
}

/*
Builds the words for an item, such as "a sword", "an apple" or "some
boots", in one of four buffers used in turn, and returns it.  The item
flags choose the article: ANDAN "an", PLURAL "some", else "a".
*/
/* Format the item name with its article. */
char* item_name_with_article(struct loot* itum) {
  item_name_last = ((item_name_last + 1) & 3);
  if (itum->flags & ANDAN) {
    strcpy(item_name_buffers[item_name_last], "an ");
  } else if (itum->flags & PLURAL) {
    strcpy(item_name_buffers[item_name_last], "some ");
  } else {
    strcpy(item_name_buffers[item_name_last], "a ");
  }
  strcat(item_name_buffers[item_name_last], itum->name);
  return (item_name_buffers[item_name_last]);
}

/*
Builds the name of a monster in one of four buffers used in
turn, and returns it.
*/
/* Prepare the monster name for display. */
char* monster_name_buffer(struct creep* thing) {
  monster_name_last = ((monster_name_last + 1) & 3);
  strcpy(monster_name_buffers[monster_name_last], "");
  strcat(monster_name_buffers[monster_name_last], thing->name);
  return (monster_name_buffers[monster_name_last]);
}

/*
Throws a die: a number from low up to hi.  A hi of 0 gives 0 and equal
numbers give that number.
*/
/* Sum the requested number of die rolls. */
int throw_dice(int low, int hi) {
  int a; /* the number thrown */

  if (!hi) {
    return (0);
  }
  if (low == hi) {
    return (low);
  }
  a = rand() % hi;
  while (a < low) {
    a += (random_below(hi - a));
  }
  return (a);
}

/*
The same die for long numbers (the second helper, 11:169A, draws the
number below hi).
*/
/* Accumulate the dice total in a long integer. */
long throw_dice_long(long low, long hi) {
  long a; /* the number thrown */

  if (!hi) {
    return (0L);
  }
  if (low == hi) {
    return (low);
  }
  a = rand() % hi;
  while (a < low) {
    a += (random_below_long(hi - a));
  }
  return (a);
}

/*
A random number below hi.
*/
/* Draw an integer below the upper limit. */
STATIC int random_below(int hi) { return (rand() % hi); }

/*
A random number below the long number hi.
*/
/* Draw a long integer below the upper limit. */
STATIC long random_below_long(long hi) { return (rand() % hi); }

/*
Names the other players in the room of this player who can be seen
("P: Name", "P: Name, Name" or "P: Name, Name, Name"): not the ones
with flag 0x10 set (flags) and only those whose word invtmr is 0.
The names are collected in the memory made at start-up (pplscn).
*/
/* List other players in room. */
void list_other_players_in_room(struct advent* plr) {
  int i, ncngps;          /* counter; players found */
  struct advent* roomogp; /* the record being looked at */

  setmem(pplscn, pplamt, 0);
  /* collect the names of the others in the room */
  for (i = 0, ncngps = 0; i < nterms; i++) {
    roomogp = &advarr[i];
    if (roomogp->advrroom == plr->advrroom && roomogp != plr &&
        !(roomogp->flags & 16) && roomogp->invtmr == 0) {
      strcpy(pplscn[ncngps].uidnam, roomogp->tempnam);
      ncngps++;
    }
  }
  switch (ncngps) {
    case 0:
      break;
    case 1:
      prf("P: %s\r\r", pplscn[0].uidnam);
      break;
    case 2:
      prf("P: %s,", pplscn[0].uidnam);
      prf(" %s\r\r", pplscn[1].uidnam);
      break;
    default:
      prf("P: ");
      for (i = 0; i < ncngps - 1; i++) {
        prf("%s", pplscn[i].uidnam);
        prf(", ");
      }
      prf("%s\r\r", pplscn[i].uidnam);
  }
}

/*
Answers 1 when another player is in the same room as this one and is to
be seen: the system user is not invisible (INVISB) and the current
player's word invtmr is 1 or less; else 0.
*/
/* Look for another character in the current room. */
int other_player_in_room(struct advent* plr) {
  int i;                  /* channel being looked at */
  struct advent* roomogp; /* its record */

  setmem(pplscn, pplamt, 0);
  for (i = 0; i < nterms; i++) {
    roomogp = &advarr[i];
    if (roomogp->advrroom == plr->advrroom && roomogp != plr) {
      /* the sighted player must not be invisible nor hidden */
      if ((usrptr->flags & INVISB) || advptr->invtmr > 1) {
        return (0);
      }
      return (1);
    }
  }
  return (0);
}

/*
Puts the player into a room and shows what is there.  A blind player
(blind) is only told so; in a dark place (the checks on night, torch,
lantern, infratmr and helm, in the rooms above 38 except 500, without the
sysop key) the player is told it is dark.  Otherwise the room's text
(from the room table) is shown with three marks in it: M when monsters
are here, P when another player is here and $ when items lie here; the
mark that does not apply is a blank, or a * or ~ for a player with
mood1 or mood2 equal to 1.  Then the things (list_visible_monsters) and the
other players are listed, and the others in the room are told the player
has come in ("just" and the text given).  The two halves (another player
here or not) are written out in full, as the original does.
*/
/* Enter room. */
void enter_room(int room, struct advent* plr, char* enttxt) {
  char a = 'M'; /* the mark for monsters here */
  char b = 'P'; /* the mark for another player here */
  char c = '$'; /* the mark for items here */
  char d = ' '; /* the blank mark (first place) */
  char e = ' '; /* the blank mark (middle place) */
  char f = ' '; /* the blank mark (last place) */

  plr->advrroom = plr->pgproom = room;
  /* a blind player sees nothing */
  if (plr->blind > 0) {
    btuxmt(usrnum, "\f\rYou are blind.\r");
    return;
  }
  /* a dark place needs light, or the sysop key */
  if (plr->night == 1 && plr->torch <= 0 && plr->lantern <= 0 &&
      advptr->infratmr == 0 && plr->helm < 2 && plr->advrroom > 38 &&
      plr->advrroom != 500 && !haskey(syskey)) {
    btuxmt(usrnum, "\f\rIt is dark.\r");
    return;
  }
  if (other_player_in_room(plr)) {
    /* another player is here: the mark b is shown */
    if (advptr->mood1 == 1) {
      d = '*';
      e = '*';
    }
    if (advptr->mood2 == 1) {
      d = '~';
      e = '~';
    }
    if (advrrms[plr->advrroom].nlcrps > 0) {
      /* monsters here */
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        prfmsg(locrou[room].longlook, a, b, c);
      } else {
        setmbk(vlmb);
        prfmsg(locrou[room].longlook, a, b, d);
      }
    } else {
      /* no monsters here */
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        prfmsg(locrou[room].longlook, d, b, c);
      } else {
        setmbk(vlmb);
        prfmsg(locrou[room].longlook, d, b, e);
      }
    }
    setmbk(vmb);
    list_visible_monsters(room);
    list_other_players_in_room(plr);
    outprf(usrnum);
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
    /* no other player here: a blank in its place */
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
      /* monsters here */
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        prfmsg(locrou[room].longlook, a, d, c);
      } else {
        setmbk(vlmb);
        prfmsg(locrou[room].longlook, a, d, e);
      }
    } else {
      /* no monsters here */
      if (advrrms[plr->advrroom].nlloots > 0) {
        setmbk(vlmb);
        prfmsg(locrou[room].longlook, d, e, c);
      } else {
        setmbk(vlmb);
        prfmsg(locrou[room].longlook, d, e, f);
      }
    }
    setmbk(vmb);
    list_visible_monsters(room);
    list_other_players_in_room(plr);
    outprf(usrnum);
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
The sysop's gold command: the amount must follow.  Only a sysop (the key
SYSKEY) gets it done, and only on a registered system (the demo says so);
anyone else, or a wrong number of words, gets the text DUH.  A sysop
who gave no amount is asked for one.
*/
/* Handle the sysop gold command. */
void sysop_gold_command(void) {
  setmbk(vmb);
  if (margc == 1 && haskey(syskey)) {
    /* a sysop who gave no amount */
    prfmsg(HWMHGO);
  } else if (margc != 1 && margc == 2) {
    if (haskey(syskey) && is_registered == 0) {
      prf("Sorry, but only registered sysops "
          "may use this command.\r");
    } else if (haskey(syskey) && is_registered == 1) {
      sysop_set_gold();
      return;
    } else {
      prfmsg(DUH);
    }
  } else {
    prfmsg(DUH);
  }
  outprf(usrnum);
}

/*
Gives the sysop the gold asked for: the number in the second word, from
0 to 1,000,000, is stored as the gold carried (gold) and a hundredth of
it is added to the word weight; any other number is refused (TMH2LT).
*/
/* Process the operator request to set gold. */
STATIC void sysop_set_gold(void) {
  long gold; /* the amount asked for */

  setmbk(vmb);
  if ((gold = atol(margv[1])) < 0L || gold > 1000000L) {
    prfmsg(TMH2LT);
  } else {
    advptr->gold = gold;
    advptr->weight = advptr->weight + gold * .01;
    prfmsg(HERGOLD);
  }
  outprf(usrnum);
}

/*
The sysop's level command: the level must follow.  Only a sysop (the key
SYSKEY) gets it done, and only on a registered system (the demo says so);
anyone else, or a wrong number of words, gets the text DUH.  A sysop
who gave no level is asked for one (WHTLVL).
*/
/* Handle the sysop level command. */
void sysop_level_command(void) {
  setmbk(vmb);
  if (margc == 1 && haskey(syskey)) {
    /* a sysop who gave no level */
    prfmsg(WHTLVL);
  } else if (margc != 1 && margc == 2) {
    if (haskey(syskey) && is_registered == 0) {
      prf("Sorry, but only registered sysops "
          "may use this command.\r");
    } else if (haskey(syskey) && is_registered == 1) {
      sysop_set_level();
      return;
    } else {
      prfmsg(DUH);
    }
  } else {
    prfmsg(DUH);
  }
  outprf(usrnum);
}

/*
Gives the sysop the level asked for: the number in the second word must
be 1 to 20 (TMH2LT otherwise) and the character may not be of class 3 or
4 (MSTBET).  The level is stored (level) and the hit points follow it:
8 a level for class 8, 10 a level for any other class.  The saved
maximum (hitsav) and the maximum (hitmax) are set to that and the hit
points (hitpts) are made equal to the maximum.  UVCHGL says it is done.
*/
/* Process the operator request to set level. */
STATIC void sysop_set_level(void) {
  int a; /* the level asked for */

  a = (int)atol(margv[1]);
  if ((a = (int)atol(margv[1])) < 1 || a > 20) {
    prfmsg(TMH2LT);
  } else if (advptr->class == 3 || advptr->class == 4) {
    prfmsg(MSTBET);
  } else {
    advptr->level = a; /* the level, level */
    if (advptr->class == 8) {
      advptr->hitsav = a * 8;
      advptr->hitmax = a * 8;
    } else {
      advptr->hitsav = a * 10; /* the saved maximum, hitsav */
      advptr->hitmax = a * 10; /* the maximum, hitmax */
    }
    advptr->hitpts = advptr->hitmax; /* hit points, hitpts */
    prfmsg(UVCHGL);
  }
  outprf(usrnum);
}

/*
The sysop's zap command: moves the sysop to a room, 1 to 648, by
3:53B6.  A sysop who gave no room is asked for one (NEEDNUM); anyone
else gets IDUNNO.  Registered version only.
*/
/* Handle the sysop zap command. */
void sysop_zap_command(void) {
  int i; /* the room asked for */

  drop_article_words();
  setmbk(vmb);
  if (margc == 1) {
    if (haskey(syskey)) {
      prfmsg(NEEDNUM);
    } else {
      prfmsg(IDUNNO);
    }
  } else if (haskey(syskey)) {
    /* the room must be 1 to 648 */
    if ((i = (int)atol(margv[1])) < 1 || i > 648) {
      prfmsg(RMNTHR);
      outprf(usrnum);
      return;
    } else if (is_registered == 0) {
      /* the demo limit: works only when registered */
      prf("Sorry, but only registered sysops "
          "may use this command.\r");
      outprf(usrnum);
      return;
    } else {
      sysop_go_to_room();
    }
  } else {
    prfmsg(IDUNNO);
  }
}

/*
The sysop's teleport command: brings the named player to the sysop by
3:545A.  A sysop who gave no name is asked for one (NDNAM); anyone else
gets IDUNNO; a name that 2:0F3D does not find gets PLYNOTH.  Registered
version only.
*/
/* Handle the sysop teleport command. */
void sysop_teleport_command(void) {
  drop_article_words();
  setmbk(vmb);
  if (margc == 1) {
    if (haskey(syskey)) {
      prfmsg(NDNAM);
    } else {
      prfmsg(IDUNNO);
    }
  } else if (haskey(syskey)) {
    if (is_registered == 0) {
      /* the demo limit: works only when registered */
      prf("Sorry, but only registered sysops "
          "may use this command.\r");
      outprf(usrnum);
      return;
    } else if (find_player_by_name(margv[1])) {
      sysop_fetch_player();
    } else {
      prfmsg(PLYNOTH);
      outprf(usrnum);
      return;
    }
  } else {
    prfmsg(IDUNNO);
  }
}

/*
The sysop's "make item" command: creates item 0 to 107 in the room by
3:54F6, if fewer than fifteen items lie there.  A sysop who gave no item
is asked for one (ITMNUMP); anyone else gets IDUNNO.  Not in the rooms
5 to 38, 111 to 118, 145 to 155 and 246 to 251 (NOMHER), and registered
version only.
*/
/* Handle the sysop make item command. */
void sysop_make_item_command(void) {
  int i; /* the item asked for */

  drop_article_words();
  setmbk(vmb);
  if (margc == 1) {
    if (haskey(syskey)) {
      prfmsg(ITMNUMP);
    } else {
      prfmsg(IDUNNO);
    }
  } else if (haskey(syskey)) {
    /* the room the player is in, advrroom, may not be one of four ranges
     */
    if ((advptr->advrroom >= 5 && advptr->advrroom <= 38) ||
        (advptr->advrroom >= 111 && advptr->advrroom <= 118) ||
        (advptr->advrroom >= 145 && advptr->advrroom <= 155) ||
        (advptr->advrroom >= 246 && advptr->advrroom <= 251)) {
      prfmsg(NOMHER);
      outprf(usrnum);
      return;
    } else if ((i = (int)atol(margv[1])) < 0 || i > 107) {
      prfmsg(NOITMSH);
      outprf(usrnum);
      return;
    } else if (advlptr->nlloots >= 15) {
      /* the room holds fifteen items at most */
      prfmsg(LESST15);
      outprf(usrnum);
      return;
    } else if (is_registered == 0) {
      /* the demo limit: works only when registered */
      prf("Sorry, but only registered sysops "
          "may use this command.\r");
      outprf(usrnum);
      return;
    } else {
      sysop_put_item_in_room();
    }
  } else {
    prfmsg(IDUNNO);
  }
}

/*
The "turn" command of a cleric (class 3 or 7): Turn undead.  The word
after it is the monster; the checks come first and each says why not.
*/
/* Handle the turn command. */
void turn_command(void) {
  drop_article_words();
  setmbk(vmb);
  advptr->help_state = 0;
  /* each state that bars the Turn says why, in this order */
  if (margc >= 2 && advptr->class != 3 && advptr->class != 7) {
    prfmsg(ONLYPC);
    outprf(usrnum);
    return;
  } else if (margc >= 2 && advptr->ghost == 1) {
    /* dead */
    prfmsg(URDED);
    outprf(usrnum);
    return;
  } else if (margc >= 2 && advptr->stone > 0) {
    /* turned to stone */
    prfmsg(URSTONE);
    outprf(usrnum);
    return;
  } else if (margc >= 2 && advptr->stuntmr > 0) {
    /* stunned */
    prfmsg(OUTOFIT);
    outprf(usrnum);
    return;
  } else if (margc >= 2 && advptr->sleeptmr > 0) {
    /* asleep */
    prfmsg(SLEEP);
    outprf(usrnum);
    return;
  } else if (advptr->qikkie > 0) {
    prfmsg(UNESECM);
    outprf(usrnum);
    return;
  } else if (margc >= 2) {
    /* all clear: Turn the monster named */
    turn_undead_monster(margv[1]);
  } else {
    prfmsg(DOHUH);
    return;
  }
}

/*
Turns the monster named: a character of wisdom (wis) 11 or more
turns an undead monster (flag 0x1000L at +0x32) of a lower level when the
dice (1 to 101) are above 50.  Class 3 turns monsters below its skill
rank (priest_rank), any other class those below that rank less 2.  Each turn
adds 5 a level to the long total at priest_exp and 15 a level to the long at
exp and is told to the room by 2:1870.  Every other outcome prints its
own text and then sends it (outprf).  Each arm ends in its own outprf,
and the success path has none; the compiler merges the equal tails.
*/
/* Resolve an attempt to repel the undead. */
STATIC void turn_undead_monster(char* what) /*   the name as typed       */
{
  int a;    /* the dice for the Turn, 1 to 101 */
  int ploc; /* the room of the player */

  a = throw_dice(1, 101);
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];
  setmbk(vmb);
  if ((crpsptr = find_monster_here(margv[1])) == NULL) {
    /* no such monster here */
    prfmsg(NOTARD, what);
    outprf(usrnum);
  } else if (advptr->wis < 11) {
    /* the ability at wis (wisdom) is too low */
    prfmsg(NOWISEN);
    outprf(usrnum);
  } else if ((crpsptr = find_monster_here(margv[1])) != NULL) {
    /* the monster found: its name, and one more try counted at qikkie */
    what = crpsptr->name;
    advptr->qikkie++;
    if (crpsptr->flagbits & 0x1000L) {
      /* an undead monster: the class sets the rank needed */
      if (advptr->class == 3) {
        if (crpsptr->level < advptr->priest_rank) {
          if (a > 50) {
            /* 5 a level into the total, priest_exp */
            advptr->priest_exp += 5 * crpsptr->level;
            if (crpsptr->attkind == 1) {
              prfmsg(FALAPAR, what);
            } else {
              prfmsg(FALAPAR1, what);
            }
            send_to_room(ploc);
            /* 15 a level, exp */
            advptr->exp += 15 * crpsptr->level;
            remove_current_room_monster(crpno);
            if (advlptr->nlloots < 15) {
              put_room_item(oadvlptr, &loots[91]);
            }
            prfmsg(CHSTFAL);
            send_to_room(ploc);
          } else {
            prfmsg(ATTPFLS);
            outprf(usrnum);
          }
        } else {
          prfmsg(ATTPFLS);
          outprf(usrnum);
        }
      } else {
        if (crpsptr->level < advptr->priest_rank - 2) {
          if (a > 50) {
            /* 5 a level into the total, priest_exp */
            advptr->priest_exp += 5 * crpsptr->level;
            if (crpsptr->attkind == 1) {
              prfmsg(FALAPAR, what);
            } else {
              prfmsg(FALAPAR1, what);
            }
            send_to_room(ploc);
            /* 15 a level, exp */
            advptr->exp += 15 * crpsptr->level;
            remove_current_room_monster(crpno);
            if (advlptr->nlloots < 15) {
              put_room_item(oadvlptr, &loots[91]);
            }
            prfmsg(CHSTFAL);
            send_to_room(ploc);
          } else {
            prfmsg(ATTPFLS);
            outprf(usrnum);
          }
        } else {
          prfmsg(ATTPFLS);
          outprf(usrnum);
        }
      }
    } else {
      /* not undead: the Turn does nothing */
      prfmsg(TURNNG);
      outprf(usrnum);
    }
  } else {
    /* (sic) the monster was just found, so this looks unreachable */
    prfmsg(DUH);
    outprf(usrnum);
  }
}

/*
The "kill me" command: the player gives up and becomes a ghost
(SUIDED to the player, UISDED to the others).  Everything that ran on
the character stops.
*/
/* Handle the kill me command. */
void kill_me_command(void) {
  setmbk(vmb);
  prfmsg(SUIDED);
  prfmsg(UISDED);
  outprf(advptr->station);
  advptr->nploots = 0; /* no items carried, nploots */
  advptr->ghost = 1;   /* dead, ghost */
  advptr->stone = 0;   /* not stone, stone */
  advptr->monnum = 0;
  advptr->poison = 0;
  advptr->blind = 0;
  advptr->armtmr = 0;
  advptr->strtmr = 0;
  advptr->stuntmr = 0;
  advptr->sleeptmr = 0;
}

/*
The character class choice at character creation. The player typed 1 to 7:
warrior, knight, ninja, priest, wizard, thief or esper (the messages WARCLAS to
ESPCLAS). The class is stored (class), the hit points are made equal to the
maximum (hitmax), and the class gets its skill ranks (fight_rank to
psionic_rank) with a skill total of 550 for each, its starting item, 20 gold
(30 for the esper) and 10 more for weight. The spell points (spts, sptmax) are
5 for the priest, wizard and knight. A high first ability (str or dex, 18)
earns a bonus in strbon or dexbon. The creation moves on to the next step
(state 12). An empty line, or anything but 1 to 7, asks for the class again
(GETCLSS).
*/
/* Choose character class. */
void choose_character_class(void) {
  setmbk(vmb);
  if (!margc) {
    prfmsg(GETCLSS);
  } else {
    switch (*margv[0]) {
      case '1':
        /* warrior */
        prfmsg(WARCLAS);
        advptr->class = 1; /* the class */
        advptr->hitpts = advptr->hitmax;
        advptr->fight_rank = 1;   /* fighting rank */
        advptr->fight_exp = 550L; /* fighting total */
        advptr->gold += 20;
        /* the starting item */
        put_my_pack_item(&loots[26], 0);
        advptr->weight += 10;
        if (advptr->str == 18) {
          advptr->strbon++; /* strength bonus */
          advptr->wtmax += 10;
        }
        usrptr->substt = 12; /* next creation step */
        break;
      case '2':
        /* knight */
        prfmsg(KNIGCLAS);
        advptr->class = 7; /* the class */
        advptr->hitpts = advptr->hitmax;
        advptr->fight_rank = 1;    /* fighting rank */
        advptr->fight_exp = 550L;  /* fighting total */
        advptr->priest_rank = 1;   /* priest rank */
        advptr->priest_exp = 550L; /* priest total */
        advptr->gold += 20;
        advptr->sptmax = 5; /* spell points */
        advptr->spts = 5;
        /* the starting item */
        put_my_pack_item(&loots[26], 0);
        advptr->weight += 10;
        if (advptr->str == 18) {
          advptr->strbon++; /* strength bonus */
          advptr->wtmax += 10;
        }
        usrptr->substt = 12; /* next creation step */
        break;
      case '3':
        /* ninja */
        prfmsg(NINCLAS);
        advptr->class = 2; /* the class */
        advptr->hitpts = advptr->hitmax;
        advptr->martial_rank = 1;   /* martial arts rank */
        advptr->martial_exp = 550L; /* martial arts total */
        advptr->gold += 20;
        /* the starting item */
        put_my_pack_item(&loots[26], 0);
        advptr->weight += 10;
        if (advptr->dex == 18) {
          advptr->dexbon++; /* dexterity bonus */
        }
        usrptr->substt = 12; /* next creation step */
        break;
      case '4':
        /* priest */
        prfmsg(PRICLAS);
        advptr->class = 3;  /* the class */
        advptr->sptmax = 5; /* spell points */
        advptr->spts = 5;
        advptr->hitpts = advptr->hitmax;
        advptr->gold += 20;
        /* the starting item */
        put_my_pack_item(&loots[26], 0);
        advptr->weight += 10;
        advptr->priest_rank = 1;   /* priest rank */
        advptr->priest_exp = 550L; /* priest total */
        usrptr->substt = 12;       /* next creation step */
        break;
      case '5':
        /* wizard */
        prfmsg(WIZCLAS);
        advptr->class = 4;  /* the class */
        advptr->sptmax = 5; /* spell points */
        advptr->spts = 5;
        advptr->hitpts = advptr->hitmax;
        advptr->gold += 20;
        /* the starting item */
        put_my_pack_item(&loots[26], 0);
        advptr->weight += 10;
        advptr->wizard_rank = 1;   /* wizard rank */
        advptr->wizard_exp = 550L; /* wizard total */
        usrptr->substt = 12;       /* next creation step */
        break;
      case '6':
        /* thief */
        prfmsg(THICLAS);
        advptr->class = 5; /* the class */
        advptr->hitpts = advptr->hitmax;
        advptr->thief_rank = 1;   /* thief rank */
        advptr->archery_rank = 1; /* archery rank */
        advptr->gold += 20;
        /* the starting item */
        put_my_pack_item(&loots[26], 0);
        advptr->weight += 10;
        advptr->thief_exp = 550L;   /* thief total */
        advptr->archery_exp = 550L; /* total of 1 */
        usrptr->substt = 12;        /* next creation step */
        break;
      case '7':
        /* esper */
        prfmsg(ESPCLAS);
        advptr->class = 8; /* the class */
        advptr->hitsav = 8;
        advptr->hitmax = 8;
        advptr->hitpts = 8;
        advptr->psionic_rank = 1; /* psionic rank */
        advptr->gold += 30;
        advptr->psionic_exp = 550L; /* psionic total */
        usrptr->substt = 12;        /* next creation step */
        break;
      default:
        prfmsg(GETCLSS);
        break;
    }
  }
}

/*
The home area choice at character creation.  The player typed 1 to 6;
the area (hometown) and the six abilities of that choice (str to con),
two more scores (stammax, stamina), a value in wtmax, 8 in statpts and 10
for the hit points (hitpts to hitsav) and roll are set, and the
creation moves on to the next step (state ADDPTS).  An empty line asks
again (GETHOME), and so does anything but 1 to 6.
*/
/* Choose home area. */
void choose_home_area(void) {
  setmbk(vmb);
  if (!margc) {
    prfmsg(GETHOME);
  } else {
    switch (*margv[0]) {
      case '1':
        /* home area 1: its six scores and the points */
        advptr->hometown = 0; /* the area */
        advptr->str = 14;
        advptr->dex = 7;
        advptr->iq = 6;
        advptr->wis = 8;
        advptr->con = 14;
        advptr->cha = 8;
        advptr->stamina = 14;
        advptr->stammax = 14;
        advptr->wtmax = 140;
        advptr->statpts = 8;
        advptr->hitsav = 10;
        advptr->hitmax = 10;
        advptr->hitpts = 10;
        advptr->roll = 10;
        prfmsg(usrptr->substt = ADDPTS);
        break;
      case '2':
        /* home area 2: its six scores and the points */
        advptr->hometown = 1; /* the area */
        advptr->str = 8;
        advptr->dex = 7;
        advptr->iq = 14;
        advptr->wis = 8;
        advptr->con = 14;
        advptr->stamina = 14;
        advptr->stammax = 14;
        advptr->wtmax = 80;
        advptr->cha = 8;
        advptr->statpts = 8;
        advptr->hitsav = 10;
        advptr->hitmax = 10;
        advptr->hitpts = 10;
        advptr->roll = 10;
        prfmsg(usrptr->substt = ADDPTS);
        break;
      case '3':
        /* home area 3: its six scores and the points */
        advptr->hometown = 2; /* the area */
        advptr->str = 6;
        advptr->dex = 14;
        advptr->iq = 10;
        advptr->wis = 9;
        advptr->con = 6;
        advptr->stamina = 6;
        advptr->stammax = 6;
        advptr->wtmax = 60;
        advptr->cha = 12;
        advptr->statpts = 8;
        advptr->hitsav = 10;
        advptr->hitmax = 10;
        advptr->hitpts = 10;
        advptr->roll = 10;
        prfmsg(usrptr->substt = ADDPTS);
        break;
      case '4':
        /* home area 4: its six scores and the points */
        advptr->hometown = 3; /* the area */
        advptr->str = 9;
        advptr->dex = 9;
        advptr->iq = 8;
        advptr->wis = 14;
        advptr->con = 9;
        advptr->stamina = 9;
        advptr->stammax = 9;
        advptr->wtmax = 90;
        advptr->cha = 8;
        advptr->statpts = 8;
        advptr->hitsav = 10;
        advptr->hitmax = 10;
        advptr->hitpts = 10;
        advptr->roll = 10;
        prfmsg(usrptr->substt = ADDPTS);
        break;
      case '5':
        /* home area 5: its six scores and the points */
        advptr->hometown = 4; /* the area */
        advptr->str = 10;
        advptr->dex = 10;
        advptr->iq = 8;
        advptr->wis = 9;
        advptr->con = 12;
        advptr->stamina = 12;
        advptr->stammax = 12;
        advptr->wtmax = 100;
        advptr->cha = 8;
        advptr->statpts = 8;
        advptr->hitsav = 10;
        advptr->hitmax = 10;
        advptr->hitpts = 10;
        advptr->roll = 10;
        prfmsg(usrptr->substt = ADDPTS);
        break;
      case '6':
        /* home area 6: its six scores and the points */
        advptr->hometown = 5; /* the area */
        advptr->str = 7;
        advptr->dex = 13;
        advptr->con = 6;
        advptr->stamina = 9;
        advptr->stammax = 9;
        advptr->wtmax = 70;
        advptr->iq = 9;
        advptr->cha = 14;
        advptr->wis = 8;
        advptr->statpts = 8;
        advptr->hitsav = 10;
        advptr->hitmax = 10;
        advptr->hitpts = 10;
        advptr->roll = 10;
        prfmsg(usrptr->substt = ADDPTS);
        break;
      default:
        prfmsg(usrptr->substt = GETHOME);
        break;
    }
  }
}

/*
The ability-point step of character creation.  The player has points to
spend (statpts) and types an ability word and an amount ("str 3").  With
no argument the points left and the six abilities are shown (CREATE).
An ability is raised by the amount, never past 18; any excess goes back
to the points.  Strength also adds ten times the amount to wtmax (never
past 180).  When no points are left the roll step (roll) is set to 5
and the next step (state 17) starts; otherwise the list is shown again.
A bad word, count or amount just shows the list again.
*/
/* Spend ability points. */
void spend_ability_points(void) {
  int i; /* the amount typed */

  drop_article_words();
  setmbk(vmb);
  if (!margc) {
    /* show the points left and the six abilities */
    prfmsg(CREATE, advptr->statpts, advptr->str, advptr->dex, advptr->iq,
           advptr->wis, advptr->con, advptr->cha);
  } else if (sameas(margv[0], "str")) {
    if (margc != 2) {
      show_ability_points();
    } else if ((int)atol(margv[1]) + advptr->str > 18) {
      show_ability_points(); /* would pass 18 */
    } else if (advptr->str >= 18) {
      show_ability_points(); /* already at 18 */
    } else if ((i = (int)atol(margv[1])) > advptr->statpts || i <= 0) {
      show_ability_points(); /* not enough points */
    } else {
      advptr->statpts -= i;    /* spend the points */
      advptr->str += i;        /* the strength */
      advptr->wtmax += i * 10; /* the carrying limit? */
      if (advptr->str > 18) {
        advptr->statpts += (advptr->str - 18);
        advptr->str = 18; /* the cap */
      }
      if (advptr->wtmax > 180) {
        advptr->wtmax = 180;
      }
      if (advptr->statpts == 0) {
        advptr->roll = 5; /* roll step done */
        prfmsg(usrptr->substt = 17);
      } else {
        show_ability_points();
      }
    }
  } else if (sameas(margv[0], "dex")) {
    if (margc != 2) {
      show_ability_points();
    } else if ((int)atol(margv[1]) + advptr->dex > 18) {
      show_ability_points(); /* would pass 18 */
    } else if (advptr->dex >= 18) {
      show_ability_points(); /* already at 18 */
    } else if ((i = (int)atol(margv[1])) > advptr->statpts || i <= 0) {
      show_ability_points(); /* not enough points */
    } else {
      advptr->statpts -= i; /* spend the points */
      advptr->dex += i;     /* the dexterity */
      if (advptr->dex > 18) {
        advptr->statpts += (advptr->dex - 18);
        advptr->dex = 18; /* the cap */
      }
      if (advptr->statpts == 0) {
        advptr->roll = 5; /* roll step done */
        prfmsg(usrptr->substt = 17);
      } else {
        show_ability_points();
      }
    }
  } else if (sameas(margv[0], "int")) {
    if (margc != 2) {
      show_ability_points();
    } else if ((int)atol(margv[1]) + advptr->iq > 18) {
      show_ability_points(); /* would pass 18 */
    } else if (advptr->iq >= 18) {
      show_ability_points(); /* already at 18 */
    } else if ((i = (int)atol(margv[1])) > advptr->statpts || i <= 0) {
      show_ability_points(); /* not enough points */
    } else {
      advptr->statpts -= i; /* spend the points */
      advptr->iq += i;      /* intelligence */
      if (advptr->iq > 18) {
        advptr->statpts += (advptr->iq - 18);
        advptr->iq = 18; /* the cap */
      }
      if (advptr->statpts == 0) {
        advptr->roll = 5; /* roll step done */
        prfmsg(usrptr->substt = 17);
      } else {
        show_ability_points();
      }
    }
  } else if (sameas(margv[0], "wis")) {
    if (margc != 2) {
      show_ability_points();
    } else if ((int)atol(margv[1]) + advptr->wis > 18) {
      show_ability_points(); /* would pass 18 */
    } else if (advptr->wis >= 18) {
      show_ability_points(); /* already at 18 */
    } else if ((i = (int)atol(margv[1])) > advptr->statpts || i <= 0) {
      show_ability_points(); /* not enough points */
    } else {
      advptr->statpts -= i; /* spend the points */
      advptr->wis += i;     /* the wisdom */
      if (advptr->wis > 18) {
        advptr->statpts += (advptr->wis - 18);
        advptr->wis = 18; /* the cap */
      }
      if (advptr->statpts == 0) {
        advptr->roll = 5; /* roll step done */
        prfmsg(usrptr->substt = 17);
      } else {
        show_ability_points();
      }
    }
  } else if (sameas(margv[0], "con")) {
    if (margc != 2) {
      show_ability_points();
    } else if ((int)atol(margv[1]) + advptr->con > 18) {
      show_ability_points(); /* would pass 18 */
    } else if (advptr->con >= 18) {
      show_ability_points(); /* already at 18 */
    } else if ((i = (int)atol(margv[1])) > advptr->statpts || i <= 0) {
      show_ability_points(); /* not enough points */
    } else {
      advptr->statpts -= i; /* spend the points */
      advptr->con += i;     /* constitution */
      if (advptr->con > 18) {
        advptr->statpts += (advptr->con - 18);
        advptr->con = 18; /* the cap */
      }
      if (advptr->statpts == 0) {
        advptr->roll = 5; /* roll step done */
        prfmsg(usrptr->substt = 17);
      } else {
        show_ability_points();
      }
    }
  } else if (sameas(margv[0], "cha")) {
    if (margc != 2) {
      show_ability_points();
    } else if ((int)atol(margv[1]) + advptr->cha > 18) {
      show_ability_points(); /* would pass 18 */
    } else if (advptr->cha >= 18) {
      show_ability_points(); /* already at 18 */
    } else if ((i = (int)atol(margv[1])) > advptr->statpts || i <= 0) {
      show_ability_points(); /* not enough points */
    } else {
      advptr->statpts -= i; /* spend the points */
      advptr->cha += i;     /* the charisma */
      if (advptr->cha > 18) {
        advptr->statpts += (advptr->cha - 18);
        advptr->cha = 18; /* the cap */
      }
      if (advptr->statpts == 0) {
        advptr->roll = 5; /* roll step done */
        prfmsg(usrptr->substt = 17);
      } else {
        show_ability_points();
      }
    }
  } else {
    show_ability_points();
  }
}

/*
Show the ability points left and the six abilities.
*/
/* Display the ability points. */
STATIC void show_ability_points(void) {
  setmbk(vmb);
  prfmsg(CREATE, advptr->statpts, advptr->str, advptr->dex, advptr->iq,
         advptr->wis, advptr->con, advptr->cha);
}

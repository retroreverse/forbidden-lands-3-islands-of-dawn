/***************************************************************************
 *                                                                         *
 *   DAWNROUT.C                                                            *
 *                                                                         *
 *   The Islands of Dawn: the shops and other special rooms.  The room     *
 *   routines of the towns: the pawnbroker, the weapon, potion, key,       *
 *   food, light and lock-pick shops, the tavern, the beggar's gift, the   *
 *   fountain, the trainers, the bank, the toss command, the look          *
 *   command and the sysop's room commands.  The room-routine table in     *
 *   DAWNHAPP.C names these routines.  The file starts with the price      *
 *   lists.                                                                *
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
STATIC int typed_drink_water(void);
STATIC void start_training_in_center(void);
STATIC void gain_level_points(void);

/*
The price lists, 191 entries of 6 bytes (a far pointer to the item's name
and its value in gold), first in the data segment, in four lists.  A slot
that holds no item has an empty name and the value 0.  The shops sell at
three times the value in their list; the pawnbroker pays a third of the
value (more to a seller of high charisma) from the third list, which has
108 slots in the order of the loot table.
*/
struct priced_item {
  char* name; /* +0  the item's name, as typed    */
  int value;  /* +4  its value in gold            */
};

/*
0000  The first shopping list: 36 slots, mostly weapons and armour.  The
weapon and armour shops' buy routines look a name up here.  (The empty name
of an unused slot is the first string literal of the file, the single zero
byte at 047A where the literal pool starts.)
*/
static struct priced_item lootlst[36] = {{"", 0},  /* lootlst table */
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"dagger", 5},
                                         {"shortsword", 30},
                                         {"staff", 15},
                                         {"sling", 10},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"whip", 15},
                                         {"", 0},
                                         {"longsword", 75},
                                         {"hammer", 50},
                                         {"mace", 75},
                                         {"", 0},
                                         {"trident", 25},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"clothmail", 20},
                                         {"splintmail", 50},
                                         {"scalemail", 75},
                                         {"ringmail", 100},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"", 0},
                                         {"shield", 50}};

/*
00D8  The second shopping list: 43 slots, all empty but the last three,
which are bottles.  The potion shop's buy routines look
a name up here.
*/
static struct priced_item lootlist[43] = {  /* lootlist table */
    {"", 0},     {"", 0}, {"", 0}, {"", 0}, {"", 0},        {"", 0},
    {"", 0},     {"", 0}, {"", 0}, {"", 0}, {"", 0},        {"", 0},
    {"", 0},     {"", 0}, {"", 0}, {"", 0}, {"", 0},        {"", 0},
    {"", 0},     {"", 0}, {"", 0}, {"", 0}, {"", 0},        {"", 0},
    {"", 0},     {"", 0}, {"", 0}, {"", 0}, {"", 0},        {"", 0},
    {"", 0},     {"", 0}, {"", 0}, {"", 0}, {"", 0},        {"", 0},
    {"", 0},     {"", 0}, {"", 0}, {"", 0}, {"bottle", 30}, {"flask", 10},
    {"vial", 20}};

/*
01DA  What the pawnbroker will pay for an item: 108 entries, in the order
of the loot table.  pawnbroker_buys_item pays a third of the value, plus
a tenth of it for each point of charisma above 11.
*/
static struct priced_item lootglist[108] = {{"tigereye", 20},  /* lootglist table */
                                            {"quartz", 5},
                                            {"stone", 10},
                                            {"pearl", 25},
                                            {"rock", 2},
                                            {"dagger", 5},
                                            {"shortsword", 30},
                                            {"staff", 15},
                                            {"sling", 15},
                                            {"club", 10},
                                            {"handaxe", 25},
                                            {"knife", 15},
                                            {"shortbow", 75},
                                            {"whip", 15},
                                            {"book", 50},
                                            {"longsword", 75},
                                            {"hammer", 50},
                                            {"mace", 75},
                                            {"spear", 20},
                                            {"trident", 25},
                                            {"bastardsword", 50},
                                            {"greatsword", 150},
                                            {"battleaxe", 100},
                                            {"longbow", 200},
                                            {"halberd", 125},
                                            {"gloves", 30},
                                            {"clothmail", 20},
                                            {"splintmail", 50},
                                            {"scalemail", 75},
                                            {"ringmail", 100},
                                            {"chainmail", 150},
                                            {"platemail", 300},
                                            {"torch", 5},
                                            {"lantern", 20},
                                            {"helmet", 50},
                                            {"shield", 50},
                                            {"buckler", 100},
                                            {"diamond", 1000},
                                            {"emerald", 1000},
                                            {"nugget", 5000},
                                            {"bottle", 30},
                                            {"flask", 10},
                                            {"vial", 20},
                                            {"tapestry", 5000},
                                            {"scroll", 200},
                                            {"tome", 500},
                                            {"parchment", 1000},
                                            {"necklace", 5000},
                                            {"pendant", 4500},
                                            {"bracelet", 2300},
                                            {"amulet", 4500},
                                            {"carpet", 2020},
                                            {"harp", 1500},
                                            {"mirror", 450},
                                            {"bracers", 1000},
                                            {"comb", 500},
                                            {"cup", 1300},
                                            {"ingot", 5000},
                                            {"chevron", 450},
                                            {"talisman", 600},
                                            {"flail", 1500},
                                            {"lance", 250},
                                            {"pike", 1000},
                                            {"sledgehammer", 3000},
                                            {"bladed-pole", 3000},
                                            {"katana", 1000},
                                            {"crossbow", 150},
                                            {"powerstaff", 10000},
                                            {"rod", 5000},
                                            {"gauntlets", 250},
                                            {"", 0},
                                            {"lockpick", 10},
                                            {"vestment", 5000},
                                            {"robe", 2000},
                                            {"cape", 3200},
                                            {"cloak", 2500},
                                            {"fur", 2000},
                                            {"beaker", 1500},
                                            {"jug", 500},
                                            {"bowl", 500},
                                            {"jar", 500},
                                            {"pot", 500},
                                            {"box", 500},
                                            {"key", 50},
                                            {"scales", 10000},
                                            {"ration", 10},
                                            {"broadsword", 15000},
                                            {"wakizashi", 10000},
                                            {"silvermail", 20000},
                                            {"helm", 10000},
                                            {"", 0},
                                            {"", 0},
                                            {"", 0},
                                            {"cloth", 10},
                                            {"ruby", 4000},
                                            {"egg", 6500},
                                            {"wand", 500},
                                            {"ore", 10},
                                            {"coal", 10},
                                            {"blood", 10},
                                            {"heart", 5000},
                                            {"feather", 500},
                                            {"wool", 10},
                                            {"needle", 1000},
                                            {"sash", 100},
                                            {"wire", 10},
                                            {"bucket", 10},
                                            {"symbol", 10}};

/*
0462  The tavern's drinks: 4 slots.  The tavern's buy routine looks a name
up here and sells at the value given.
*/
static struct priced_item drinklist[4] = {  /* drinklist table */
    {"rum", 10}, {"gin", 20}, {"mead", 5}, {"lemonade", 1}};

/*
The pawnbroker's room routine: the commands "give", "sell" and "trade"
in the rooms of the pawnbroker, the trader (room 22) and the dwarf (room
576), which buy what the player carries.  Any other command returns 1, so
that the input routine goes on to the next routine.  The player names an
item that he carries (find_item_in_my_pack leaves it in lootptr and
its place in the pack in lootno).  The item is looked up by name in
the pawnbroker's price list (lootglist, one slot for each of the 108 kinds
the pawnbroker knows).  A player turned to stone (stone) is refused
(STANOND).  An item with the worn bit (0x20 of the flags) is refused when
the player has just that piece on: one of the neck pieces (neck, items 47,
48, 50, 59), the bracelet or bracers (bracelet, items 49, 54), the suits of
armour (armor, items 26 to 31, 84, 88), the helmet or helm (helm, items
34, 89), the shield or buckler (shield, items 35, 36); the answer is UMRMVF.
An item with the wielded bit (0x10) is refused when it is the weapon in
hand (weapon, one of 31 weapons, each tied to its item number); the answer
is DEARMF.  Otherwise the item leaves the pack, the price (a
third of the listed value, more for a charming seller) is added to the gold
(gold) and the player is told.  An item that is neither worn nor wielded
is sold at once; a torch (item 32) or lantern (item 33) that was burning
(torch, lantern) is put out, and an item with the bit 0x4000 clears the
state kept at magicwep and wepcnt.  A name that is not in the list gets the
second answer of the room's texts (TRAD02, DWF02, PWN02), an item that is
not carried the third.
(sic) The sale of a weapon tells the player twice: its arm ends without a
return, so it falls into the answer that closes the routine.
*/
/* Apply the pawnbroker offer to the selected item. */
int pawnbroker_buys_item(void) {
  int i;    /* the slot in the pawnbroker's list    */
  int paid; /* the gold paid for the item           */

  drop_article_words();
  setmbk(vmb);

  /* the give, sell and trade commands */
  if (sameas(margv[0], "give") || sameas(margv[0], "sell") ||
      sameas(margv[0], "trade")) {
    /* an item that the player carries, looked up by name */
    if (margc >= 2 && (lootptr = find_item_in_my_pack(margv[1])) != NULL) {
      for (i = 0; i < 108; i++) {
        if (sameas(lootptr->name, lootglist[i].name)) {
          /* turned to stone (stone) */
          if (advptr->stone > 0) {
            prfmsg(STANOND);
            outprf(usrnum);
            return (0);
          }
          /* the item is worn: refuse it when it is on */
          if (lootptr->flags & 0x20) {
            if (lootptr == &loots[47] && advptr->neck == 1) {
              /* the necklace */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[48] && advptr->neck == 2) {
              /* the pendant */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[50] && advptr->neck == 3) {
              /* the amulet */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[59] && advptr->neck == 4) {
              /* the talisman */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[49] && advptr->bracelet == 2) {
              /* the bracelet */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[26] && advptr->armor == 2) {
              /* the clothmail */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[27] && advptr->armor == 3) {
              /* the splintmail */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[28] && advptr->armor == 4) {
              /* the scalemail */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[29] && advptr->armor == 5) {
              /* the ringmail */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[30] && advptr->armor == 6) {
              /* the chainmail */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[31] && advptr->armor == 7) {
              /* the platemail */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[84] && advptr->armor == 8) {
              /* the scales */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[88] && advptr->armor == 10) {
              /* the silvermail */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[34] && advptr->helm == 1) {
              /* the helmet */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[89] && advptr->helm == 2) {
              /* the helm */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[35] && advptr->shield == 1) {
              /* the shield */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[36] && advptr->shield == 2) {
              /* the buckler */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[54] && advptr->bracelet == 1) {
              /* the bracers */
              prfmsg(UMRMVF);
              outprf(usrnum);
              return (0);
            } else {
              remove_my_pack_item(lootno);
              /* load figure (weight) goes down */
              advptr->weight -= lootptr->weight;
              /* price: a third, more for charisma */
              if (advptr->cha > 11) {
                paid = (int)((advptr->cha - 11) * 0.1 * lootglist[i].value +
                             lootglist[i].value / 3);
              }
              if (advptr->cha <= 11) {
                paid = lootglist[i].value / 3;
              }
              if (paid <= 0) {
                paid = 1;
              }
              /* the gold, gold */
              advptr->gold += paid;
              /* load figure up by a hundredth */
              advptr->weight = (int)(advptr->weight + paid * 0.01);
              /* tell: trader, dwarf or pawnbroker */
              if (advptr->advrroom == 22) {
                prfmsg(TRAD01, paid);
              } else if (advptr->advrroom == 576) {
                prfmsg(DWF01, paid);
              } else {
                prfmsg(PWN01, paid);
              }
              outprf(usrnum);
              return (0);
            }
          }
          /* a weapon: refuse it when in hand */
          else if (lootptr->flags & 0x10 && advptr->weapon > 0) {
            if (lootptr == &loots[5] && advptr->weapon == 1) {
              /* the dagger */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[6] && advptr->weapon == 2) {
              /* the shortsword */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[7] && advptr->weapon == 3) {
              /* the staff */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[8] && advptr->weapon == 4) {
              /* the sling */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[9] && advptr->weapon == 5) {
              /* the club */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[10] && advptr->weapon == 6) {
              /* the handaxe */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[11] && advptr->weapon == 7) {
              /* the knife */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[12] && advptr->weapon == 8) {
              /* the shortbow */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[13] && advptr->weapon == 9) {
              /* the whip */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[15] && advptr->weapon == 10) {
              /* the longsword */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[16] && advptr->weapon == 11) {
              /* the hammer */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[17] && advptr->weapon == 12) {
              /* the mace */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[18] && advptr->weapon == 13) {
              /* the spear */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[19] && advptr->weapon == 14) {
              /* the trident */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[20] && advptr->weapon == 15) {
              /* the bastardsword */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[21] && advptr->weapon == 16) {
              /* the greatsword */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[22] && advptr->weapon == 17) {
              /* the battleaxe */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[23] && advptr->weapon == 18) {
              /* the longbow */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[24] && advptr->weapon == 19) {
              /* the halberd */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[60] && advptr->weapon == 20) {
              /* the flail */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[61] && advptr->weapon == 21) {
              /* the lance */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[62] && advptr->weapon == 22) {
              /* the pike */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[63] && advptr->weapon == 23) {
              /* the sledgehammer */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[64] && advptr->weapon == 24) {
              /* the bladed-pole */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[65] && advptr->weapon == 25) {
              /* the katana */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[66] && advptr->weapon == 26) {
              /* the crossbow */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[67] && advptr->weapon == 27) {
              /* the powerstaff */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[68] && advptr->weapon == 28) {
              /* the rod */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[70] && advptr->weapon == 29) {
              /* the thunderbolt */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[86] && advptr->weapon == 30) {
              /* the broadsword */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else if (lootptr == &loots[87] && advptr->weapon == 31) {
              /* the wakizashi */
              prfmsg(DEARMF);
              outprf(usrnum);
              return (0);
            } else {
              remove_my_pack_item(lootno);
              /* load figure (weight) goes down */
              advptr->weight -= lootptr->weight;
              /* price: a third, more for charisma */
              if (advptr->cha > 11) {
                paid = (int)((advptr->cha - 11) * 0.1 * lootglist[i].value +
                             lootglist[i].value / 3);
              }
              if (advptr->cha <= 11) {
                paid = lootglist[i].value / 3;
              }
              if (paid <= 0) {
                paid = 1;
              }
              /* the gold, gold */
              advptr->gold += paid;
              /* load figure up by a hundredth */
              advptr->weight = (int)(advptr->weight + paid * 0.01);
              /* tell: trader, dwarf or pawnbroker */
              if (advptr->advrroom == 22) {
                prfmsg(TRAD01, paid);
              } else if (advptr->advrroom == 576) {
                prfmsg(DWF01, paid);
              } else {
                prfmsg(PWN01, paid);
              }
              outprf(usrnum);
              /* (sic) no return here */
            }
          }
          /* anything else */
          else {
            /* a torch or lantern that burns is put out */
            if (lootptr == &loots[32] && advptr->torch > 0) {
              advptr->torch = 0;
            }
            if (lootptr == &loots[33] && advptr->lantern > 0) {
              advptr->lantern = 0;
            }
            remove_my_pack_item(lootno);
            /* a magic item: no magic weapon */
            if (lootptr->flags & 0x4000) {
              advptr->wepcnt = 0;
              advptr->magicwep = 0;
            }
            /* load figure (weight) goes down */
            advptr->weight -= lootptr->weight;
            /* price: a third, more for charisma */
            if (advptr->cha > 11) {
              paid = (int)((advptr->cha - 11) * 0.1 * lootglist[i].value +
                           lootglist[i].value / 3);
            }
            if (advptr->cha <= 11) {
              paid = lootglist[i].value / 3;
            }
            if (paid <= 0) {
              paid = 1;
            }
            /* the gold, gold */
            advptr->gold += paid;
            /* load figure up by a hundredth */
            advptr->weight = (int)(advptr->weight + paid * 0.01);
          }
          /* tell: trader, dwarf or pawnbroker */
          if (advptr->advrroom == 22) {
            prfmsg(TRAD01, paid);
          } else if (advptr->advrroom == 576) {
            prfmsg(DWF01, paid);
          } else {
            prfmsg(PWN01, paid);
          }
          outprf(usrnum);
          return (0);
        }
      }
      /* the name is not in the list: no use for it */
      if (advptr->advrroom == 22) {
        prfmsg(TRAD02);
      } else if (advptr->advrroom == 576) {
        prfmsg(DWF02);
      } else {
        prfmsg(PWN02);
      }
      outprf(usrnum);
      return (0);
    }
    /* the player does not carry such an item */
    if (advptr->advrroom == 22) {
      prfmsg(TRAD03);
    } else if (advptr->advrroom == 576) {
      prfmsg(DWF03);
    } else {
      prfmsg(PWN03);
    }
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a weapon and armour shop. Its answers are
the texts BUYNON1, TMUCHS, BYWEP1 and BYWEP2. The player names an item of
the shop's list (lootlst, 36 slots; the slot number is the number of the
item in the item table). The shop does not hand the item over: it puts it
on the floor of the room for the player to pick up (put_room_item), takes
the listed value from the gold (gold) and lowers the load figure (weight)
by a hundredth of the price, the weight of the gold. Refused, in this
order: no name given (checked in each pass of the loop, as the original
does), a player turned to stone (stone, STANOND), a room that already
holds 15 items (+0x0C of the room record; the shopkeeper first says so in
his own words with prf, then TMUCHS) and too little gold. A name that is
not in the list gets the first text, the same one as for a missing name.
Any other command returns 1.
*/
/* Handle purchases at weapon shop 1. */
int buy_in_weapon_shop_1(void) {
  int i;    /* the slot in the shop's list          */
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    for (i = 0; i < 36; i++) {
      /* "buy" with no name */
      if (margc == 1) {
        prfmsg(BUYNON1);
        outprf(usrnum);
        return (0);
      }
      if (sameas(margv[1], lootlst[i].name)) {
        /* turned to stone (stone) */
        if (advptr->stone > 0) {
          prfmsg(STANOND);
          outprf(usrnum);
          return (0);
        }
        /* the room is full */
        if (advlptr->nlloots >= 15) {
          prf("Darkarm: ");
          prfmsg(TMUCHS);
          outprf(usrnum);
        } else if (lootlst[i].value > advptr->gold) {
          prfmsg(BYWEP1);
          outprf(usrnum);
        } else {
          put_room_item(oadvlptr, &loots[i]);
          advptr->gold -= lootlst[i].value;
          advptr->weight = advptr->weight - lootlst[i].value * 0.01;
          prfmsg(BYWEP2);
          outprf(usrnum);
        }
        return (0);
      }
    }
    prfmsg(BUYNON1);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a second weapon and armour shop (the same
routine as 3:0EB2 with texts of its own). Its answers are the texts
CRINOTH, CRICANT and CRITOSS. The player names an item of the shop's list
(lootlst, 36 slots; the slot number is the number of the item in the item
table). The shop does not hand the item over: it puts it on the floor of
the room for the player to pick up (put_room_item), takes the listed value
from the gold (gold) and lowers the load figure (weight) by a hundredth of
the price, the weight of the gold. Refused, in this order: no name given
(checked in each pass of the loop, as the original does), a player turned
to stone (stone, STANOND), a room that already holds 15 items (+0x0C of
the room record; the shopkeeper first says so in his own words with prf,
then TMUCHS) and too little gold. A name that is not in the list gets the
first text, the same one as for a missing name. Any other command returns
1.
*/
/* Handle purchases at weapon shop 2. */
int buy_in_weapon_shop_2(void) {
  int i;    /* the slot in the shop's list          */
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    for (i = 0; i < 36; i++) {
      /* "buy" with no name */
      if (margc == 1) {
        prfmsg(CRINOTH);
        outprf(usrnum);
        return (0);
      }
      if (sameas(margv[1], lootlst[i].name)) {
        /* turned to stone (stone) */
        if (advptr->stone > 0) {
          prfmsg(STANOND);
          outprf(usrnum);
          return (0);
        }
        /* the room is full */
        if (advlptr->nlloots >= 15) {
          prf("Cright: ");
          prfmsg(TMUCHS);
          outprf(usrnum);
        } else if (lootlst[i].value > advptr->gold) {
          prfmsg(CRICANT);
          outprf(usrnum);
        } else {
          put_room_item(oadvlptr, &loots[i]);
          advptr->gold -= lootlst[i].value;
          advptr->weight = advptr->weight - lootlst[i].value * 0.01;
          prfmsg(CRITOSS);
          outprf(usrnum);
        }
        return (0);
      }
    }
    prfmsg(CRINOTH);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a potion shop. Its answers are the texts
TIYR1 to TIYR4. The player names an item of the shop's list (lootlist, 43
slots, only the last three filled: bottle, flask and vial; the slot number
is the number of the item in the item table). The shop does not hand the
item over: it puts it on the floor of the room for the player to pick up
(put_room_item), takes the listed value from the gold (gold) and lowers
the load figure (weight) by a hundredth of the price, the weight of the
gold. Refused, in this order: no name given (checked in each pass of the
loop, as the original does), a room that already holds 15 items (+0x0C of
the room record), a player turned to stone (stone, STANOND) and too little
gold. A name that is not in the list gets the first text, the same one as
for a missing name. Any other command returns 1.
*/
/* Handle purchases at potion shop 1. */
int buy_in_potion_shop_1(void) {
  int i;    /* the slot in the shop's list          */
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    for (i = 0; i < 43; i++) {
      /* "buy" with no name */
      if (margc == 1) {
        prfmsg(TIYR1);
        outprf(usrnum);
        return (0);
      }
      if (sameas(margv[1], lootlist[i].name)) {
        /* the room is full */
        if (advlptr->nlloots >= 15) {
          prfmsg(TIYR2);
          outprf(usrnum);
          return (0);
        }
        /* turned to stone (stone) */
        if (advptr->stone > 0) {
          prfmsg(STANOND);
          outprf(usrnum);
          return (0);
        }
        if (lootlist[i].value > advptr->gold) {
          prfmsg(TIYR3);
          outprf(usrnum);
          return (0);
        }
        put_room_item(oadvlptr, &loots[i]);
        advptr->gold -= lootlist[i].value;
        advptr->weight = advptr->weight - lootlist[i].value * 0.01;
        prfmsg(TIYR4);
        outprf(usrnum);
        return (0);
      }
    }
    prfmsg(TIYR1);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a second potion shop (the same routine as
3:12CF with texts of its own). Its answers are the texts BUYNON2, ENOCH1,
BYWEP4 and BYWEP3. The player names an item of the shop's list (lootlist,
43 slots, only the last three filled: bottle, flask and vial; the slot
number is the number of the item in the item table). The shop does not hand
the item over: it puts it on the floor of the room for the player to pick
up (put_room_item), takes the listed value from the gold (gold) and lowers
the load figure (weight) by a hundredth of the price, the weight of the
gold. Refused, in this order: no name given (checked in each pass of the
loop, as the original does), a room that already holds 15 items (+0x0C of
the room record), a player turned to stone (stone, STANOND) and too little
gold. A name that is not in the list gets the first text, the same one as
for a missing name. Any other command returns 1.
*/
/* Handle purchases at potion shop 2. */
int buy_in_potion_shop_2(void) {
  int i;    /* the slot in the shop's list          */
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    for (i = 0; i < 43; i++) {
      /* "buy" with no name */
      if (margc == 1) {
        prfmsg(BUYNON2);
        outprf(usrnum);
        return (0);
      }
      if (sameas(margv[1], lootlist[i].name)) {
        /* the room is full */
        if (advlptr->nlloots >= 15) {
          prfmsg(ENOCH1);
          outprf(usrnum);
          return (0);
        }
        /* turned to stone (stone) */
        if (advptr->stone > 0) {
          prfmsg(STANOND);
          outprf(usrnum);
          return (0);
        }
        if (lootlist[i].value > advptr->gold) {
          prfmsg(BYWEP4);
          outprf(usrnum);
          return (0);
        }
        put_room_item(oadvlptr, &loots[i]);
        advptr->gold -= lootlist[i].value;
        advptr->weight = advptr->weight - lootlist[i].value * 0.01;
        prfmsg(BYWEP3);
        outprf(usrnum);
        return (0);
      }
    }
    prfmsg(BUYNON2);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a third potion shop (the same routine as
3:12CF with texts of its own). Its answers are the texts RHOCK1 to RHOCK4.
The player names an item of the shop's list (lootlist, 43 slots, only the
last three filled: bottle, flask and vial; the slot number is the number of
the item in the item table). The shop does not hand the item over: it puts
it on the floor of the room for the player to pick up (put_room_item),
takes the listed value from the gold (gold) and lowers the load figure
(weight) by a hundredth of the price, the weight of the gold. Refused, in
this order: no name given (checked in each pass of the loop, as the
original does), a room that already holds 15 items (+0x0C of the room
record), a player turned to stone (stone, STANOND) and too little gold. A
name that is not in the list gets the first text, the same one as for a
missing name. Any other command returns 1.
*/
/* Handle purchases at potion shop 3. */
int buy_in_potion_shop_3(void) {
  int i;    /* the slot in the shop's list          */
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    for (i = 0; i < 43; i++) {
      /* "buy" with no name */
      if (margc == 1) {
        prfmsg(RHOCK1);
        outprf(usrnum);
        return (0);
      }
      if (sameas(margv[1], lootlist[i].name)) {
        /* the room is full */
        if (advlptr->nlloots >= 15) {
          prfmsg(RHOCK2);
          outprf(usrnum);
          return (0);
        }
        /* turned to stone (stone) */
        if (advptr->stone > 0) {
          prfmsg(STANOND);
          outprf(usrnum);
          return (0);
        }
        if (lootlist[i].value > advptr->gold) {
          prfmsg(RHOCK3);
          outprf(usrnum);
          return (0);
        }
        put_room_item(oadvlptr, &loots[i]);
        advptr->gold -= lootlist[i].value;
        advptr->weight = advptr->weight - lootlist[i].value * 0.01;
        prfmsg(RHOCK4);
        outprf(usrnum);
        return (0);
      }
    }
    prfmsg(RHOCK1);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of the tavern. The player names a drink of
the tavern's list (drinklist: rum, gin, mead and lemonade, each at its
listed value). In the demo (the registration flag is_registered is 0) the
tavern is closed and the shopkeeper says so with a prf line. Otherwise the
drink is put on the floor of the room for the player to pick up
(put_room_item: items 117 to 120 of the item table), the value is taken
from the gold (gold) and the load figure (weight) falls by a hundredth of
it, the weight of the gold. Refused, in this order: no name given (checked
in each pass of the loop, as the original does), a room that already holds
15 items (+0x0C of the room record), a player turned to stone (stone,
STANOND) and too little gold. The texts are FINN1 to FINN5. A name that is
not in the list gets FINN1. Any other command returns 1.
*/
/* Buy drink in tavern. */
int buy_drink_in_tavern(void) {
  int i;    /* the slot in the drink list           */
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    for (i = 0; i < 4; i++) {
      /* "buy" with no name */
      if (margc == 1) {
        prfmsg(FINN1);
        outprf(usrnum);
        return (0);
      }
      /* the demo has no drinks */
      if (is_registered == 0) {
        prf("Finn: Sorry bud, but the bar's closed in this "
            "demo version.\r");
        outprf(usrnum);
        return (0);
      }
      if (sameas(margv[1], drinklist[i].name)) {
        /* the room is full */
        if (advlptr->nlloots >= 15) {
          prfmsg(FINN2);
          outprf(usrnum);
          return (0);
        }
        /* turned to stone (stone) */
        if (advptr->stone > 0) {
          prfmsg(STANOND);
          outprf(usrnum);
          return (0);
        }
        if (drinklist[i].value > advptr->gold) {
          prfmsg(FINN3);
          outprf(usrnum);
          return (0);
        }
        if (sameas(margv[1], "rum")) {
          put_room_item(oadvlptr, &loots[117]);
          advptr->gold -= drinklist[i].value;
          advptr->weight = advptr->weight - drinklist[i].value * 0.01;
          prfmsg(FINN4);
          outprf(usrnum);
        }
        if (sameas(margv[1], "gin")) {
          put_room_item(oadvlptr, &loots[118]);
          advptr->gold -= drinklist[i].value;
          advptr->weight = advptr->weight - drinklist[i].value * 0.01;
          prfmsg(FINN4);
          outprf(usrnum);
        }
        if (sameas(margv[1], "mead")) {
          put_room_item(oadvlptr, &loots[119]);
          advptr->gold -= drinklist[i].value;
          advptr->weight = advptr->weight - drinklist[i].value * 0.01;
          prfmsg(FINN4);
          outprf(usrnum);
        }
        if (sameas(margv[1], "lemonade")) {
          put_room_item(oadvlptr, &loots[120]);
          advptr->gold -= drinklist[i].value;
          advptr->weight = advptr->weight - drinklist[i].value * 0.01;
          prfmsg(FINN5);
          outprf(usrnum);
          return (0);
        }
        return (0);
      }
    }
    prfmsg(FINN1);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a seller of keys: "buy key" puts a key
(item 83 of the item table) on the floor of the room for 150 gold, and the
load figure (weight) falls by one and a half, the weight of the gold.
Refused, in this order: a player turned to stone (stone, STANOND), a room
that already holds 15 items (ASH1) and too little gold (ASH2). The sale is
told with ASH3; any other name gets ASH4. Any other command returns 1.
*/
/* Buy key in shop. */
int buy_key_in_shop(void) {
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    if (sameas(margv[1], "key")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(ASH1);
        outprf(usrnum);
        return (0);
      }
      /* too little gold */
      if (advptr->gold < 150) {
        prfmsg(ASH2);
        outprf(usrnum);
        return (0);
      }
      put_room_item(oadvlptr, &loots[83]);
      advptr->gold -= 150;
      /* 150 gold weigh 150*0.01; the compiler folds it to 1.5 but */
      /* stores the product as a double (a plain 1.5 is a float) */
      advptr->weight = advptr->weight - 150 * 0.01;
      prfmsg(ASH3);
      outprf(usrnum);
      return (0);
    }
    prfmsg(ASH4);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a seller of rations and lights: "buy
ration", "buy torch" and "buy lantern" (5, 5 and 20 gold). Its answers are
the texts YDREL1, YDREL2, YDREL3 and YDREL4. As in the shops of 3:0EB2 the
item is not handed over: it is put on the floor of the room (put_room_item;
the item table loots holds the ration at 85, the torch at 32 and
the lantern at 33), the price is taken from the gold (gold) and the load
figure (weight) falls by the weight of the item (0.05, 0.05 and 0.2).
Refused, in this order: a player turned to stone (stone, STANOND), a room
that already holds 15 items (+0x0C of the room record) and too little gold.
A name that is not on the list gets the last text. Any other command
returns 1.
*/
/* Handle purchases at food and light shop 1. */
int buy_food_and_light_1(void) {
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    if (sameas(margv[1], "ration")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(YDREL1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 5) {
        prfmsg(YDREL2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[85]);
        advptr->gold -= 5;
        advptr->weight = advptr->weight - 0.05;
        prfmsg(YDREL3);
        outprf(usrnum);
      }
      return (0);
    }
    if (sameas(margv[1], "torch")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(YDREL1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 5) {
        prfmsg(YDREL2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[32]);
        advptr->gold -= 5;
        advptr->weight = advptr->weight - 0.05;
        prfmsg(YDREL3);
        outprf(usrnum);
      }
      return (0);
    }
    if (sameas(margv[1], "lantern")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(YDREL1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 20) {
        prfmsg(YDREL2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[33]);
        advptr->gold -= 20;
        advptr->weight = advptr->weight - 0.2;
        prfmsg(YDREL3);
        outprf(usrnum);
      }
      return (0);
    }
    prfmsg(YDREL4);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a second seller of rations and lights:
"buy ration", "buy torch" and "buy lantern" (5, 5 and 20 gold). Its answers
are the texts MITRON1, MITRON2, MITRON3 and MITRON4. As in the shops of
3:0EB2 the item is not handed over: it is put on the floor of the room
(put_room_item; the item table loots holds the ration at 85, the
torch at 32 and the lantern at 33), the price is taken from the gold
(gold) and the load figure (weight) falls by the weight of the item (0.05,
0.05 and 0.2). Refused, in this order: a player turned to stone (stone,
STANOND), a room that already holds 15 items (+0x0C of the room record) and
too little gold. A name that is not on the list gets the last text. Any
other command returns 1.
*/
/* Handle purchases at food and light shop 2. */
int buy_food_and_light_2(void) {
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    if (sameas(margv[1], "ration")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(MITRON1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 5) {
        prfmsg(MITRON2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[85]);
        advptr->gold -= 5;
        advptr->weight = advptr->weight - 0.05;
        prfmsg(MITRON3);
        outprf(usrnum);
      }
      return (0);
    }
    if (sameas(margv[1], "torch")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(MITRON1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 5) {
        prfmsg(MITRON2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[32]);
        advptr->gold -= 5;
        advptr->weight = advptr->weight - 0.05;
        prfmsg(MITRON3);
        outprf(usrnum);
      }
      return (0);
    }
    if (sameas(margv[1], "lantern")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(MITRON1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 20) {
        prfmsg(MITRON2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[33]);
        advptr->gold -= 20;
        advptr->weight = advptr->weight - 0.2;
        prfmsg(MITRON3);
        outprf(usrnum);
      }
      return (0);
    }
    prfmsg(MITRON4);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a third seller of rations and lights: "buy
ration", "buy torch" and "buy lantern" (5, 5 and 20 gold). Its answers are
the texts SCHALE1, SCHALE2, SCHALE3 and SCHALE4. As in the shops of 3:0EB2
the item is not handed over: it is put on the floor of the room
(put_room_item; the item table loots holds the ration at 85, the
torch at 32 and the lantern at 33), the price is taken from the gold
(gold) and the load figure (weight) falls by the weight of the item (0.05,
0.05 and 0.2). Refused, in this order: a player turned to stone (stone,
STANOND), a room that already holds 15 items (+0x0C of the room record) and
too little gold. A name that is not on the list gets the last text. Any
other command returns 1.
*/
/* Handle purchases at food and light shop 3. */
int buy_food_and_light_3(void) {
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    if (sameas(margv[1], "ration")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(SCHALE1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 5) {
        prfmsg(SCHALE2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[85]);
        advptr->gold -= 5;
        advptr->weight = advptr->weight - 0.05;
        prfmsg(SCHALE3);
        outprf(usrnum);
      }
      return (0);
    }
    if (sameas(margv[1], "torch")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(SCHALE1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 5) {
        prfmsg(SCHALE2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[32]);
        advptr->gold -= 5;
        advptr->weight = advptr->weight - 0.05;
        prfmsg(SCHALE3);
        outprf(usrnum);
      }
      return (0);
    }
    if (sameas(margv[1], "lantern")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(SCHALE1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 20) {
        prfmsg(SCHALE2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[33]);
        advptr->gold -= 20;
        advptr->weight = advptr->weight - 0.2;
        prfmsg(SCHALE3);
        outprf(usrnum);
      }
      return (0);
    }
    prfmsg(SCHALE4);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a seller of lockpicks: "buy lockpick" for
10 gold. Its answers are the texts DEMI1, DEMI2, DEMI3 and DEMI4. The
lockpick (item 71 of the item table) is put on the floor of the room, the
price is taken from the gold (gold) and the load figure (weight) falls by
0.1. Refused, in this order: a player turned to stone (stone, STANOND), a
room that already holds 15 items and too little gold. Any other name gets
the last text. Any other command returns 1.
*/
/* Handle purchases at lockpick shop 1. */
int buy_lockpick_in_shop_1(void) {
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    if (sameas(margv[1], "lockpick")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(DEMI1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 10) {
        prfmsg(DEMI2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[71]);
        advptr->gold -= 10;
        advptr->weight = advptr->weight - 0.1;
        prfmsg(DEMI3);
        outprf(usrnum);
      }
      return (0);
    }
    prfmsg(DEMI4);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The buy and purchase commands of a second seller of lockpicks: "buy
lockpick" for 10 gold. Its answers are the texts CHRY1, CHRY2, CHRY3 and
CHRY4. The lockpick (item 71 of the item table) is put on the floor of the
room, the price is taken from the gold (gold) and the load figure (weight)
falls by 0.1. Refused, in this order: a player turned to stone (stone,
STANOND), a room that already holds 15 items and too little gold. Any other
name gets the last text. Any other command returns 1.
*/
/* Handle purchases at lockpick shop 2. */
int buy_lockpick_in_shop_2(void) {
  int room; /* the room the player is in            */

  room = advptr->advrroom;
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the buy and purchase commands */
  if (sameas(margv[0], "buy") || sameas(margv[0], "purchase")) {
    if (sameas(margv[1], "lockpick")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* the room is full */
      if (advlptr->nlloots >= 15) {
        prfmsg(CHRY1);
        outprf(usrnum);
      }
      /* too little gold */
      else if (advptr->gold < 10) {
        prfmsg(CHRY2);
        outprf(usrnum);
      } else {
        put_room_item(oadvlptr, &loots[71]);
        advptr->gold -= 10;
        advptr->weight = advptr->weight - 0.1;
        prfmsg(CHRY3);
        outprf(usrnum);
      }
      return (0);
    }
    prfmsg(CHRY4);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The donate command of a beggar: "donate N gold". Its answers are the texts
BEGGR1 to BEGGR4. A player turned to stone (stone, STANOND) is refused.
The amount is read with atol from the second word; more than the player
carries (gold), or nothing, is BEGGR1 and more than 200001 is BEGGR2.
Otherwise the gift is taken from the gold, the load figure (weight) falls
by a hundredth of it (the weight of the gold), the beggar's thanks BEGGR3
are printed and a quarter of the gift is added to the long exp (the
experience). A word other than "gold" gets BEGGR4. Any other
command returns 1.
*/
/* Donate gold to beggar. */
int donate_gold_to_beggar(void) {
  long gold; /* the gold offered                     */

  drop_article_words();
  drop_filler_words();
  setmbk(vmb);

  /* the donate command: "donate N gold" */
  if (sameas(margv[0], "donate")) {
    if (sameas(margv[2], "gold")) {
      /* turned to stone (stone) */
      if (advptr->stone > 0) {
        prfmsg(STANOND);
        outprf(usrnum);
        return (0);
      }
      /* more than carried (gold), or nothing, or too much */
      if ((gold = atol(margv[1])) > advptr->gold || gold <= 0) {
        prfmsg(BEGGR1);
        outprf(usrnum);
      } else if ((gold = atol(margv[1])) > 200001) {
        prfmsg(BEGGR2);
        outprf(usrnum);
      } else {
        advptr->gold -= gold;
        advptr->weight = advptr->weight - gold * 0.01;
        prfmsg(BEGGR3);
        outprf(usrnum);
        advptr->exp += gold / 4;
      }
      return (0);
    }
    prfmsg(BEGGR4);
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The room routine of the drinking fountain: when the player has typed "drink
water" (typed_drink_water) the text TPIDW is printed and the hit points
(hitpts) are made up to the maximum (hitmax). Returns 0 when it handled the
command, else 1.
*/
/* Drink from fountain. */
int drink_from_fountain(void) {
  setmbk(vmb);
  if (typed_drink_water()) {
    prfmsg(TPIDW);
    outprf(usrnum);
    advptr->hitpts = advptr->hitmax;
    return (0);
  }
  return (1);
}

/*
Did the player type "drink water"? Returns 1 when the first word is "drink"
and the second is "water", else 0.
*/
/* Recognize a request to drink water. */
STATIC int typed_drink_water(void) {
  drop_article_words();
  setmbk(vmb);
  if (margc >= 2 && sameas(margv[0], "drink") && sameas(margv[1], "water")) {
    return (1);
  }
  return (0);
}

/*
The room routine of the glowing disk: rubbing it the first time remembers
the room as the way back (keyroom, GLOWKY); rubbing it again takes the
player back to that room, prints KEYY01, uses the disk up (the item in the
pack at lootno, its weight +0x14 taken off the load figure weight) and
forgets the room.
*/
/* Handle the room where the disk is returned. */
void disk_return_room(void) {
  setmbk(vmb);
  tell_room_is_his_her("rubbing a small disk");

  if (advptr->keyroom == 0) {
    advptr->keyroom = advptr->advrroom;
    prfmsg(GLOWKY);
    outprf(usrnum);
    return;
  } else {
    enter_room_dark_by_class(advptr->keyroom, advptr,
                             "appeared in a clap of thunder!");
    prfmsg(KEYY01);
    outprf(usrnum);
    remove_my_pack_item(lootno);
    advptr->weight -= lootptr->weight;
    advptr->keyroom = 0;
  }
}

/*
The toss command: "toss ITEM" drops an item that the player carries
(find_item_in_my_pack leaves it in lootptr and its place in the
pack in lootno) and tells the player so (TOSS1, with the item's name;
without an item name, or when the player carries no such item, TOSS2).
An item with the worn bit (0x20 of the flags) is refused (UMRMVF) while it
is the very piece the player has on: one of the pieces of armour (armor),
the neck pieces (neck), the bracelet or bracers (bracelet), the helmet or
helm (helm) or the shield or buckler (shield).  A cloak (cloak, items 72
to 76) worn by the player is refused the same way.  An item with the
wielded bit (0x10) is refused (DEARMF) while it is the weapon in hand
(weapon, one of 33 weapons, each tied to its item number).  Any other item
goes: it leaves the pack, its weight (+0x14) comes off the load figure
(weight) and a torch (item 32) or lantern (item 33) is put out (torch,
lantern).
*/
/* Handle the toss item command. */
void toss_item_command(void) {
  drop_article_words();
  setmbk(vmb);

  /* an item that the player carries, looked up by name */
  if (margc >= 2 && (lootptr = find_item_in_my_pack(margv[1])) != NULL) {
    /* an item worn on the body: refuse it while it is on */
    if (lootptr->flags & 0x20) {
      if (lootptr == &loots[26] && advptr->armor == 2) {
        /* the clothmail */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[47] && advptr->neck == 1) {
        /* the necklace */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[48] && advptr->neck == 2) {
        /* the pendant */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[50] && advptr->neck == 3) {
        /* the amulet */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[59] && advptr->neck == 4) {
        /* the talisman */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[49] && advptr->bracelet == 2) {
        /* the bracelet */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[27] && advptr->armor == 3) {
        /* the splintmail */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[28] && advptr->armor == 4) {
        /* the scalemail */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[29] && advptr->armor == 5) {
        /* the ringmail */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[30] && advptr->armor == 6) {
        /* the chainmail */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[31] && advptr->armor == 7) {
        /* the platemail */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[84] && advptr->armor == 8) {
        /* the scales */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[88] && advptr->armor == 10) {
        /* the silvermail */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[35] && advptr->shield == 1) {
        /* the shield */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[36] && advptr->shield == 2) {
        /* the buckler */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[34] && advptr->helm == 1) {
        /* the helmet */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[89] && advptr->helm == 2) {
        /* the helm */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else if (lootptr == &loots[54] && advptr->bracelet == 1) {
        /* the bracers */
        prfmsg(UMRMVF);
        outprf(usrnum);
      } else {
        remove_my_pack_item(lootno);
        /* the load (weight) falls by the weight */
        advptr->weight -= lootptr->weight;
        /* a burning torch or lantern goes out (torch/8) */
        if (lootptr == &loots[32]) {
          advptr->torch = 0;
        }
        if (lootptr == &loots[33]) {
          advptr->lantern = 0;
        }
        prfmsg(TOSS1, lootptr->name);
        outprf(usrnum);
      }
    } else if (lootptr == &loots[72] && advptr->cloak == 1) {
      prfmsg(UMRMVF);
      outprf(usrnum);
    } else if (lootptr == &loots[73] && advptr->cloak == 2) {
      prfmsg(UMRMVF);
      outprf(usrnum);
    } else if (lootptr == &loots[74] && advptr->cloak == 3) {
      prfmsg(UMRMVF);
      outprf(usrnum);
    } else if (lootptr == &loots[75] && advptr->cloak == 4) {
      prfmsg(UMRMVF);
      outprf(usrnum);
    } else if (lootptr == &loots[76] && advptr->cloak == 5) {
      prfmsg(UMRMVF);
      outprf(usrnum);
    }
    /* a weapon: refuse it while it is in hand (weapon) */
    else if (lootptr->flags & 0x10 && advptr->weapon > 0) {
      if (lootptr == &loots[5] && advptr->weapon == 1) {
        /* the dagger */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[6] && advptr->weapon == 2) {
        /* the shortsword */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[7] && advptr->weapon == 3) {
        /* the staff */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[8] && advptr->weapon == 4) {
        /* the sling */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[9] && advptr->weapon == 5) {
        /* the club */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[10] && advptr->weapon == 6) {
        /* the handaxe */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[11] && advptr->weapon == 7) {
        /* the knife */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[12] && advptr->weapon == 8) {
        /* the shortbow */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[13] && advptr->weapon == 9) {
        /* the whip */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[15] && advptr->weapon == 10) {
        /* the longsword */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[16] && advptr->weapon == 11) {
        /* the hammer */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[17] && advptr->weapon == 12) {
        /* the mace */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[18] && advptr->weapon == 13) {
        /* the spear */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[19] && advptr->weapon == 14) {
        /* the trident */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[20] && advptr->weapon == 15) {
        /* the bastardsword */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[21] && advptr->weapon == 16) {
        /* the greatsword */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[22] && advptr->weapon == 17) {
        /* the battleaxe */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[23] && advptr->weapon == 18) {
        /* the longbow */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[24] && advptr->weapon == 19) {
        /* the halberd */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[60] && advptr->weapon == 20) {
        /* the flail */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[61] && advptr->weapon == 21) {
        /* the lance */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[62] && advptr->weapon == 22) {
        /* the pike */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[63] && advptr->weapon == 23) {
        /* the sledgehammer */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[64] && advptr->weapon == 24) {
        /* the bladed-pole */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[65] && advptr->weapon == 25) {
        /* the katana */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[66] && advptr->weapon == 26) {
        /* the crossbow */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[67] && advptr->weapon == 27) {
        /* the powerstaff */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[68] && advptr->weapon == 28) {
        /* the rod */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[70] && advptr->weapon == 29) {
        /* the thunderbolt */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[71] && advptr->weapon == 30) {
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[86] && advptr->weapon == 31) {
        /* the broadsword */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[87] && advptr->weapon == 32) {
        /* the wakizashi */
        prfmsg(DEARMF);
        outprf(usrnum);
      } else if (lootptr == &loots[53] && advptr->weapon == 33) {
        prfmsg(DEARMF);
        outprf(usrnum);
      } else {
        remove_my_pack_item(lootno);
        /* the load (weight) falls by the weight */
        advptr->weight -= lootptr->weight;
        /* a burning torch or lantern goes out (torch/8) */
        if (lootptr == &loots[32]) {
          advptr->torch = 0;
        }
        if (lootptr == &loots[33]) {
          advptr->lantern = 0;
        }
        prfmsg(TOSS1, lootptr->name);
        outprf(usrnum);
      }
    } else {
      remove_my_pack_item(lootno);
      /* the load (weight) falls by the weight */
      advptr->weight -= lootptr->weight;
      /* a burning torch or lantern goes out (torch/8) */
      if (lootptr == &loots[32]) {
        advptr->torch = 0;
      }
      if (lootptr == &loots[33]) {
        advptr->lantern = 0;
      }
      prfmsg(TOSS1, lootptr->name);
      outprf(usrnum);
    }
  } else {
    prfmsg(TOSS2);
    outprf(usrnum);
  }
}

/*
The ageing of the player (reached only through a far pointer, nothing calls
it directly): the age counter (agectr, a long) selects the age class (age)
in steps: class 2 from 5000, 3 from 15000, 4 from 30000, 5 from 45000 and
6 from 60000; below 5000 it is class 1.  In the oldest class the player
dies of old age (OLDAGE and make_player_ghost) once the counter reaches a
random number from 60000 to 64000.
*/
/* Recalculate the age group from the character age. */
void update_player_age_class(void) {
  long a; /* the age at which the player dies     */

  a = throw_dice_long(60000L, 64000L);
  setmbk(vmb);
  if (advptr->agectr >= 5000L && advptr->agectr < 15000L) {
    advptr->age = 2;
  } else if (advptr->agectr >= 15000L && advptr->agectr < 30000L) {
    advptr->age = 3;
  } else if (advptr->agectr >= 30000L && advptr->agectr < 45000L) {
    advptr->age = 4;
  } else if (advptr->agectr >= 45000L && advptr->agectr < 60000L) {
    advptr->age = 5;
  } else if (advptr->agectr >= 60000L) {
    advptr->age = 6;
    if (advptr->agectr >= a) {
      prfmsg(OLDAGE);
      outprf(usrnum);
      make_player_ghost();
    }
  } else {
    advptr->age = 1;
  }
}

/*
The training command: "train me" raises the level when the experience
(exp) has reached the threshold for the current level (level): 1001 for
level 1, doubling on to 2097152001 for level 22; level 9 needs 256000.  On
levels 4, 9, 14 and 19 the player also gets a bonus by class (class): a
class 1 player gains a point of strbon and 10 of wtmax, a class 2 or 5
player a point of dexbon.  The change of level itself is made in the
training centre (the next routine).  Demo limit: in the demo version
(is_registered == 0) a level 5 player cannot go higher.  Returns 1 when the
command is not "train me".
*/
/* Handle the train me command. */
int train_me_command(void) {
  int gain; /* (sic) stored, never read */

  setmbk(vmb);
  /* "train me": is the player ready for the next level? */
  if (sameas(margv[0], "train") && sameas(margv[1], "me")) {
    /* level 1 to 2: needs 1001 experience points */
    if (advptr->exp >= 1001 && advptr->level == 1) {
      start_training_in_center();
      return (0);
    }
    /* level 2 to 3: needs 2001 experience points */
    else if (advptr->exp >= 2001 && advptr->level == 2) {
      start_training_in_center();
      return (0);
    }
    /* level 3 to 4: needs 4001 experience points */
    else if (advptr->exp >= 4001 && advptr->level == 3) {
      start_training_in_center();
      return (0);
    }
    /* level 4 to 5: needs 8001 experience points */
    else if (advptr->exp >= 8001 && advptr->level == 4) {
      /* a bonus on the way up, by class */
      if (advptr->class == 1) {
        advptr->strbon++;
        advptr->wtmax += 10;
      }
      if (advptr->class == 2 || advptr->class == 5) {
        advptr->dexbon++;
      }
      /* (sic) a store the compiler drops; with the same store in
         the other bonus arms it keeps their steps apart       */
      gain = 1;
      start_training_in_center();
      return (0);
    }
    /* level 5 to 6: needs 16001 experience points */
    else if (advptr->exp >= 16001 && advptr->level == 5) {
      /* demo version: this is as high as it goes */
      if (is_registered == 0) {
        prf("Sorry, but this is as high as you can go with this "
            "unregistered version.\r");
        outprf(usrnum);
      } else {
        start_training_in_center();
      }
      return (0);
    }
    /* level 6 to 7: needs 32001 experience points */
    else if (advptr->exp >= 32001 && advptr->level == 6) {
      start_training_in_center();
      return (0);
    }
    /* level 7 to 8: needs 64001 experience points */
    else if (advptr->exp >= 64001 && advptr->level == 7) {
      start_training_in_center();
      return (0);
    }
    /* level 8 to 9: needs 128001 experience points */
    else if (advptr->exp >= 128001 && advptr->level == 8) {
      start_training_in_center();
      return (0);
    }
    /* level 9 to 10: needs 256000 experience points */
    else if (advptr->exp >= 256000 && advptr->level == 9) {
      /* a bonus on the way up, by class */
      if (advptr->class == 1) {
        advptr->strbon++;
        advptr->wtmax += 10;
      }
      if (advptr->class == 2 || advptr->class == 5) {
        advptr->dexbon++;
      }
      /* (sic) a store the compiler drops; with the same store in
         the other bonus arms it keeps their steps apart       */
      gain = 1;
      start_training_in_center();
      return (0);
    }
    /* level 10 to 11: needs 512001 experience points */
    else if (advptr->exp >= 512001 && advptr->level == 10) {
      start_training_in_center();
      return (0);
    }
    /* level 11 to 12: needs 1024001 experience points */
    else if (advptr->exp >= 1024001 && advptr->level == 11) {
      start_training_in_center();
      return (0);
    }
    /* level 12 to 13: needs 2048001 experience points */
    else if (advptr->exp >= 2048001 && advptr->level == 12) {
      start_training_in_center();
      return (0);
    }
    /* level 13 to 14: needs 4096001 experience points */
    else if (advptr->exp >= 4096001 && advptr->level == 13) {
      start_training_in_center();
      return (0);
    }
    /* level 14 to 15: needs 8192001 experience points */
    else if (advptr->exp >= 8192001 && advptr->level == 14) {
      /* a bonus on the way up, by class */
      if (advptr->class == 1) {
        advptr->strbon++;
        advptr->wtmax += 10;
      }
      if (advptr->class == 2 || advptr->class == 5) {
        advptr->dexbon++;
      }
      /* (sic) a store the compiler drops; with the same store in
         the other bonus arms it keeps their steps apart       */
      gain = 1;
      start_training_in_center();
      return (0);
    }
    /* level 15 to 16: needs 16384001 experience points */
    else if (advptr->exp >= 16384001 && advptr->level == 15) {
      start_training_in_center();
      return (0);
    }
    /* level 16 to 17: needs 32768001 experience points */
    else if (advptr->exp >= 32768001 && advptr->level == 16) {
      start_training_in_center();
      return (0);
    }
    /* level 17 to 18: needs 65536001 experience points */
    else if (advptr->exp >= 65536001 && advptr->level == 17) {
      start_training_in_center();
      return (0);
    }
    /* level 18 to 19: needs 131072001 experience points */
    else if (advptr->exp >= 131072001 && advptr->level == 18) {
      start_training_in_center();
      return (0);
    }
    /* level 19 to 20: needs 262144001 experience points */
    else if (advptr->exp >= 262144001 && advptr->level == 19) {
      /* a bonus on the way up, by class */
      if (advptr->class == 1) {
        advptr->strbon++;
        advptr->wtmax += 10;
      }
      if (advptr->class == 2 || advptr->class == 5) {
        advptr->dexbon++;
      }
      /* (sic) a store the compiler drops; with the same store in
         the other bonus arms it keeps their steps apart       */
      gain = 1;
      start_training_in_center();
      return (0);
    }
    /* level 20 to 21: needs 524288001 experience points */
    else if (advptr->exp >= 524288001 && advptr->level == 20) {
      start_training_in_center();
      return (0);
    }
    /* level 21 to 22: needs 1048576001 experience points */
    else if (advptr->exp >= 1048576001 && advptr->level == 21) {
      start_training_in_center();
      return (0);
    }
    /* level 22 to 23: needs 2097152001 experience points */
    else if (advptr->exp >= 2097152001 && advptr->level == 22) {
      start_training_in_center();
      return (0);
    } else {
      prfmsg(NOTRNOW);
      outprf(usrnum);
      return (0);
    }
  }
  return (1);
}

/*
The change of level: in a training centre (room 15 or room 579) the
training is handed on to the school of the player's class (3:55B5);
anywhere else the player is told that he must train in a training centre
(NOTRNHR).
*/
/* Schedule the training in center. */
STATIC void start_training_in_center(void) {
  setmbk(vmb);
  if (advptr->advrroom == 15 || advptr->advrroom == 579) {
    gain_level_points();
  } else {
    prfmsg(NOTRNHR);
    outprf(usrnum);
  }
}

/*
The first bank teller: "deposit N", "withdraw N" and "balance" move gold
between the pack (gold) and the account (bank), keep the load figure
(weight, a hundredth of the gold moved) and tell the balance.  A wrong
amount (more than the pack or the account holds, or nothing) is answered
with "how much??".  Demo limit: in the demo version
(is_registered == 0) each of the three commands only says that the bank is
closed.  Returns 1 for any other command.
*/
/* Process transactions at bank counter 1. */
int bank_teller_1(void) {
  long amount; /* the amount typed after the command   */

  setmbk(vmb);
  /* deposit: gold from the pack into the account */
  if (sameas(margv[0], "deposit")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Marcellus: Sorry, but the bank is closed in the demo "
          "version.\r");
      outprf(usrnum);
    } else if ((amount = atol(margv[1])) > advptr->gold || amount <= 0) {
      prfmsg(MARCEL1);
      outprf(usrnum);
    } else {
      prfmsg(MARCEL4);
      outprf(usrnum);
      advptr->bank += amount;
      advptr->gold -= amount;
      /* the gold weighs on the player: 1 per hundred pieces */
      advptr->weight = advptr->weight - amount * 0.01;
    }
    return (0);
  }
  /* withdraw: gold from the account into the pack */
  if (sameas(margv[0], "withdraw")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Marcellus: Sorry, but the bank is closed in the demo "
          "version.\r");
      outprf(usrnum);
    } else if ((amount = atol(margv[1])) > advptr->bank || amount <= 0) {
      prfmsg(MARCEL2);
      outprf(usrnum);
    } else {
      prfmsg(MARCEL4);
      outprf(usrnum);
      advptr->bank -= amount;
      advptr->gold += amount;
      advptr->weight = advptr->weight + amount * 0.01;
    }
    return (0);
  }
  /* balance: tell the gold in the account */
  if (sameas(margv[0], "balance")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Marcellus: Sorry, but the bank is closed in the demo "
          "version.\r");
    } else {
      prfmsg(MARCEL3, l2as(advptr->bank));
    }
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The second bank teller, a twin of the first with the messages of its own
banker.
*/
/* Process transactions at bank counter 2. */
int bank_teller_2(void) {
  long amount; /* the amount typed after the command   */

  setmbk(vmb);
  /* deposit: gold from the pack into the account */
  if (sameas(margv[0], "deposit")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Izikial: Sorry, but the bank is closed in the demo "
          "version.\r");
      outprf(usrnum);
    } else if ((amount = atol(margv[1])) > advptr->gold || amount <= 0) {
      prfmsg(IZIK1);
      outprf(usrnum);
    } else {
      prfmsg(THKBUSI1);
      outprf(usrnum);
      advptr->bank += amount;
      advptr->gold -= amount;
      /* the gold weighs on the player: 1 per hundred pieces */
      advptr->weight = advptr->weight - amount * 0.01;
    }
    return (0);
  }
  /* withdraw: gold from the account into the pack */
  if (sameas(margv[0], "withdraw")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Izikial: Sorry, but the bank is closed in the demo "
          "version.\r");
      outprf(usrnum);
    } else if ((amount = atol(margv[1])) > advptr->bank || amount <= 0) {
      prfmsg(IZIK2);
      outprf(usrnum);
    } else {
      prfmsg(THKBUSI1);
      outprf(usrnum);
      advptr->bank -= amount;
      advptr->gold += amount;
      advptr->weight = advptr->weight + amount * 0.01;
    }
    return (0);
  }
  /* balance: tell the gold in the account */
  if (sameas(margv[0], "balance")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Izikial: Sorry, but the bank is closed in the demo "
          "version.\r");
    } else {
      prfmsg(IZIK3, l2as(advptr->bank));
    }
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
The third bank teller, a twin of the first with the messages of its own
banker.
*/
/* Process transactions at bank counter 3. */
int bank_teller_3(void) {
  long amount; /* the amount typed after the command   */

  setmbk(vmb);
  /* deposit: gold from the pack into the account */
  if (sameas(margv[0], "deposit")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Belam: Sorry, but the bank is closed in the demo "
          "version.\r");
      outprf(usrnum);
    } else if ((amount = atol(margv[1])) > advptr->gold || amount <= 0) {
      prfmsg(BELAM1);
      outprf(usrnum);
    } else {
      prfmsg(BELAM4);
      outprf(usrnum);
      advptr->bank += amount;
      advptr->gold -= amount;
      /* the gold weighs on the player: 1 per hundred pieces */
      advptr->weight = advptr->weight - amount * 0.01;
    }
    return (0);
  }
  /* withdraw: gold from the account into the pack */
  if (sameas(margv[0], "withdraw")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Belam: Sorry, but the bank is closed in the demo "
          "version.\r");
      outprf(usrnum);
    } else if ((amount = atol(margv[1])) > advptr->bank || amount <= 0) {
      prfmsg(BELAM2);
      outprf(usrnum);
    } else {
      prfmsg(BELAM4);
      outprf(usrnum);
      advptr->bank -= amount;
      advptr->gold += amount;
      advptr->weight = advptr->weight + amount * 0.01;
    }
    return (0);
  }
  /* balance: tell the gold in the account */
  if (sameas(margv[0], "balance")) {
    /* demo version: the bank is closed */
    if (is_registered == 0) {
      prf("Belam: Sorry, but the bank is closed in the demo "
          "version.\r");
    } else {
      prfmsg(BELAM3, l2as(advptr->bank));
    }
    outprf(usrnum);
    return (0);
  }
  return (1);
}

/*
3:4B88 The sysop's "make me a god" command. Only a holder of the sysop key who
is not yet a god (god == 0) is changed: place index 6 (hometown), class 6
(class), armour class -20 (AC), 999 hit points and spell points, level 22
(level), 18 in every ability, roll set to 5, toll to 2 and no items but item 70
of the item table in the pack; every skill rank is set to 14 and its total (the
longs at archery_exp .. psionic_exp) to 4096900. The record is saved to the
player file. Demo limit: the demo version (is_registered == 0) refuses with a
fixed text. A sysop who is a god already is told so; anyone else gets "??".
*/
/* Make sysop a god. */
void make_sysop_a_god(void) {
  setmbk(vmb);
  /* demo version: this command works only when registered */
  if (haskey(syskey) && advptr->god == 0 && is_registered == 0) {
    prf("Sorry, but this command only works in the registered "
        "version.\r");
  }
  /* a sysop who is not yet a god: set the god's values */
  else if (haskey(syskey) && advptr->god == 0 && is_registered == 1) {
    advptr->hometown = 6;
    advptr->class = 6;
    advptr->AC = -20;
    advptr->hitsav = 999;
    advptr->hitmax = 999;
    advptr->hitpts = 999;
    advptr->sptmax = 999;
    advptr->stamina = 500;
    advptr->stammax = 500;
    advptr->spts = advptr->sptmax;
    advptr->level = 22;
    advptr->str = 18;
    advptr->dex = 18;
    advptr->iq = 18;
    advptr->wis = 18;
    advptr->cha = 18;
    advptr->con = 18;
    advptr->roll = 5;
    advptr->toll = 2;
    advptr->nploots = 0;
    advptr->armor = 1;
    advptr->weapon = 0;
    advptr->shield = 0;
    advptr->glove = 0;
    advptr->bracelet = 0;
    advptr->neck = 0;
    advptr->weight = 1;
    /* the god's item: number 70 of the item table */
    put_my_pack_item(&loots[70], 0);
    advptr->align = 0;
    advptr->god = 1;
    /* every skill: the total and the rank that goes with it */
    advptr->fight_exp = 4096900L;
    advptr->fight_rank = 14;
    advptr->thief_exp = 4096900L;
    advptr->thief_rank = 14;
    advptr->martial_exp = 4096900L;
    advptr->martial_rank = 14;
    advptr->archery_exp = 4096900L;
    advptr->archery_rank = 14;
    advptr->wizard_exp = 4096900L;
    advptr->wizard_rank = 14;
    advptr->priest_exp = 4096900L;
    advptr->priest_rank = 14;
    advptr->psionic_exp = 4096900L;
    advptr->psionic_rank = 14;
    /* tell the player and save the record in the player file */
    prfmsg(NOWGOD);
    outprf(usrnum);
    setbtv(vbb);
    if (!obtbtv(NULL, usaptr->userid, 0, 5)) {
      catastro("GOD ERROR");
    }
    updbtv(advptr);
    return;
  }
  /* a sysop who is a god already */
  else if (haskey(syskey) && advptr->god == 1) {
    prfmsg(NOWGOD1);
  }
  /* anyone else */
  else {
    prf("??\r");
  }
  outprf(usrnum);
}

/*
3:5020  The sysop's "make me mortal" command, the reverse of the one
before: a holder of the sysop key who is a god (god == 1) gets the
values of a new level 1 player again (place index 1, class 1, 10 hit
points and spell points, level 1, abilities 18, 12, 10, 15, 11, 13, roll
5, toll 2, no items, no gold, the worn things cleared) and the record
is saved.  Demo limit: the demo version (is_registered == 0) refuses with the
same fixed text.  A sysop who is mortal already is told so; anyone else
gets "??".
*/
/* Make sysop mortal. */
void make_sysop_mortal(void) {
  setmbk(vmb);
  /* demo version: this command works only when registered */
  if (haskey(syskey) && advptr->god == 1 && is_registered == 0) {
    prf("Sorry, but this command only works in the registered "
        "version.\r");
  }
  /* a sysop who is a god: set the values of a new player */
  else if (haskey(syskey) && advptr->god == 1 && is_registered == 1) {
    /* place index, class, hit points and spell points of level 1 */
    advptr->hometown = 1;
    advptr->class = 1;
    advptr->AC = 10;
    advptr->hitsav = 10;
    advptr->hitmax = 10;
    advptr->hitpts = 10;
    advptr->sptmax = 10;
    advptr->spts = 10;
    advptr->level = 1;
    /* the six ability scores */
    advptr->str = 18;
    advptr->dex = 12;
    advptr->iq = 10;
    advptr->wis = 15;
    advptr->cha = 11;
    advptr->con = 13;
    /* two more starting values */
    advptr->roll = 5;
    advptr->toll = 2;
    /* nothing wielded or worn but the armour */
    advptr->weapon = 0;
    advptr->armor = 1;
    advptr->shield = 0;
    advptr->helm = 0;
    advptr->glove = 0;
    advptr->missile = 0;
    advptr->bracelet = 0;
    advptr->neck = 0;
    /* the torch and lantern counters */
    advptr->lantern = 0;
    advptr->torch = 0;
    /* no items in the pack, no gold, no load */
    advptr->nploots = 0;
    advptr->gold = 0L;
    advptr->weight = 0;
    /* the alignment of a new player; no longer a god */
    advptr->align = 1;
    advptr->god = 0;
    /* tell the player and save the record in the player file */
    prfmsg(NOWMOR);
    outprf(usrnum);
    setbtv(vbb);
    if (!obtbtv(NULL, usaptr->userid, 0, 5)) {
      catastro("MORTAL ERROR");
    }
    updbtv(advptr);
    return;
  }
  /* a sysop who is mortal already */
  else if (haskey(syskey) && advptr->god == 0) {
    prfmsg(NOWMOR1);
  }
  /* anyone else */
  else {
    prf("??\r");
  }
  outprf(usrnum);
}

/*
3:53B6  The sysop's move command: the sysop moves to the room whose
number is typed (margv[1]).
*/
/* Process the operator request to go to room. */
void sysop_go_to_room(void) {
  int i;    /* the room to go to                    */
  int room; /* the room the sysop leaves            */

  room = advptr->advrroom;
  i = atol(margv[1]);

  tell_room_is_his_her("concentrating.");
  enter_room_dark_by_class(i, advptr, "appeared in a clap of thunder!");
  setmbk(vmb);
  prfmsg(ZAPPP);
  outprf(usrnum);
  prfmsg(KEYY02);
  send_to_room(room);
}

/*
3:545A  The sysop's fetch command: the sysop brings the other player
(oadvtr) to the sysop's room.
*/
/* Process the operator request to fetch player. */
void sysop_fetch_player(void) {
  int i;    /* the room of the other player         */
  int room; /* the sysop's room                     */

  room = advptr->advrroom;
  i = oadvtr->advrroom;

  tell_room_is_his_her("concentrating.");
  setmbk(vmb);
  prfmsg(KEYY02);
  send_to_room(room);
  enter_room_dark_by_class(i, advptr, "appeared in a clap of thunder!");
  prfmsg(ZAPPP);
  outprf(usrnum);
}

/*
3:54F6  The sysop's item command: puts the item whose number is typed
(margv[1]) into the sysop's room.
*/
/* Process the operator request to put item in room. */
void sysop_put_item_in_room(void) {
  int i;    /* the item number                      */
  int ploc; /* the sysop's room                     */

  i = atol(margv[1]);
  ploc = advptr->advrroom;
  oadvlptr = &advrrms[ploc];

  setmbk(vmb);
  tell_room_is_his_her("concentrating.");
  put_room_item(oadvlptr, &loots[i]);
  prfmsg(HRSITM);
  outprf(usrnum);
}

/*
3:55B5  Raising the level: throws the gains (hit points 3 to 11, 1 to 6
for stammax, hit points 1 to 9 for class 8, spell points 1 to 5), tells
the player (TRANME) and adds them.  Class 8 uses its own hit point die and
loses a point of armour class; classes 3 and 4 gain spell points, class 3
more for wis above 15 and class 4 more for iq above 15; con above
15 adds to the hit points.
*/
/* Award attribute gains for the new level. */
STATIC void gain_level_points(void) {
  int a; /* hit points gained, 3 to 11           */
  int b; /* the gain of stammax, 1 to 6           */
  int c; /* hit points of a class 8, 1 to 9      */
  int d; /* spell points gained, 1 to 5          */

  a = throw_dice(3, 11);
  b = throw_dice(1, 6);
  c = throw_dice(1, 9);
  d = throw_dice(1, 5);

  prfmsg(TRANME, advptr->secnam);
  outprf(usrnum);
  advptr->level++;
  if (advptr->class == 8) {
    advptr->hitsav += c;
    advptr->hitmax += c;
  } else {
    advptr->hitsav += a;
    advptr->hitmax += a;
  }
  advptr->stammax += b;
  if (advptr->class == 3 || advptr->class == 4) {
    advptr->sptmax += d;
    if (advptr->wis > 15 && advptr->class == 3) {
      advptr->sptmax += advptr->wis - 15;
    }
    if (advptr->iq > 15 && advptr->class == 4) {
      advptr->sptmax += advptr->iq - 15;
    }
  }
  if (advptr->class == 8) {
    advptr->AC--;
  }
  if (advptr->con > 15) {
    advptr->hitsav += advptr->con - 15;
    advptr->hitmax += advptr->con - 15;
  }
}

/*
3:57D6  The look command (the command table names it for "look", "l" and
"examine"). A blind player sees nothing. In the dark, with no light, the
room cannot be seen. "look down" and "look up" describe the floor and the
ceiling or sky by room, "look <item>" describes an item lying in the room
or in the pack, "look <monster>" describes a monster and how hurt it is,
and "look <player>" describes another player (and, for a sysop, his
account). With nothing typed the room is shown again with the items that
lie in it. Demo limits: none.
*/
/* Handle the look command. */
void look_command(void) {
  int roll; /* a die for the sky, 1 to 6          */

  roll = throw_dice(1, 6);
  /* drop the filler words (such as "at") from the typed words */
  drop_article_words();
  drop_filler_words();

  setmbk(vmb);

  /* a blind player sees nothing (blind counts the turns) */
  if (advptr->blind > 0) {
    btuxmt(usrnum, "You are blind.\r");
  }
  /* too dark to see: night == 1 (no sky), no torch (torch) or
     lantern (lantern) alight, infratmr clear, not class 6, and not in
     the first rooms or room 500 */
  else if (advptr->night == 1 && advptr->torch <= 0 && advptr->lantern <= 0 &&
           advptr->infratmr == 0 && advptr->class != 6 &&
           advptr->advrroom > 38 && advptr->advrroom != 500) {
    prfmsg(TOODARK);
    outprf(usrnum);
  }
  /* "look down": what lies below, by room (how far one would fall) */
  else if (margc >= 2 && sameas(margv[1], "down")) {
    if (advptr->advrroom == 94) {
      prfmsg(DROP20);
      outprf(usrnum);
    } else if (advptr->advrroom == 145) {
      prfmsg(DROP50);
      outprf(usrnum);
    } else if (advptr->advrroom == 248) {
      prfmsg(DROP80);
      outprf(usrnum);
    } else if (advptr->advrroom == 284 || advptr->advrroom == 324 ||
               advptr->advrroom == 325 || advptr->advrroom == 332) {
      prfmsg(DROP100);
      outprf(usrnum);
    } else if (advptr->advrroom == 451 || advptr->advrroom == 487) {
      prfmsg(DROPTHO);
      outprf(usrnum);
    } else if (advptr->advrroom == 617) {
      prfmsg(DROP100);
      outprf(usrnum);
    } else if (advptr->advrroom == 618) {
      prfmsg(DROP200);
      outprf(usrnum);
    } else if (advptr->advrroom == 619) {
      prfmsg(DROP300);
      outprf(usrnum);
    } else {
      prfmsg(LOOKGRND);
      outprf(usrnum);
    }
  }
  /* "look up": the ceiling, a climb, or the sky by chance (roll) */
  else if (margc >= 2 && sameas(margv[1], "up")) {
    if ((advptr->advrroom >= 361 && advptr->advrroom <= 370) ||
        (advptr->advrroom >= 324 && advptr->advrroom <= 330) ||
        advptr->advrroom == 460 || advptr->advrroom == 461) {
      prfmsg(LKRCEIL);
      outprf(usrnum);
    } else if ((advptr->advrroom >= 145 && advptr->advrroom <= 155) ||
               (advptr->advrroom >= 336 && advptr->advrroom <= 360) ||
               (advptr->advrroom >= 114 && advptr->advrroom <= 118) ||
               (advptr->advrroom >= 246 && advptr->advrroom <= 251) ||
               advptr->advrroom == 643 || advptr->advrroom == 648 ||
               advptr->advrroom == 500 ||
               (advptr->advrroom >= 310 && advptr->advrroom <= 313) ||
               advptr->advrroom == 318 || advptr->advrroom == 319 ||
               advptr->advrroom == 321 ||
               (advptr->advrroom >= 630 && advptr->advrroom <= 638) ||
               advptr->advrroom == 323) {
      prfmsg(LKCEIL);
      outprf(usrnum);
    } else if ((advptr->advrroom >= 463 && advptr->advrroom <= 486) ||
               (advptr->advrroom >= 561 && advptr->advrroom <= 603)) {
      prfmsg(LKRCEIL);
      outprf(usrnum);
    } else if ((advptr->advrroom >= 11 && advptr->advrroom <= 13) ||
               (advptr->advrroom >= 17 && advptr->advrroom <= 19) ||
               advptr->advrroom == 15 || advptr->advrroom == 22 ||
               advptr->advrroom == 23 || advptr->advrroom == 36) {
      prfmsg(LKCEIL);
      outprf(usrnum);
    } else if (advptr->advrroom == 113) {
      prfmsg(CLIM20);
      outprf(usrnum);
    } else if (advptr->advrroom == 147) {
      prfmsg(CLIM50);
      outprf(usrnum);
    } else if (advptr->advrroom == 245) {
      prfmsg(CLIM80);
      outprf(usrnum);
    } else if (advptr->advrroom == 324 || advptr->advrroom == 325 ||
               advptr->advrroom == 326 || advptr->advrroom == 336) {
      prfmsg(CLIM100);
      outprf(usrnum);
    } else if (advptr->advrroom == 384 || advptr->advrroom == 429) {
      prfmsg(CLIMICE);
      outprf(usrnum);
    } else if (advptr->advrroom == 448 || advptr->advrroom == 488) {
      prfmsg(CLIMTHO);
      outprf(usrnum);
    } else if (advptr->advrroom == 616) {
      prfmsg(CLIM300);
      outprf(usrnum);
    } else if (advptr->advrroom == 617) {
      prfmsg(CLIM200);
      outprf(usrnum);
    } else if (advptr->advrroom == 618) {
      prfmsg(CLIM100);
      outprf(usrnum);
    } else if (advptr->night == 1) {
      prfmsg(LOOKNSKY);
      outprf(usrnum);
    } else if (roll == 1) {
      prfmsg(LOOKSKY1);
      outprf(usrnum);
    } else if (roll == 2) {
      prfmsg(LOOKSKY2);
      outprf(usrnum);
    } else if (roll == 3) {
      prfmsg(LOOKSKY3);
      outprf(usrnum);
    } else if (roll == 4) {
      prfmsg(LOOKSKY4);
      outprf(usrnum);
    } else {
      prfmsg(LOOKSKY5);
      outprf(usrnum);
    }
  }
  /* an item lying in the room */
  else if (margc >= 2 && (lootptr = find_item_here(margv[1])) != NULL) {
    prfmsg(LOOKAT);
    prfmsg(lootptr->lootdes);
    /* a light that shines on its own (flag 0x4000) */
    if (lootptr->flags & 0x4000) {
      prfmsg(SVRLGHT);
    }
    prf("\r");
    outprf(usrnum);
  }
  /* an item in the caller's pack */
  else if (margc >= 2 && (lootptr = find_item_in_my_pack(margv[1])) != NULL) {
    prfmsg(LOOKAT);
    prfmsg(lootptr->lootdes);
    if (lootptr->flags & 0x4000) {
      prfmsg(SVRLGHT);
    }
    /* a torch or a lantern whose light is used up (-1) */
    if (sameas(margv[1], "torch") && advptr->torch == -1) {
      prfmsg(TORCH1);
    }
    if (sameas(margv[1], "lantern") && advptr->lantern == -1) {
      prfmsg(TORCH2);
    }
    prf("\r");
    outprf(usrnum);
  }
  /* a monster in the room */
  else if (margc >= 2 && (crpsptr = find_monster_here(margv[1])) != NULL) {
    /* +0x26 == 1: the monster is told by its looks (age +0x22,
       alignment +0x16, sex +0x2A, kind +0x24 and place +0x20 are
       indexes into the name tables); else by alignment only */
    if (crpsptr->attkind == 1) {
      /* a weapon in hand (index +0x1E into the weapon names) */
      if (crpsptr->weapon > 0) {
        prfmsg(MONDES1, olds[crpsptr->age], alines[crpsptr->align],
               sexx[crpsptr->sex], kind_names[crpsptr->kind],
               place_names[crpsptr->place], crpsptr->name,
               armours[crpsptr->armor], wepons[crpsptr->weapon]);
      } else {
        prfmsg(MONDES2, olds[crpsptr->age], alines[crpsptr->align],
               sexx[crpsptr->sex], kind_names[crpsptr->kind],
               place_names[crpsptr->place], crpsptr->name,
               armours[crpsptr->armor]);
      }
      /* how badly the monster is hurt (stunned: +0x30) */
      if (crpsptr->hitpts < crpsptr->hitmax) {
        /* half or more of the hit points left */
        if (crpsptr->hitpts >= (crpsptr->hitmax) / 2) {
          prfmsg(WOUNDS1, crpsptr->name);
          if (crpsptr->stunned > 0) {
            prfmsg(ISSTUN, crpsptr->name);
          }
        }
        /* between a half and a third left */
        else if (crpsptr->hitpts < (crpsptr->hitmax) / 2 &&
                 crpsptr->hitpts > (crpsptr->hitmax) / 3) {
          prfmsg(MWOUNDS1, crpsptr->name);
          if (crpsptr->stunned > 0) {
            prfmsg(ISSTUN, crpsptr->name);
          }
        }
        /* between a third and a quarter left */
        else if (crpsptr->hitpts <= (crpsptr->hitmax) / 3 &&
                 crpsptr->hitpts > (crpsptr->hitmax) / 4) {
          prfmsg(BWOUNDS1, crpsptr->name);
          if (crpsptr->stunned > 0) {
            prfmsg(ISSTUN, crpsptr->name);
          }
        }
        /* a quarter or less left */
        else {
          prfmsg(NWOUNDS1, crpsptr->name);
          if (crpsptr->stunned > 0) {
            prfmsg(ISSTUN, crpsptr->name);
          }
        }
      }
      /* not hurt at all */
      else {
        prfmsg(UNWOUNS1, crpsptr->name);
        if (crpsptr->stunned > 0) {
          prfmsg(ISSTUN, crpsptr->name);
        }
      }
      prf("\r");
      outprf(usrnum);
    } else {
      /* wearing armour (index +0x1A, the armour names) */
      if (crpsptr->armor > 0) {
        if (crpsptr->weapon > 0) {
          prfmsg(MONDES4, alines[crpsptr->align], crpsptr->name, crpsptr->name,
                 armours[crpsptr->armor], wepons[crpsptr->weapon]);
        } else {
          prfmsg(MONDES3, alines[crpsptr->align], crpsptr->name, crpsptr->name,
                 armours[crpsptr->armor]);
        }
      } else {
        prfmsg(MONDES, alines[crpsptr->align], crpsptr->name);
      }
      /* how badly the monster is hurt (stunned: +0x30) */
      if (crpsptr->hitpts < crpsptr->hitmax) {
        /* half or more of the hit points left */
        if (crpsptr->hitpts >= (crpsptr->hitmax) / 2) {
          prfmsg(WOUND, crpsptr->name);
          if (crpsptr->stunned > 0) {
            prfmsg(ISSTUN, crpsptr->name);
          }
        }
        /* between a half and a third left */
        else if (crpsptr->hitpts < (crpsptr->hitmax) / 2 &&
                 crpsptr->hitpts > (crpsptr->hitmax) / 3) {
          prfmsg(MWOUND, crpsptr->name);
          if (crpsptr->stunned > 0) {
            prfmsg(ISSTUN, crpsptr->name);
          }
        }
        /* between a third and a quarter left */
        else if (crpsptr->hitpts <= (crpsptr->hitmax) / 3 &&
                 crpsptr->hitpts > (crpsptr->hitmax) / 4) {
          prfmsg(BWOUND, crpsptr->name);
          if (crpsptr->stunned > 0) {
            prfmsg(ISSTUN, crpsptr->name);
          }
        }
        /* a quarter or less left */
        else {
          prfmsg(NWOUND, crpsptr->name);
          if (crpsptr->stunned > 0) {
            prfmsg(ISSTUN, crpsptr->name);
          }
        }
      }
      /* not hurt at all */
      else {
        prfmsg(UNWOUN, crpsptr->name);
        if (crpsptr->stunned > 0) {
          prfmsg(ISSTUN, crpsptr->name);
        }
      }
      prf("\r");
      outprf(usrnum);
    }
  }
  /* the caller's own character name (+0x1E) */
  else if (margc >= 2 && sameas(margv[1], advptr->secnam)) {
    prfmsg(UANO);
    outprf(usrnum);
  }
  /* another player is here, but is a god (god) */
  else if (margc >= 2 && find_player_in_room(margv[1]) && oadvtr->god == 1) {
    prfmsg(AGODD);
    outprf(usrnum);
  }
  /* another player is here, but is a ghost (ghost) */
  else if (margc >= 2 && find_player_in_room(margv[1]) && oadvtr->ghost == 1) {
    prfmsg(SEEGHO, oadvtr->tempnam);
    outprf(usrnum);
  }
  /* another player is here, but is turned to stone (stone) */
  else if (margc >= 2 && find_player_in_room(margv[1]) && oadvtr->stone > 0) {
    prfmsg(SEESTA, oadvtr->tempnam);
    outprf(usrnum);
  }
  /* the word ? : a shadow */
  else if (margc >= 2 && sameas(margv[1], "?")) {
    prfmsg(LKSHAD);
    outprf(usrnum);
  }
  /* another player is here: he is weapon only */
  else if (margc >= 2 && find_player_in_room(margv[1]) && oadvtr->weapon > 0 &&
           oadvtr->shield == 0) {
    prfmsg(LOOK1, olds[oadvtr->age], alines[oadvtr->align], sexx[oadvtr->sex],
           class_names[oadvtr->class], place_names[oadvtr->hometown],
           word_she_or_he((char*)oadvtr), wepons[oadvtr->weapon],
           armours[oadvtr->armor]);
    /* he or she wears a cloak (index cloak) */
    if (oadvtr->cloak > 0) {
      prfmsg(ISWEAR, word_she_or_he((char*)oadvtr), cloak_names[oadvtr->cloak]);
    }
    /* a sysop (holding the sysop key) also sees the account */
    if (haskey(syskey)) {
      prfmsg(LSYS1, oadvtr, oadvtr->str, oadvtr->dex, oadvtr->iq, oadvtr->wis,
             oadvtr->con, oadvtr->cha, oadvtr->hitpts, oadvtr->hitmax,
             word_she_or_he((char*)oadvtr), l2as(oadvtr->exp));
    }
    /* stunned or webbed (stuntmr): say so */
    if (oadvtr->stuntmr > 0) {
      prfmsg(ISSTUN, oadvtr->tempnam);
    }
    /* how badly the player is hurt */
    if (oadvtr->hitpts < oadvtr->hitmax) {
      /* half or more of the hit points left */
      if (oadvtr->hitpts >= (oadvtr->hitmax) / 2) {
        prfmsg(PAIN1, oadvtr->tempnam);
      }
      /* between a half and a third left */
      else if (oadvtr->hitpts < (oadvtr->hitmax) / 2 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 3) {
        prfmsg(PAIN2, oadvtr->tempnam);
      }
      /* between a third and a quarter left */
      else if (oadvtr->hitpts <= (oadvtr->hitmax) / 3 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 4) {
        prfmsg(PAIN3, oadvtr->tempnam);
      }
      /* a quarter or less left */
      else {
        prfmsg(PAIN4, oadvtr->tempnam);
      }
    }
    outprf(usrnum);
  }
  /* another player is here: he is shield only */
  else if (margc >= 2 && find_player_in_room(margv[1]) && oadvtr->weapon == 0 &&
           oadvtr->shield > 0) {
    prfmsg(LOOK2, olds[oadvtr->age], alines[oadvtr->align], sexx[oadvtr->sex],
           class_names[oadvtr->class], place_names[oadvtr->hometown],
           word_she_or_he((char*)oadvtr), armours[oadvtr->armor],
           shealds[oadvtr->shield]);
    /* he or she wears a cloak (index cloak) */
    if (oadvtr->cloak > 0) {
      prfmsg(ISWEAR, word_she_or_he((char*)oadvtr), cloak_names[oadvtr->cloak]);
    }
    /* a sysop (holding the sysop key) also sees the account */
    if (haskey(syskey)) {
      prfmsg(LSYS2, oadvtr, oadvtr->str, oadvtr->dex, oadvtr->iq, oadvtr->wis,
             oadvtr->con, oadvtr->cha, oadvtr->hitpts, oadvtr->hitmax,
             word_she_or_he((char*)oadvtr), l2as(oadvtr->exp));
    }
    /* stunned or webbed (stuntmr): say so */
    if (oadvtr->stuntmr > 0) {
      prfmsg(ISSTUN, oadvtr->tempnam);
    }
    /* how badly the player is hurt */
    if (oadvtr->hitpts < oadvtr->hitmax) {
      /* half or more of the hit points left */
      if (oadvtr->hitpts >= (oadvtr->hitmax) / 2) {
        prfmsg(PAIN1, oadvtr->tempnam);
      }
      /* between a half and a third left */
      else if (oadvtr->hitpts < (oadvtr->hitmax) / 2 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 3) {
        prfmsg(PAIN2, oadvtr->tempnam);
      }
      /* between a third and a quarter left */
      else if (oadvtr->hitpts <= (oadvtr->hitmax) / 3 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 4) {
        prfmsg(PAIN3, oadvtr->tempnam);
      }
      /* a quarter or less left */
      else {
        prfmsg(PAIN4, oadvtr->tempnam);
      }
    }
    outprf(usrnum);
  }
  /* another player is here: he is weapon and shield */
  else if (margc >= 2 && find_player_in_room(margv[1]) && oadvtr->weapon > 0 &&
           oadvtr->shield > 0) {
    prfmsg(LOOK3, olds[oadvtr->age], alines[oadvtr->align], sexx[oadvtr->sex],
           class_names[oadvtr->class], place_names[oadvtr->hometown],
           word_she_or_he((char*)oadvtr), wepons[oadvtr->weapon],
           armours[oadvtr->armor], shealds[oadvtr->shield]);
    /* he or she wears a cloak (index cloak) */
    if (oadvtr->cloak > 0) {
      prfmsg(ISWEAR, word_she_or_he((char*)oadvtr), cloak_names[oadvtr->cloak]);
    }
    /* a sysop (holding the sysop key) also sees the account */
    if (haskey(syskey)) {
      prfmsg(LSYS3, oadvtr, oadvtr->str, oadvtr->dex, oadvtr->iq, oadvtr->wis,
             oadvtr->con, oadvtr->cha, oadvtr->hitpts, oadvtr->hitmax,
             word_she_or_he((char*)oadvtr), l2as(oadvtr->exp));
    }
    /* stunned or webbed (stuntmr): say so */
    if (oadvtr->stuntmr > 0) {
      prfmsg(ISSTUN, oadvtr->tempnam);
    }
    /* how badly the player is hurt */
    if (oadvtr->hitpts < oadvtr->hitmax) {
      /* half or more of the hit points left */
      if (oadvtr->hitpts >= (oadvtr->hitmax) / 2) {
        prfmsg(PAIN1, oadvtr->tempnam);
      }
      /* between a half and a third left */
      else if (oadvtr->hitpts < (oadvtr->hitmax) / 2 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 3) {
        prfmsg(PAIN2, oadvtr->tempnam);
      }
      /* between a third and a quarter left */
      else if (oadvtr->hitpts <= (oadvtr->hitmax) / 3 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 4) {
        prfmsg(PAIN3, oadvtr->tempnam);
      }
      /* a quarter or less left */
      else {
        prfmsg(PAIN4, oadvtr->tempnam);
      }
    }
    outprf(usrnum);
  }
  /* another player is here: he is gloves */
  else if (margc >= 2 && find_player_in_room(margv[1]) && oadvtr->glove > 0) {
    prfmsg(LOOK4, olds[oadvtr->age], alines[oadvtr->align], sexx[oadvtr->sex],
           class_names[oadvtr->class], place_names[oadvtr->hometown],
           word_she_or_he((char*)oadvtr), glove_names[oadvtr->glove],
           armours[oadvtr->armor]);
    /* he or she wears a cloak (index cloak) */
    if (oadvtr->cloak > 0) {
      prfmsg(ISWEAR, word_she_or_he((char*)oadvtr), cloak_names[oadvtr->cloak]);
    }
    /* a sysop (holding the sysop key) also sees the account */
    if (haskey(syskey)) {
      prfmsg(LSYS4, oadvtr, oadvtr->str, oadvtr->dex, oadvtr->iq, oadvtr->wis,
             oadvtr->con, oadvtr->cha, oadvtr->hitpts, oadvtr->hitmax,
             word_she_or_he((char*)oadvtr), l2as(oadvtr->exp));
    }
    /* stunned or webbed (stuntmr): say so */
    if (oadvtr->stuntmr > 0) {
      prfmsg(ISSTUN, oadvtr->tempnam);
    }
    /* how badly the player is hurt */
    if (oadvtr->hitpts < oadvtr->hitmax) {
      /* half or more of the hit points left */
      if (oadvtr->hitpts >= (oadvtr->hitmax) / 2) {
        prfmsg(PAIN1, oadvtr->tempnam);
      }
      /* between a half and a third left */
      else if (oadvtr->hitpts < (oadvtr->hitmax) / 2 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 3) {
        prfmsg(PAIN2, oadvtr->tempnam);
      }
      /* between a third and a quarter left */
      else if (oadvtr->hitpts <= (oadvtr->hitmax) / 3 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 4) {
        prfmsg(PAIN3, oadvtr->tempnam);
      }
      /* a quarter or less left */
      else {
        prfmsg(PAIN4, oadvtr->tempnam);
      }
    }
    outprf(usrnum);
  }
  /* another player is here: he is nothing in the hands */
  else if (margc >= 2 && find_player_in_room(margv[1]) && oadvtr->weapon == 0 &&
           oadvtr->shield == 0) {
    prfmsg(LOOK5, olds[oadvtr->age], alines[oadvtr->align], sexx[oadvtr->sex],
           class_names[oadvtr->class], place_names[oadvtr->hometown],
           word_she_or_he((char*)oadvtr), armours[oadvtr->armor]);
    /* he or she wears a cloak (index cloak) */
    if (oadvtr->cloak > 0) {
      prfmsg(ISWEAR, word_she_or_he((char*)oadvtr), cloak_names[oadvtr->cloak]);
    }
    /* a sysop (holding the sysop key) also sees the account */
    if (haskey(syskey)) {
      prfmsg(LSYS5, oadvtr, oadvtr->str, oadvtr->dex, oadvtr->iq, oadvtr->wis,
             oadvtr->con, oadvtr->cha, oadvtr->hitpts, oadvtr->hitmax,
             word_she_or_he((char*)oadvtr), l2as(oadvtr->exp));
    }
    /* stunned or webbed (stuntmr): say so */
    if (oadvtr->stuntmr > 0) {
      prfmsg(ISSTUN, oadvtr->tempnam);
    }
    /* how badly the player is hurt */
    if (oadvtr->hitpts < oadvtr->hitmax) {
      /* half or more of the hit points left */
      if (oadvtr->hitpts >= (oadvtr->hitmax) / 2) {
        prfmsg(PAIN1, oadvtr->tempnam);
      }
      /* between a half and a third left */
      else if (oadvtr->hitpts < (oadvtr->hitmax) / 2 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 3) {
        prfmsg(PAIN2, oadvtr->tempnam);
      }
      /* between a third and a quarter left */
      else if (oadvtr->hitpts <= (oadvtr->hitmax) / 3 &&
               oadvtr->hitpts > (oadvtr->hitmax) / 4) {
        prfmsg(PAIN3, oadvtr->tempnam);
      }
      /* a quarter or less left */
      else {
        prfmsg(PAIN4, oadvtr->tempnam);
      }
    }
    outprf(usrnum);
  }
  /* the spellbook: opens the spell list of a class 3 or 4 player */
  else if (margc >= 2 && sameas(margv[1], "spellbook")) {
    if (advptr->class == 3 || advptr->class == 4) {
      show_spell_book_text();
    } else {
      prfmsg(NOGOT);
      outprf(usrnum);
    }
  }
  /* nothing named: the room itself and what lies in it */
  else {
    show_room_again(advptr->advrroom, advptr);
    if (advrrms[advptr->advrroom].nlloots >= 1 || advptr->advrroom == 561) {
      setmbk(vmb);
      list_items_in_room(advptr->advrroom);
      outprf(usrnum);
    }
  }
}

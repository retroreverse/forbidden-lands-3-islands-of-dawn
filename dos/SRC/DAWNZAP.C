/***************************************************************************
 *                                                                         *
 *   DAWNZAP.C                                                             *
 *                                                                         *
 *   The Islands of Dawn: the spells.  The table of 602 monster names (the *
 *   names the spell routines look for), the table of the 28 spells (the   *
 *   word that casts each one and its routine), the check every cast       *
 *   starts with, the spell routines and the routines that list the        *
 *   spells.                                                               *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "dawn.h"
#include "cptdtxt.h"
#include "cptdrms.h"

/*
The file's own functions that no other file calls.  The spell table below
names the spell routines.
*/
STATIC int check_can_cast_spell(void);
STATIC void spell_cure_light_wounds(void);
STATIC void spell_cause_light_wounds(void);
STATIC void spell_spiritual_hammer(void);
STATIC void spell_light(void);
STATIC void spell_protect(void);
STATIC void spell_stun(void);
STATIC void spell_cure(void);
STATIC void spell_slash(void);
STATIC void spell_cure_poison(void);
STATIC void spell_stone_to_flesh(void);
STATIC void spell_megaheal(void);
STATIC void spell_harm(void);
STATIC void spell_restoration(void);
STATIC void spell_raise_dead(void);
STATIC void spell_missile(void);
STATIC void spell_infravision(void);
STATIC void spell_shield(void);
STATIC void spell_knock(void);
STATIC void spell_fireball(void);
STATIC void spell_featherfall(void);
STATIC void spell_snowball(void);
STATIC void spell_fear(void);
STATIC void spell_lightning(void);
STATIC void spell_teleport(void);
STATIC void spell_ice_storm(void);
STATIC void spell_earthquake(void);
STATIC void spell_firestorm(void);
STATIC void spell_meteor(void);
STATIC void cast_wizard_high_spell(void);
STATIC void add_rank_total(void);

/*
The name table, first in the data segment: 602 entries of 6 bytes, a far
pointer to a name and an int that is 0 or 1 (in runs: the first 43 are 0,
then 0 and 1 alternate in runs).  The four spell routines at 5:5338,
5:5563, 5:578E and 5:59C3 pass every name of the table in turn (a loop over
all 602) to the monster finder
2:135A; nothing in this file reads the flag.  The name literals are the
first literals of the file, from 1034, in the order of the table.
*/
struct nameflag {
  char* name; /* +0  the name                     */
  int flag;   /* +4  0 or 1 (nothing here reads it) */
};

static struct nameflag namelist[602] = {  /* namelist table */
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
    {"Azurewing", 1},    {"Copperwing", 1}};

/*
0E1C  The spell table: 28 spells of 19 bytes (struct presto).  A spell is
cast by typing its word, which is also its name here; splrou is the routine
that casts it.  Then zapptr (1030), a spell pointer that no code reads.
*/
static struct presto spells[28] = {{"heal", spell_cure_light_wounds},  /* spell dispatch table */
                                   {"wounds", spell_cause_light_wounds},
                                   {"hammer", spell_spiritual_hammer},
                                   {"light", spell_light},
                                   {"protect", spell_protect},
                                   {"stun", spell_stun},
                                   {"cure", spell_cure},
                                   {"slash", spell_slash},
                                   {"cpoison", spell_cure_poison},
                                   {"flesh", spell_stone_to_flesh},
                                   {"megaheal", spell_megaheal},
                                   {"harm", spell_harm},
                                   {"restore", spell_restoration},
                                   {"raisedead", spell_raise_dead},
                                   {"missile", spell_missile},
                                   {"infra", spell_infravision},
                                   {"shield", spell_shield},
                                   {"knock", spell_knock},
                                   {"fireball", spell_fireball},
                                   {"ffall", spell_featherfall},
                                   {"snowball", spell_snowball},
                                   {"fear", spell_fear},
                                   {"lightning", spell_lightning},
                                   {"teleport", spell_teleport},
                                   {"icestorm", spell_ice_storm},
                                   {"earthquake", spell_earthquake},
                                   {"firestorm", spell_firestorm},
                                   {"meteor", spell_meteor}};

struct presto* zapptr;  /* selected spell entry */

/*
5:0000  The check every spell starts with.  It tells the player why the
spell cannot be cast and returns 0, or returns 1 when it can.  Cases, in
order: in the band of rooms 2 to 38 (the room number, advrroom) no magic is
allowed, and the spell points (spts) are taken away; dead (ghost,
DEDCNCST); turned to stone (stone, STACST); stunned (stuntmr over 1,
OUTOFIT); blind (blind over 1, URBLND); a caster of class 3 or 7 with
wisdom (wis) under 11 (NOWIS); a caster of class 4 with intelligence
(iq) under 11 (NOIQ).  When it can be cast, the routine at 5:6FBF runs
first.
*/
/* Check the caster and spell requirements before casting. */
STATIC int check_can_cast_spell(void) {
  /* the texts of this module */
  setmbk(vmb);
  /* in the rooms 2 to 38 the magic is forced away */
  if (advptr->advrroom >= 2 && advptr->advrroom <= 38) {
    prfmsg(PHORCE);
    outprf(usrnum);
    advptr->spts = 0;
    return (0);
  }
  /* a dead player casts nothing */
  else if (advptr->ghost >= 1) {
    prfmsg(DEDCNCST);
    outprf(usrnum);
    return (0);
  }
  /* nor one turned to stone */
  else if (advptr->stone > 0) {
    prfmsg(STACST);
    outprf(usrnum);
    return (0);
  }
  /* nor a stunned one */
  else if (advptr->stuntmr > 1) {
    prfmsg(OUTOFIT);
    outprf(usrnum);
    return (0);
  }
  /* nor a blind one */
  else if (advptr->blind > 1) {
    prfmsg(URBLND);
    outprf(usrnum);
    return (0);
  }
  /* classes 3 and 7 need wisdom 11 */
  else if ((advptr->class == 3 || advptr->class == 7) && advptr->wis < 11) {
    prfmsg(NOWIS);
    outprf(usrnum);
    return (0);
  }
  /* and class 4 needs intelligence 11 */
  else if (advptr->class == 4 && advptr->iq < 11) {
    prfmsg(NOIQ);
    outprf(usrnum);
    return (0);
  }
  /* the spell may be cast */
  else {
    add_rank_total();
    return (1);
  }
}

/*
5:0153  The healing spell of the priest (class 3, class): "cast NAME
[TARGET]".  On a named target in the room (the cast only reaches a target
when the caster is a priest) it heals the target by a dice roll (1 to 5)
plus the caster's priest rank (priest_rank), up to the target's maximum
(hitmax), and tells the target "NAME casts heal on you"; it fails for a
target who is poisoned (poison equal to 1, NOHLDE), turned to stone
(stone) or dead (ghost).  The caster earns 5 plus the priest rank in
experience (exp).  With no target the caster heals himself, unless
poisoned (UMBCUR): a priest gets the dice roll (1 to 5) plus the rank, any
other class the second roll (1 to 6) times the rank.  Hit points are
hitpts.
*/
/* Resolve the Cure Light Wounds spell. */
STATIC void spell_cure_light_wounds(void) {
  int a;    /* the first dice roll, 1 to 5          */
  int b;    /* the second dice roll, 1 to 6         */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 5);
  b = throw_dice(1, 6);
  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) && advptr->class == 3) {
        /* poisoned (poison) */
        if (oadvtr->poison == 1) {
          prfmsg(NOHLDE);
          outprf(usrnum);
          return;
        }
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        prfmsg(HSHEAL, oadvtr->tempnam);
        outprf(usrnum);
        prfmsg(CSTHE, advptr->tempnam);
        outprf(oadvtr->station);
        advptr->exp += (5 + advptr->priest_rank);
        oadvtr->hitpts += (a + advptr->priest_rank);
        if (oadvtr->hitpts > oadvtr->hitmax) {
          oadvtr->hitpts = oadvtr->hitmax;
        }
      }
      /* no target: the caster heals himself */
      else if (margc == 2) {
        /* poisoned (poison) */
        if (advptr->poison == 1) {
          prfmsg(UMBCUR);
          outprf(usrnum);
          return;
        }
        if (advptr->class == 3) {
          prfmsg(YEROK);
          outprf(usrnum);
          advptr->exp += (5 + advptr->priest_rank);
          advptr->hitpts += (a + advptr->priest_rank);
          if (advptr->hitpts > advptr->hitmax) {
            advptr->hitpts = advptr->hitmax;
          }
        } else {
          prfmsg(YEROK);
          outprf(usrnum);
          advptr->exp += (5 + advptr->priest_rank);
          advptr->hitpts += (b * advptr->priest_rank);
          if (advptr->hitpts > advptr->hitmax) {
            advptr->hitpts = advptr->hitmax;
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:04A7  The attack spell of the priest, a twin of Cause Light Wounds of
the other game: "cast NAME TARGET".  It wounds a player in the room (not
the caster himself) or a monster by the priest rank (priest_rank) plus a dice
roll (1 to 5); the caster earns 5 plus the rank in experience (exp).  A
target who is turned to stone (stone) or dead (ghost) makes it fail.
Against a player or monster whose alignment index (align, +0x16 of a
monster) is under 3 a caster whose own alignment is under 3 moves one step
(CHGALI).  A player killed gives the caster the experience for his level
(level), loses his gold (gold) and is revived or made a ghost; a monster
killed is taken out of the room and the caster is given its experience.
Either kill puts item 92 on the floor of the room when it holds fewer than
15 items.
*/
/* Resolve the Cause Light Wounds spell. */
STATIC void spell_cause_light_wounds(void) {
  int a;    /* the dice roll, 1 to 5                */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 5);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
          return;
        }
        prfmsg(USLAPH, oadvtr->tempnam, advptr->priest_rank + a);
        outprf(usrnum);
        prfmsg(HZAPU, advptr->tempnam, advptr->priest_rank + a);
        /* the target loses the hit points (hitpts) */
        oadvtr->hitpts -= (advptr->priest_rank + a);
        outprf(oadvtr->station);
        advptr->exp += (5 + advptr->priest_rank);
        /* the target is dead: the caster takes the experience */
        if (oadvtr->hitpts <= 0) {
          advptr->exp += oadvtr->level;
          prfmsg(UDEDH, oadvtr->tempnam);
          oadvtr->gold = 0;
          outprf(usrnum);
          revive_or_ghost_target();
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(YUHIT, crpsptr->name, advptr->priest_rank + a);
        outprf(usrnum);
        advptr->exp += (5 + advptr->priest_rank);
        crpsptr->hitpts -= (advptr->priest_rank + a);
        /* the monster is dead: its experience is the caster's */
        if (crpsptr->hitpts <= 0) {
          prfmsg(YOUKMS);
          outprf(usrnum);
          prfmsg(ITSGON, crpsptr->name);
          send_to_room(advptr->advrroom);
          award_monster_experience();
          crpsptr->hitpts = crpsptr->hitmax;
          remove_current_room_monster(crpno);
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:092B  A second attack spell of the priest, a twin of the one at 5:04A7:
"cast NAME TARGET".  The dice roll is 1 to 7 and is added to the priest
rank (priest_rank) as the damage, against a player in the room (not the caster)
or a monster; the caster earns 5 plus the rank in experience (exp).
The checks, the alignment step (CHGALI) and the kill are those of 5:04A7;
only the order in a player kill differs: the message UDEDH is shown first,
then the caster takes the experience for the dead player's level (level)
and the player's gold (gold) is lost.  Either kill puts item 92 on the
floor of the room when it holds fewer than 15 items.
*/
/* Resolve the Spiritual Hammer spell. */
STATIC void spell_spiritual_hammer(void) {
  int a;    /* the dice roll, 1 to 7                */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 7);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
          return;
        }
        prfmsg(USLAPH, oadvtr->tempnam, a + advptr->priest_rank);
        outprf(usrnum);
        prfmsg(HZAPU, advptr->tempnam, a + advptr->priest_rank);
        /* the target loses the hit points (hitpts) */
        oadvtr->hitpts -= (a + advptr->priest_rank);
        outprf(oadvtr->station);
        advptr->exp += (5 + advptr->priest_rank);
        /* the target is dead: the caster takes the experience */
        if (oadvtr->hitpts <= 0) {
          prfmsg(UDEDH, oadvtr->tempnam);
          outprf(usrnum);
          advptr->exp += oadvtr->level;
          oadvtr->gold = 0;
          revive_or_ghost_target();
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(YUHIT, crpsptr->name, a + advptr->priest_rank);
        outprf(usrnum);
        advptr->exp += (5 + advptr->priest_rank);
        crpsptr->hitpts -= (a + advptr->priest_rank);
        /* the monster is dead: its experience is the caster's */
        if (crpsptr->hitpts <= 0) {
          prfmsg(YOUKMS);
          outprf(usrnum);
          prfmsg(ITSGON, crpsptr->name);
          send_to_room(advptr->advrroom);
          award_monster_experience();
          crpsptr->hitpts = crpsptr->hitmax;
          remove_current_room_monster(crpno);
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:0DAF  The spell Light, a priest spell: "cast NAME TARGET".  On a player
in the room (not the caster) it only blinds the target for a moment: the
target's blindness count (blind) grows by 4 (LBLIND and LBLIND2 tell the
two players).  On a monster with the undead bit (+0x32, 0x1000) it strikes
for the dice roll (1 to 11) times the priest rank (priest_rank) and the caster
earns 5 plus the rank in experience (exp); any other monster laughs
(LAFFATT).  Both arms may step the alignment (CHGALI) as the attack spells
do, and a monster killed puts item 92 on the floor of the room when it
holds fewer than 15 items.
*/
/* Resolve the Light spell. */
STATIC void spell_light(void) {
  int a;    /* the dice roll, 1 to 11               */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 11);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(LBLIND, oadvtr->tempnam);
        outprf(usrnum);
        prfmsg(LBLIND2, advptr->tempnam);
        outprf(oadvtr->station);
        /* the target is blinded for a while (blind) */
        oadvtr->blind += 4;
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        /* undead (+0x32): the light hits it */
        if (crpsptr->flagbits & 0x1000L) {
          prfmsg(LBLIND3, crpsptr->name, a * advptr->priest_rank);
          outprf(usrnum);
          advptr->exp += (5 + advptr->priest_rank);
          crpsptr->hitpts -= (a * advptr->priest_rank);
          /* the monster is dead: the caster takes its exp */
          if (crpsptr->hitpts <= 0) {
            prfmsg(YOUKMS);
            outprf(usrnum);
            prfmsg(ITSGON, crpsptr->name);
            send_to_room(advptr->advrroom);
            award_monster_experience();
            crpsptr->hitpts = crpsptr->hitmax;
            remove_current_room_monster(crpno);
            if (advlptr->nlloots < 15) {
              put_room_item(oadvlptr, &loots[92]);
            }
          }
        } else {
          if (crpsptr->align < 3 && advptr->align < 3) {
            advptr->align++;
            prfmsg(CHGALI);
            outprf(usrnum);
          }
          prfmsg(LAFFATT, crpsptr->name);
          outprf(usrnum);
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:1168  The spell Protection from Evil: with no target (just the word)
and no spell running (armtmr is 0) it lowers the caster's armour class
(AC) by 2, sets the spell timer (armtmr) to 11 and earns the caster 10
plus the priest rank (priest_rank) in experience.  Otherwise the spell fails.
*/
/* Resolve the Protect spell. */
STATIC void spell_protect(void) {
  /* the texts of this module */
  setmbk(vmb);
  if (check_can_cast_spell()) {
    if (margc == 2 && advptr->armtmr == 0) {
      prfmsg(YERSAFE);
      outprf(usrnum);
      advptr->AC += (-2);
      advptr->armtmr = 11;
      advptr->exp += (10 + advptr->priest_rank);
    } else {
      prfmsg(SPFAILS);
      outprf(usrnum);
    }
  }
}

/*
5:122B  The spell Stun: on a player in the room (not the caster, and of
the caster's level or lower) it sets the stun count (stuntmr) to 2 and
earns the caster 10 plus his level (level) in experience; the target must
not be turned to stone (stone) or dead (ghost).  On a monster of a lower
level than the caster's it adds 2 to the monster's word at +0x30; a monster
of the caster's level or higher laughs (LAFFATT).  Both arms may step the
alignment (CHGALI).
*/
/* Resolve the Stun spell. */
STATIC void spell_stun(void) {
  int room; /* the room the caster is in            */

  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          advptr->level >= oadvtr->level && !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
          return;
        }
        prfmsg(ISSTUN, oadvtr->tempnam);
        outprf(usrnum);
        advptr->exp += (10 + advptr->level);
        prfmsg(CSTSTUN, advptr->tempnam);
        outprf(oadvtr->station);
        oadvtr->stuntmr = 2;
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        if (advptr->level < crpsptr->level) {
          prfmsg(LAFFATT, crpsptr->name);
        } else {
          prfmsg(ISSTUN, crpsptr->name);
          outprf(usrnum);
          crpsptr->stunned += 2;
          return;
        }
        outprf(usrnum);
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:1514  The healing spell of the priest, the stronger twin of the one at
5:0153: "cast NAME [TARGET]".  The dice roll is 3 to 16 and is added to the
priest rank (priest_rank) as the cure, up to the maximum (hitmax), for the
target named in the room or, with no target, for the caster himself; the
caster earns 10 plus the rank in experience (exp).  There is no class
test.  It fails for a target who is poisoned (poison equal to 1, NOHLDE),
turned to stone (stone) or dead (ghost), and for a poisoned caster
(UMBCUR).  Hit points are hitpts.
*/
/* Resolve the Cure spell. */
STATIC void spell_cure(void) {
  int a;    /* the dice roll, 3 to 16               */
  int room; /* the room the caster is in            */

  a = throw_dice(3, 16);
  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2])) {
        /* poisoned (poison) */
        if (oadvtr->poison == 1) {
          prfmsg(NOHLDE);
          outprf(usrnum);
          return;
        }
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        prfmsg(HSHEAL, oadvtr->tempnam);
        outprf(usrnum);
        prfmsg(CSTHE, advptr->tempnam);
        outprf(oadvtr->station);
        advptr->exp += (10 + advptr->priest_rank);
        oadvtr->hitpts += (a + advptr->priest_rank);
        if (oadvtr->hitpts > oadvtr->hitmax) {
          oadvtr->hitpts = oadvtr->hitmax;
        }
      }
      /* no target: the caster heals himself */
      else if (margc == 2) {
        /* poisoned (poison) */
        if (advptr->poison == 1) {
          prfmsg(UMBCUR);
          outprf(usrnum);
          return;
        }
        prfmsg(YEROK);
        outprf(usrnum);
        advptr->exp += (10 + advptr->priest_rank);
        advptr->hitpts += (a + advptr->priest_rank);
        if (advptr->hitpts > advptr->hitmax) {
          advptr->hitpts = advptr->hitmax;
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:17AA  The strongest attack spell of the priest in this file, a twin of
the one at 5:092B: "cast NAME TARGET".  The dice roll is 3 to 16.  Against
a player in the room (not the caster) the roll plus the priest rank
(priest_rank) is taken from the hit points (hitpts), and the same figure from
the hit points of a monster.  The caster earns 15 plus the rank in
experience (exp).
The checks, the alignment step (CHGALI) and the kill are those of 5:092B;
a monster killed gives the caster its experience before the message.
Either kill puts item 92 on the floor of the room when it holds fewer
than 15 items.
*/
/* Resolve the Slash spell. */
STATIC void spell_slash(void) {
  int a;    /* the dice roll, 3 to 16               */
  int room; /* the room the caster is in            */

  a = throw_dice(3, 16);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
          return;
        }
        prfmsg(USLAPH, oadvtr->tempnam, a + advptr->priest_rank);
        outprf(usrnum);
        prfmsg(HZAPU, advptr->tempnam, a + advptr->priest_rank);
        outprf(oadvtr->station);
        advptr->exp += (15 + advptr->priest_rank);
        /* the target loses the hit points (hitpts) */
        oadvtr->hitpts -= (a + advptr->priest_rank);
        /* the target is dead: the caster takes the experience */
        if (oadvtr->hitpts <= 0) {
          advptr->exp += oadvtr->level;
          prfmsg(UDEDH, oadvtr->tempnam);
          outprf(usrnum);
          oadvtr->gold = 0;
          revive_or_ghost_target();
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(YUHIT, crpsptr->name, a + advptr->priest_rank);
        outprf(usrnum);
        advptr->exp += (15 + advptr->priest_rank);
        crpsptr->hitpts -= (a + advptr->priest_rank);
        /* the monster is dead: the caster takes its exp */
        if (crpsptr->hitpts <= 0) {
          prfmsg(YOUKMS);
          award_monster_experience();
          outprf(usrnum);
          prfmsg(ITSGON, crpsptr->name);
          send_to_room(advptr->advrroom);
          crpsptr->hitpts = crpsptr->hitmax;
          remove_current_room_monster(crpno);
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:1C2E  The spell Cure Poison, a priest spell: "cast NAME TARGET".  On a
player in the room (not turned to stone, stone, and not dead, ghost) it
clears the poison counter (poison); ISCUR tells the caster, CASTCUR the
target, and the caster earns 15 plus the priest rank (priest_rank) in
experience (exp).  With no target ("cast NAME") the caster cures
himself (UISCUR) for the same experience.  Anything else fails (SPFAILS).
*/
/* Resolve the Cure Poison spell. */
STATIC void spell_cure_poison(void) {
  int room; /* the room the caster is in            */

  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2])) {
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        prfmsg(ISCUR, oadvtr->tempnam);
        outprf(usrnum);
        advptr->exp += (15 + advptr->priest_rank);
        prfmsg(CASTCUR, advptr->tempnam);
        outprf(oadvtr->station);
        /* the poison counter (poison) is cleared */
        oadvtr->poison = 0;
      }
      /* no target: the caster cures himself */
      else if (margc == 2) {
        prfmsg(UISCUR);
        outprf(usrnum);
        advptr->exp += (15 + advptr->priest_rank);
        advptr->poison = 0;
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:1DE0  The spell Stone to Flesh, a priest spell: "cast NAME TARGET".  On a
live player in the room (not dead, ghost) who is turned to stone (stone)
the stone is cleared; ISFLES tells the caster and CSTSTO the target, and
the caster earns 20 plus the priest rank (priest_rank) in experience (exp).
A target who is not stoned only gets the message UWAST.  With no player
target the spell fails (SPFAILS).
*/
/* Resolve the Stone To Flesh spell. */
STATIC void spell_stone_to_flesh(void) {
  int room; /* the room the caster is in            */

  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a live player */
      if (margc >= 3 && find_player_in_room(margv[2]) && oadvtr->ghost <= 0) {
        /* not turned to stone (stone) */
        if (oadvtr->stone == 0) {
          prfmsg(UWAST);
          outprf(usrnum);
        } else {
          prfmsg(ISFLES, oadvtr->tempnam);
          outprf(usrnum);
          advptr->exp += (20 + advptr->priest_rank);
          prfmsg(CSTSTO, advptr->tempnam);
          outprf(oadvtr->station);
          /* the stone counter (stone) is cleared */
          oadvtr->stone = 0;
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:1F3E  The spell Heal, a priest spell: "cast NAME TARGET".  On a player in
the room (not turned to stone, stone, and not dead, ghost) it restores
the hit points (hitpts) to the maximum (hitmax); HSHEAL tells the caster
and CSTHE the target, and the caster earns 20 plus the priest rank
(priest_rank) in experience (exp).  With no target ("cast NAME") the caster
heals himself (YEROK) for the same experience.  Anything else fails
(SPFAILS).
*/
/* Resolve the Megaheal spell. */
STATIC void spell_megaheal(void) {
  int room; /* the room the caster is in            */

  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2])) {
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        prfmsg(HSHEAL, oadvtr->tempnam);
        outprf(usrnum);
        advptr->exp += (20 + advptr->priest_rank);
        prfmsg(CSTHE, advptr->tempnam);
        outprf(oadvtr->station);
        /* the hit points (hitpts) go up to the maximum */
        oadvtr->hitpts = oadvtr->hitmax;
      }
      /* no target: the caster heals himself */
      else if (margc == 2) {
        prfmsg(YEROK);
        outprf(usrnum);
        advptr->exp += (20 + advptr->priest_rank);
        advptr->hitpts = advptr->hitmax;
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:210D  The spell Harm, an attack spell of the priest: "cast NAME
TARGET".  The dice roll is 5 to 81.  Against a player in the room (not the
caster) the target is told the roll (USLAPH) and the caster is told the
figure of roll plus priest rank (priest_rank) (CSTFLAM); that figure is taken
from the hit points (hitpts).  A player who is stoned (stone) or dead
(ghost) only gets the message SPFAILS, and the caster still goes on to
the damage lines (an original defect, kept).  A player killed gives the
caster the target's level (level) in experience (exp) and loses the
gold (gold).  Against a monster the same figure is taken from its hit
points and the caster earns the level plus 25.  Both arms may step the
alignment (CHGALI) as the other attack spells do, and either kill puts
item 92 on the floor of the room when it holds fewer than 15 items.
*/
/* Resolve the Harm spell. */
STATIC void spell_harm(void) {
  int a;    /* the dice roll, 5 to 81               */
  int room; /* the room the caster is in            */

  a = throw_dice(5, 81);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) or dead (ghost) */
        if (oadvtr->stone > 0 || oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
        } else if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(USLAPH, oadvtr->tempnam, a);
        outprf(usrnum);
        prfmsg(CSTFLAM, advptr->tempnam, a + advptr->priest_rank);
        outprf(oadvtr->station);
        /* the target loses the hit points (hitpts) */
        oadvtr->hitpts -= (a + advptr->priest_rank);
        /* the target is dead: the caster takes the level */
        if (oadvtr->hitpts <= 0) {
          advptr->exp += oadvtr->level;
          prfmsg(UDEDH, oadvtr->tempnam);
          outprf(usrnum);
          oadvtr->gold = 0;
          revive_or_ghost_target();
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(YUHIT, crpsptr->name, a + advptr->priest_rank);
        outprf(usrnum);
        advptr->exp += (advptr->level + 25);
        crpsptr->hitpts -= (a + advptr->priest_rank);
        /* the monster is dead: the caster takes its exp */
        if (crpsptr->hitpts <= 0) {
          prfmsg(YOUKMS);
          award_monster_experience();
          outprf(usrnum);
          prfmsg(ITSGON, crpsptr->name);
          send_to_room(advptr->advrroom);
          crpsptr->hitpts = crpsptr->hitmax;
          remove_current_room_monster(crpno);
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:256D  The spell Restoration, a priest spell that makes a player younger:
"cast NAME TARGET".  The age dice a (1 to 1000) is the number of years
(counter units) taken off; the backfire dice b (1 to 100) decides whether
it works.  On a player in the room (not turned to stone, stone, not dead,
ghost, and with an age index age of 3 or more; a younger one gets
NORESY) a roll of 90 or more garbles the spell (GARBL1, GARBL2) and ADDS
the dice to the age counter (agectr, a long); the age class is then
re-worked and the spell stops.  Otherwise RENEWD tells the caster, RENEWD1
the target, the caster earns 30 plus the priest rank (priest_rank) in
experience (exp) and the target's age counter goes down by a.  The
counter never goes under 10000: it is then set to 11000 and the age index
(age) to 3.  With no target ("cast NAME") the caster restores himself
(RENEWD2) in the same way.  Anything else fails (SPFAILS).
*/
/* Resolve the Restoration spell. */
STATIC void spell_restoration(void) {
  int a;    /* the age dice, 1 to 1000              */
  int b;    /* the backfire dice, 1 to 100          */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 1000);
  b = throw_dice(1, 100);
  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2])) {
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* dead (ghost) */
        if (oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* too young to restore */
        if (oadvtr->age < 3) {
          prfmsg(NORESY);
          outprf(usrnum);
          return;
        }
        /* the spell backfires: the target grows older */
        if (b >= 90) {
          prfmsg(GARBL1, oadvtr->tempnam);
          outprf(usrnum);
          prfmsg(GARBL2);
          outprf(oadvtr->station);
          oadvtr->agectr += a;
          update_player_age_class();
          return;
        }
        prfmsg(RENEWD, oadvtr->tempnam);
        outprf(usrnum);
        prfmsg(RENEWD1, advptr->tempnam);
        outprf(oadvtr->station);
        advptr->exp += (advptr->priest_rank + 30);
        oadvtr->agectr -= a;
        if (oadvtr->agectr < 10000) {
          oadvtr->agectr = 11000;
          oadvtr->age = 3;
        }
      }
      /* no target: the caster restores himself */
      else if (margc == 2) {
        prfmsg(RENEWD2);
        outprf(usrnum);
        advptr->exp += (advptr->priest_rank + 30);
        advptr->agectr -= a;
        if (advptr->agectr < 10000) {
          advptr->agectr = 11000;
          advptr->age = 3;
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:2868  The spell Raise Dead, a priest spell: "cast NAME TARGET".  The
target must be a player in the room other than the caster, and must not
be turned to stone (stone); otherwise the spell fails (SPFAILS) and the
caster ages 500 (the age counter, agectr).  A roll of 5 or less on 1 to 100
is a miscast: the target is destroyed for good (destroyed is set to 1,
GONEV and GONEV1) and the caster ages 100.  A target that is already
destroyed cannot be raised (GONEV2, the caster ages 100).  Otherwise the
target comes back to life: no longer dead (ghost) or stone, food 10
(food), 1 hit point, no poison (poison), blindness (blind) or stun
(stuntmr), age index 3 with the age counter at 13000, and any of the six
ability scores below 3 raised to 3; RASUP tells the caster, RASUP1 the
target, the caster earns 30 plus his level (level) in experience and ages
500.
*/
/* Resolve the Raise Dead spell. */
STATIC void spell_raise_dead(void) {
  int a;    /* the dice roll, 1 to 100              */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 100);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) */
        if (oadvtr->stone > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
          return;
        }
        /* a miscast: the target is lost for good */
        if (a <= 5) {
          prfmsg(SPFAILS);
          prfmsg(GONEV, oadvtr->tempnam);
          outprf(usrnum);
          prfmsg(GONEV1, advptr->tempnam);
          outprf(oadvtr->station);
          oadvtr->destroyed = 1;
          advptr->agectr += 100;
          return;
        }
        /* already destroyed for good (destroyed) */
        if (oadvtr->destroyed == 1) {
          prfmsg(GONEV2, oadvtr->tempnam);
          outprf(usrnum);
          advptr->agectr += 100;
        } else {
          /* back to life, weak but alive */
          oadvtr->ghost = 0;
          oadvtr->stone = 0;
          oadvtr->food = 10;
          oadvtr->hitpts = 1;
          oadvtr->poison = 0;
          oadvtr->blind = 0;
          oadvtr->stuntmr = 0;
          oadvtr->age = 3;
          oadvtr->agectr = 13000;
          /* no ability score stays below 3 */
          if (oadvtr->iq < 3) {
            oadvtr->iq = 3;
          }
          if (oadvtr->str < 3) {
            oadvtr->str = 3;
          }
          if (oadvtr->dex < 3) {
            oadvtr->dex = 3;
          }
          if (oadvtr->wis < 3) {
            oadvtr->wis = 3;
          }
          if (oadvtr->cha < 3) {
            oadvtr->cha = 3;
          }
          if (oadvtr->con < 3) {
            oadvtr->con = 3;
          }
          prfmsg(RASUP, oadvtr->tempnam);
          outprf(usrnum);
          prfmsg(RASUP1, advptr->tempnam);
          outprf(oadvtr->station);
          advptr->exp += (30 + advptr->level);
          advptr->agectr += 500;
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
        advptr->agectr += 500;
      }
    }
  }
}

/*
5:2C76  The spell Missile, an attack spell: "cast NAME TARGET".  The dice
roll is 1 to 5 and is multiplied by the wizard rank (wizard_rank); the product
is the damage.  The checks, the alignment step (CHGALI) and the kill are
those of 5:210D: a target turned to stone (stone) or dead (ghost) gets
SPFAILS but the spell goes on, as in the original.  The caster earns 5
plus the rank (wizard_rank) in experience (exp).  A player brought to 0 hit
points gives the caster the target's level (level) in experience, loses all
gold (gold), and is revived or made a ghost; a monster killed is removed
from the room.
Either kill puts item 92 on the floor of the room when it holds fewer
than 15 items.
*/
/* Resolve the Missile spell. */
STATIC void spell_missile(void) {
  int a;    /* the dice roll, 1 to 5                */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 5);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) or dead (ghost) */
        if (oadvtr->stone > 0 || oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
        } else if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(USLAPH, oadvtr->tempnam, a * advptr->wizard_rank);
        outprf(usrnum);
        advptr->exp += (advptr->wizard_rank + 5);
        prfmsg(HZAPU, advptr->tempnam, a * advptr->wizard_rank);
        outprf(oadvtr->station);
        /* the target loses the hit points (hitpts) */
        oadvtr->hitpts -= a * advptr->wizard_rank;
        /* the target is dead */
        if (oadvtr->hitpts <= 0) {
          advptr->exp += oadvtr->level;
          prfmsg(UDEDH, oadvtr->tempnam);
          oadvtr->gold = 0;
          outprf(usrnum);
          revive_or_ghost_target();
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(YUHIT, crpsptr->name, a * advptr->wizard_rank);
        outprf(usrnum);
        advptr->exp += (advptr->wizard_rank + 5);
        crpsptr->hitpts -= a * advptr->wizard_rank;
        /* the monster is dead */
        if (crpsptr->hitpts <= 0) {
          prfmsg(YOUKMS);
          outprf(usrnum);
          prfmsg(ITSGON, crpsptr->name);
          send_to_room(advptr->advrroom);
          award_monster_experience();
          crpsptr->hitpts = crpsptr->hitmax;
          remove_current_room_monster(crpno);
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:310C  The spell Infravision, a wizard spell: "cast NAME" with no
target.  EYETIN tells the caster; he earns 5 plus his level (level) in
experience (exp) and the word infratmr grows by 5 times the wizard rank
(wizard_rank).  With a target the spell fails (SPFAILS).
*/
/* Resolve the Infravision spell. */
STATIC void spell_infravision(void) {
  int room; /* the room the caster is in            */

  room = advptr->advrroom;

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      if (margc == 2) {
        prfmsg(EYETIN);
        outprf(usrnum);
        advptr->exp += (advptr->level + 5);
        advptr->infratmr += advptr->wizard_rank * 5;
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:31DD  The spell Shield, a wizard spell: "cast NAME" with no target.  It
works when no spell timer (armtmr) is running and either the intelligence
(iq) is 15 or more or a roll of 25 or more on 1 to 100 comes up.  Then
YERSAFE tells the caster, he earns 10 plus the wizard rank (wizard_rank) in
experience (exp), the armour class (AC) improves by 2 and the spell
timer is set to 11.  Otherwise the spell fails (SPFAILS).
*/
/* Resolve the Shield spell. */
STATIC void spell_shield(void) {
  int a = throw_dice(1, 100); /* the dice roll, 1 to 100              */

  /* the texts of this module */
  setmbk(vmb);
  if (check_can_cast_spell()) {
    /* enough intelligence: the shield is raised */
    if (margc == 2 && advptr->iq >= 15 && advptr->armtmr == 0) {
      prfmsg(YERSAFE);
      outprf(usrnum);
      advptr->exp += (advptr->wizard_rank + 10);
      advptr->AC += (-2);
      advptr->armtmr = 11;
    }
    /* otherwise a lucky roll will do */
    else if (margc == 2 && a >= 25 && advptr->armtmr == 0) {
      prfmsg(YERSAFE);
      outprf(usrnum);
      advptr->exp += (advptr->wizard_rank + 10);
      advptr->AC += (-2);
      advptr->armtmr = 11;
    } else {
      prfmsg(SPFAILS);
      outprf(usrnum);
    }
  }
}

/*
5:32F1  The spell Knock, a wizard spell: "cast knock TARGET".  The
spell does nothing in a room whose number is -1.  It has three uses.
With a third word naming a chest lying in the room (find_item_here), a
roll of 5 or less on 1 to 100 is a miscast: the chest explodes and is
taken out of the room (BACKF) and the spell ends.  Otherwise the roll
decides what the chest holds: 25 or less nothing (NOTING, CHESTS), 26 to
50 gold (CHEST1), 51 to 75 an item (CHEST2), above 75 gold and an item
(CHEST3).  The size of the find depends on the room number, in five
ranges from 50 to 499 and a last small one.  An opened chest is taken out
of the room, the caster earns 15 plus the wizard rank (wizard_rank) in
experience (exp) and ages 100 (the age counter, agectr).  A third word
that is not a chest makes the spell fail (SPFAILS).  With exactly two
words the spell opens a door: in 17 rooms (the door's room number is
compared one by one) the caster appears in the room beyond (the others
there see "zipped in from" a direction) and the room he left is told that
he slipped through the door; in room 646 "The door resists the spell!"
and in any other room "Why cast that?".  Any other target fails and ages
the caster 100.
*/
/* Resolve the Knock spell. */
STATIC void spell_knock(void) {
  int a;    /* the dice roll, 1 to 100; then gold   */
  int room; /* the room the caster is in            */
  int b;    /* the miscast roll, 1 to 100           */
  int y;    /* the number of the item in the chest  */

  a = throw_dice(1, 100);
  b = throw_dice(1, 100);
  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is an item lying in the room */
      if (margc >= 3 && (lootptr = find_item_here(margv[2])) != NULL) {
        if (sameas(margv[2], "chest")) {
          /* a miscast: the chest explodes */
          if (b <= 5) {
            remove_current_room_item(lootno);
            show_room_again(advptr->advrroom, advptr);
            prfmsg(BACKF);
            outprf(usrnum);
            return;
          }
          /* the chest is empty; the caster earns 15 plus
             the wizard rank (wizard_rank) in experience (exp)
             and ages 100 (the age counter, agectr) */
          if (a <= 25) {
            remove_current_room_item(lootno);
            prfmsg(NOTING);
            prfmsg(CHESTS);
            outprf(usrnum);
            advptr->exp += (advptr->wizard_rank + 15);
            advptr->agectr += 100;
          }
          /* the chest holds gold (added to gold) */
          else if (a > 25 && a <= 50) {
            /* the region sets the size of the find */
            /* rooms 50 to 69 */
            if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
              a = throw_dice(10, 100);
              y = throw_dice(1, 5);
            }
            /* rooms 70 to 151 */
            else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
              a = throw_dice(100, 1000);
              y = throw_dice(1, 27);
            }
            /* rooms 152 to 213 */
            else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
              a = throw_dice(200, 2000);
              y = throw_dice(1, 35);
            }
            /* rooms 214 to 282 */
            else if (advptr->advrroom >= 214 && advptr->advrroom <= 282) {
              a = throw_dice(300, 3000);
              y = throw_dice(40, 54);
            }
            /* rooms 283 to 499 */
            else if (advptr->advrroom >= 283 && advptr->advrroom <= 499) {
              a = throw_dice(500, 5000);
              y = throw_dice(31, 62);
            } else {
              a = throw_dice(1, 50);
              y = throw_dice(1, 15);
            }
            remove_current_room_item(lootno);
            show_room_again(advptr->advrroom, advptr);
            prfmsg(CHEST1, a);
            outprf(usrnum);
            advptr->gold += a;
            advptr->exp += (advptr->wizard_rank + 15);
            advptr->agectr += 100;
          }
          /* the chest holds an item */
          else if (a > 50 && a <= 75) {
            /* the region sets the size of the find */
            /* rooms 50 to 69 */
            if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
              a = throw_dice(10, 100);
              y = throw_dice(1, 5);
            }
            /* rooms 70 to 151 */
            else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
              a = throw_dice(100, 1000);
              y = throw_dice(1, 27);
            }
            /* rooms 152 to 213 */
            else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
              a = throw_dice(200, 2000);
              y = throw_dice(1, 35);
            }
            /* rooms 214 to 282 */
            else if (advptr->advrroom >= 214 && advptr->advrroom <= 282) {
              a = throw_dice(300, 3000);
              y = throw_dice(40, 54);
            }
            /* rooms 283 to 499 */
            else if (advptr->advrroom >= 283 && advptr->advrroom <= 499) {
              a = throw_dice(500, 5000);
              y = throw_dice(31, 62);
            } else {
              a = throw_dice(1, 50);
              y = throw_dice(1, 15);
            }
            remove_current_room_item(lootno);
            put_current_room_item(&loots[y]);
            show_room_again(advptr->advrroom, advptr);
            prfmsg(CHEST2, loots[y].name);
            outprf(usrnum);
            advptr->exp += (advptr->wizard_rank + 15);
            advptr->agectr += 100;
          }
          /* the chest holds gold and an item */
          else {
            /* the region sets the size of the find */
            /* rooms 50 to 69 */
            if (advptr->advrroom >= 50 && advptr->advrroom <= 69) {
              a = throw_dice(10, 100);
              y = throw_dice(1, 5);
            }
            /* rooms 70 to 151 */
            else if (advptr->advrroom >= 70 && advptr->advrroom <= 151) {
              a = throw_dice(100, 1000);
              y = throw_dice(1, 27);
            }
            /* rooms 152 to 213 */
            else if (advptr->advrroom >= 152 && advptr->advrroom <= 213) {
              a = throw_dice(200, 2000);
              y = throw_dice(1, 35);
            }
            /* rooms 214 to 282 */
            else if (advptr->advrroom >= 214 && advptr->advrroom <= 282) {
              a = throw_dice(300, 3000);
              y = throw_dice(40, 54);
            }
            /* rooms 283 to 499 */
            else if (advptr->advrroom >= 283 && advptr->advrroom <= 499) {
              a = throw_dice(500, 5000);
              y = throw_dice(31, 62);
            } else {
              a = throw_dice(1, 50);
              y = throw_dice(1, 15);
            }
            remove_current_room_item(lootno);
            put_current_room_item(&loots[y]);
            show_room_again(advptr->advrroom, advptr);
            prfmsg(CHEST3, loots[y].name, a);
            outprf(usrnum);
            advptr->gold += a;
            advptr->exp += (advptr->wizard_rank + 15);
            advptr->agectr += 100;
          }
        } else {
          prfmsg(SPFAILS);
          outprf(usrnum);
        }
      }
      /* two words: the spell opens a door */
      else if (margc == 2) {
        if (advptr->advrroom == 144) {
          enter_room_dark_by_class(145, advptr, "zipped in from the south");
          /* the caster's name, +0x1E */
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(144);
        } else if (advptr->advrroom == 154) {
          enter_room_dark_by_class(155, advptr, "zipped in from the north");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(154);
        } else if (advptr->advrroom == 309) {
          enter_room_dark_by_class(310, advptr, "zipped in from the east");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(309);
        } else if (advptr->advrroom == 218) {
          enter_room_dark_by_class(219, advptr, "zipped in from the east");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(218);
        } else if (advptr->advrroom == 210) {
          enter_room_dark_by_class(219, advptr, "zipped in from the south");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(210);
        } else if (advptr->advrroom == 321) {
          enter_room_dark_by_class(323, advptr, "zipped in from the east");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(321);
        } else if (advptr->advrroom == 359) {
          enter_room_dark_by_class(360, advptr, "zipped in from the west");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(359);
        } else if (advptr->advrroom == 462) {
          enter_room_dark_by_class(463, advptr, "zipped in from the north");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(462);
        } else if (advptr->advrroom == 595) {
          enter_room_dark_by_class(596, advptr, "zipped in from the west");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(595);
        } else if (advptr->advrroom == 596) {
          enter_room_dark_by_class(599, advptr, "zipped in from the north");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(596);
        } else if (advptr->advrroom == 597) {
          enter_room_dark_by_class(596, advptr, "zipped in from the east");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(597);
        } else if (advptr->advrroom == 627) {
          enter_room_dark_by_class(631, advptr, "zipped in from the south");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(627);
        } else if (advptr->advrroom == 631) {
          enter_room_dark_by_class(630, advptr, "zipped in from the west");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(631);
        } else if (advptr->advrroom == 632) {
          enter_room_dark_by_class(633, advptr, "zipped in from the south");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(632);
        } else if (advptr->advrroom == 635) {
          enter_room_dark_by_class(636, advptr, "zipped in from the south");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(635);
        } else if (advptr->advrroom == 636) {
          enter_room_dark_by_class(637, advptr, "zipped in from the east");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(636);
        } else if (advptr->advrroom == 637) {
          enter_room_dark_by_class(638, advptr, "zipped in from the east");
          prf("%s cast a spell and slipped through the door!\r",
              advptr->secnam);
          send_to_room(637);
        } else {
          if (advptr->advrroom == 646) {
            prf("The door resists the spell!\r");
          } else {
            prf("Why cast that?\r");
          }
          outprf(usrnum);
        }
      }
      /* a target that is no item: the spell fails and ages */
      else if (margc >= 2 && (lootptr = find_item_here(margv[1])) == NULL) {
        prfmsg(SPFAILS);
        outprf(usrnum);
        advptr->agectr += 100;
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
        advptr->agectr += 100;
      }
    }
  }
}

/*
5:3FC9  The spell Fireball, an attack spell: "cast fireball TARGET".  The
dice roll is 1 to 21 and the damage is the roll plus the wizard rank
(wizard_rank).  The checks and the alignment step (CHGALI) are those of 5:2C76:
a target turned to stone (stone) or dead (ghost) gets SPFAILS but the
spell goes on, as in the original.  A player is told USLAPH (the roll times
the rank) and the target is told CASTFIR and loses the roll plus the rank in
hit points (hitpts); a player brought to 0 gives the caster the target's
level (level) in experience, loses all gold (gold), and is revived or made
a ghost.  A monster gives the caster 15 plus the rank in experience (exp);
a monster killed is removed from the room, after the experience it is worth.
Either kill puts item 92 on the floor of the room when it holds fewer than
15 items.
*/
/* Resolve the Fireball spell. */
STATIC void spell_fireball(void) {
  int a;    /* the dice roll, 1 to 21               */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 21);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) or dead (ghost) */
        if (oadvtr->stone > 0 || oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
        } else if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(USLAPH, oadvtr->tempnam, a * advptr->wizard_rank);
        outprf(usrnum);
        prfmsg(CASTFIR, advptr->tempnam, a + advptr->wizard_rank);
        outprf(oadvtr->station);
        /* the target loses the hit points (hitpts) */
        oadvtr->hitpts -= a + advptr->wizard_rank;
        /* the target is dead */
        if (oadvtr->hitpts <= 0) {
          advptr->exp += oadvtr->level;
          prfmsg(UDEDH, oadvtr->tempnam);
          oadvtr->gold = 0;
          outprf(usrnum);
          revive_or_ghost_target();
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(YUHIT, crpsptr->name, a + advptr->wizard_rank);
        outprf(usrnum);
        advptr->exp += (advptr->wizard_rank + 15);
        crpsptr->hitpts -= a + advptr->wizard_rank;
        /* the monster is dead */
        if (crpsptr->hitpts <= 0) {
          prfmsg(YOUKMS);
          award_monster_experience();
          outprf(usrnum);
          prfmsg(ITSGON, crpsptr->name);
          send_to_room(advptr->advrroom);
          crpsptr->hitpts = crpsptr->hitmax;
          remove_current_room_monster(crpno);
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:443A  The spell Featherfall, a wizard spell: "cast ffall" with no
target.  It works when the word feather is not 1 and either the
intelligence (iq) is 15 or more or a roll of 25 or more on 1 to 100
comes up.  Then FLLIT tells the caster, he earns 20 plus the wizard rank
(wizard_rank) in experience (exp), the word feather becomes 1 (the spell is
active) and the word feathtmr becomes five times the rank.  When feather is 1
already FFON tells him the spell is active; any other cast fails (SPFAILS).
*/
/* Resolve the Featherfall spell. */
STATIC void spell_featherfall(void) {
  int a; /* the dice roll, 1 to 100              */

  a = throw_dice(1, 100);
  /* the texts of this module */
  setmbk(vmb);
  /* the spell is already active */
  if (advptr->feather == 1) {
    prfmsg(FFON);
    outprf(usrnum);
  }
  /* enough intelligence: the spell is cast */
  else if (margc == 2 && advptr->iq >= 15) {
    prfmsg(FLLIT);
    outprf(usrnum);
    advptr->exp += (advptr->wizard_rank + 20);
    advptr->feather = 1;
    advptr->feathtmr = advptr->wizard_rank * 5;
  }
  /* otherwise a lucky roll will do */
  else if (margc == 2 && a >= 25) {
    prfmsg(FLLIT);
    outprf(usrnum);
    advptr->exp += (advptr->wizard_rank + 20);
    advptr->feather = 1;
    advptr->feathtmr = advptr->wizard_rank * 5;
  } else {
    prfmsg(SPFAILS);
    outprf(usrnum);
  }
}

/*
5:45B8  The spell Snowball, an attack spell: "cast snowball TARGET".  The
twin of 5:3FC9 with a dice roll of 1 to 41 and the message CASTICE for the
target.
*/
/* Resolve the Snowball spell. */
STATIC void spell_snowball(void) {
  int a;    /* the dice roll, 1 to 41               */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 41);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) or dead (ghost) */
        if (oadvtr->stone > 0 || oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
        } else if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(USLAPH, oadvtr->tempnam, a * advptr->wizard_rank);
        outprf(usrnum);
        prfmsg(CASTICE, advptr->tempnam, a + advptr->wizard_rank);
        outprf(oadvtr->station);
        /* the target loses the hit points (hitpts) */
        oadvtr->hitpts -= a + advptr->wizard_rank;
        /* the target is dead */
        if (oadvtr->hitpts <= 0) {
          advptr->exp += oadvtr->level;
          prfmsg(UDEDH, oadvtr->tempnam);
          oadvtr->gold = 0;
          outprf(usrnum);
          revive_or_ghost_target();
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prfmsg(YUHIT, crpsptr->name, a + advptr->wizard_rank);
        outprf(usrnum);
        advptr->exp += (advptr->wizard_rank + 15);
        crpsptr->hitpts -= a + advptr->wizard_rank;
        /* the monster is dead */
        if (crpsptr->hitpts <= 0) {
          prfmsg(YOUKMS);
          award_monster_experience();
          outprf(usrnum);
          prfmsg(ITSGON, crpsptr->name);
          send_to_room(advptr->advrroom);
          crpsptr->hitpts = crpsptr->hitmax;
          remove_current_room_monster(crpno);
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:4A29  The spell Fear, a wizard spell: "cast fear TARGET".  The target
must be a monster in the room (any other cast fails with SPFAILS).  A
monster of a higher level than the caster (level), or of level 10 or more,
laughs at the spell and attacks (LAFFATT).  Otherwise it panics and runs
away when the caster's intelligence (iq) is 15 or more or a roll of 6
or more on 1 to 10 comes up (PANRAN, or PANRAN1 on the lucky roll): the
others in the room are told, the caster earns a roll of 1 to 50 in
experience (exp), the monster is healed to its full hit points and is
removed from the room.  The cast is not checked for its result.
*/
/* Resolve the Fear spell. */
STATIC void spell_fear(void) {
  int a;    /* the dice roll, 1 to 10               */
  int b;    /* the experience, 1 to 50              */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 10);
  b = throw_dice(1, 50);
  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
    check_can_cast_spell();
    /* the monster is too strong: it laughs and attacks */
    if (advptr->level < crpsptr->level) {
      prfmsg(LAFFATT, crpsptr->name);
      outprf(usrnum);
    } else if (crpsptr->level >= 10) {
      prfmsg(LAFFATT, crpsptr->name);
      outprf(usrnum);
    }
    /* enough intelligence: the monster runs away */
    else if (advptr->iq >= 15) {
      if (crpsptr->align < 3 && advptr->align < 3) {
        advptr->align++;
        prfmsg(CHGALI);
        outprf(usrnum);
      }
      prfmsg(PANRAN, crpsptr->name);
      send_to_room(room);
      advptr->exp += b;
      crpsptr->hitpts = crpsptr->hitmax;
      remove_current_room_monster(crpno);
    }
    /* otherwise a lucky roll will do */
    else if (a > 5) {
      if (crpsptr->align < 3 && advptr->align < 3) {
        advptr->align++;
        prfmsg(CHGALI);
        outprf(usrnum);
      }
      prfmsg(PANRAN1, crpsptr->name);
      send_to_room(room);
      advptr->exp += b;
      crpsptr->hitpts = crpsptr->hitmax;
      remove_current_room_monster(crpno);
    } else {
      prfmsg(SPFAILS);
      outprf(usrnum);
    }
  } else {
    prfmsg(SPFAILS);
    outprf(usrnum);
  }
}

/*
5:4C5D  The spell Lightning, an attack spell: "cast lightning TARGET".  The
dice roll is 1 to 61 and the damage is the roll plus the wizard rank
(wizard_rank).  The checks and the alignment step (CHGALI) are those of 5:3FC9:
a target turned to stone (stone) or dead (ghost) gets SPFAILS but the
spell goes on, as in the original.  The text sent with prf() just before
the messages is thrown away by the prfmsg() that follows (sic).  A player
is told USLAPH (the roll plus the rank) and the caster earns the target's
level plus 20 in experience (exp); the target is told CASTLIT (the roll
times the rank) and loses the roll plus the rank in hit points (hitpts); a
player brought to 0 gives the caster the target's level in experience,
loses all gold (gold), and is revived or made a ghost.  A monster is told
YUHIT, loses the same hit points and, when killed, gives its experience
and is removed from the room.  Either kill puts item 92 on the floor of the
room when it holds fewer than 15 items.
*/
/* Resolve the Lightning spell. */
STATIC void spell_lightning(void) {
  int a;    /* the dice roll, 1 to 61               */
  int room; /* the room the caster is in            */

  a = throw_dice(1, 61);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      /* the target is a player */
      if (margc >= 3 && find_player_in_room(margv[2]) &&
          !sameas(margv[2], advptr->secnam)) {
        /* turned to stone (stone) or dead (ghost) */
        if (oadvtr->stone > 0 || oadvtr->ghost > 0) {
          prfmsg(SPFAILS);
          outprf(usrnum);
        } else if (oadvtr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prf("ZZZZZZZZZZZOT!!!\r");
        prfmsg(USLAPH, oadvtr->tempnam, a + advptr->wizard_rank);
        outprf(usrnum);
        advptr->exp += (oadvtr->level + 20);
        prfmsg(CASTLIT, advptr->tempnam, a * advptr->wizard_rank);
        outprf(oadvtr->station);
        /* the target loses the hit points (hitpts) */
        oadvtr->hitpts -= a + advptr->wizard_rank;
        /* the target is dead */
        if (oadvtr->hitpts <= 0) {
          advptr->exp += oadvtr->level;
          prfmsg(UDEDH, oadvtr->tempnam);
          oadvtr->gold = 0;
          outprf(usrnum);
          revive_or_ghost_target();
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      }
      /* the target is a monster */
      else if (margc >= 3 && (crpsptr = find_monster_here(margv[2])) != NULL) {
        if (crpsptr->align < 3 && advptr->align < 3) {
          advptr->align++;
          prfmsg(CHGALI);
          outprf(usrnum);
        }
        prf("ZZZZZZZZZZZOT!!\r");
        prfmsg(YUHIT, crpsptr->name, a + advptr->wizard_rank);
        outprf(usrnum);
        crpsptr->hitpts -= a + advptr->wizard_rank;
        /* the monster is dead */
        if (crpsptr->hitpts <= 0) {
          prfmsg(YOUKMS);
          award_monster_experience();
          outprf(usrnum);
          prfmsg(ITSGON, crpsptr->name);
          send_to_room(advptr->advrroom);
          crpsptr->hitpts = crpsptr->hitmax;
          remove_current_room_monster(crpno);
          if (advlptr->nlloots < 15) {
            put_room_item(oadvlptr, &loots[92]);
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:50E6  The spell Teleport, for registered versions only (the demo prints
that and stops).  It does not work in rooms 452 to 459.  With a target
("cast teleport TARGET") the caster sends a player away: unless the target
is stone (stone) or dead (ghost), THYGOBI tells the caster, KEYY02 the
room, the caster earns 20 plus the skill rank (priest_rank), UGOBI tells the
target and he enters the room b, a roll of 3 dice of 28, dazed.  With the
spell word alone (margc 2) the caster needs an intelligence (iq) of 15
or a roll of 25 or more on 1 to 100, and teleports himself to the room b
(and earns 30 plus the wizard rank, wizard_rank).  Anything else fails
(SPFAILS).
*/
/* Resolve the Teleport spell. */
STATIC void spell_teleport(void) {
  int a;    /* the dice roll, 1 to 100              */
  int b;    /* the room he lands in, 3 to 84        */
  int room; /* the room the caster is in            */

  b = throw_dice(3, 28);
  a = throw_dice(1, 100);
  room = advptr->advrroom;
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  /* not in the rooms 452 to 459 */
  if (advptr->advrroom < 452 || advptr->advrroom > 459) {
    /* the demo cannot cast this */
    if (is_registered == 0) {
      prf("Sorry, only the registered game allows you to cast "
          "this spell.\r");
      outprf(usrnum);
    }
    /* the target is a player */
    else if (margc >= 3 && find_player_in_room(margv[2])) {
      /* turned to stone (stone): the spell fails */
      if (oadvtr->stone > 0) {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
      /* dead (ghost): the spell fails */
      else if (oadvtr->ghost > 0) {
        prfmsg(SPFAILS);
        outprf(usrnum);
      } else {
        prfmsg(THYGOBI, oadvtr->tempnam);
        outprf(usrnum);
        prfmsg(KEYY02);
        send_to_room(room);
        advptr->exp += (advptr->priest_rank + 20);
        prfmsg(UGOBI);
        outprf(oadvtr->station);
        enter_room_dark_by_class(b, oadvtr, "appeared, looking confused!");
      }
    }
    /* he teleports himself */
    else if ((margc == 2 && advptr->iq >= 15) || (margc == 2 && a >= 25)) {
      check_can_cast_spell();
      prfmsg(UGOBI);
      outprf(usrnum);
      prfmsg(KEYY02);
      send_to_room(room);
      enter_room_dark_by_class(b, advptr, "appeared, looking confused!");
      advptr->exp += (advptr->wizard_rank + 30);
    } else {
      prfmsg(SPFAILS);
      outprf(usrnum);
    }
  } else {
    prfmsg(SPFAILS);
    outprf(usrnum);
  }
}

/*
5:5338  The spell Ice Storm, an area spell: "cast icestorm" (two or more
words).  ICEBLST tells the room and the caster earns 25 plus the wizard
rank (wizard_rank) in experience (exp).  Then every one of the 602 monster
names in the name table is looked for in the room; each one found loses
the roll (1 to 11) times the rank in hit points (+0x6), ICEHIT tells the
room, and a monster that falls to 0 is reported (ISKIL), restored to full
hit points, rewarded, removed from the room and put back in the game, and
the room is shown again when it holds no more monsters.  Item 92 is put on
the floor when the room holds fewer than 15 items.  The loop stops at the
first monster killed.  Any other cast fails (SPFAILS).
*/
/* Resolve the Ice Storm spell. */
STATIC void spell_ice_storm(void) {
  int a;    /* the dice roll, 1 to 11               */
  int room; /* the room the caster is in            */
  int i;    /* the entry of the name table          */

  a = throw_dice(1, 11);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      if (margc >= 2) {
        prfmsg(ICEBLST);
        send_to_room(room);
        advptr->exp += (advptr->wizard_rank + 25);
        for (i = 0; i < 602; i++) {
          /* a monster of this name is here */
          if ((crpsptr = find_monster_here(namelist[i].name)) != NULL) {
            crpsptr->hitpts -= a * advptr->wizard_rank;
            prfmsg(ICEHIT, crpsptr->name);
            send_to_room(room);
            /* the monster is dead */
            if (crpsptr->hitpts <= 0) {
              prfmsg(ISKIL, crpsptr->name);
              send_to_room(room);
              crpsptr->hitpts = crpsptr->hitmax;
              award_monster_experience();
              if (advlptr->nlloots < 15) {
                put_room_item(oadvlptr, &loots[92]);
              }
              remove_current_room_monster(crpno);
              put_monster_back_in_game();
              if (oadvlptr->nlcrps == 0) {
                show_room_again(advptr->advrroom, advptr);
              }
              break;
            }
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:5563  The spell Earthquake: the same as Ice Storm (5:5338) with the roll
2 to 32 (2 dice of 16) and the messages EARRUM and EARHIT.
*/
/* Resolve the Earthquake spell. */
STATIC void spell_earthquake(void) {
  int a;    /* the dice roll, 2 to 32               */
  int room; /* the room the caster is in            */
  int i;    /* the entry of the name table          */

  a = throw_dice(2, 16);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      if (margc >= 2) {
        prfmsg(EARRUM);
        send_to_room(room);
        advptr->exp += (advptr->wizard_rank + 25);
        for (i = 0; i < 602; i++) {
          /* a monster of this name is here */
          if ((crpsptr = find_monster_here(namelist[i].name)) != NULL) {
            crpsptr->hitpts -= a * advptr->wizard_rank;
            prfmsg(EARHIT, crpsptr->name);
            send_to_room(room);
            /* the monster is dead */
            if (crpsptr->hitpts <= 0) {
              prfmsg(ISKIL, crpsptr->name);
              send_to_room(room);
              crpsptr->hitpts = crpsptr->hitmax;
              award_monster_experience();
              if (advlptr->nlloots < 15) {
                put_room_item(oadvlptr, &loots[92]);
              }
              remove_current_room_monster(crpno);
              put_monster_back_in_game();
              if (oadvlptr->nlcrps == 0) {
                show_room_again(advptr->advrroom, advptr);
              }
              break;
            }
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:578E  The spell Firestorm: the area spell of 5:5338 with the roll 5 to
130 (5 dice of 26), the messages FIRARE and BURNHIT, 30 experience plus the
rank, only with exactly two words (margc 2), and the two word-dropping
calls that start the other spells.
*/
/* Resolve the Firestorm spell. */
STATIC void spell_firestorm(void) {
  int a;    /* the dice roll, 5 to 130              */
  int room; /* the room the caster is in            */
  int i;    /* the entry of the name table          */

  a = throw_dice(5, 26);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      if (margc == 2) {
        prfmsg(FIRARE);
        send_to_room(room);
        advptr->exp += (advptr->wizard_rank + 30);
        for (i = 0; i < 602; i++) {
          /* a monster of this name is here */
          if ((crpsptr = find_monster_here(namelist[i].name)) != NULL) {
            crpsptr->hitpts -= a * advptr->wizard_rank;
            prfmsg(BURNHIT, crpsptr->name);
            send_to_room(room);
            /* the monster is dead */
            if (crpsptr->hitpts <= 0) {
              prfmsg(ISKIL, crpsptr->name);
              send_to_room(room);
              crpsptr->hitpts = crpsptr->hitmax;
              award_monster_experience();
              if (advlptr->nlloots < 15) {
                put_room_item(oadvlptr, &loots[92]);
              }
              remove_current_room_monster(crpno);
              put_monster_back_in_game();
              if (oadvlptr->nlcrps == 0) {
                show_room_again(advptr->advrroom, advptr);
              }
              break;
            }
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:59C3  The spell Meteor: Firestorm (5:578E) with the messages METARE and
METHIT and 35 experience plus the rank.
*/
/* Resolve the Meteor spell. */
STATIC void spell_meteor(void) {
  int a;    /* the dice roll, 5 to 130              */
  int room; /* the room the caster is in            */
  int i;    /* the entry of the name table          */

  a = throw_dice(5, 26);
  room = advptr->advrroom;
  /* the room record of the caster */
  oadvlptr = &advrrms[room];
  drop_article_words();
  drop_filler_words();

  /* the texts of this module */
  setmbk(vmb);
  if (room != -1) {
    if (check_can_cast_spell()) {
      if (margc == 2) {
        prfmsg(METARE);
        send_to_room(room);
        advptr->exp += (advptr->wizard_rank + 35);
        for (i = 0; i < 602; i++) {
          /* a monster of this name is here */
          if ((crpsptr = find_monster_here(namelist[i].name)) != NULL) {
            crpsptr->hitpts -= a * advptr->wizard_rank;
            prfmsg(METHIT, crpsptr->name);
            send_to_room(room);
            /* the monster is dead */
            if (crpsptr->hitpts <= 0) {
              prfmsg(ISKIL, crpsptr->name);
              send_to_room(room);
              crpsptr->hitpts = crpsptr->hitmax;
              award_monster_experience();
              if (advlptr->nlloots < 15) {
                put_room_item(oadvlptr, &loots[92]);
              }
              remove_current_room_monster(crpno);
              put_monster_back_in_game();
              if (oadvlptr->nlcrps == 0) {
                show_room_again(advptr->advrroom, advptr);
              }
              break;
            }
          }
        }
      } else {
        prfmsg(SPFAILS);
        outprf(usrnum);
      }
    }
  }
}

/*
5:5BF8  The text of the spell book, a help text for the spells: the
help state (help_state) is set to 1, the heading SPELLBK1 is shown with the
player's name (+0x1E), then SPELLBK2.  A player of class 3 and one of
class 4 get a text for their class: PLYRSP0 plus the skill rank (priest_rank)
for class 3, and PLYRSP0 plus 14 plus the skill rank (wizard_rank) for class
4.  The closing text is SPELLBK3.
*/
/* Display the spell book text. */
void show_spell_book_text(void) {
  int msg;  /* the first message of the book        */
  int msg2; /* the first class text, PLYRSP0        */

  advptr->help_state = 1;
  msg = SPELLBK1;
  prfmsg(msg, advptr->secnam);
  prfmsg(msg + 1);
  msg2 = PLYRSP0;
  if (advptr->class == 3) {
    prfmsg(msg2 + advptr->priest_rank);
  }
  if (advptr->class == 4) {
    prfmsg(advptr->wizard_rank + msg2 + 14);
  }
  prfmsg(msg + 2);
  outprf(usrnum);
}

/*
5:5CBC  The spell-casting command: "cast WORD".  The player types
"cast" and the spell word; the word picks one of the spells of the
priest, wizard and mixed classes.  A command with no word is answered
with CSTWHT (the text is only built, never sent: (sic) there is no
outprf).  A class other than 3, 4 and 7 without the sysop key gets
WROCLAS; a player stunned (stuntmr) gets OUTOFIT, a sleeping one (sleeptmr)
gets SLEEP and one with quick actions still counted (qikkie) gets
UNESECM.  The spells are tried in the order of the spell table, each by
its word.  The priest spells (heal to raisedead) are refused to class 4
(NOPRI) and need the skill rank (priest_rank) shown below (NOENSKI when it is
too low); the wizard spells (missile to lightning) are refused to
classes 3 and 7 (NOWIZ) and need the rank (wizard_rank).  Spell points
(spts) must pay the cost (NPOWER otherwise); a cast takes the cost,
adds to the age counter (agectr) and counts one quick action (qikkie).
Costs and age added, by word: heal 1 or 5 / 5; wounds 2 / 5; hammer 3 /
10; light 4 / 10; protect 5 / 15; stun 6 / 15; cure 7 / 25; slash 8 / 25;
cpoison 9 / 50; flesh 10 / 50; harm 15 / 50 (sic: it casts megaheal);
megaheal 15 / 50; restore 20 / 100; raisedead 30 / 200; missile the rank /
5; infra 2 / 5; shield 3 / 10; knock 4 / 20; fireball 5 / 20; fear 8 / 50;
lightning 9 / 100.  Any other word goes on to cast_wizard_high_spell.
*/
/* Handle the cast spell command. */
void cast_spell_command(void) {
  setmbk(vmb);
  if (margc == 1) {
    /* no spell word */
    prfmsg(CSTWHT);
  }
  if (advptr->class != 3 && advptr->class != 4 && advptr->class != 7 &&
      !haskey(syskey)) {
    prfmsg(WROCLAS);
    outprf(usrnum);
    return;
  } else if (advptr->stuntmr > 0) {
    prfmsg(OUTOFIT);
    outprf(usrnum);
    return;
  } else if (advptr->sleeptmr > 0) {
    prfmsg(SLEEP);
    outprf(usrnum);
    return;
  } else if (advptr->qikkie > 0) {
    prfmsg(UNESECM);
    outprf(usrnum);
    return;
  } else if (margc >= 2 && sameas(margv[1], "heal")) {
    /* "heal": not for class 4; classes 3 and 7 pay the points */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 1 && advptr->class == 3) {
      prfmsg(NPOWER);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 5 && advptr->class == 7) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_cure_light_wounds();
      if (advptr->class == 3) {
        advptr->spts--;
      }
      if (advptr->class == 7) {
        advptr->spts -= 5;
      }
      advptr->agectr += 5;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "wounds")) {
    /* "wounds": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 2) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 2) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_cause_light_wounds();
      advptr->spts -= 2;
      advptr->agectr += 5;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "hammer")) {
    /* "hammer": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 3) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 3) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_spiritual_hammer();
      advptr->spts -= 3;
      advptr->agectr += 10;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "light")) {
    /* "light": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 4) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 4) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_light();
      advptr->spts -= 4;
      advptr->agectr += 10;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "protect")) {
    /* "protect": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 5) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 5) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_protect();
      advptr->spts -= 5;
      advptr->agectr += 15;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "stun")) {
    /* "stun": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 6) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 6) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_stun();
      advptr->spts -= 6;
      advptr->agectr += 15;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "cure")) {
    /* "cure": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 7) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 7) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_cure();
      advptr->spts -= 7;
      advptr->agectr += 25;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "slash")) {
    /* "slash": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 8) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 8) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_slash();
      advptr->spts -= 8;
      advptr->agectr += 25;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "cpoison")) {
    /* "cpoison": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 9) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 9) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_cure_poison();
      advptr->spts -= 9;
      advptr->agectr += 50;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "flesh")) {
    /* "flesh": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 10) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 10) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_stone_to_flesh();
      advptr->spts -= 10;
      advptr->agectr += 50;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "harm")) {
    /* "harm": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 12) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 15) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_megaheal();
      advptr->spts -= 15;
      advptr->agectr += 50;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "megaheal")) {
    /* "megaheal": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 11) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 15) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_megaheal();
      advptr->spts -= 15;
      advptr->agectr += 50;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "restore")) {
    /* "restore": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 13) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 20) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_restoration();
      advptr->spts -= 20;
      advptr->agectr += 100;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "raisedead")) {
    /* "raisedead": priest spell, rank priest_rank, not for 4 or 7 */
    if (advptr->class == 4 || advptr->class == 7) {
      prfmsg(NOPRI);
      outprf(usrnum);
    } else if (advptr->priest_rank < 14) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 30) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_raise_dead();
      advptr->spts -= 30;
      advptr->agectr += 200;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "missile")) {
    /* "missile": wizard spell, rank wizard_rank, not for 3 or 7 */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->wizard_rank < 1) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < advptr->wizard_rank) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_missile();
      advptr->spts -= advptr->wizard_rank;
      advptr->agectr += 5;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "infra")) {
    /* "infra": wizard spell, rank wizard_rank, not for 3 or 7 */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->wizard_rank < 2) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 2) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_infravision();
      advptr->spts -= 2;
      advptr->agectr += 5;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "shield")) {
    /* "shield": wizard spell, rank wizard_rank, not for 3 or 7 */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->wizard_rank < 3) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 3) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_shield();
      advptr->spts -= 3;
      advptr->agectr += 10;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "knock")) {
    /* "knock": wizard spell, rank wizard_rank, not for 3 or 7 */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->wizard_rank < 4) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 4) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_knock();
      advptr->spts -= 4;
      advptr->agectr += 20;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "fireball")) {
    /* "fireball": wizard spell, rank wizard_rank, not for 3 or 7 */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->wizard_rank < 5) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 5) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_fireball();
      advptr->spts -= 5;
      advptr->agectr += 20;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "fear")) {
    /* "fear": wizard spell, rank wizard_rank, not for 3 or 7 */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->wizard_rank < 8) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 8) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_fear();
      advptr->spts -= 8;
      advptr->agectr += 50;
      advptr->qikkie++;
    }
  } else if (margc >= 2 && sameas(margv[1], "lightning")) {
    /* "lightning": wizard spell, rank wizard_rank, not for 3 or 7 */
    if (advptr->class == 3 || advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->wizard_rank < 9) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* too few spell points (spts) */
    else if (advptr->spts < 9) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      /* cast it, pay the points, age the caster */
      spell_lightning();
      advptr->spts -= 9;
      advptr->agectr += 100;
      advptr->qikkie++;
    }
  } else {
    /* any other word: the spells of the higher levels */
    cast_wizard_high_spell();
  }
}

/*
5:6B12  The higher spells of the cast command, reached from 5:5CBC when
the spell word is none of the earlier ones.  The word picks one of seven
spells: ffall (featherfall), earthquake, teleport, icestorm, snowball,
firestorm and meteor.  All seven are wizard spells: a player of class 3
or 7 gets NOWIZ; the wizard rank (wizard_rank) must reach the level shown
below (NOENSKI otherwise) and the spell points (spts) must pay the cost
(NPOWER otherwise).  A cast takes the cost, adds to the age counter
(agectr) and counts one quick action (qikkie).  Level / cost / age added,
by word: ffall 6 / 6 / 100; earthquake 12 / 15 / 200; teleport 10 / 10 /
200; icestorm 11 / 15 / 200; snowball 7 / 7 / 200; firestorm 13 / 20 /
500; meteor 14 / 30 / 500.  Any other word gets ATTPFLS.
*/
/* Resolve a high-level wizard spell. */
STATIC void cast_wizard_high_spell(void) {
  /* the word "ffall" */
  if (margc >= 2 && sameas(margv[1], "ffall")) {
    /* classes 3 and 7 are refused */
    if (advptr->class == 3 || advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
      return;
    }
    /* the wizard rank must reach 6 */
    else if (advptr->wizard_rank < 6) {
      prfmsg(NOENSKI);
      outprf(usrnum);
      return;
    }
    /* the spell points must pay 6 */
    else if (advptr->spts < 6) {
      prfmsg(NPOWER);
      outprf(usrnum);
      return;
    } else {
      spell_featherfall();
      advptr->spts -= 6;
      advptr->agectr += 100;
      advptr->qikkie++;
    }
  }
  /* the word "earthquake" */
  else if (margc >= 2 && sameas(margv[1], "earthquake")) {
    /* classes 3 and 7 are refused */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    }
    /* the wizard rank must reach 12 */
    else if (advptr->wizard_rank < 12) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* the spell points must pay 15 */
    else if (advptr->spts < 15) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      spell_earthquake();
      advptr->spts -= 15;
      advptr->agectr += 200;
      advptr->qikkie++;
    }
  }
  /* the word "teleport" */
  else if (margc >= 2 && sameas(margv[1], "teleport")) {
    /* classes 3 and 7 are refused */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    }
    /* the wizard rank must reach 10 */
    else if (advptr->wizard_rank < 10) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* the spell points must pay 10 */
    else if (advptr->spts < 10) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      spell_teleport();
      advptr->spts -= 10;
      advptr->agectr += 200;
      advptr->qikkie++;
    }
  }
  /* the word "icestorm" */
  else if (margc >= 2 && sameas(margv[1], "icestorm")) {
    /* classes 3 and 7 are refused */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    }
    /* the wizard rank must reach 11 */
    else if (advptr->wizard_rank < 11) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* the spell points must pay 15 */
    else if (advptr->spts < 15) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      spell_ice_storm();
      advptr->spts -= 15;
      advptr->agectr += 200;
      advptr->qikkie++;
    }
  }
  /* the word "snowball" */
  else if (margc >= 2 && sameas(margv[1], "snowball")) {
    /* classes 3 and 7 are refused */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    }
    /* the wizard rank must reach 7 */
    else if (advptr->wizard_rank < 7) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* the spell points must pay 7 */
    else if (advptr->spts < 7) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      spell_snowball();
      advptr->spts -= 7;
      advptr->agectr += 200;
      advptr->qikkie++;
    }
  }
  /* the word "firestorm" */
  else if (margc >= 2 && sameas(margv[1], "firestorm")) {
    /* classes 3 and 7 are refused */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    }
    /* the wizard rank must reach 13 */
    else if (advptr->wizard_rank < 13) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* the spell points must pay 20 */
    else if (advptr->spts < 20) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      spell_firestorm();
      advptr->spts -= 20;
      advptr->agectr += 500;
      advptr->qikkie++;
    }
  }
  /* the word "meteor" */
  else if (margc >= 2 && sameas(margv[1], "meteor")) {
    /* classes 3 and 7 are refused */
    if (advptr->class == 3) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    } else if (advptr->class == 7) {
      prfmsg(NOWIZ);
      outprf(usrnum);
    }
    /* the wizard rank must reach 14 */
    else if (advptr->wizard_rank < 14) {
      prfmsg(NOENSKI);
      outprf(usrnum);
    }
    /* the spell points must pay 30 */
    else if (advptr->spts < 30) {
      prfmsg(NPOWER);
      outprf(usrnum);
    } else {
      spell_meteor();
      advptr->spts -= 30;
      advptr->agectr += 500;
      advptr->qikkie++;
    }
  } else {
    /* not a spell word of any level */
    prfmsg(ATTPFLS);
    outprf(usrnum);
    advptr->qikkie++;
  }
}

/*
5:6FBF Adds experience for a cast spell (nothing calls it): the
skill rank times 50 is added to a long total of the record. A player of class 3
or 7 uses the skill rank (priest_rank) and the total at priest_exp; any other
class uses the rank (wizard_rank) and the total at wizard_exp.
*/
/* Accumulate the contribution to the skill rank. */
STATIC void add_rank_total(void) {
  if (advptr->class == 3 || advptr->class == 7) {
    /* the total at priest_exp grows by 50 for each rank of priest_rank
     */
    advptr->priest_exp += advptr->priest_rank * 50;
  } else {
    /* the total at wizard_exp grows by 50 for each rank of wizard_rank
     */
    advptr->wizard_exp += advptr->wizard_rank * 50;
  }
}

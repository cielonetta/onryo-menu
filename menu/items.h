/* Every row of every page. No pointers here: constants are linked without the game's base. */
#pragma once
#include <stdint.h>

#define TABLE __attribute__((section(".table"))) /* the second place for constants */

enum { P_MAIN, P_PLAYER, P_TELEPORT, P_WORLD, P_INFO, P_PERKS,
       P_COMBAT, P_WEAPONS, P_BOW, P_STEALTH, P_SURVIVAL, P_WOLF, P_EXPLORE, P_QUESTS, P_ITEMS, P_GEAR,
       P_SPAWN, P_FOES, P_BOSSES, P_CAST, P_LEGENDS, P_BEASTS, P_BODY,
       P_LIST, /* its rows are the game's own gear, see gear() */
       P_SETS, /* its rows are the sections of sets.h */
       P_TASKS /* its rows are the game's own quests, see quests() */, PAGES };

enum { A_PAGE, A_COLOUR, A_CLOSE, A_TOGGLE, A_SIZE, A_SAVE, A_GO, A_BACK, A_HOUR, A_INFO, A_PERK,
       A_ALL, A_RESTORE, A_FLY_SPEED, A_QUEST, A_UNLOCK, A_GIVE_BACK, A_LIST, A_KIND, A_POINTS, A_GIVE, A_SPAWN, A_BODY,
       A_SURE, /* from here on permanent: X must be pressed twice */
       A_STEPS = A_SURE, A_MAP, A_SKILLS, A_GEAR };

/* Switches, in state_t.on */
enum { T_GOD, T_SPIRIT, T_ONE_HIT, T_FREEZE, T_NO_CLIP, T_AMMO, T_DYES, TOGGLES };

enum { I_HEALTH, I_SPIRIT, I_X, I_Y, I_Z, I_TIME, I_LOCKED, I_OPEN, I_DONE };

typedef struct {
  char name[24];
  uint8_t page, action;
  uint16_t arg; /* page, switch, info line, or perk number in dump/perks.txt */
} item_t;

/* Item kinds from..to, how many: 0 fills up, 1 is 20, 10 is 1000. */
#define GIVE(from, to, n) ((from) | (to) << 6 | (n) << 12)

#include "spawn.h"

/* Rows of one page are next to each other, perks in the first 160 rows. */
static const item_t items[] TABLE = {
    {"Player", P_MAIN, A_PAGE, P_PLAYER},
    {"Teleport", P_MAIN, A_PAGE, P_TELEPORT},
    {"World", P_MAIN, A_PAGE, P_WORLD},
    {"Perks", P_MAIN, A_PAGE, P_PERKS},
    {"Info", P_MAIN, A_PAGE, P_INFO},
    {"Quests", P_MAIN, A_PAGE, P_QUESTS},
    {"Skills and items", P_MAIN, A_PAGE, P_ITEMS},
    {"Gear", P_MAIN, A_PAGE, P_GEAR},
    {"Spawn enemies", P_MAIN, A_PAGE, P_SPAWN},
    {"Play as", P_MAIN, A_PAGE, P_BODY},
    {"Menu colour", P_MAIN, A_COLOUR, 0},
    {"Close menu", P_MAIN, A_CLOSE, 0},

    {"God mode", P_PLAYER, A_TOGGLE, T_GOD},
    {"Endless spirit", P_PLAYER, A_TOGGLE, T_SPIRIT},
    {"One-hit kills", P_PLAYER, A_TOGGLE, T_ONE_HIT},
    {"Player size", P_PLAYER, A_SIZE, 0},
    {"No clip", P_PLAYER, A_TOGGLE, T_NO_CLIP},
    {"No clip speed", P_PLAYER, A_FLY_SPEED, 0},

    {"Save this spot", P_TELEPORT, A_SAVE, 0},
    {"Go to saved spot", P_TELEPORT, A_GO, 0},
    {"Undo last teleport", P_TELEPORT, A_BACK, 0},

    {"Time of day", P_WORLD, A_HOUR, 0},
    {"Freeze time of day", P_WORLD, A_TOGGLE, T_FREEZE},
    {"Reveal whole map", P_WORLD, A_MAP, 0},

    {"Health", P_INFO, A_INFO, I_HEALTH},
    {"Spirit", P_INFO, A_INFO, I_SPIRIT},
    {"Position X", P_INFO, A_INFO, I_X},
    {"Position Y", P_INFO, A_INFO, I_Y},
    {"Position Z", P_INFO, A_INFO, I_Z},
    {"Time of day", P_INFO, A_INFO, I_TIME},
    {"Quest steps locked", P_INFO, A_INFO, I_LOCKED},
    {"Quest steps open", P_INFO, A_INFO, I_OPEN},
    {"Quest steps finished", P_INFO, A_INFO, I_DONE},

    {"Combat", P_PERKS, A_PAGE, P_COMBAT},
    {"Weapons", P_PERKS, A_PAGE, P_WEAPONS},
    {"Bow", P_PERKS, A_PAGE, P_BOW},
    {"Stealth", P_PERKS, A_PAGE, P_STEALTH},
    {"Survival", P_PERKS, A_PAGE, P_SURVIVAL},
    {"Wolf", P_PERKS, A_PAGE, P_WOLF},
    {"Exploring", P_PERKS, A_PAGE, P_EXPLORE},
    {"Turn on all of these", P_PERKS, A_ALL, 0},
    {"Restore my perks", P_PERKS, A_RESTORE, 0},

    {"Perfect parry", P_COMBAT, A_PERK, 76},
    {"Perfect dodge", P_COMBAT, A_PERK, 77},
    {"Rising tempo", P_COMBAT, A_PERK, 83},
    {"Charging bull", P_COMBAT, A_PERK, 87},
    {"Descending talons", P_COMBAT, A_PERK, 88},
    {"Perfect defense", P_COMBAT, A_PERK, 90},
    {"Yellow glint disarm", P_COMBAT, A_PERK, 91},
    {"Yellow glint training", P_COMBAT, A_PERK, 96},
    {"All swap attacks", P_COMBAT, A_PERK, 162},
    {"Fast swap attacks", P_COMBAT, A_PERK, 163},
    {"Spirit attack upgrade", P_COMBAT, A_PERK, 225},
    {"Super armor", P_COMBAT, A_PERK, 230},
    {"Super parry", P_COMBAT, A_PERK, 241},
    {"Burning strikes", P_COMBAT, A_PERK, 392},

    {"Dual katana stance", P_WEAPONS, A_PERK, 102},
    {"Spear stance", P_WEAPONS, A_PERK, 103},
    {"Kusarigama stance", P_WEAPONS, A_PERK, 104},
    {"Odachi stance", P_WEAPONS, A_PERK, 105},
    {"Katana combo", P_WEAPONS, A_PERK, 113},
    {"Katana finisher", P_WEAPONS, A_PERK, 114},
    {"Katana boost 1", P_WEAPONS, A_PERK, 115},
    {"Katana boost 2", P_WEAPONS, A_PERK, 116},
    {"Dual katana combo", P_WEAPONS, A_PERK, 122},
    {"Dual katana boost 1", P_WEAPONS, A_PERK, 125},
    {"Dual katana boost 2", P_WEAPONS, A_PERK, 126},
    {"Spear combo", P_WEAPONS, A_PERK, 132},
    {"Spear boost 1", P_WEAPONS, A_PERK, 134},
    {"Spear boost 2", P_WEAPONS, A_PERK, 135},
    {"Kusarigama combo", P_WEAPONS, A_PERK, 142},
    {"Kusarigama boost 1", P_WEAPONS, A_PERK, 144},
    {"Kusarigama boost 2", P_WEAPONS, A_PERK, 145},
    {"Odachi combo", P_WEAPONS, A_PERK, 148},
    {"Odachi boost 1", P_WEAPONS, A_PERK, 153},
    {"Odachi boost 2", P_WEAPONS, A_PERK, 154},

    {"Arrows stagger", P_BOW, A_PERK, 171},
    {"Headshot damage", P_BOW, A_PERK, 172},
    {"Headshot spirit", P_BOW, A_PERK, 173},
    {"Headshot ammo refund", P_BOW, A_PERK, 174},
    {"Silent arrows", P_BOW, A_PERK, 175},
    {"Concentration", P_BOW, A_PERK, 176},
    {"Multishot", P_BOW, A_PERK, 178},
    {"Quickfire", P_BOW, A_PERK, 179},
    {"Iron grip", P_BOW, A_PERK, 180},

    {"Silent assassination", P_STEALTH, A_PERK, 192},
    {"Silent walking", P_STEALTH, A_PERK, 193},
    {"Silent running", P_STEALTH, A_PERK, 194},
    {"Chain kill", P_STEALTH, A_PERK, 195},
    {"Better chain kill", P_STEALTH, A_PERK, 196},
    {"Assassinate brutes", P_STEALTH, A_PERK, 197},
    {"Kusarigama kill", P_STEALTH, A_PERK, 198},
    {"Grass assassination", P_STEALTH, A_PERK, 238},

    {"Health regen", P_SURVIVAL, A_PERK, 214},
    {"Regen in combat", P_SURVIVAL, A_PERK, 215},
    {"Melee lifesteal", P_SURVIVAL, A_PERK, 218},
    {"Heal on parry", P_SURVIVAL, A_PERK, 220},
    {"Cheat death", P_SURVIVAL, A_PERK, 246},
    {"No fall damage", P_SURVIVAL, A_PERK, 260},
    {"Heal on lethal hit", P_SURVIVAL, A_PERK, 272},

    {"Follow-up kill", P_WOLF, A_PERK, 407},
    {"Joins assassinations", P_WOLF, A_PERK, 409},
    {"Joins standoffs", P_WOLF, A_PERK, 411},
    {"Fights after rescue", P_WOLF, A_PERK, 414},
    {"Rescue gives spirit", P_WOLF, A_PERK, 417},
    {"Always appears", P_WOLF, A_PERK, 419},
    {"Summon wolf", P_WOLF, A_PERK, 421},
    {"Joins fights", P_WOLF, A_PERK, 423},

    {"Auto-pick flowers", P_EXPLORE, A_PERK, 249},
    {"Detect Ainu artifacts", P_EXPLORE, A_PERK, 250},
    {"Detect skill statues", P_EXPLORE, A_PERK, 251},
    {"More plants", P_EXPLORE, A_PERK, 262},
    {"More minerals", P_EXPLORE, A_PERK, 263},
    {"More from hunting", P_EXPLORE, A_PERK, 264},
    {"Luck", P_EXPLORE, A_PERK, 265},

    {"Main story", P_QUESTS, A_KIND, 1},
    {"Side tales", P_QUESTS, A_KIND, 2},
    {"Bounties", P_QUESTS, A_KIND, 3},
    {"Camps and villages", P_QUESTS, A_KIND, 4},
    {"Activities", P_QUESTS, A_KIND, 5},
    {"Collections and other", P_QUESTS, A_KIND, 6},
    {"Running quest", P_QUESTS, A_QUEST, 0},
    {"Finish its open steps", P_QUESTS, A_STEPS, 0},

    {"Upgrade points +5", P_ITEMS, A_POINTS, 5},
    {"Unlock all skills", P_ITEMS, A_SKILLS, 0},
    {"Upgrade all gear", P_ITEMS, A_GEAR, 0},
    {"Fill materials", P_ITEMS, A_GIVE, GIVE(27, 35, 0)},
    {"Money +1000", P_ITEMS, A_GIVE, GIVE(38, 38, 10)},
    {"Flowers +20", P_ITEMS, A_GIVE, GIVE(36, 36, 1)},
    {"Endless ammo", P_ITEMS, A_TOGGLE, T_AMMO},

    {"Unlock all gear", P_GEAR, A_UNLOCK, 0},
    {"Armor sets and more", P_GEAR, A_PAGE, P_SETS},
    {"Unlock all dyes", P_GEAR, A_TOGGLE, T_DYES},
    {"Take unlocks back", P_GEAR, A_GIVE_BACK, 0},

    {"Enemies", P_SPAWN, A_PAGE, P_FOES},
    {"Bosses", P_SPAWN, A_PAGE, P_BOSSES},
    {"Senseis and story", P_SPAWN, A_PAGE, P_CAST},
    {"Legends monsters", P_SPAWN, A_PAGE, P_LEGENDS},
    {"Animals", P_SPAWN, A_PAGE, P_BEASTS},

    SPAWN_ROWS

    {"Atsu", P_BODY, A_BODY, 0},
    {"Jin Sakai", P_BODY, A_BODY, 1},
    {"Oyuki", P_BODY, A_BODY, 2},
    {"Nagato", P_BODY, A_BODY, 3},
    {"Jubei", P_BODY, A_BODY, 4},
    {"Young Atsu", P_BODY, A_BODY, 5},

    {"", P_LIST, A_LIST, 0},
    {"", P_SETS, A_LIST, 0},
    {"", P_TASKS, A_LIST, 0},
};
#define ITEMS (sizeof(items) / sizeof(items[0]))

static const char page_name[PAGES][12] = {"",       "Player",  "Teleport", "World",    "Info", "Perks",
                                          "Combat", "Weapons", "Bow",      "Stealth",  "Survival", "Wolf",
                                          "Exploring", "Quests", "Items", "Gear",
                                          "Spawn", "Enemies", "Bosses", "Characters", "Legends", "Animals", "Play as", "Gear",
                                          "Armor sets", "Quest list"};
/* The sections after the armor sets. */
static const char sect_text[] = "PlayStation sets\0Headbands\0Helmets\0Hats\0Onryo masks\0Masks\0Charms\0Weapons and other";

/* The A_KIND list for each of the game's kinds of quest. 0x26 is the online mode. */
static const uint8_t kind_list[] = {1, 2, 2, 2, 3, 2, 2, 4, 4, 4, 4, 3, 3, 5, 5, 5, 6, 6, 5, 5,
                                    5, 5, 6, 6, 6, 6, 6, 5, 6, 6, 4, 6, 6, 5, 6, 6, 6, 6, 0};

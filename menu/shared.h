/* Layout shared by the loader, the injected hooks and the offline test.
   Every offset is relative to the eboot base of PPSA26344 02.002.000. */
#pragma once
#include <stdint.h>
#include "sets.h"
#define SECTIONS (ARMORS + 8) /* and those of sect_text in items.h */

#define OFF_CAVE      0x17e8d10 /* zero padding after the game's code */
#define CAVE_SIZE     0x32f0
/* A second place for code: a function of the game that nothing calls or points to (0x36d600, checked with
   the index and a search for its address in the whole dump and in the running game). The loader compares it before writing. */
#define OFF_FAR       0x36d600
#define FAR_SIZE      0x1e4a
#define FAR_HASH      0x4a08ac4455f7d112ull /* FNV-1a, 64 bits, of the game's own bytes */
#define OFF_CONST     0x1e7c100 /* zero padding after the import slots, read-only for the game */
#define CONST_SIZE    0x3f00
/* Zero padding between two read-only parts of the file. The code and a search of the dump show no pointer to it. */
#define OFF_TABLE     0x2029400
#define TABLE_SIZE    0x2c00
#define OFF_STATE     0x717f000 /* zero padding after the game's variables, which end at 0x717d608 */
#define OFF_SLOT_PAD  0x1e7a0f8 /* import slot: scePadReadState */
#define OFF_SLOT_FLIP 0x1e7a680 /* import slot: sceAgcDcbSetFlip */
#define OFF_SLOT_HEALTH 0x1cdc938 /* player class table: set current health */
#define OFF_SET_HEALTH  0xe23030  /* what that slot holds */
#define OFF_SLOT_ENEMY  0x1d15a18 /* enemy (STEP) class table: set current health */
#define OFF_SET_ENEMY   0x14b2ad0 /* what that slot holds */
/* The game updates characters through a second table, for the part of the object at +0x610.
   The copy of this function in the main table (0x1cdc8d0) is not used. */
#define OFF_SLOT_TICK   0x1cdc9e8
#define OFF_TICK        0xe24dc0  /* what that slot holds */
#define UPDATE_PART     0x610
#define HOOKS 5
#define OFF_RENDERER  0x5093580
#define OFF_PLAYER    0x53c4308 /* pointer to the player character */
#define PLAYER_MAX_HEALTH 0x1814 /* float */
#define PLAYER_HEALTH     0x1818 /* float */

#define PLAYER_FLAGS      0xee8
#define PLAYER_SPIRIT     0x33bc /* float; the maximum is 2 + the two bonuses */
#define PLAYER_SPIRIT_BONUS1 0x38e0
#define PLAYER_SPIRIT_BONUS2 0x38a0
#define PLAYER_PERKS      0x31ce /* one byte per perk */
#define OBJ_PARENT   0x40
#define OBJ_ATTACHED 0xe4  /* byte, 1 while riding or attached to the parent */
#define OBJ_SCALE    0xf0  /* vec4 */
#define OBJ_POSITION 0x110 /* vec4 */
#define CAST_LISTS   0x110 /* hash table of the cast list: how many lists, then the lists: key, entry, hash, next */
#define CAST_SITE    0x20  /* in an entry: the place that makes the character */
#define ROLE_STEP    0x88  /* in a role: its character */
#define PLAYER_BODY  0x2fb0 /* the body that replaces the usual one, 0 for none. A new player object starts with 0 */
#define PLAYER_FACE_LOOK   0x738  /* key of an animation */
#define PLAYER_FACE_FLOAT  0x2f30
#define PLAYER_GADGETS     0x788  /* what holds the player's weapons */
#define PLAYER_STANCE      0x3008 /* int, the one in use */
#define PLAYER_STANCE_NEXT 0x3010 /* int, the one the next weapon draw uses */
#define PLAYER_STANCE_ASK  0x3014 /* int, waits until the player can change, -1 for none */
#define SAVE_STANCE        0xf10  /* int, story mode: PLAYER_STANCE_NEXT for the next load */
#define PERK_STONE         109    /* the first of Jin's four stances */
#define SIDE_ENEMY   1     /* fights the player's side, 0 */
#define PLAYER_NO_FALL   0xc38  /* counter, the character does not fall while it is above 0 */
#define PLAYER_NO_GROUND 0x680  /* counter, the same for following the ground */
#define PLAYER_ITEM_MAX  0x3040 /* one int per item kind */
#define SAVE_ITEMS       0xa68  /* one int per item kind, story mode */
#define VIEW_FORWARD 0xe0  /* vec4, the axis the camera looks along; its sign is not known */
#define VIEW_POSITION 0x110

/* The quest graph. A quest (group) has steps (tasks); skills and gear upgrades are steps too. */
#define GRAPH_READY   0xe8  /* int, events are accepted from 2 */
#define GRAPH_EVENTS  0x250
#define GROUP_NESTED  0x8   /* byte, 1 for a part of another group */
#define GROUP_RECORD  0xa   /* int16, index into the state table */
#define GROUP_FIRST   0x3e  /* int16, first step */
#define GROUP_END     0x40
#define TASK_RUNNING  0xa8  /* pointer, set while the quest is loaded */
#define UPGRADE_INFO  0x30  /* pointer in the upgrade object; +0xb8 cost, +0xbc kind of points */
#define UPGRADE_COST  0x114
#define UPGRADE_CHOICE 0x118
#define UPGRADE_BOUGHT 0x11c
#define UPGRADE_AVAILABLE 0x1a8 /* questions in its class table */
#define UPGRADE_MATERIALS 0x1b0
#define UPGRADE_CAN_BUY   0x1b8
/* Gear. The game keeps a table of all gear and a few lists of what has been given. */
#define GEAR_RECORD  0x28   /* bytes per record: +0 definition, +0x20 byte, 1 while the player has it */
#define GEAR_ENABLED 0xb8   /* one byte per slot, 1 when the slot is in use */
#define GEAR_SLOTS   28
#define GEAR_ID      0x18   /* in the definition */
#define GEAR_WORLD   0x3b   /* signed byte, -1 for every world */
#define GEAR_FITS    0x58   /* one bit per slot */
#define GEAR_TITLE   0x60   /* text number */
#define GEAR_LOOKS   0x90   /* pointer to a pointer to the looks (dyes) of this gear, both can be 0 */
#define LOOKS_LIST   0x60   /* in there: pointers to pointers to a look, then the count at +8 */
#define LOOK_ID      0x50
#define GEAR_WORN    0xf    /* slots: 8 armor, 1 hat, 2 and 4 mask */
#define DYE_OURS     0x10000 /* added to the use count of a dye that the menu unlocked */
#define PLAYER_GEAR  0x3c20 /* pointer to the player's own list (GEAR_MOD); its +0x50 is 1 while the game uses it */
#define PLAYER_GEAR_READY 0x3c11
#define GEAR_LIST_TAG 0x44  /* in that list: int, 0x73 from the game and never read (0xe1f7ad) */
#define TAG_SEEN     0x6f000073 /* what the menu puts there, so that a new list is noticed */
#define GEAR_OBJECTS 0x8    /* in a record: pointer to the loaded objects, then the count */
#define PIECE_OWNER  0xf8   /* in such an object */
#define PIECE_SLOT   0x100  /* int, -1 when it is not worn */
#define PIECE_LOOK   0x1a0
#define PIECE_TIER   0x1a8
#define KEEP_TRIES   40     /* every 8 updates */
#define GEAR_MAX     512    /* the game has 494 */
#define EVENT_COMPLETE 0
#define QUEST_MAX    2400   /* the game has 2358 groups of steps */
#define QUEST_LISTS  7
#define QUEST_RESET  0x10000
#define QUEST_TALE   0x11b9af100ae4d09e /* title of quests that were never finished */
#define GROUP_LAST   0x3c   /* the group is finished when this step is */
#define GROUP_TITLE  0x60
#define GROUP_KIND   0x70
#define STEP_AREA    0x8a   /* bit number in GRAPH_AREAS, 0xff for every area */
#define GRAPH_AREAS  0x24c
#define GRAPH_PLACES 0x1f8  /* hash table of map places: count, then a pointer to the lists */
#define PLACE_OBJECT 0x8    /* in an entry of a list */
#define PLACE_NEXT   0x18
#define PLACE_KNOWN  0x270  /* bits, the map shows a place with any of 0x78 */
#define KNOWN_ON_MAP 0x20   /* what the game sets when something is revealed on the map, 0x40 is visited */
#define FOG_REGIONS  0x1c20 /* int, how many */
#define FOG_FIRST    0xe0
#define FOG_SIZE     0xda0
#define SKILL_GEAR   0x120  /* in a skill's definition: gear that the player must have */
#define SKILL_LOCKED 0x111
#define FLAG_IGNORE_DEATH 0x20000
#define FLAG_IGNORE_HERO  0x80000
#define FLAG_INFINITE_HP  0x200000
#define FLAG_INVULNERABLE 0x400000
#define FLAGS_SCENE (FLAG_IGNORE_DEATH | FLAG_INVULNERABLE) /* both are set during a cutscene */
#define TASK_SIZE  0xc8
#define TASK_STATE 0x38 /* int: 0 locked, 1 open, 2 finished */

/* Renderer fields */
#define R_DCB    0xa7e0 /* pointer to the current command buffer */
#define R_RT0    0xe0   /* render target for even buffer indices */
#define R_RT1    0xe58  /* render target for odd buffer indices */
#define RT_BASE_LO 0x2c
#define RT_INFO    0x3c
#define RT_BASE_HI 0x7c
#define RT_ATTRIB3 0xa4
#define RT_DCC     0xa8

/* 3840x2160, 10-bit colour, 64KB_R_X tiles, DCC on: the only mode we can draw in. */
#define EXPECT_INFO    0x10008024
#define EXPECT_ATTRIB3 0x4dc6c000
#define DCC_DISTANCE   0x2008000 /* colour start to DCC start */

#define PAD_R3     0x0004
#define PAD_UP     0x0010
#define PAD_RIGHT  0x0020
#define PAD_DOWN   0x0040
#define PAD_LEFT   0x0080
#define PAD_CIRCLE 0x2000
#define PAD_CROSS  0x4000
#define MENU_HOLD  PAD_R3   /* hold this ... */
#define MENU_PRESS PAD_LEFT /* ... then press this */
/* The game never sees these while the menu is open. */
#define MENU_KEYS (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT | PAD_CIRCLE | PAD_CROSS)

/* The panel is the top-right 1024x768 pixels: 8x6 tiles of 64 KB (128x128 pixels). */
#define TILE       0x10000
#define PANEL_COLS 8
#define PANEL_ROWS 6
#define PANEL_LEFT 22 /* first tile column, of 30 */
#define PANEL_W    (PANEL_COLS * 128)
#define PANEL_H    (PANEL_ROWS * 128)
#define PANEL_SIZE (PANEL_COLS * PANEL_ROWS * TILE)

#define ROWS 12 /* rows that fit on the panel */
#define NORMAL_SIZE 2 /* index of 100% in sizes[] */
#define STATE_MAGIC 0x4f59524eu

enum { SPOT_NONE, SPOT_SAVED, SPOT_DONE, SPOT_FAR, SPOT_BUSY };
enum { NOTE_NONE, NOTE_SURE, NOTE_WAIT, NOTE_DONE, NOTE_BUSY, NOTE_NOTHING };
enum { GEAR_NONE, GEAR_ALL, GEAR_BACK, GEAR_ONE /* + record */, GEAR_SET = 0x10000 /* + section */ };
enum { ASK_NONE, ASK_SAVE, ASK_GO, ASK_BACK };

/* Busy fields first: the first 128 bytes take shorter instructions, and code space is scarce. */
typedef struct {
  uint32_t magic;
  uint32_t visible;
  uint64_t panel;        /* the drawn menu, 0 until it is first opened */
  uint32_t page, row, top; /* row is an index into the page, top the first one shown */
  uint32_t theme, size;    /* size is an index into sizes[] */
  uint32_t on[8];          /* switches, see items.h */
  uint32_t note, note_item; /* text at the right of one row: see NOTE_ */
  uint32_t todo;            /* item to carry out + 1 */
  uint32_t quest;           /* index of the chosen quest + 1, 0 for none */
  int32_t quest_step;       /* -1 or 1: choose another */
  uint32_t flying, speed, clock;
  uint32_t stick;           /* left stick, x and y bytes */
  uint32_t ticks;   /* player updates seen */
  uint64_t player;  /* the player the perks were last applied to */
  uint32_t ask, spot_state;
  uint32_t sized; /* the player is not at the normal size */
  uint32_t ask_hour, hour; /* ask_hour is the wanted hour + 1, 0 for none */
  float clock_rate;        /* the game's own rate while the time of day is frozen */
  uint32_t scene;          /* 1 while a scene or another game mode is in control */
  uint32_t gear_ask;       /* see GEAR_ALL */
  uint32_t gear_count, gear_scan, gear_rows; /* records, how many were looked at, how many are for the story */
  uint32_t gear_wanted, gear_given;
  uint32_t redraw;        /* gear_shown changed */
  uint32_t dyed, dyes;    /* the dyes switch as last applied, and how many dyes the game had then */
  uint32_t sect;          /* the open section of the gear, see sets.h */
  uint32_t list;          /* the open quest list, see kind_list */
  uint32_t quest_ask;     /* group + 1, and QUEST_RESET */
  uint32_t quest_scan, quest_rows[QUEST_LISTS];
  uint64_t orig_pad;
  uint64_t orig_flip;
  uint64_t orig_health;
  uint64_t orig_enemy;
  uint64_t orig_tick;
  uint64_t alloc_direct; /* sceKernelAllocateMainDirectMemory */
  uint64_t map_direct;   /* sceKernelMapDirectMemory */
  uint64_t map_flexible; /* sceKernelMapFlexibleMemory */
  int32_t alloc_error;   /* why there is no panel; the menu then stays closed */
  uint32_t quest_done, quest_steps;
  uint32_t cursor, left, bought; /* the search for upgrades: next step, how many to look at */
  float fly[4];             /* where no clip keeps the player */
  uint32_t blocked; /* health losses that God mode stopped */
  uint32_t prev[4], hide[4]; /* per controller: last buttons, buttons hidden until released */
  uint32_t kills;   /* enemy hits made deadly */
  float spot[4], undo[4];
  uint32_t have_spot, have_undo;
  uint32_t perk_on[5], perk_set[5], perk_had[5]; /* bits by row of items[]: wanted, applied, had before */
  uint32_t perk_live[5];   /* the perk is on in the game right now */
  int32_t info[9];         /* see items.h */
  struct {
    uint32_t row, record; /* both + 1, row with the list number above bit 16 */
    uint32_t has;         /* gear: 0 no, 1 from the game, 2 from the menu. quests: the state.
                             sections: how many the player has, and of how many above bit 16 */
    char name[32];        /* the last byte is always 0 */
  } gear_shown[ROWS];
  uint32_t restore;         /* tries left to put back what the player wore before a load */
  uint16_t kept_slot[GEAR_SLOTS]; /* record + 1 of gear from the menu that is worn in this slot */
  uint8_t kept_look[GEAR_MAX];    /* by record: number + 1 of the dye, if only the menu unlocked it */
  uint64_t quest_table;   /* what the bits below belong to */
  uint32_t pad_calls, flip_calls, drawn;
  uint32_t skipped; /* flips where the menu was open but the screen mode or buffer did not fit */
  uint32_t gear_ok[GEAR_MAX / 32], gear_on[GEAR_MAX / 32], gear_set[GEAR_MAX / 32]; /* bits by record: story gear, wanted, given */
  uint16_t sect_count[SECTIONS], sect_first[SECTIONS]; /* pieces, and the first one's record */
  uint8_t gear_sect[GEAR_MAX]; /* by record */
  uint32_t body;          /* index into body_key, 0 for the usual body */
  uint32_t spawned;
  uint32_t jin;           /* Jin's stances are on, or still have to be put away */
  uint64_t spawn_last;    /* the last one, only for a look from outside. It may be gone */
  uint32_t quest_in[QUEST_MAX / 32];  /* bits by group: a quest with a name */
  uint32_t quest_row[QUEST_MAX / 32]; /* the first group with its name, which has the row */
} state_t;
_Static_assert(sizeof(state_t) <= 0x1000, "state gap");

typedef struct {
  uint32_t *bottom, *top, *up, *down; /* free space is between up and down */
  void *callback, *user;
  uint32_t reserved;
} dcb_t;

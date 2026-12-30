/* Code copied into the game. The game's code pages are execute-only, so hook.ld
   puts constants in a readable gap and rejects writable data: all state is in g_state. */
#include "shared.h"
#include "font.h"
#include "items.h"

/* Defined in hook.ld at their eboot offsets. */
extern state_t g_state __attribute__((visibility("hidden")));
/* Keeps the address in a register. Without this every use is a longer instruction, and space is scarce. */
static inline state_t *state(void) {
  state_t *s = &g_state;
  __asm__("" : "+r"(s));
  return s;
}
extern uint8_t g_renderer[] __attribute__((visibility("hidden")));
extern uint8_t g_player[] __attribute__((visibility("hidden")));
extern uint8_t g_mode[] __attribute__((visibility("hidden")));       /* 0 = story */
extern uint8_t g_clock[] __attribute__((visibility("hidden")));      /* part of the day, 0 to 1 */
extern uint8_t g_clock_rate[] __attribute__((visibility("hidden")));
extern uint8_t g_tasks[] __attribute__((visibility("hidden")));
extern uint8_t g_task_count[] __attribute__((visibility("hidden")));

/* The game's own functions. */
typedef float vec4 __attribute__((vector_size(16)));
void fill_spirit(uint8_t *who, uint64_t cause, uint32_t announce) __attribute__((visibility("hidden")));
void set_position(uint8_t *who, vec4 to) __attribute__((visibility("hidden")));
void set_scale(uint8_t *who, vec4 to) __attribute__((visibility("hidden")));
void set_hour(float hour) __attribute__((visibility("hidden")));
extern uint8_t g_ticks[] __attribute__((visibility("hidden")));      /* 1440 a second */
extern uint8_t g_view[] __attribute__((visibility("hidden")));
extern uint8_t g_save[] __attribute__((visibility("hidden")));
extern uint8_t g_graph[] __attribute__((visibility("hidden")));
extern uint8_t g_steps[] __attribute__((visibility("hidden")));      /* 16 bytes each: object, state */
extern uint8_t g_step_info[] __attribute__((visibility("hidden")));
extern uint8_t g_groups[] __attribute__((visibility("hidden")));
extern uint8_t g_step_count[] __attribute__((visibility("hidden")));
extern uint8_t g_online[] __attribute__((visibility("hidden")));     /* 3 = this console decides */
extern uint8_t t_skill[] __attribute__((visibility("hidden")));      /* class tables */
extern uint8_t t_gear_upgrade[] __attribute__((visibility("hidden")));
uint8_t *add_event(uint8_t *list) __attribute__((visibility("hidden")));
/* Also finishes every step that must come before it. It does nothing for a step of another mode. */
void set_step(uint8_t *graph, uint64_t info, int32_t state, int32_t from, uint32_t quiet)
    __attribute__((visibility("hidden")));
void replay(uint8_t *graph, uint8_t *group) __attribute__((visibility("hidden"))); /* open it again */
extern uint8_t g_fog[] __attribute__((visibility("hidden")));
void fill_fog(uint8_t *region, uint32_t fog) __attribute__((visibility("hidden"))); /* 255 hides everything */
uint8_t can_discover(uint8_t *place) __attribute__((visibility("hidden")));
void discover(uint8_t *place, uint32_t known, uint32_t quiet, uint64_t cause) __attribute__((visibility("hidden")));
void finish_task(uint8_t *task, uint32_t force) __attribute__((visibility("hidden")));
void buy_free(uint8_t *up, int32_t choice) __attribute__((visibility("hidden")));
int32_t points_now(uint8_t *save, int32_t kind) __attribute__((visibility("hidden")));
void add_points(uint8_t *save, int32_t kind, int32_t n, uint32_t quiet, uint64_t cause)
    __attribute__((visibility("hidden")));
void add_item(uint8_t *who, int32_t kind, int32_t n, uint64_t cause, uint32_t a, uint32_t overflow,
              uint64_t b, uint64_t c) __attribute__((visibility("hidden")));
extern uint8_t g_gear[] __attribute__((visibility("hidden")));
extern uint8_t t_gear_mod[] __attribute__((visibility("hidden")));
extern uint8_t g_world[] __attribute__((visibility("hidden")));
void acquire_gear(uint8_t *list, uint64_t id, int32_t v, uint32_t quiet) __attribute__((visibility("hidden")));
/* The result is a 16-bit use count, -1 for one that is never freed, and then the text. */
extern uint8_t g_dyes[] __attribute__((visibility("hidden"))); /* hash table: look, use count */
int32_t *add_dye(uint8_t *table, uint32_t hash, uint64_t *id, int32_t *count) __attribute__((visibility("hidden")));
void apply_gear(uint8_t *table, uint32_t quiet) __attribute__((visibility("hidden")));
/* The two things the game's own gear screen does. The look must be unlocked, the save is updated too. */
void set_look(uint8_t *piece, uint64_t gear, uint64_t look, int32_t tier, uint32_t a, uint32_t save)
    __attribute__((visibility("hidden")));
void wear(uint8_t *piece, int32_t how, int32_t slot, uint32_t save) __attribute__((visibility("hidden")));
void find_text(uint8_t **out, uint64_t id, uint64_t dict, uint32_t a) __attribute__((visibility("hidden")));
void free_text(uint8_t *text) __attribute__((visibility("hidden")));
extern uint8_t g_cast[] __attribute__((visibility("hidden")));
/* A role is the game's handle for one entry of its cast list; name is as in spawn(), copy is 1 for a character beside the story's. */
uint8_t **new_role(uint8_t **role, uint8_t *cast, uint64_t roster, const uint64_t *name, int32_t seed, uint32_t copy)
    __attribute__((visibility("hidden")));
typedef void (*role_free_t)(uint8_t *role);
void fill_role(uint8_t *role, uint32_t make) __attribute__((visibility("hidden"))); /* makes the character, dressed and armed */
uint8_t can_spawn(uint64_t site) __attribute__((visibility("hidden")));            /* is the character's file loaded? */
void set_side(uint8_t *step, int32_t side) __attribute__((visibility("hidden")));
uint8_t can_be_hostile(uint8_t *who) __attribute__((visibility("hidden"))); /* to the player */

/* The player object can wear another body. The first makes it for this player and adds a use to its count (int at +8),
   0 if it is not loaded; the second is what the game's scripts call (SET_OVERRIDE_STEP_SWAP), 0 for the usual body. */
void get_body(uint8_t **body, uint8_t *who, uint64_t key) __attribute__((visibility("hidden")));
void use_body(uint8_t *who, uint8_t *body) __attribute__((visibility("hidden")));
/* What the game's scripts set for the face after that. Each ignores a key that is not loaded. */
void set_manifest(uint8_t *who, uint64_t key) __attribute__((visibility("hidden")));
void set_blink(uint8_t *who, uint64_t key) __attribute__((visibility("hidden")));
void set_saccade(uint8_t *who, uint64_t key) __attribute__((visibility("hidden")));
void set_lip(uint8_t *who, uint64_t key) __attribute__((visibility("hidden")));
void set_neck(uint8_t *who, uint64_t key) __attribute__((visibility("hidden")));
/* The weapon of this kind, made if the player has none. */
void *ensure_gadget(uint8_t *gadgets, uint32_t kind, uint64_t key, void *none) __attribute__((visibility("hidden")));
/* Changes the stance (REQUEST_SNAP_TO_STANCE), now or as soon as the player can. Also writes it to the save. */
void snap_stance(uint8_t *who, uint32_t stance, uint32_t flag) __attribute__((visibility("hidden")));

#define FAR __attribute__((noinline, section(".far"))) /* the second place for code */
#define FIELD(type, p) (*(volatile type *)(p))

/* 10 bits each for blue, green, red. Text stays below full white, which HDR shows as glare. */
#define RGB(r, g, b) (3u << 30 | (uint32_t)(b) << 20 | (uint32_t)(g) << 10 | (r))
#define INK   RGB(0x2b0, 0x298, 0x260) /* bone white */
#define DIM   RGB(0x190, 0x178, 0x150)
#define GOLD  RGB(0x2a0, 0x1e0, 0x0c0)
#define PAPER RGB(0x030, 0x02a, 0x02c) /* ink black */
#define ROCK  RGB(0x020, 0x01c, 0x020)
#define SNOW  RGB(0x078, 0x070, 0x074)

static const uint32_t theme_colour[] = {RGB(0x260, 0x050, 0x030), RGB(0x1d0, 0x110, 0x018),
                                        RGB(0x048, 0x0d8, 0x1a0)};
static const char theme_name[][12] = {"Vermilion", "Ginkgo", "Winter"};
#define THEMES (sizeof(theme_colour) / sizeof(theme_colour[0]))

static const char title[] = "ONRY\x7f MENU";
static const char help[] = "D-pad: move, change     X: select     O: back";
static const char off_on[][4] = {"off", "on"};
static const char yours[] = "yours";
static const char locked[] = "locked by scene";
static const char spot_text[][16] = {"", "saved", "done", "too far", "not right now"};
static const char none[] = "none";
static const char whole[] = "Whole set", take[] = "take back", unlock[] = "unlock";
static const char loading[] = "...";
static const char gear_text[][12] = {"locked", "yours", "unlocked"};
static const char quest_text[][12] = {"locked", "open", "complete"};
static const char sure_text[][20] = {"X again to finish", "X again to reset"};
static const char no_spot[] = "no spot saved";
static const char note_text[][16] = {"", "press X again", "working", "done", "not right now", "nothing to do"};
static const uint8_t speeds[] = {5, 10, 20, 40, 80}; /* meters a second, at 100 units a meter */
#define SPEEDS (sizeof(speeds) / sizeof(speeds[0]))
static const uint8_t sizes[] = {50, 75, 100, 125, 150, 200};
#define SIZES (sizeof(sizes) / sizeof(sizes[0]))

#define ROW_H    52
#define ROW_TOP  78
#define MARGIN   28
#define INDENT   46
#define KANJI    48
/* shortcut: an untested teleport over unloaded ground could drop the player through the world.
   About 200 m; raise it once short ones work on the console. */
#define MAX_JUMP 20000.0f

static inline void put(uint32_t x, uint32_t y, uint32_t colour) {
  if (x >= PANEL_W || y >= PANEL_H) return;
  uint64_t tile = (uint64_t)((y >> 7) * PANEL_COLS + (x >> 7)) * TILE;
  FIELD(uint32_t, g_state.panel + tile + (tile_x[x & 127] ^ tile_y[y & 127])) = colour;
}

static void rect(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint32_t colour) {
  for (uint32_t y = y0; y < y1; y++)
    for (uint32_t x = x0; x < x1; x++) put(x, y, colour);
}

/* The empty panel: Mount Yotei in front of a low sun. */
static void clear(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1) {
  uint32_t sun = (theme_colour[g_state.theme] >> 2 & 0x0ff3fcff) | 3u << 30;
  for (uint32_t y = y0; y < y1; y++)
    for (uint32_t x = x0; x < x1; x++) {
      int32_t dx = (int32_t)x - 770, dy = (int32_t)y - 400, far = dx < 0 ? -dx : dx, high = 0;
      if (far < 640) high = (640 - far) * (640 - far) / 1500;
      if (high > 262) high = 262 + (int32_t)(x >> 2 & 3); /* the crater */
      uint32_t c = dx * dx + dy * dy < 172 * 172 ? sun : PAPER;
      if ((int32_t)y > PANEL_H - high) c = y < 556 + ((x ^ x >> 2) & 15) * 2 ? SNOW : ROCK;
      put(x, y, c);
    }
}

/* One stroke of a wide brush that runs dry at the right. */
static void stroke(uint32_t y) {
  for (uint32_t j = 0; j < 44; j++) {
    uint32_t edge = j < 43 - j ? j : 43 - j, rough = (j * 0x9e3779b1u) >> 24;
    uint32_t thin = edge < 5 ? 5 - edge : 0, end = PANEL_W - 8 - (rough & 31) - thin * thin * 9;
    rect(12 + (rough & 7) + thin * 3, y + 4 + j, end - (rough & 3 ? 0 : 30), y + 5 + j, theme_colour[g_state.theme]);
  }
}

static uint32_t text_width(const char *s) {
  uint32_t w = 0;
  for (; *s; s++) w += font_width[*s - 32];
  return w;
}

static void text(uint32_t x, uint32_t y, const char *s, uint32_t colour) {
  for (; *s; x += font_width[*s++ - 32]) {
    const uint8_t *p = font_bits + font_start[*s - 32];
    uint32_t size = (font_start[*s - 31] - font_start[*s - 32]) / 40;
    for (uint32_t j = 0; j < 40; j++)
      for (uint32_t b = 0; b < size; b++, p++)
        for (uint32_t bits = *p, i = b * 8; bits; bits >>= 1, i++)
          if (bits & 1) put(x + i, y + j, colour);
  }
}

static void kanji(uint32_t x, uint32_t y, uint32_t n, uint32_t colour) {
  for (uint32_t i = 0; i < KANJI * KANJI; i++)
    if (kanji_bits[n * KANJI * KANJI / 8 + i / 8] >> (i & 7) & 1) put(x + i % KANJI, y + i / KANJI, colour);
}

static inline int bit(const uint32_t *set, uint32_t i) { return set[i >> 5] >> (i & 31) & 1; }
static inline void set_bit(uint32_t *set, uint32_t i, uint32_t v) {
  set[i >> 5] = (set[i >> 5] & ~(1u << (i & 31))) | v << (i & 31);
}

static void wipe(uint32_t *p, uint64_t n) {
  __asm__ volatile("rep stosl" : "+D"(p), "+c"(n) : "a"(0) : "memory");
}
static void copy4(float *to, const volatile void *from) {
  vec4 v;
  __asm__("movups %1, %0" : "=x"(v) : "m"(*(const volatile float(*)[4])from));
  __asm__("movups %1, %0" : "=m"(*(float(*)[4])to) : "x"(v));
}

static char *number(char *out, int32_t v) {
  char digits[12];
  uint32_t n = 0, u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
  if (v < 0) *out++ = '-';
  do digits[n++] = '0' + u % 10;
  while (u /= 10);
  while (n) *out++ = digits[--n];
  *out = 0;
  return out;
}

static char *add(char *out, const char *s) {
  while ((*out = *s++)) out++;
  return out;
}

static uint32_t text_length(const char *s) {
  uint32_t n = 0;
  while (s[n]) n++;
  return n;
}

static uint32_t first_item(uint32_t page) {
  uint32_t i = 0;
  while (items[i].page != page) i++;
  return i;
}

static uint32_t page_rows(uint32_t page) {
  uint32_t n = 0;
  if (page >= P_LIST) {
    if (page == P_SETS) return SECTIONS;
    if (page == P_LIST) return g_state.sect_count[g_state.sect] + 1; /* "Whole set" */
    n = g_state.quest_rows[g_state.list];
    return n ? n : 1;
  }
  for (uint32_t i = first_item(page); i < ITEMS && items[i].page == page; i++) n++;
  return n;
}

/* The text at the right of a row. buf holds 24 characters. */
static __attribute__((noinline)) const char *value(uint32_t i, char *buf) {
  state_t *s = state();
  const item_t *it = &items[i];
  buf[0] = 0;
  if (it->action >= A_POINTS) return s->note_item == i ? note_text[s->note] : buf;
  switch (it->action) {
  case A_KIND:
  case A_PAGE: buf[0] = '>', buf[1] = 0; break;
  case A_COLOUR: return theme_name[s->theme];
  case A_TOGGLE: return off_on[s->on[it->arg]];
  case A_PERK: return bit(s->perk_on, i) ? off_on[1] : bit(s->perk_live, i) ? yours : off_on[0];
  case A_SIZE: {
    add(number(buf, sizes[s->size]), "%");
    break;
  }
  case A_FLY_SPEED: {
    add(number(buf, speeds[s->speed]), " m/s");
    break;
  }
  case A_UNLOCK:
    if (s->gear_ask == GEAR_ALL) return note_text[NOTE_WAIT];
    if (s->gear_wanted) {
      number(add(number(buf, s->gear_given), " / "), s->gear_wanted);
    }
    break;
  case A_QUEST: {
    if (!s->quest) return none;
    char *end = add(number(buf, s->quest - 1), ": ");
    number(add(number(end, s->quest_done), "/"), s->quest_steps);
    break;
  }
  case A_SAVE: return s->have_spot ? spot_text[SPOT_SAVED] : buf;
  case A_GO:
    if (!s->have_spot) return no_spot;
    return s->spot_state == SPOT_SAVED ? buf : spot_text[s->spot_state];
  case A_HOUR:
    if (s->scene) return locked;
    add(number(buf, s->ask_hour ? s->ask_hour - 1 : s->hour), ":00");
    break;
  case A_INFO:
    if (it->arg == I_TIME) {
      char *p = number(buf, s->info[I_TIME] / 60);
      uint32_t m = s->info[I_TIME] % 60;
      p[0] = ':', p[1] = '0' + m / 10, p[2] = '0' + m % 10, p[3] = 0;
    } else if (it->arg == I_SPIRIT) {
      char *p = number(buf, s->info[I_SPIRIT] / 10);
      p[0] = '.', p[1] = '0' + s->info[I_SPIRIT] % 10, p[2] = 0;
    } else {
      number(buf, s->info[it->arg]);
    }
  }
  return buf;
}

/* Tells the rows of one list from those of another in gear_shown. */
static uint32_t list_tag(uint32_t page) {
  return (page == P_TASKS ? g_state.list : page == P_LIST ? 32 + g_state.sect : 64) << 16;
}

/* What gear_shown says about a row, 0 while it is not known yet. */
static uint32_t shown_row(uint32_t row) {
  uint32_t k = row - g_state.top;
  return k < ROWS && g_state.gear_shown[k].row == (row + 1 | list_tag(g_state.page)) ? k + 1 : 0;
}

static void draw_row(uint32_t row) {
  state_t *s = state();
  uint32_t shown = row - s->top, y = ROW_TOP + shown * ROW_H, i = first_item(s->page) + row;
  char buf[24];
  if (shown >= ROWS) return;
  clear(0, y, PANEL_W, y + ROW_H);
  if (row >= page_rows(s->page)) return;
  const char *v, *name;
  if (s->page >= P_LIST) {
    uint32_t known = shown_row(row), has = s->gear_shown[shown].has;
    name = known ? s->gear_shown[shown].name : loading;
    v = !known ? loading + sizeof(loading) - 1 : s->page == P_LIST ? gear_text[has & 3] : quest_text[has & 3];
    if (s->page == P_LIST && !row) {
      name = whole;
      v = !known ? v : has ? take : unlock;
    } else if (s->page == P_SETS && known) {
      if (row >= ARMORS)
        for (name = sect_text, i = row - ARMORS; i; i--) name += text_length(name) + 1;
      number(add(number(buf, has & 0xffff), " / "), has >> 16);
      v = buf;
    }
    if (s->note_item == ITEMS + row && s->note) v = s->note == NOTE_SURE ? sure_text[has == 2] : note_text[s->note];
  } else {
    v = value(i, buf);
    name = items[i].name;
  }
  if (row == s->row) stroke(y);
  text(INDENT, y + 6, name, INK);
  text(PANEL_W - INDENT - text_width(v), y + 6, v, row == s->row ? INK : GOLD);
}

/* "8 / 9" at the bottom right of a page that scrolls. */
static void draw_count(void) {
  char buf[24];
  uint32_t n = page_rows(g_state.page);
  if (n <= ROWS) return;
  number(add(number(buf, g_state.row + 1), " / "), n);
  clear(PANEL_W - 200, PANEL_H - 50, PANEL_W, PANEL_H - 8);
  text(PANEL_W - INDENT - text_width(buf), PANEL_H - 50, buf, GOLD);
}

static void draw_rows(void) {
  for (uint32_t i = 0; i < ROWS; i++) draw_row(g_state.top + i);
}

static void draw_menu(void) {
  state_t *s = state();
  const char *name = page_name[s->page];
  clear(0, 0, PANEL_W, PANEL_H);
  rect(MARGIN, 10, MARGIN + 2 * KANJI + 8, 66, theme_colour[s->theme]); /* a seal: "onryo", vengeful spirit */
  kanji(MARGIN + 4, 14, 0, INK);
  kanji(MARGIN + 4 + KANJI, 14, 1, INK);
  text(MARGIN + 2 * KANJI + 28, 16, title, INK);
  text(PANEL_W - INDENT - text_width(name), 16, name, GOLD);
  rect(MARGIN, 72, PANEL_W - MARGIN, 74, GOLD);
  text(INDENT, PANEL_H - 50, help, DIM);
  draw_count();
  draw_rows();
}

static void select_row(uint32_t row) {
  state_t *s = state();
  s->row = row;
  if (s->note == NOTE_SURE) s->note = NOTE_NONE;
  if (row < s->top) s->top = row;
  if (row >= s->top + ROWS) s->top = row - ROWS + 1;
}

static void open_page(uint32_t page, uint32_t row) {
  g_state.page = page;
  g_state.top = 0;
  if (g_state.note != NOTE_WAIT) g_state.note = NOTE_NONE;
  select_row(row);
  draw_menu();
}

/* Get memory that both the game and the graphics chip can use. Tried once per game start. */
static int have_panel(void) {
  state_t *s = state();
  if (s->panel) return 1;
  if (s->alloc_error) return 0;
  int64_t phys = 0;
  uint64_t va = 0;
  int32_t rc = ((int32_t(*)(uint64_t, uint64_t, int32_t, int64_t *))s->alloc_direct)(
      PANEL_SIZE, TILE, 3 /* write-combined */, &phys);
  if (!rc)
    rc = ((int32_t(*)(uint64_t *, uint64_t, int32_t, int32_t, int64_t, uint64_t))s->map_direct)(
        &va, PANEL_SIZE, 0x33 /* CPU and GPU read and write */, 0, phys, TILE);
  if (rc || !va) {
    va = 0;
    rc = ((int32_t(*)(uint64_t *, uint64_t, int32_t, int32_t))s->map_flexible)(&va, PANEL_SIZE,
                                                                               0x33, 0);
  }
  if (rc || !va) {
    s->alloc_error = rc ? rc : -1;
    return 0;
  }
  s->panel = va;
  return 1;
}

/* O: up one page, onto the row that led here. Closes the menu on the first page. */
static void go_back(void) {
  state_t *s = state();
  uint32_t i = 0;
  if (s->page == P_MAIN) {
    s->visible = 0;
    return;
  }
  if (s->page == P_LIST) {
    open_page(P_SETS, s->sect);
    return;
  }
  uint32_t tasks = s->page == P_TASKS, to = tasks ? s->list : s->page;
  while (items[i].action != (tasks ? A_KIND : A_PAGE) || items[i].arg != to) i++;
  open_page(items[i].page, i - first_item(items[i].page));
}

static void all_perks(uint32_t v) {
  for (uint32_t i = 0; i < ITEMS; i++)
    if (items[i].action == A_PERK) set_bit(g_state.perk_on, i, v);
}

/* step: -1 or 1 for Left or Right, 0 for X. */
static void use_row(int32_t step) {
  state_t *s = state();
  uint32_t i = first_item(s->page) + (s->page >= P_LIST ? 0 : s->row), action = items[i].action, arg = items[i].arg;
  if (action == A_HOUR) {
    if (s->scene || !step) return;
    uint32_t hour = s->ask_hour ? s->ask_hour - 1 : s->hour;
    s->ask_hour = (hour + 24 + step) % 24 + 1;
  } else if (action == A_SIZE) {
    if (!step) s->size = NORMAL_SIZE;
    else if (s->size + step < SIZES) s->size += step;
  } else if (action == A_FLY_SPEED) {
    if (s->speed + step < SPEEDS) s->speed += step;
  } else if (action == A_QUEST) {
    s->quest_step = step ? step : 1;
  } else if (action == A_COLOUR) {
    s->theme = (s->theme + (step < 0 ? THEMES - 1 : 1)) % THEMES;
    draw_menu();
    return;
  } else if (action == A_LIST) {
    uint32_t n = page_rows(s->page), row = s->row, k = shown_row(row);
    if (!step) {
      if (s->page == P_SETS) {
        s->sect = row;
        open_page(P_LIST, 0);
        return;
      }
      if (!k || s->quest_ask) return;
      if (s->page == P_LIST && !row) {
        s->gear_ask = GEAR_SET + s->sect;
        return;
      }
      uint32_t record = s->gear_shown[k - 1].record;
      if (s->page == P_LIST) {
        s->gear_ask = GEAR_ONE + record - 1;
        return;
      }
      int sure = s->note == NOTE_SURE && s->note_item == ITEMS + row;
      s->note = sure ? NOTE_WAIT : NOTE_SURE;
      s->note_item = ITEMS + row;
      if (sure) s->quest_ask = record | (s->gear_shown[k - 1].has == 2 ? QUEST_RESET : 0);
      draw_row(row);
      return;
    }
    if (step < 0) row = row < ROWS ? 0 : row - ROWS;
    else row = row + ROWS < n ? row + ROWS : n - 1;
    select_row(row);
    draw_rows();
    draw_count();
    return;
  } else if (action == A_TOGGLE) {
    s->on[arg] = !s->on[arg];
  } else if (action == A_PERK) {
    if (bit(s->perk_on, i) || !bit(s->perk_live, i)) set_bit(s->perk_on, i, !bit(s->perk_on, i));
  } else if (step) {
    return;
  } else if (action == A_UNLOCK || action == A_GIVE_BACK) {
    s->gear_ask = action == A_UNLOCK ? GEAR_ALL : GEAR_BACK;
  } else if (action == A_KIND) {
    s->list = arg;
    open_page(P_TASKS, 0);
    return;
  } else if (action == A_PAGE) {
    open_page(arg, 0);
    return;
  } else if (action == A_CLOSE) {
    s->visible = 0;
    return;
  } else if (action == A_SAVE) {
    s->ask = ASK_SAVE;
  } else if (action == A_GO) {
    s->ask = ASK_GO;
  } else if (action == A_BACK) {
    s->ask = ASK_BACK;
  } else if (action == A_ALL || action == A_RESTORE) {
    all_perks(action == A_ALL);
  } else if (!s->todo) {
    int sure = action < A_SURE || (s->note == NOTE_SURE && s->note_item == i);
    s->note = sure ? NOTE_WAIT : NOTE_SURE;
    s->note_item = i;
    draw_rows(); /* another row may have lost its text */
    if (sure) s->todo = i + 1;
  }
  draw_row(s->row);
}

static __attribute__((noinline)) void navigate(uint32_t pressed) {
  state_t *s = state();
  uint32_t old = s->row, top = s->top, n = page_rows(s->page);
  if (pressed & (PAD_UP | PAD_DOWN)) {
    select_row((old + (pressed & PAD_UP ? n - 1 : 1)) % n);
    if (s->top != top) {
      draw_rows();
    } else {
      draw_row(old);
      draw_row(s->row);
    }
    draw_count();
  } else if (pressed & PAD_CIRCLE) {
    go_back();
  } else if (pressed & PAD_CROSS) {
    use_row(0);
  } else if (pressed & (PAD_LEFT | PAD_RIGHT)) {
    use_row(pressed & PAD_LEFT ? -1 : 1);
  } else if (s->page >= P_LIST ? s->redraw : s->page != P_MAIN && s->pad_calls % 32 == 0) {
    s->redraw = 0;
    draw_rows(); /* values change while the game runs */
    if (s->page >= P_LIST) draw_count();
  }
}

__attribute__((section(".text.pad"))) int32_t pad_hook(int32_t handle, uint32_t *pad) {
  state_t *s = state();
  int32_t ret = ((int32_t(*)(int32_t, uint32_t *))s->orig_pad)(handle, pad);
  s->pad_calls++;
  if (ret || !pad) return ret;

  uint32_t now = pad[0], i = handle & 3, pressed = now & ~s->prev[i], was = s->visible;
  s->prev[i] = now;
  s->stick = pad[1] & 0xffff;
  if (now & MENU_HOLD && pressed & MENU_PRESS) {
    if (was) {
      s->visible = 0;
    } else if (have_panel()) {
      open_page(P_MAIN, 0);
      s->visible = 1;
    }
  } else if (was) {
    navigate(pressed);
  }
  __asm__ volatile("sfence"); /* the panel is write-combined memory */

  /* Also hide a button held while the menu closes, until it is released. */
  if (was || s->visible) s->hide[i] = MENU_KEYS;
  s->hide[i] &= now;
  pad[0] = now & ~s->hide[i];
  return ret;
}

/* CP DMA that the graphics chip finishes before the next packet. */
static inline uint32_t *dma(uint32_t *p, uint64_t dst, uint32_t control, uint64_t src,
                            uint32_t bytes) {
  p[0] = 0xc0055000;
  p[1] = control;
  p[2] = (uint32_t)src;
  p[3] = (uint32_t)(src >> 32);
  p[4] = (uint32_t)dst;
  p[5] = (uint32_t)(dst >> 32);
  p[6] = bytes;
  return p + 7;
}
#define DMA_COPY 0x80000000 /* memory to memory */
#define DMA_FILL 0xc0000000 /* 32-bit value to memory */

#define TILES_WIDE   30         /* tiles in one row of the screen */
/* One byte for each 256 of colour, 0x100 for a tile. In that number the tile's column has bits 8, 10, 12, 13
   and 14, its row has bits 9 and 11 and then counts blocks of 0x8000. Start and size here, in tiles. */
static const uint8_t panel_dcc[][2] = {{0x54, 4}, {0x5c, 0x18}, {0x78, 4}, {0xd4, 4}, {0xe0, 8}, {0xf0, 4}};
#define FILLS (sizeof(panel_dcc) / sizeof(panel_dcc[0]))
#define DCC_RAW      0xffffffff /* "not compressed" */
#define PANEL_DWORDS ((PANEL_ROWS + FILLS) * 7)
#define SPARE_DWORDS 0x100      /* left for the flip packet that follows */

static inline int show_panel(dcb_t *dcb, uint32_t index) {
  uint8_t *r = g_renderer, *rt = r + (index & 1 ? R_RT1 : R_RT0);
  if (FIELD(dcb_t *, r + R_DCB) != dcb) return 0;
  if (FIELD(uint32_t, rt + RT_INFO) != EXPECT_INFO) return 0;
  if (FIELD(uint32_t, rt + RT_ATTRIB3) != EXPECT_ATTRIB3) return 0;
  uint64_t colour = (uint64_t)FIELD(uint32_t, rt + RT_BASE_LO) << 8 |
                    (uint64_t)FIELD(uint8_t, rt + RT_BASE_HI) << 40;
  uint64_t dcc = FIELD(uint64_t, rt + RT_DCC);
  if (!colour || dcc != colour + DCC_DISTANCE) return 0;
  if (dcb->up >= dcb->down ||
      dcb->down - dcb->up < (long)(PANEL_DWORDS + SPARE_DWORDS + dcb->reserved))
    return 0;

  uint32_t *p = dcb->up;
  for (uint32_t y = 0; y < PANEL_ROWS; y++)
    p = dma(p, colour + (uint64_t)(y * TILES_WIDE + PANEL_LEFT) * TILE, DMA_COPY,
            g_state.panel + (uint64_t)y * PANEL_COLS * TILE, PANEL_COLS * TILE);
  for (uint32_t i = 0; i < FILLS; i++)
    p = dma(p, dcc + panel_dcc[i][0] * 0x100, DMA_FILL, DCC_RAW, panel_dcc[i][1] * 0x100);
  dcb->up = p;
  return 1;
}

__attribute__((section(".text.flip"))) uint64_t flip_hook(dcb_t *dcb, uint32_t handle,
                                                          uint32_t index, uint32_t mode,
                                                          int64_t arg) {
  state_t *s = state();
  s->flip_calls++;
  if (s->visible) {
    if (show_panel(dcb, index))
      s->drawn++;
    else
      s->skipped++;
  }
  return ((uint64_t(*)(dcb_t *, uint32_t, uint32_t, uint32_t, int64_t))s->orig_flip)(
      dcb, handle, index, mode, arg);
}

static inline int story(void) { return FIELD(uint8_t, g_mode) == 0; }

/* The game sets the player's health here for damage and healing alike. */
__attribute__((section(".text.health"))) void health_hook(uint8_t *who, float health, void *cause) {
  state_t *s = state();
  float now = FIELD(float, who + PLAYER_HEALTH);
  if (s->on[T_GOD] && story() && who == FIELD(uint8_t *, g_player) && !(health >= now)) {
    health = now;
    s->blocked++;
  }
  ((void (*)(uint8_t *, float, void *))s->orig_health)(who, health, cause);
}

/* The same for people the game controls. Friends and characters the story protects are left alone. */
__attribute__((section(".text.enemy"))) void enemy_hook(uint8_t *who, float health, void *cause) {
  state_t *s = state();
  const uint32_t safe = FLAG_IGNORE_DEATH | FLAG_IGNORE_HERO | FLAG_INFINITE_HP | FLAG_INVULNERABLE;
  if (s->on[T_ONE_HIT] && story() && health > 0 && health < FIELD(float, who + PLAYER_HEALTH) &&
      !(FIELD(uint32_t, who + PLAYER_FLAGS) & safe) && can_be_hostile(who)) {
    health = 0;
    s->kills++;
  }
  ((void (*)(uint8_t *, float, void *))s->orig_enemy)(who, health, cause);
}

static void apply_perks(uint8_t *who) {
  state_t *s = state();
  if (s->player != (uint64_t)who) { /* a new player object starts with the game's own perks */
    s->player = (uint64_t)who;
    wipe(s->perk_set, 5);
  }
  for (uint32_t i = 0; i < ITEMS; i++) {
    if (items[i].action != A_PERK) continue;
    volatile uint8_t *perk = who + PLAYER_PERKS + items[i].arg;
    if (bit(s->perk_on, i)) {
      /* Remember what was there. If the game cleared it since, the player does not own it. */
      if (!bit(s->perk_set, i) || !*perk) set_bit(s->perk_had, i, *perk != 0);
      set_bit(s->perk_set, i, 1);
      if (!*perk) *perk = 1;
    } else if (bit(s->perk_set, i)) {
      if (!bit(s->perk_had, i)) *perk = 0;
      set_bit(s->perk_set, i, 0);
    }
    set_bit(s->perk_live, i, *perk != 0);
  }
}

static void teleport(uint8_t *who, uint32_t ask, int busy) {
  state_t *s = state();
  volatile float *here = (volatile float *)(who + OBJ_POSITION);
  if (ask == ASK_SAVE) {
    copy4(s->spot, here);
    s->have_spot = 1;
    s->spot_state = SPOT_SAVED;
    return;
  }
  if (!(ask == ASK_GO ? s->have_spot : s->have_undo)) return;
  const float *goal = ask == ASK_GO ? s->spot : s->undo;
  vec4 to = {goal[0], goal[1], goal[2], goal[3]}, from = {here[0], here[1], here[2], here[3]};
  float x = to[0] - from[0], y = to[1] - from[1], z = to[2] - from[2];
  if (busy || (FIELD(uint64_t, who + OBJ_PARENT) && FIELD(uint8_t, who + OBJ_ATTACHED) == 1)) {
    s->spot_state = SPOT_BUSY;
  } else if (!(x * x + y * y + z * z <= MAX_JUMP * MAX_JUMP)) {
    s->spot_state = SPOT_FAR;
  } else {
    copy4(s->undo, &from);
    s->have_undo = 1;
    set_position(who, to);
    s->spot_state = SPOT_DONE;
  }
}

static void update_info(uint8_t *who) {
  state_t *s = state();
  uint64_t task = FIELD(uint64_t, g_tasks);
  int32_t count = FIELD(int16_t, g_task_count), seen[3] = {0};
  s->info[I_HEALTH] = (int32_t)FIELD(float, who + PLAYER_HEALTH);
  s->info[I_SPIRIT] = (int32_t)(FIELD(float, who + PLAYER_SPIRIT) * 10);
  for (int i = 0; i < 3; i++) s->info[I_X + i] = (int32_t)FIELD(float, who + OBJ_POSITION + 4 * i);
  s->info[I_TIME] = (int32_t)(FIELD(float, g_clock) * 1440);
  for (int32_t i = 0; task && i < count; i++, task += TASK_SIZE) {
    uint32_t state = FIELD(uint32_t, task + TASK_STATE);
    if (state < 3) seen[state]++;
  }
  for (int i = 0; i < 3; i++) s->info[I_LOCKED + i] = seen[i];
}

/* Leave the ground, or stand on it again. */
static void fly(uint8_t *who, uint32_t on) {
  state_t *s = state();
  if (s->flying == on) return;
  s->flying = on;
  FIELD(int32_t, who + PLAYER_NO_FALL) += on ? 1 : -1;
  FIELD(int32_t, who + PLAYER_NO_GROUND) += on ? 1 : -1;
  copy4(s->fly, who + OBJ_POSITION);
}

static inline float root(float x) {
  __asm__("sqrtss %0, %0" : "+x"(x));
  return x;
}

/* The left stick moves the player where the camera looks, through everything. */
__attribute__((noinline)) static void no_clip(uint8_t *who, int busy) {
  state_t *s = state();
  const volatile float *here = (volatile float *)(who + OBJ_POSITION);
  uint64_t view = FIELD(uint64_t, g_view);
  uint32_t now = FIELD(uint32_t, g_ticks), passed = now - s->clock;
  s->clock = now;
  fly(who, s->on[T_NO_CLIP] && !busy && view);
  if (!s->flying) return;

  const volatile float *look = (volatile float *)(view + VIEW_FORWARD), *eye = (volatile float *)(view + VIEW_POSITION);
  float f[3], away = 0, ahead = 0, flat, x, y, go;
  for (int i = 0; i < 3; i++) {
    float d = here[i] - s->fly[i];
    away += d * d;
    f[i] = look[i];
    ahead += f[i] * (here[i] - eye[i]);
  }
  if (!(away < 1000.0f * 1000.0f)) /* the game took the player somewhere else */
    copy4(s->fly, here);
  if (ahead < 0) /* the player is in front of the camera */
    for (int i = 0; i < 3; i++) f[i] = -f[i];

  x = ((float)(s->stick & 255) - 128) / 128;
  y = (128 - (float)(s->stick >> 8 & 255)) / 128;
  if (x * x + y * y < 0.04f) x = y = 0;
  if (passed > 144) passed = 144; /* a tenth of a second */
  go = (float)speeds[s->speed] * 100 * (float)passed / 1440;
  flat = root(f[0] * f[0] + f[1] * f[1]);
  if (flat > 0.01f && flat < 1.1f) {
    s->fly[0] += (f[0] * y + f[1] / flat * x) * go;
    s->fly[1] += (f[1] * y - f[0] / flat * x) * go;
    s->fly[2] += f[2] * y * go;
  }
  set_position(who, (vec4){s->fly[0], s->fly[1], s->fly[2], here[3]});
}

/* Never above the player's own maximum; n = 0 fills up, to 999 at most. Returns how many kinds changed. */
static uint32_t give(uint8_t *who, uint32_t from, uint32_t to, int32_t n) {
  uint32_t changed = 0;
  for (uint32_t kind = from; kind <= to; kind++) {
    int32_t most = FIELD(int32_t, who + PLAYER_ITEM_MAX + 4 * kind);
    if (!n && most > 999) most = 999;
    int32_t room = most - FIELD(int32_t, g_save + SAVE_ITEMS + 4 * kind);
    int32_t add = n && n < room ? n : room;
    if (add <= 0) continue;
    add_item(who, kind, add, 0x968fb36c4954616 /* the cause the game gives for a refund */, 0, 0, 0, ~0ull);
    changed++;
  }
  return changed;
}

static inline uint32_t step_state(uint32_t i) {
  return FIELD(uint32_t, FIELD(uint64_t, g_steps) + 16 * i + 8) & 15;
}

/* The quest with this index, if it is loaded and in progress. */
static uint8_t *running_quest(uint32_t i) {
  uint8_t *group = (uint8_t *)FIELD(uint64_t, FIELD(uint64_t, g_groups) + 8 * i);
  if (!group || FIELD(uint8_t, group + GROUP_NESTED)) return 0;
  int32_t record = FIELD(int16_t, group + GROUP_RECORD);
  if (record < 0 || record >= FIELD(int16_t, g_task_count)) return 0;
  uint64_t task = FIELD(uint64_t, g_tasks) + TASK_SIZE * record;
  return FIELD(uint32_t, task + TASK_STATE) == 1 && FIELD(uint64_t, task + TASK_RUNNING) ? group : 0;
}

static uint8_t *update_quest(void) {
  state_t *s = state();
  int32_t count = FIELD(int16_t, g_task_count), step = s->quest_step;
  uint8_t *group = 0;
  s->quest_step = 0;
  s->quest_done = s->quest_steps = 0;
  if (!FIELD(uint64_t, g_groups) || !FIELD(uint64_t, g_tasks) || !FIELD(uint64_t, g_steps) || count <= 0) {
    s->quest = 0;
    return 0;
  }
  int32_t dir = step < 0 ? -1 : 1, at = s->quest ? (int32_t)s->quest - 1 + step : 0;
  for (int32_t n = 0; n < count && !group; n++, at += dir) {
    if (at < 0) at = count - 1;
    if (at >= count) at = 0;
    group = running_quest(at);
  }
  s->quest = group ? at - dir + 1 : 0;
  if (!group) return 0;
  int32_t end = FIELD(int16_t, group + GROUP_END);
  for (int32_t t = FIELD(int16_t, group + GROUP_FIRST); t >= 0 && t < end; t++) {
    s->quest_steps++;
    if (step_state(t) == 2) s->quest_done++;
  }
  return group;
}

static uint8_t *event(uint32_t kind, uint64_t cause, int32_t from) {
  uint8_t *e = add_event(g_graph + GRAPH_EVENTS);
  FIELD(uint32_t, e) = kind;
  FIELD(uint64_t, e + 0x38) = cause;
  FIELD(int32_t, e + 0x40) = from;
  return e;
}

/* The game itself ignores this for a step that is not open. */
static uint32_t finish_step(uint32_t i) {
  uint64_t info = FIELD(uint64_t, FIELD(uint64_t, g_step_info) + 8 * i);
  if (step_state(i) != 1 || !info) return 0;
  FIELD(uint64_t, event(EVENT_COMPLETE, 0x42c6d1f0cb5396b, -1) + 8) = info;
  return 1;
}

/* The step that finishes the group, 0 if it belongs to another mode. */
static uint64_t last_step(uint8_t *group) {
  int32_t last = FIELD(int16_t, group + GROUP_LAST);
  uint64_t info = last < 0 ? 0 : FIELD(uint64_t, FIELD(uint64_t, g_step_info) + 8 * last);
  uint32_t area = info ? FIELD(uint8_t, info + STEP_AREA) : 0;
  return area == 0xff || FIELD(uint32_t, g_graph + GRAPH_AREAS) >> (area & 31) & 1 ? info : 0;
}

static uint32_t finish_quest(uint8_t *group) {
  uint32_t sent = 0;
  if (!group) return 0;
  int32_t end = FIELD(int16_t, group + GROUP_END);
  for (int32_t t = FIELD(int16_t, group + GROUP_FIRST); t >= 0 && t < end; t++) sent += finish_step(t);
  return sent;
}

static inline uint32_t ask_upgrade(uint8_t *up, uint32_t slot) {
  return ((uint8_t(*)(uint8_t *, int32_t))FIELD(uint64_t, FIELD(uint64_t, up) + slot))(up, -1);
}

/* Buy one upgrade the way the game does. One that costs materials is checked, marked and finished as
   its shop does (0x62bc60); one that only needs points goes through the game's own function. */
__attribute__((noinline)) static int buy(uint8_t *up, int skill) {
  if (!ask_upgrade(up, UPGRADE_AVAILABLE)) return 0;
  uint32_t materials = ask_upgrade(up, UPGRADE_MATERIALS);
  int32_t kind = 0, missing = 0;
  uint64_t info = FIELD(uint64_t, up + UPGRADE_INFO);
  if (info) {
    int32_t cost = FIELD(int32_t, info + 0xb8), own = FIELD(int32_t, up + UPGRADE_COST);
    kind = FIELD(int32_t, info + 0xbc);
    if (own > cost) cost = own;
    if (kind >= 0 && kind <= 12 && cost > 0 && cost <= 100) missing = cost - points_now(g_save, kind);
  }
  if (missing > 0) {
    if (!skill) return 0;
    add_points(g_save, kind, missing, 0, ~0ull);
  }
  if (!materials) {
    buy_free(up, -1);
    return 1;
  }
  if (!ask_upgrade(up, UPGRADE_CAN_BUY)) { /* not enough materials: take the points back */
    if (missing > 0) add_points(g_save, kind, -missing, 0, ~0ull);
    return 0;
  }
  FIELD(int32_t, up + UPGRADE_CHOICE) = -1;
  FIELD(int32_t, up + UPGRADE_BOUGHT) = 1;
  finish_task(up, 0);
  return 1;
}

/* Looks at a part of all steps each frame and buys at most one thing. Each purchase can open more,
   so it goes on until one whole round finds nothing. */
static uint32_t buy_all(int skill) {
  state_t *s = state();
  uint32_t count = FIELD(uint16_t, g_step_count);
  uint64_t steps = FIELD(uint64_t, g_steps);
  if (!s->left) s->left = count, s->cursor = s->bought = 0;
  if (!steps || !count) return s->left = 0, NOTE_NOTHING;
  for (uint32_t n = 0; n < 1024 && s->left; n++) {
    uint32_t i = s->cursor < count ? s->cursor : 0;
    uint8_t *up = (uint8_t *)FIELD(uint64_t, steps + 16 * i);
    s->cursor = i + 1;
    s->left--;
    if (step_state(i) != 1 || !up || FIELD(uint64_t, up) != (uint64_t)(skill ? t_skill : t_gear_upgrade)) continue;
    if (s->bought < 1000 && buy(up, skill)) {
      s->bought++;
      s->left = count + 1024; /* the purchase is carried out later in the frame */
      break;
    }
  }
  return s->left ? NOTE_WAIT : s->bought ? NOTE_DONE : NOTE_NOTHING;
}

/* The game's name for a piece of gear, in the letters the menu has. Returns 0 if it has none. */
static int gear_name(char *out, uint32_t record, uint64_t id) {
  uint8_t *t = 0;
  uint32_t n = 0, any = 0, letters = 0;
  *out = 0;
  if (id == ~0ull) return 0;
  find_text(&t, id, 0, 0);
  if (!t) return 0;
  for (const uint8_t *p = t + 2; *p && n < sizeof(g_state.gear_shown[0].name) - 1; p++) {
    uint32_t c = *p;
    any = 1;
    if ((c & 0xc0) == 0x80) continue; /* the rest of a longer letter */
    if (c >= 0x80) {
      uint32_t two = c << 8 | p[1];
      c = two == 0xc58c ? 0x7f : two == 0xc58d ? 'o' : two == 0xc5ab ? 'u' : two == 0xc481 ? 'a'
          : two == 0xe280 ? '\'' : 0;
      if (!c) continue;
    } else if (c < 32 || c == 127) {
      c = ' ';
    } else {
      letters += c > 64;
    }
    out[n++] = c;
  }
  if (FIELD(int16_t, t) != -1 && !__atomic_sub_fetch((int16_t *)t, 1, __ATOMIC_SEQ_CST)) free_text(t);
  if (letters < 3) n = 0; /* a language the menu has no letters for */
  out[n] = 0;
  if (any && !n) {
    number(add(out, "No "), record + 1);
  }
  return any;
}

/* Gear for the story: made for this world, for a slot that is in use, and with a name. */
__attribute__((noinline)) static int story_gear(uint32_t i, uint64_t def) {
  char name[32];
  int32_t world = FIELD(int8_t, def + GEAR_WORLD);
  uint32_t fits = FIELD(uint32_t, def + GEAR_FITS), slot = 0;
  if (world != -1 && world != FIELD(int32_t, g_world)) return 0;
  while (slot < GEAR_SLOTS && !(fits >> slot & 1 && FIELD(uint8_t, g_gear + GEAR_ENABLED + slot) == 1)) slot++;
  return slot < GEAR_SLOTS && gear_name(name, i, FIELD(uint64_t, def + GEAR_TITLE));
}

/* The section of a piece of gear, see sets.h. */
static __attribute__((noinline)) uint32_t section(uint64_t def) {
  uint32_t code = FIELD(uint16_t, def + GEAR_ID), fits = FIELD(uint32_t, def + GEAR_FITS), n = 0;
  for (uint32_t i = 0; i < sizeof(set_gear) / 2; i++) {
    if (!set_gear[i]) n++;
    else if (set_gear[i] == code) return n;
  }
  return ARMORS + (fits & 1 ? 3 : fits & 6 ? 5 : fits & 0x3f0 ? 6 : 7);
}

/* Fill one line of the open list. Returns 1 if it changed. */
static uint32_t show(uint32_t k, uint32_t row, uint32_t i, uint32_t has, uint64_t name) {
  state_t *s = state();
  if (k >= ROWS) return 0;
  if (s->gear_shown[k].row == row && s->gear_shown[k].record == i + 1 && s->gear_shown[k].has == has) return 0;
  FIELD(uint32_t, &s->gear_shown[k].row) = 0;
  s->gear_shown[k].record = i + 1;
  s->gear_shown[k].has = has;
  gear_name(s->gear_shown[k].name, i, name);
  __asm__ volatile("" ::: "memory"); /* the row number last: the menu is drawn on another thread */
  s->gear_shown[k].row = row;
  return 1;
}

/* The skill tree of a weapon opens with a step that waits for the story's own weapon. */
static void open_skill(uint64_t gear) {
  uint64_t steps = FIELD(uint64_t, g_steps);
  if (!steps || FIELD(int32_t, g_graph + GRAPH_READY) < 2 || FIELD(uint32_t, g_online) != 3) return;
  for (uint32_t i = 0; i < FIELD(uint16_t, g_step_count); i++) {
    uint64_t up = FIELD(uint64_t, steps + 16 * i);
    if (step_state(i) != 1 || !up || FIELD(uint64_t, up) != (uint64_t)t_skill) continue;
    uint64_t def = FIELD(uint64_t, up + UPGRADE_INFO);
    if (def && FIELD(uint64_t, def + SKILL_GEAR) == gear && !(FIELD(uint8_t, up + SKILL_LOCKED) & 1)) finish_step(i);
  }
}

/* A quest can have several groups with the same title. Returns 2 when all are finished, 1 when one is open. */
static uint32_t each_part(uint64_t title, int finish, int reset) {
  uint32_t all = 2, any = 0;
  for (uint32_t i = 0; i < g_state.quest_scan; i++) {
    if (!bit(g_state.quest_in, i)) continue;
    uint8_t *group = (uint8_t *)FIELD(uint64_t, FIELD(uint64_t, g_groups) + 8 * i);
    if (FIELD(uint64_t, group + GROUP_TITLE) != title) continue;
    uint32_t state = FIELD(uint32_t, FIELD(uint64_t, g_tasks) + TASK_SIZE * FIELD(int16_t, group + GROUP_RECORD) + TASK_STATE);
    if (state != 2) all = 0;
    if (state) any = 1;
    uint64_t info = last_step(group);
    if (finish && state != 2 && info) set_step(g_graph, info, 2, 0, 0);
    if (reset && state == 2) replay(g_graph, group);
  }
  return all ? all : any;
}

__attribute__((noinline)) static uint32_t list_of(uint8_t *group) {
  uint32_t kind = FIELD(uint8_t, group + GROUP_KIND);
  return kind < sizeof(kind_list) ? kind_list[kind] : 0;
}

/* The lists of all quests, one row for each title. */
static void quests(int busy) {
  state_t *s = state();
  uint32_t ask = s->quest_ask, count = FIELD(uint16_t, g_task_count), row = 0, top = s->top, list = s->list, changed = 0;
  uint64_t groups = FIELD(uint64_t, g_groups);
  int ready = groups && FIELD(uint64_t, g_tasks) && FIELD(uint64_t, g_step_info) && FIELD(int32_t, g_graph + GRAPH_READY) >= 2;
  char name[32];
  if (!ask && !(s->visible && (s->page == P_QUESTS || s->page == P_TASKS))) return;
  if (count > QUEST_MAX) count = QUEST_MAX;
  if (ready && s->quest_table != groups + FIELD(uint32_t, g_graph + GRAPH_AREAS)) {
    s->quest_table = groups + FIELD(uint32_t, g_graph + GRAPH_AREAS);
    wipe(s->quest_in, sizeof(s->quest_in) / 2); /* and quest_row, right behind it */
    wipe(s->quest_rows, QUEST_LISTS);
    s->quest_scan = ask = 0;
  }
#define GROUP(i) ((uint8_t *)FIELD(uint64_t, groups + 8 * (uint64_t)(i)))
#define TITLE(i) FIELD(uint64_t, GROUP(i) + GROUP_TITLE)
  for (int n = 0; ready && n < 32 && s->quest_scan < count; n++) {
    uint32_t i = s->quest_scan++, k = 0;
    uint8_t *group = GROUP(i);
    if (!group || FIELD(uint8_t, group + GROUP_NESTED) || FIELD(int16_t, group + GROUP_RECORD) < 0 || !list_of(group) ||
        TITLE(i) == QUEST_TALE || !last_step(group) || !gear_name(name, i, TITLE(i)) || name[0] >= 'a')
      continue; /* the names that start small are notes of the developers */
    set_bit(s->quest_in, i, 1);
    while (k < i && !(bit(s->quest_row, k) && TITLE(k) == TITLE(i))) k++;
    if (k < i) continue;
    set_bit(s->quest_row, i, 1);
    s->quest_rows[list_of(group)]++;
    changed = 1;
  }
  if (ask) {
    int ok = ready && !busy && FIELD(uint32_t, g_online) == 3;
    if (ok) each_part(TITLE((ask & 0xffff) - 1), !(ask & QUEST_RESET), ask & QUEST_RESET);
    s->note = ok ? NOTE_NONE : NOTE_BUSY;
    s->quest_ask = 0;
    changed = 1;
  }
  if (ready && s->page == P_TASKS && s->ticks % 4 == 0)
    for (uint32_t i = 0; i < s->quest_scan; i++) {
      if (!bit(s->quest_row, i) || list_of(GROUP(i)) != list) continue;
      uint32_t k = row++ - top;
      if (k < ROWS) changed |= show(k, row | list << 16, i, each_part(TITLE(i), 0, 0), TITLE(i));
    }
  if (changed) s->redraw = 1;
}

static uint8_t *gear_list(uint8_t *who) {
  uint8_t *own = (uint8_t *)FIELD(uint64_t, who + PLAYER_GEAR);
  return own && FIELD(uint64_t, own) == (uint64_t)t_gear_mod ? own : 0;
}

/* After a load the player and its gear list are new, often at the same address as before. */
static __attribute__((noinline)) void notice_load(uint8_t *who) {
  state_t *s = state();
  uint8_t *own = gear_list(who);
  if (own && FIELD(uint32_t, own + GEAR_LIST_TAG) != TAG_SEEN) {
    FIELD(uint32_t, own + GEAR_LIST_TAG) = TAG_SEEN;
    s->player = 0;
  }
  if (s->player == (uint64_t)who) return;
  s->flying = 0; /* its counters start at 0 */
  wipe(s->gear_set, GEAR_MAX / 32);
  s->restore = KEEP_TRIES;
}

#define GEAR_BATCH 8
/* Unlocks are put in the player's own list, which the game builds anew for each player object and does
   not save. So they are given again after a load, and are gone in a game without the menu. */
FAR static void gear(uint8_t *who, int busy) {
  state_t *s = state();
  uint64_t list = FIELD(uint64_t, g_gear);
  uint32_t count = list ? FIELD(uint32_t, g_gear + 8) : 0, ask = s->gear_ask, wanted = 0, given = 0, changed = 0;
  uint32_t page = s->page, sect = s->sect;
  int open = s->visible && (page == P_GEAR || page == P_LIST || page == P_SETS);
  uint8_t *own = gear_list(who);
#define RECORD(i) (list + GEAR_RECORD * (uint64_t)(i))
#define HAS(i) (FIELD(uint8_t, RECORD(i) + 0x20) != 0)
  if (!count) return; /* in the middle of a load, the same table comes back */
  if (count > GEAR_MAX) count = GEAR_MAX;
  if (count < s->gear_count) { /* the game started a new table, the numbers mean other gear now */
    wipe(s->gear_ok, 3 * GEAR_MAX / 32 + SECTIONS / 2); /* and gear_on, gear_set and sect_count */
    s->gear_scan = s->gear_rows = s->gear_ask = ask = 0;
  }
  s->gear_count = count;
  for (int n = 0; (open || ask) && n < 8 && s->gear_scan < count; n++) {
    uint32_t i = s->gear_scan++;
    uint64_t def = FIELD(uint64_t, RECORD(i));
    if (!def || !story_gear(i, def)) continue;
    uint32_t in = section(def);
    s->gear_sect[i] = in;
    if (!s->sect_count[in]++) s->sect_first[in] = i;
    set_bit(s->gear_ok, i, 1);
    s->gear_rows++;
    changed = 1;
  }

  if (ask >= GEAR_SET) { /* all that is missing; if nothing is, all that the menu gave */
    uint32_t missing = 0;
    for (int again = 0; again < 2; again++)
      for (uint32_t i = 0; i < s->gear_scan; i++) {
        if (!bit(s->gear_ok, i) || s->gear_sect[i] != ask - GEAR_SET) continue;
        if (!again) missing |= !bit(s->gear_on, i) && !HAS(i);
        else set_bit(s->gear_on, i, missing && !HAS(i) ? 1 : missing ? bit(s->gear_on, i) : 0);
      }
  } else if (ask >= GEAR_ONE) {
    uint32_t i = ask - GEAR_ONE;
    if (i < count) set_bit(s->gear_on, i, !bit(s->gear_on, i) && !HAS(i));
  }
  if (ask != GEAR_ALL || s->gear_scan == count) s->gear_ask = GEAR_NONE;
  int all = ask == GEAR_ALL && s->gear_scan == count;
  int ready = !busy && s->ticks % 4 == 0 && FIELD(uint8_t, who + PLAYER_GEAR_READY) == 1 && own && FIELD(uint8_t, own + 0x50) == 1
                  ? GEAR_BATCH : 0, batch = ready;
  for (uint32_t i = 0; i < s->gear_scan; i++) {
    if (all && bit(s->gear_ok, i) && !HAS(i)) set_bit(s->gear_on, i, 1);
    if (ask == GEAR_BACK) set_bit(s->gear_on, i, 0);
    uint32_t on = bit(s->gear_on, i);
    if (ready && on != (uint32_t)bit(s->gear_set, i)) { /* not all at once: each one makes an object */
      uint64_t id = FIELD(uint64_t, FIELD(uint64_t, RECORD(i)) + GEAR_ID);
      FIELD(uint8_t, own + 0x50) = 0; /* the game then waits with the objects */
      acquire_gear(own, id, on ? 1 : -1, 1);
      FIELD(uint8_t, own + 0x50) = 1;
      if (on) open_skill(id);
      set_bit(s->gear_set, i, on);
      ready--;
    }
    wanted += on;
    given += on && bit(s->gear_set, i);
  }
  if (ready != batch) apply_gear(g_gear, 1), list = FIELD(uint64_t, g_gear);
  s->gear_wanted = wanted;
  s->gear_given = given;

  if (!open || page == P_GEAR || s->ticks % 4) return;
  uint32_t row = 1, top = s->top, tag = (page == P_LIST ? 32 + sect : 64) << 16, menu = 0, owned[SECTIONS];
  wipe(owned, SECTIONS);
  for (uint32_t i = 0; i < s->gear_scan; i++) {
    if (!bit(s->gear_ok, i)) continue;
    uint32_t in = s->gear_sect[i], has = bit(s->gear_on, i) ? 2 : HAS(i);
    owned[in] += has != 0;
    if (page != P_LIST || in != sect) continue;
    uint32_t k = row++ - top;
    menu |= has == 2;
    changed |= show(k, row | tag, i, has, FIELD(uint64_t, FIELD(uint64_t, RECORD(i)) + GEAR_TITLE));
  }
  if (s->gear_scan == count) { /* these need all of the table */
    if (page == P_LIST) changed |= show(0 - top, 1 | tag, 0, menu && owned[sect] == s->sect_count[sect], ~0ull);
    for (uint32_t k = 0; page == P_SETS && k < ROWS && top + k < SECTIONS; k++) {
      uint32_t n = top + k, i = s->sect_first[n];
      changed |= show(k, n + 1 | tag, i, owned[n] | (uint32_t)s->sect_count[n] << 16,
                      s->sect_count[n] ? FIELD(uint64_t, FIELD(uint64_t, RECORD(i)) + GEAR_TITLE) : ~0ull);
    }
  }
  if (changed) s->redraw = 1;
}

/* Dye k of a piece of gear, 0 after the last one. */
static __attribute__((noinline)) uint64_t look_of(uint64_t def, int32_t k) {
  uint64_t looks = FIELD(uint64_t, def + GEAR_LOOKS);
  if (looks) looks = FIELD(uint64_t, looks);
  if (!looks || k >= FIELD(int32_t, looks + LOOKS_LIST + 8)) return 0;
  return FIELD(uint64_t, FIELD(uint64_t, FIELD(uint64_t, FIELD(uint64_t, looks + LOOKS_LIST) + 8 * k)) + LOOK_ID);
}

#define LOOK_HASH(id) ((uint32_t)((id) >> 32) ^ (uint32_t)(id))
/* The game's use count of a dye, 0 if it is not in the table. */
FAR static int32_t *dye(uint64_t id) {
  uint32_t lists = FIELD(uint32_t, g_dyes + 0x18);
  uint64_t at = lists ? FIELD(uint64_t, FIELD(uint64_t, g_dyes + 0x20) + 8ull * (LOOK_HASH(id) % lists)) : 0;
  while (at && FIELD(uint64_t, at) != id) at = FIELD(uint64_t, at + 16);
  return at ? (int32_t *)(at + 8) : 0;
}

/* Unlocks the dyes of everything worn, or takes back the ones that only the menu unlocked. The game builds
   the table from the finished quests when it loads, and does not save it: then the number of dyes changes. */
FAR static void dyes(void) {
  state_t *s = state();
  uint32_t on = s->on[T_DYES];
  uint64_t gear = FIELD(uint64_t, g_gear);
  if (s->dyed == on && (!on || s->dyes == FIELD(uint32_t, g_dyes + 0x1c))) return;
  if (!gear || FIELD(int32_t, g_graph + GRAPH_READY) < 2) return;
  for (int32_t i = 0; i < FIELD(int32_t, g_gear + 8); i++, gear += GEAR_RECORD) {
    uint64_t def = FIELD(uint64_t, gear), id;
    if (!def || !(FIELD(uint32_t, def + GEAR_FITS) & GEAR_WORN)) continue;
    for (int32_t k = 0; (id = look_of(def, k)); k++) {
      int32_t none = 0, *count = dye(id);
      if (!count && on) count = add_dye(g_dyes, LOOK_HASH(id), &id, &none);
      if (count && (*count >= DYE_OURS) != on) *count += on ? DYE_OURS : -DYE_OURS;
    }
  }
  s->dyed = on;
  s->dyes = FIELD(uint32_t, g_dyes + 0x1c);
  s->restore = KEEP_TRIES; /* the game has taken the dyes off what the player wears */
}

/* On a load the game takes off gear and dyes that the save has no right to, before the menu can give them
   again. So remember what is worn of them, and put it back. Only what the menu unlocked is touched. */
FAR static void keep(uint8_t *who, int busy) {
  state_t *s = state();
  uint64_t rec = FIELD(uint64_t, g_gear);
  int32_t count = FIELD(int32_t, g_gear + 8);
  uint32_t restore = s->restore, left = 0;
  if (busy || s->ticks % 8 || !rec || FIELD(uint8_t, who + PLAYER_GEAR_READY) != 1 ||
      FIELD(int32_t, g_graph + GRAPH_READY) < 2) /* dyes() has not run since the load */
    return;
  if (count > GEAR_MAX) count = GEAR_MAX;
  if (!restore) wipe((uint32_t *)s->kept_slot, sizeof(s->kept_slot) / 4);
  for (int32_t i = 0; i < count; i++, rec += GEAR_RECORD) {
    uint64_t def = FIELD(uint64_t, rec), id;
    uint8_t *piece = 0;
    for (int32_t k = 0; def && k < FIELD(int32_t, rec + GEAR_OBJECTS + 8); k++) {
      uint8_t *p = (uint8_t *)FIELD(uint64_t, FIELD(uint64_t, rec + GEAR_OBJECTS) + 8 * k);
      if (FIELD(uint64_t, p + PIECE_OWNER) == (uint64_t)who) piece = p;
    }
    if (!piece) continue;
    uint32_t slot = FIELD(uint32_t, piece + PIECE_SLOT), look = s->kept_look[i];
    if (restore) {
      if (look && (id = look_of(def, look - 1)) && FIELD(uint64_t, piece + PIECE_LOOK) != id) {
        set_look(piece, FIELD(uint64_t, def + GEAR_ID), id, FIELD(int32_t, piece + PIECE_TIER), 0, 1);
        left = 1;
      }
      for (uint32_t k = 0; k < GEAR_SLOTS; k++)
        if (s->kept_slot[k] == i + 1 && slot != k) wear(piece, 0, k, 1), left = 1;
      continue;
    }
    if (slot < GEAR_SLOTS && bit(s->gear_set, i)) s->kept_slot[slot] = i + 1;
    look = 0;
    for (int32_t k = 0; (id = look_of(def, k)); k++) {
      if (FIELD(uint64_t, piece + PIECE_LOOK) != id) continue;
      int32_t *uses = dye(id);
      if (uses && *uses == DYE_OURS && k < 255) look = k + 1;
    }
    s->kept_look[i] = look;
  }
  if (restore && s->gear_given == s->gear_wanted) s->restore = left ? restore - 1 : 0;
}

/* Clears the fog, then marks the places one list each frame, because each mark copies all quest states. */
static uint32_t reveal(void) {
  state_t *s = state();
  uint8_t *fog = (uint8_t *)FIELD(uint64_t, g_fog);
  if (!s->left) {
    if (!fog) return NOTE_BUSY;
    for (int32_t i = 0; i < FIELD(int32_t, fog + FOG_REGIONS); i++) fill_fog(fog + FOG_FIRST + FOG_SIZE * i, 0);
    s->left = FIELD(uint32_t, g_graph + GRAPH_PLACES);
    if (!s->left) return NOTE_DONE;
  }
  uint64_t at = FIELD(uint64_t, FIELD(uint64_t, g_graph + GRAPH_PLACES + 8) + 8ull * --s->left);
  for (; at; at = FIELD(uint64_t, at + PLACE_NEXT)) {
    uint8_t *place = (uint8_t *)FIELD(uint64_t, at + PLACE_OBJECT);
    if (place && can_discover(place)) discover(place, FIELD(uint32_t, place + PLACE_KNOWN) | KNOWN_ON_MAP, 1, ~0ull);
  }
  return s->left ? NOTE_WAIT : NOTE_DONE;
}

/* Puts a character of the cast list in front of the player, the way the game brings the player's horse: the entry gives it
   clothes, weapons and settings, then it is moved.
   shortcut: 1 m above the player's feet and no look at the ground, so it can be stuck on a steep slope;
   ask the game for the ground if that happens. */
static __attribute__((noinline)) int spawn(uint8_t *who, uint32_t arg) {
  uint64_t key = spawn_key[arg & 255], view = FIELD(uint64_t, g_view);
  uint8_t *cast = (uint8_t *)FIELD(uint64_t, g_cast), *role, *step;
  uint32_t lists = cast ? FIELD(uint32_t, cast + CAST_LISTS) : 0;
  if (!view || !lists) return 0;
  uint64_t at = FIELD(uint64_t, FIELD(uint64_t, cast + CAST_LISTS + 8) + 8ull * (LOOK_HASH(key) % lists));
  while (at && FIELD(uint64_t, at) != key) at = FIELD(uint64_t, at + 0x18);
  /* fill_role writes to address 0 when the file is not loaded. */
  if (!at || !can_spawn(FIELD(uint64_t, FIELD(uint64_t, at + 8) + CAST_SITE))) return 0;

  const volatile float *here = (volatile float *)(who + OBJ_POSITION), *eye = (volatile float *)(view + VIEW_POSITION);
  float x = here[0] - eye[0], y = here[1] - eye[1], flat = root(x * x + y * y);
  if (!(flat > 1)) return 0;
  flat = (float)(arg >> 8) * 100 / flat;

  const uint64_t name[5] = {key, 1, 0x3fffffffff, ~0ull, 0}; /* what the game fills in for a horse */
  if (!*new_role(&role, cast, 0, name, -1, 1)) return 0;
  fill_role(role, 1);
  step = (uint8_t *)FIELD(uint64_t, role + ROLE_STEP);
  /* When this role goes, the character makes one of its own, which sets its side again. */
  if (!--FIELD(int32_t, role + 8)) {
    FIELD(uint32_t, role + 12) = 0xdeadb0d1;
    FIELD(role_free_t, FIELD(uint64_t, role) + 0x18)(role);
  }
  if (!step) return 0;
  set_position(step, (vec4){here[0] + x * flat, here[1] + y * flat, here[2] + 100, 1});
  set_side(step, SIDE_ENEMY);
  g_state.spawn_last = (uint64_t)step;
  g_state.spawned++;
  return 1;
}

static const uint64_t body_key[] = {
    0,
    0x084e2be8f1ca79a0, /* stepswap_hero_jin */
    0xf2f3b54aed2871b4, /* stepswap_hero_oyuki */
    0xda26868c88c7c30d, /* stepswap_hero_nagato */
    0xf2f3b54acde36a12, /* stepswap_hero_jubei */
    0x46d752e7653f1373, /* stepswap_hero_past */
};

/* The game's own table for its hero bodies: manifest, look, blink, saccade, lip, neck. It has no Jubei: his manifest
   is that of the character in the story, and he goes without the rest. */
static const uint64_t face_key[][6] = {
    {0x581638efea322872, 0xa1d13458236f7621, 0xe4e5e370cbbcaedc, 0xed1baefed0842978, 0x03f546197216be6c,
     0x03f54619729522be},
    {0x657b30ef6315b45d, 0xc8ad05dece3bb08, 0x4527148538abf53, 0xe3f006bd4b864b67, 0x3095577bf444d44b,
     0x3095577bf4c3389d},
    {0xf943d6225dbe1e79, 0xd39a07c04f44d514, 0x69a250b63404409f, 0xca7b1ead2aa0ea13, 0x3c5378d1bdf601b7,
     0x3c5378d1be746609},
    {0xd8e9ba01da4a7e12, 0x951f1ae4dffbd201, 0xfc83e0eca1f08cbc, 0xbc777a2d222c6e58, 0x1a7f01b3eadaf14c,
     0x1a7f01b3eb59559e},
    {0xc3c5c34cf6f40a9f, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull},
    {0x27338b185a55f0, 0xb1903dfdd3c69c17, 0x78e90064a45f1972, 0xe00ed951372dee3e, 0xf401f6ccd1fff192,
     0xf401f6ccd27e55e4},
};

static FAR int body(uint8_t *who, uint32_t n) {
  uint8_t *to = 0;
  if (FIELD(uint8_t, who + PLAYER_GEAR_READY) != 1 ||
      (FIELD(uint64_t, who + OBJ_PARENT) && FIELD(uint8_t, who + OBJ_ATTACHED) == 1)) /* riding */
    return 0;
  if (n) {
    get_body(&to, who, body_key[n]);
    if (!to) return 0;
    /* The player does not count as a use, so keep one for each body, or the game deletes it. */
    if (FIELD(int32_t, to + 8) > 1) FIELD(int32_t, to + 8)--;
  }
  use_body(who, to);
  g_state.body = n;
  const uint64_t *face = face_key[!n && FIELD(int32_t, g_world) == 2 ? 5 : n]; /* Atsu is young in that world */
  set_manifest(who, face[0]);
  FIELD(uint64_t, who + PLAYER_FACE_LOOK) = face[1];
  set_blink(who, face[2]);
  set_saccade(who, face[3]);
  set_lip(who, face[4]);
  set_neck(who, face[5]);
  FIELD(float, who + PLAYER_FACE_FLOAT) = n == 1 ? 0.5f : 1;
  return 1;
}

/* As in Most Wanted, where only Jin has stances of his own: on the weapon wheel Stone, Wind, Water and Moon take the
   places of the katana, two katanas, kusarigama and odachi. The game lets the player pick the usual weapon, and this
   changes it to his stance. */
static FAR void stances(uint8_t *who) {
  /* What each stance turns into, for Atsu and for Jin. The last places keep 9 to 12 and -1 (none) as they are. */
  static const uint8_t turn[2][16] = {{0, 1, 2, 3, 4, 0, 0, 0, 0, 9, 10, 11, 12, 13, 14, 15},
                                      {5, 7, 2, 6, 8, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}};
  uint32_t jin = g_state.body == 1, now = FIELD(uint32_t, who + PLAYER_STANCE) & 15, to;
  uint8_t *gadgets = (uint8_t *)FIELD(uint64_t, who + PLAYER_GADGETS);
  if (!(jin | g_state.jin) || !gadgets) return;
  /* The save must not name a stance that the game lacks without the menu. */
  if (FIELD(uint32_t, g_save + SAVE_STANCE) - 5 < 4) FIELD(uint32_t, g_save + SAVE_STANCE) = 0;
  FIELD(uint32_t, who + PLAYER_PERKS + PERK_STONE) = jin * 0x01010101;
  for (uint32_t kind = 6; jin && kind < 10; kind++) ensure_gadget(gadgets, kind, ~0ull, 0);
  /* The one in use counts first: the wheel changes it before the other. */
  to = turn[jin][now];
  if (to == now) to = turn[jin][now = FIELD(uint32_t, who + PLAYER_STANCE_NEXT) & 15];
  g_state.jin = jin | (to != now);
  if (to != now && FIELD(int32_t, who + PLAYER_STANCE_ASK) == -1) snap_stance(who, to, 0);
}

/* The row the player pressed X on. */
static __attribute__((noinline)) void carry_out(uint8_t *who, int busy) {
  state_t *s = state();
  uint32_t i = s->todo - 1, arg = items[i].arg, done = 0;
  uint8_t *quest = update_quest();
  if (busy || FIELD(int32_t, g_graph + GRAPH_READY) < 2 || FIELD(uint32_t, g_online) != 3) {
    s->note = NOTE_BUSY;
    s->todo = s->left = 0;
    return;
  }
  switch (items[i].action) {
  case A_SKILLS:
  case A_GEAR:
  case A_MAP:
    s->note = items[i].action == A_MAP ? reveal() : buy_all(items[i].action == A_SKILLS);
    if (s->note != NOTE_WAIT) s->todo = 0;
    return;
  case A_POINTS:
    for (int32_t kind = 0; kind < 5; kind++) add_points(g_save, kind, arg, 0, ~0ull);
    done = 1;
    break;
  case A_GIVE:
    done = give(who, arg & 63, arg >> 6 & 63, arg >> 12 == 10 ? 1000 : arg >> 12 ? 20 : 0);
    /* Oni Raider Mask Pieces, Shinobi Steel, Gun Parts and Viper Rations */
    if (!(arg >> 12)) done += give(who, 39, 42, 0);
    break;
  case A_SPAWN:
    s->note = spawn(who, arg) ? NOTE_DONE : NOTE_BUSY;
    s->todo = 0;
    return;
  case A_BODY:
    s->note = body(who, arg) ? NOTE_DONE : NOTE_BUSY;
    s->todo = 0;
    return;
  case A_STEPS: done = finish_quest(quest);
  }
  s->note = done ? NOTE_DONE : NOTE_NOTHING;
  s->todo = 0;
}

/* Everything that changes the player or the world, on the game's own thread. */
static __attribute__((noinline)) void act(uint8_t *who) {
  state_t *s = state();
  uint32_t flags = FIELD(uint32_t, who + PLAYER_FLAGS), ask = s->ask, hour = s->ask_hour;
  int scene = (flags & FLAGS_SCENE) == FLAGS_SCENE;
  float rate = FIELD(float, g_clock_rate);

  s->hour = (uint32_t)(FIELD(float, g_clock) * 24) % 24;
  /* The game stops the clock itself in some scenes. */
  s->scene = scene || (rate == 0 && !(s->on[T_FREEZE] && s->clock_rate != 0));
  s->ask = ASK_NONE;
  s->ask_hour = 0;
  notice_load(who);
  if (ask) teleport(who, ask, scene);
  if (ask && s->flying)
    copy4(s->fly, who + OBJ_POSITION);
  no_clip(who, scene || (FIELD(uint64_t, who + OBJ_PARENT) && FIELD(uint8_t, who + OBJ_ATTACHED) == 1));
  if (s->todo) carry_out(who, scene);
  else if (s->visible && s->page == P_QUESTS && (s->quest_step || s->ticks % 16 == 0)) update_quest();
  if (s->on[T_AMMO] && s->ticks % 32 == 0) give(who, 0, 26, 0);
  if (hour && !s->scene) set_hour((float)(hour - 1));

  if (s->on[T_FREEZE]) {
    if (rate != 0) {
      s->clock_rate = rate;
      FIELD(float, g_clock_rate) = 0;
    }
  } else if (s->clock_rate != 0) {
    if (rate == 0) FIELD(float, g_clock_rate) = s->clock_rate;
    s->clock_rate = 0;
  }

  if (s->on[T_SPIRIT] && FIELD(float, who + PLAYER_SPIRIT) <
                             2 + FIELD(float, who + PLAYER_SPIRIT_BONUS1) +
                                 FIELD(float, who + PLAYER_SPIRIT_BONUS2))
    fill_spirit(who, 0x76ed480a7a87fbea /* the cause the game gives for its own refill */, 1);

  float size = (float)sizes[s->size] / 100;
  if (s->sized || s->size != NORMAL_SIZE) {
    if (FIELD(float, who + OBJ_SCALE) != size)
      set_scale(who, (vec4){size, size, size, FIELD(float, who + OBJ_SCALE + 12)});
    s->sized = s->size != NORMAL_SIZE;
  }
  /* A load makes a new player with the usual body. */
  if (s->body && !scene && s->ticks % 32 == 0 && !FIELD(uint64_t, who + PLAYER_BODY)) body(who, s->body);
  if (!scene && s->ticks % 8 == 0) stances(who);
  gear(who, scene);
  dyes();
  keep(who, scene);
  quests(scene);
  apply_perks(who);
  if (s->visible && s->page == P_INFO && s->ticks % 16 == 0) update_info(who);
}

__attribute__((section(".text.tick"))) uint64_t tick_hook(uint8_t *part, uint64_t a, uint64_t b,
                                                          uint64_t c) {
  state_t *s = state();
  uint8_t *who = part - UPDATE_PART;
  if (who == FIELD(uint8_t *, g_player) && story()) {
    s->ticks++;
    act(who);
  }
  return ((uint64_t(*)(uint8_t *, uint64_t, uint64_t, uint64_t))s->orig_tick)(part, a, b, c);
}

/* Fixed entry points, 16 bytes apart, in the order of the loader's slot list. */
__asm__(".section .text.entry,\"ax\",@progbits\n"
        ".globl entry\nentry:\n"
        "jmp pad_hook\n.balign 16, 0xcc\n"
        "jmp flip_hook\n.balign 16, 0xcc\n"
        "jmp health_hook\n.balign 16, 0xcc\n"
        "jmp enemy_hook\n.balign 16, 0xcc\n"
        "jmp tick_hook\n.balign 16, 0xcc\n");

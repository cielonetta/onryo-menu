/* Runs the real hook code inside a copy of the real game image (Linux x86-64).
   Usage: test_hook eboot.dump hook.bin const.bin FOLDER (for pictures of the pages) */
#define _GNU_SOURCE
#include <immintrin.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include "shared.h"
#include "items.h"

#define BASE   0x33cf0000ul
#define SIZE   0x7180000ul
#define COL0   0x5005160000ul
#define COL1   0x5007190000ul

static uint32_t stick = 0x8080, buttons, flips, flip_index, *flip_cursor;
static int pad_ret, direct_fails, flexible_fails, allocs;

static int32_t fake_pad(int32_t handle, uint32_t *pad) { (void)handle; pad[0] = buttons; pad[1] = stick; return pad_ret; }
static uint64_t fake_flip(dcb_t *d, uint32_t h, uint32_t i, uint32_t m, int64_t a) {
  assert(h == 0x4e100100 && m == 1 && a == 77);
  flips++; flip_index = i; flip_cursor = d->up;
  return 0x1234;
}
static int32_t fake_alloc(uint64_t len, uint64_t align, int32_t type, int64_t *phys) {
  assert(len == PANEL_SIZE && align == TILE && type == 3);
  allocs++;
  *phys = 0x7000000;
  return direct_fails;
}
static int32_t fake_map(uint64_t *va, uint64_t len, int32_t prot, int32_t flags, int64_t phys, uint64_t align) {
  assert(!*va && len == PANEL_SIZE && prot == 0x33 && !flags && phys == 0x7000000 && align == TILE);
  /* one page extra on each side, unmapped, so a stray write crashes the test */
  uint8_t *p = mmap(0, len + 0x2000, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  assert(!mprotect(p + 0x1000, len, PROT_READ | PROT_WRITE));
  *va = (uint64_t)p + 0x1000;
  return 0;
}
static int32_t fake_flexible(uint64_t *va, uint64_t len, int32_t prot, int32_t flags) {
  return flexible_fails ? flexible_fails : fake_map(va, len, prot, flags, 0x7000000, TILE);
}

static float health_set;
static void *health_who, *health_cause;
static void fake_health(void *who, float health, void *cause) { health_who = who; health_set = health; health_cause = cause; }

static float enemy_set;
static int enemy_calls, tick_calls;
static void *tick_who;
static void fake_enemy(void *who, float health, void *cause) { (void)who, (void)cause; enemy_set = health; enemy_calls++; }
static uint64_t fake_tick(void *who, uint64_t a, uint64_t b, uint64_t c) { tick_who = who, tick_calls++; return a + b + c; }
static float hour_set = -1, spirit_set = -1;
static int hostile = 1, moved;
static void fake_hour(float h) { hour_set = h; }
static uint8_t fake_hostile(void *who) { (void)who; return hostile; }
static void fake_set_spirit(uint8_t *who, uint64_t cause, uint32_t flag, float to, float change) {
  assert(cause == 0x76ed480a7a87fbea && flag == 1 && change > 0);
  *(float *)(who + PLAYER_SPIRIT) = spirit_set = to;
}
static void fake_moved(void *who) { (void)who; moved++; }

/* The game's quest events, points and items. */
static uint8_t events[16][0x48];
static int event_count, points[13], bought_free, bought, item_calls, items_given[64];
static uint8_t *fake_event(uint8_t *list) { assert(list == (uint8_t *)BASE + 0x6e3eb00 && event_count < 16); return events[event_count++]; }
static int fake_points(uint8_t *save, int kind) { assert(save == (uint8_t *)BASE + 0x4ff61d0); return points[kind]; }
static void fake_add_points(uint8_t *save, int kind, int n, uint32_t quiet, uint64_t cause) { (void)save, (void)quiet, (void)cause; points[kind] += n; }
static void fake_item(uint8_t *who, int kind, int n) { (void)who; item_calls++; items_given[kind] += n; *(int *)((uint8_t *)BASE + 0x4ff61d0 + SAVE_ITEMS + 4 * kind) += n; }
static uint8_t step_table[16 * 1100];
static void finish_step(uint8_t *up) { for (int i = 0; i < 1100; i++) if (*(uint8_t **)(step_table + 16 * i) == up) *(uint32_t *)(step_table + 16 * i + 8) = 0x802; }
static int materials_owned = 1;
static uint8_t up_available(uint8_t *up, int c) { (void)c; return !up[0x100]; }
static uint8_t up_materials(uint8_t *up, int c) { (void)c; return up[0x101]; }
static uint8_t up_can_buy(uint8_t *up, int c) { assert(c == -1); int *info = *(int **)(up + UPGRADE_INFO); return materials_owned && points[info[0xbc / 4]] >= info[0xb8 / 4]; }
static void fake_free(uint8_t *up, int c) { assert(c == -1 && !up[0x101]); bought_free++; finish_step(up); }
static void fake_finish(uint8_t *up, uint32_t force) { assert(!force && *(int *)(up + UPGRADE_CHOICE) == -1 && *(int *)(up + UPGRADE_BOUGHT) == 1); bought++; finish_step(up); }

/* The map: fog in two regions, and places in lists. */
static uint8_t fog_table[FOG_REGIONS + 8], place[6][0x280];
static int fog_calls, found;
static void fake_fog(uint8_t *region, uint32_t fog) { assert(!fog && region == fog_table + FOG_FIRST + FOG_SIZE * fog_calls); fog_calls++; }
static uint8_t fake_can_discover(uint8_t *p) { return p[0] == 0; }
static void fake_discover(uint8_t *p, uint32_t known, uint32_t quiet, uint64_t cause) { assert(!p[0] && quiet == 1 && cause == ~0ull); *(uint32_t *)(p + PLACE_KNOWN) = known; found++; }

/* The game's gear: a table, the player's own list, and names. */
#define GEARS 200
static uint8_t gear_table[GEARS * GEAR_RECORD], gear_def[GEARS][0x98], gear_text_buf[80];
static int gear_calls, gear_live, text_open, freed;
static void *gear_owner;
static void fake_acquire(uint8_t *owner, uint64_t id, int v, uint32_t quiet) {
  int n = 0;
  while (n < GEARS && *(uint64_t *)(gear_def[n] + GEAR_ID) != id) n++;
  assert(owner == gear_owner && !owner[0x50] && quiet == 1 && (v == 1 || v == -1) && n < GEARS);
  uint8_t *has = gear_table + n * GEAR_RECORD + 0x20;
  assert(*has == (v == -1)); /* never twice, never something the game gave */
  *has = v == 1, gear_calls++, gear_live += v;
}
static int applied;
static void fake_apply(uint8_t *table, uint32_t quiet) { assert(table == (uint8_t *)BASE + 0x5092730 && quiet == 1 && ((uint8_t *)gear_owner)[0x50] == 1); applied++; }
/* Loaded gear: 0 and 1 are the player's (record 11 and 12), 2 is record 12 of someone else. */
static uint8_t piece[3][0x200];
static int looks_set, worn;
static void fake_look(uint8_t *p, uint64_t gear, uint64_t look, int tier, uint32_t a, uint32_t save) {
  assert(p == piece[0] && gear == 1011 && tier == 3 && !a && save == 1);
  assert(((uint64_t(*)(uint8_t *, uint64_t))(BASE + 0x155ba10))((uint8_t *)BASE + 0x6e3e8b0, look) & 1); /* or the game refuses */
  *(uint64_t *)(p + PIECE_LOOK) = look, looks_set++;
}
static void fake_wear(uint8_t *p, int how, int slot, uint32_t save) {
  assert(p == piece[1] && !how && slot == 1 && save == 1 && gear_table[12 * GEAR_RECORD + 0x20]);
  *(int *)(p + PIECE_SLOT) = slot, worn++;
}
static void fake_text(uint8_t **out, uint64_t id, uint64_t dict, uint32_t a) {
  static uint8_t none[4] = {0xff, 0xff, 0};
  assert(!dict && !a && !text_open);
  *out = none;
  if (id == 5) return;
  assert(id < 100);
  *(int16_t *)gear_text_buf = 1, text_open = 1, *out = gear_text_buf;
  if (id >= 20) sprintf((char *)gear_text_buf + 2, "The Tale of Story %d", (int)id);
  else strcpy((char *)gear_text_buf + 2, id == 9 ? "m01 test" : id == 6 ? "\xe9\x8e\xa7\xe9\x8e\xa7" : id == 7 ? "Saint\xe2\x80\x99s Y\xc5\x8dtei Armor of a very long name" : "Bear Hide Armor");
}
/* Making a character. The side setter is the game's own code; the role and the move are stand-ins. */
static uint8_t person[0x3000] __attribute__((aligned(16))), role_now[0x108];
static uint64_t role_class[8], want_name, want_site, cast_list[0x30];
static int people, roles, not_loaded, make_fails;
static float put_at[4];
static void role_gone(uint8_t *role) {
  assert(role == role_now && !*(int *)(role + 8) && *(uint32_t *)(role + 12) == 0xdeadb0d1);
  roles--, *(int *)(person + 0x2308) = *(int *)(person + 0x230c) = 7; /* the character's own role sets the side again */
}
static uint8_t **fake_role(uint8_t **role, void *cast, uint64_t roster, const uint8_t *name, int seed, uint8_t copy) {
  assert(cast == cast_list && !roster && *(uint64_t *)name == want_name && seed == -1 && copy == 1);
  /* The rest is what the game itself passes at 0x136fa90. */
  assert(name[8] == 1 && !*(int *)(name + 12) && *(int *)(name + 16) == -1 && *(int *)(name + 20) == 0x3f);
  assert(*(int64_t *)(name + 24) == -1 && !*(uint16_t *)(name + 32));
  memset(role_now, 0, sizeof(role_now)), role_class[3] = (uint64_t)role_gone;
  *(void **)role_now = role_class, *(int *)(role_now + 8) = 1, roles++, *role = role_now;
  return role;
}
static void fake_fill(uint8_t *role, uint8_t make) {
  assert(role == role_now && make == 1);
  memset(person, 0, sizeof(person)), memset(put_at, 0, sizeof(put_at));
  *(int *)(person + 0xf1c) = -1; /* no side forced by the story */
  if (!make_fails) *(void **)(role + ROLE_STEP) = person;
}
static uint8_t fake_loaded(uint64_t site) { assert(site == want_site); return !not_loaded; }
static void fake_move(uint8_t *step, __m128 to) { assert(step == person && !roles); _mm_storeu_ps(put_at, to), people++; }
static uint64_t hash_of(const char *name) { uint64_t h = 0; while (*name) h = h * 101 + *name++; return h; }
static void *fake_block(uint64_t *want) { return aligned_alloc(16, (want[0] + 15) & ~15ull); }
static void fake_free_text(uint8_t *t) { if (t != gear_text_buf) { free(t); return; } /* the dye table grew */ assert(text_open && !*(int16_t *)t); text_open = 0, freed++; }

/* Another body for the player. */
static uint8_t bodies[6][0x48];
static int body_made, body_gone, body_calls;
static void fake_body(uint8_t **out, uint8_t *who, uint64_t key) {
  static const char *name[] = {"", "stepswap_hero_jin", "stepswap_hero_oyuki", "stepswap_hero_nagato", "stepswap_hero_jubei", "stepswap_hero_past"};
  (void)who, body_made = 0;
  for (int i = 1; i < 6; i++) if (key == hash_of(name[i])) body_made = i;
  assert(body_made);
  *out = body_gone ? 0 : bodies[body_made];
  if (*out) ++*(int *)(*out + 8);
}
static void fake_use(uint8_t *who, uint8_t *body) { *(uint8_t **)(who + PLAYER_BODY) = body, body_calls++; }
static uint8_t *at(uint64_t off) { return (uint8_t *)BASE + off; }
/* Faces and stances. */
static uint64_t face_got[5];
static void fake_manifest(uint8_t *who, uint64_t key) { (void)who, face_got[0] = key; }
static void fake_blink(uint8_t *who, uint64_t key) { (void)who, face_got[1] = key; }
static void fake_saccade(uint8_t *who, uint64_t key) { (void)who, face_got[2] = key; }
static void fake_lip(uint8_t *who, uint64_t key) { (void)who, face_got[3] = key; }
static void fake_neck(uint8_t *who, uint64_t key) { (void)who, face_got[4] = key; }
static uint8_t gadgets[16];
static int gadget_kinds, snaps, snap_waits;
static void *fake_gadget(uint8_t *held, uint32_t kind, uint64_t key, void *none) {
  assert(held == gadgets && kind >= 6 && kind < 10 && key == ~0ull && !none);
  gadget_kinds |= 1 << kind;
  return held;
}
static void fake_snap(uint8_t *who, uint32_t stance, uint32_t flag) {
  assert(!flag), snaps++;
  *(uint32_t *)(who + PLAYER_STANCE_NEXT) = stance;
  *(uint32_t *)at(0x4ff6450 + 0xc90) = stance; /* the save */
  *(uint32_t *)(who + (snap_waits ? PLAYER_STANCE_ASK : PLAYER_STANCE)) = stance;
}

/* Call through the game's own import stubs, as the game does. */
static uint32_t pad(int32_t handle, uint32_t b) {
  uint32_t data[64] = {0};
  buttons = b;
  int r = ((int32_t(*)(int32_t, uint32_t *))at(0x17e75b0))(handle, data);
  assert(r == pad_ret);
  return data[0];
}
static uint64_t flip(dcb_t *d, uint32_t i) {
  return ((uint64_t(*)(dcb_t *, uint32_t, uint32_t, uint32_t, int64_t))at(0x17e80c0))(d, 0x4e100100, i, 1, 77);
}

static state_t *s;
static int at_line;
static void load(const char *path, uint64_t off, size_t max) {
  uint64_t hash = 0xcbf29ce484222325ull;
  for (size_t i = 0; i < max; i++) hash = (hash ^ at(off)[i]) * 0x100000001b3ull;
  for (size_t i = 0; i < max && off != OFF_FAR; i++) assert(!at(off)[i]);
  assert(off != OFF_FAR || hash == FAR_HASH);
  FILE *f = fopen(path, "rb");
  assert(f);
  size_t n = fread(at(off), 1, max, f);
  assert(n > 32 && fgetc(f) == EOF);
  printf("%s: %zu of %zu bytes\n", path, n, max);
  fclose(f);
}

/* AMD addrlib (Mesa, MIT) GFX10_SW_64K_R_X_1xaa, 16 pipes, 4 bytes: nibbles 2, 74, 31. */
static uint32_t pixel(uint32_t x, uint32_t y) {
#define X(n) (x >> n & 1)
#define Y(n) (y >> n & 1)
  uint32_t bit[16] = {0, 0, X(0), X(1), Y(0), Y(1), Y(2), X(2),
                      X(3) ^ Y(3), X(4) ^ Y(4), Y(5) ^ X(6), X(5) ^ Y(6), Y(3), X(4), Y(6), X(6)};
  uint32_t off = 0;
  for (int i = 0; i < 16; i++) off |= bit[i] << i;
  return *(uint32_t *)(s->panel + (uint64_t)((y >> 7) * 8 + (x >> 7)) * 0x10000 + off);
}
/* Replace a game function: mov rax, target; jmp rax */
static void patch(uint64_t off, void *target) {
  uint8_t code[12] = {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};
  memcpy(code + 2, &target, 8);
  memcpy(at(off), code, 12);
}
static void press(uint32_t b) { pad(5, b); pad(5, 0); }
#define press(b) (at_line = __LINE__, (void)press(b))
static void open_menu(void) { pad(5, PAD_R3); pad(5, PAD_R3 | PAD_LEFT); pad(5, 0); assert(s->visible && s->page == P_MAIN && !s->row); }
static void go_to(uint32_t row) { while (s->row != row) press(PAD_DOWN); }
static void save_picture(const char *dir, const char *name) {
  char path[300];
  snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
  FILE *f = fopen(path, "wb");
  assert(f);
  fprintf(f, "P6 %d %d 255\n", PANEL_W, PANEL_H);
  for (int y = 0; y < PANEL_H; y++)
    for (int x = 0; x < PANEL_W; x++) {
      uint32_t c = pixel(x, y);
      assert(c >> 30 == 3); /* every pixel was drawn */
      fputc(c >> 2 & 255, f), fputc(c >> 12 & 255, f), fputc(c >> 22 & 255, f);
    }
  fclose(f);
}
static uint32_t row_pixel(int row) { return pixel(30, 78 + row * 52 + 26); }
static void only_row_lit(int row) {
  for (int i = 0; i < 11; i++) assert((row_pixel(i) == row_pixel(row)) == (i == row));
}

enum { PACKETS = 12, DWORDS = PACKETS * 7 };
static uint32_t ring[0x1000];
/* The panel is the top right 1024x768 of 3840x2160: tile columns 22 to 29, rows 0 to 5. The bytes that must say
   "not compressed" follow from how tiles are numbered, measured on the console (NOTES.md, version 6). */
static void check_packets(uint64_t colour, const uint32_t *p) {
  static uint8_t raw[0x28000];
  memset(raw, 0, sizeof(raw));
  for (int n = 0; n < PACKETS; n++, p += 7) {
    uint64_t src = p[2] | (uint64_t)p[3] << 32, dst = p[4] | (uint64_t)p[5] << 32;
    assert(p[0] == 0xc0055000);
    if (n < 6) {
      assert(p[1] == 0x80000000 && src == s->panel + n * 0x80000ul && dst == colour + (n * 30ul + 22) * 0x10000 && p[6] == 0x80000);
      continue;
    }
    assert(p[1] == 0xc0000000 && src == 0xffffffff && dst >= colour + 0x2008000 && dst + p[6] <= colour + 0x2030000);
    for (uint32_t i = 0; i < p[6]; i++) assert(!raw[dst - colour - 0x2008000 + i]++);
  }
  for (int y = 0; y < 20; y++)
    for (int x = 0; x < 32; x++) {
      int tile = (y / 4 * 4 + x / 8) * 32 + (x & 1) + (x >> 1 & 1) * 4 + (x >> 2 & 1) * 16 + (y & 1) * 2 + (y >> 1 & 1) * 8;
      for (int i = 0; i < 256; i++) assert(raw[tile * 256 + i] == (x >= 22 && x < 30 && y < 6));
    }
}

static void crashed(int sig, siginfo_t *i, void *u) {
  printf("signal %d at eboot+%#lx, address %p, after line %d\n", sig, (long)((ucontext_t *)u)->uc_mcontext.gregs[REG_RIP] - (long)BASE, i->si_addr, at_line);
  fflush(stdout), _Exit(1);
}

int main(int argc, char **argv) {
  sigaction(SIGSEGV, &(struct sigaction){.sa_sigaction = crashed, .sa_flags = SA_SIGINFO}, 0);
  assert(argc == 7);
  uint8_t *m = mmap((void *)BASE, SIZE, PROT_READ | PROT_WRITE | PROT_EXEC,
                    MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
  assert(m == (void *)BASE);
  FILE *f = fopen(argv[1], "rb");
  assert(f && fread(m, 1, SIZE, f) == SIZE);
  fclose(f);
  for (int i = 0; i < 0x1000; i++) assert(!at(OFF_STATE)[i]);
  load(argv[2], OFF_CAVE, CAVE_SIZE);
  load(argv[3], OFF_FAR, FAR_SIZE);
  load(argv[4], OFF_CONST, CONST_SIZE);
  load(argv[5], OFF_TABLE, TABLE_SIZE);
  /* same access the game has: constants read-only */
  assert(!mprotect(at(0x1e7c000), 0x4000, PROT_READ) && !mprotect(at(0x2028000), 0x4000, PROT_READ));

  s = (state_t *)at(OFF_STATE);
  const state_t fresh = {.magic = STATE_MAGIC, .orig_pad = (uint64_t)fake_pad, .orig_flip = (uint64_t)fake_flip,
                         .orig_health = (uint64_t)fake_health, .size = NORMAL_SIZE, .stick = 0x8080, .speed = 1,
                         .orig_enemy = (uint64_t)fake_enemy, .orig_tick = (uint64_t)fake_tick,
                         .alloc_direct = (uint64_t)fake_alloc, .map_direct = (uint64_t)fake_map,
                         .map_flexible = (uint64_t)fake_flexible};
  *s = fresh;
  *(uint64_t *)at(OFF_SLOT_PAD) = BASE + OFF_CAVE;
  *(uint64_t *)at(OFF_SLOT_FLIP) = BASE + OFF_CAVE + 16;
  assert(*(uint64_t *)at(OFF_SLOT_HEALTH) == BASE + OFF_SET_HEALTH);
  *(uint64_t *)at(OFF_SLOT_HEALTH) = BASE + OFF_CAVE + 32;
  assert(*(uint64_t *)at(OFF_SLOT_ENEMY) == BASE + OFF_SET_ENEMY);
  *(uint64_t *)at(OFF_SLOT_ENEMY) = BASE + OFF_CAVE + 48;
  assert(*(uint64_t *)at(OFF_SLOT_TICK) == BASE + OFF_TICK);
  *(uint64_t *)at(OFF_SLOT_TICK) = BASE + OFF_CAVE + 64;
  dcb_t d = {ring, ring + 0x1000, ring + 8, ring + 0xff0, 0, 0, 4};
  *(dcb_t **)at(OFF_RENDERER + R_DCB) = &d;

  /* No memory at all: stays closed, the game keeps its buttons, and it is not retried. */
  direct_fails = flexible_fails = 0x80020023;
  pad(5, PAD_R3);
  pad(5, PAD_R3 | PAD_LEFT);
  assert(!s->visible && s->alloc_error == (int)0x80020023 && allocs == 1);
  pad(5, 0);
  assert(pad(5, PAD_UP) == PAD_UP);
  pad(5, PAD_R3);
  pad(5, PAD_R3 | PAD_LEFT);
  assert(allocs == 1);
  /* Only the second kind of memory works. */
  *s = fresh;
  flexible_fails = 0;
  pad(5, PAD_R3);
  pad(5, PAD_R3 | PAD_LEFT);
  assert(s->visible && s->panel);
  *s = fresh;
  direct_fails = 0;

  /* Closed: everything passes through, and L3 + R3 or Left then R3 do not open it. */
  assert(flip(&d, 0) == 0x1234 && d.up == ring + 8 && flips == 1);
  assert(pad(5, 0x06) == 0x06 && pad(5, 0) == 0);
  assert(pad(5, ~0u & ~PAD_R3) == (~0u & ~PAD_R3) && pad(5, ~0u) == ~0u && !s->visible);
  pad(5, 0);

  /* Open. The press is hidden, other buttons are not. */
  assert(pad(5, PAD_R3) == PAD_R3);
  assert(pad(5, PAD_R3 | PAD_LEFT) == PAD_R3 && s->visible && s->row == 0);
  only_row_lit(0);
  assert(pad(5, 0) == 0);

  /* Open: no D-pad, X or O on any controller; all other buttons still work. */
  for (int b = 0; b < 32; b++) {
    if (1u << b == PAD_CIRCLE) continue; /* checked below */
    uint32_t want = 1u << b & MENU_KEYS ? 0 : 1u << b;
    assert(pad(5, 1u << b) == want && pad(6, 0) == 0 && pad(5, 0) == 0 && s->visible);
  }
  assert(s->page == P_PLAYER && s->row == 0); /* X opened the first page */
  assert(pad(5, PAD_CIRCLE) == 0 && pad(5, 0) == 0 && s->visible && s->page == P_MAIN && s->row == 0);
  only_row_lit(0);

  /* Move: one step per press, wraps both ways. */
  pad(5, PAD_DOWN); pad(5, PAD_DOWN); pad(5, 0);
  assert(s->row == 1);
  only_row_lit(1);
  pad(5, PAD_UP); pad(5, 0); pad(5, PAD_UP); pad(5, 0);
  assert(s->row == 11); /* the last row */
  only_row_lit(11);

  /* Colour row: three presses come back to the first colour. */
  pad(5, PAD_UP); pad(5, 0);
  uint32_t first = row_pixel(10);
  pad(5, PAD_CROSS); pad(5, 0);
  assert(s->theme == 1 && row_pixel(10) != first);
  pad(5, PAD_CROSS); pad(5, 0); pad(5, PAD_CROSS); pad(5, 0);
  assert(s->theme == 0 && row_pixel(10) == first);

  /* Shown: both screen buffers get the panel before the flip. */
  assert(flip(&d, 2) == 0x1234 && flip_index == 2 && d.up == ring + 8 + DWORDS && flip_cursor == d.up);
  check_packets(COL0, ring + 8);
  flip(&d, 3);
  check_packets(COL1, ring + 8 + DWORDS);
  assert(d.up == ring + 8 + 2 * DWORDS && s->drawn == 2 && !s->skipped);

  /* Nearly full buffer, unknown buffer and other screen mode: skip, but still flip. */
  uint32_t *up = d.up;
  d.down = d.up + DWORDS + 0x100 + 3;
  flip(&d, 0);
  d.down = ring + 0xff0;
  dcb_t other = d;
  flip(&other, 0);
  *(uint32_t *)at(OFF_RENDERER + R_RT0 + RT_INFO) ^= 0x10000000;
  flip(&d, 0);
  *(uint32_t *)at(OFF_RENDERER + R_RT0 + RT_INFO) ^= 0x10000000;
  assert(d.up == up && other.up == up && s->skipped == 3 && flips == 6);

  /* A failed read is left alone. */
  pad_ret = -1;
  assert(pad(5, PAD_CIRCLE) == PAD_CIRCLE && s->visible);
  pad_ret = 0;

  go_to(0);
  /* O closes; the game does not see it until it is pressed again. D-pad works again. */
  assert(pad(5, PAD_CIRCLE) == 0 && !s->visible);
  assert(pad(5, PAD_CIRCLE | PAD_UP) == PAD_UP && pad(5, 0) == 0);
  assert(pad(5, PAD_CIRCLE) == PAD_CIRCLE && pad(5, MENU_KEYS) == MENU_KEYS && !s->visible);
  pad(5, 0);

  /* The combo and "Close menu" close it too; a held D-pad stays hidden until released. */
  pad(5, PAD_R3); pad(5, PAD_R3 | PAD_LEFT); pad(5, PAD_R3);
  assert(s->visible && allocs == 3);
  assert(pad(5, PAD_R3 | PAD_LEFT) == PAD_R3 && !s->visible);
  assert(pad(5, PAD_LEFT) == 0 && pad(5, 0) == 0 && pad(5, PAD_LEFT) == PAD_LEFT);
  pad(5, PAD_R3); pad(5, PAD_R3 | PAD_LEFT); pad(5, 0);
  pad(5, PAD_UP); pad(5, 0);
  assert(pad(5, PAD_CROSS) == 0 && !s->visible);
  flip(&d, 0);
  assert(d.up == up);

  /* From here on with a player. Its class table is the game's own; only "moved" is replaced. */
  static uint8_t player[0x5000], other_player[0x5000];
  static uint64_t table[0x80];
  memcpy(table, at(0x1cdc658), sizeof(table));
  table[0x180 / 8] = (uint64_t)fake_moved;
  *(void **)at(OFF_PLAYER) = player;
  *(void **)player = table;
  /* As in the frame loop: the first entry of the table at +0x610. The class builder (0xe1fa00) sets it. */
  *(uint64_t *)(player + UPDATE_PART) = *(uint64_t *)(other_player + UPDATE_PART) = BASE + 0x1cdc9e8;
  patch(0xa54030, fake_hour), patch(0x101f650, fake_hostile), patch(0xe2fa70, fake_set_spirit);
#define F(who, off) (*(float *)((who) + (off)))
#define RATE (*(float *)at(0x7173fdc))
#define CLOCK (*(float *)at(0x7173fd0))
#define MODE (*at(0x50924d8))
#define FLAGS(who) (*(uint32_t *)((who) + PLAYER_FLAGS))
#define PERK(n) player[PLAYER_PERKS + (n)]
#define TICK(who) ((uint64_t(*)(void *, uint64_t, uint64_t, uint64_t))**(uint64_t **)((uint8_t *)(who) + UPDATE_PART))((uint8_t *)(who) + UPDATE_PART, 1, 2, 3)
#define SET(who, hp) ((void (*)(void *, float, void *))*(uint64_t *)at(OFF_SLOT_HEALTH))(who, hp, &d)
#define HIT(who, hp) ((void (*)(void *, float, void *))*(uint64_t *)at(OFF_SLOT_ENEMY))(who, hp, &d)
  MODE = 0, RATE = 1, CLOCK = 10.5f / 24;
  F(player, PLAYER_HEALTH) = F(other_player, PLAYER_HEALTH) = 60;
  F(player, PLAYER_SPIRIT) = 1;
  F(player, PLAYER_SPIRIT_BONUS1) = 1;
  for (int i = 0; i < 4; i++) F(player, OBJ_SCALE + 4 * i) = 1, F(player, OBJ_POSITION + 4 * i) = i < 3 ? 1000 * (i + 1) : 1;
  static uint8_t before[0x5000];

  /* Everything off: the update runs, returns its result and leaves the player untouched. */
  memcpy(before, player, sizeof(player));
  uint32_t ticks = s->ticks;
  assert(TICK(player) == 6 && TICK(other_player) == 6 && tick_calls == 2 && s->ticks == ticks + 1);
  assert(tick_who == other_player + UPDATE_PART);
  assert(!memcmp(before, player, sizeof(player)) && RATE == 1 && !moved && s->hour == 10 && !s->scene);
  SET(player, 10);
  assert(health_set == 10 && health_who == player && health_cause == &d);
  HIT(other_player, 50);
  assert(enemy_set == 50 && !s->kills);

  /* God mode: X toggles it, only losses of the player are stopped. */
  open_menu();
  press(PAD_CROSS);
  assert(s->page == P_PLAYER);
  press(PAD_CROSS);
  assert(s->on[T_GOD]);
  SET(player, 10);
  assert(health_set == 60 && s->blocked == 1);
  SET(player, __builtin_nanf(""));
  assert(health_set == 60 && s->blocked == 2);
  SET(player, 80); /* healing */
  assert(health_set == 80);
  SET(other_player, 10);
  assert(health_set == 10 && health_who == other_player && s->blocked == 2);
  MODE = 1; /* other game modes: nothing works */
  SET(player, 10);
  assert(health_set == 10);
  MODE = 0;

  /* Endless spirit: filled to the player's own maximum, once. */
  go_to(1), press(PAD_CROSS);
  TICK(player);
  assert(spirit_set == 3);
  spirit_set = -1;
  TICK(player);
  assert(spirit_set == -1);

  /* One-hit kills: only real hits, only on people who can be hostile and are not protected. */
  go_to(2), press(PAD_CROSS);
  HIT(other_player, 50);
  assert(enemy_set == 0 && s->kills == 1);
  HIT(other_player, 60);
  assert(enemy_set == 60);
  HIT(other_player, 70);
  assert(enemy_set == 70 && s->kills == 1);
  hostile = 0;
  HIT(other_player, 50);
  assert(enemy_set == 50);
  hostile = 1;
  for (int b = 0; b < 32; b++) {
    FLAGS(other_player) = 1u << b;
    HIT(other_player, 50);
    assert(enemy_set == (0x6a0000u >> b & 1 ? 50 : 0));
  }
  FLAGS(other_player) = 0;

  /* Size: steps with Left and Right, stops at the ends, X goes back to normal. */
  go_to(3);
  save_picture(argv[6], "player");
  for (int i = 0; i < 8; i++) press(PAD_RIGHT);
  TICK(player);
  assert(F(player, OBJ_SCALE) == 2 && F(player, OBJ_SCALE + 8) == 2 && F(player, OBJ_SCALE + 12) == 1 && moved == 1);
  TICK(player);
  assert(moved == 1);
  for (int i = 0; i < 8; i++) press(PAD_LEFT);
  TICK(player);
  assert(F(player, OBJ_SCALE) == 0.5f);
  press(PAD_CROSS);
  TICK(player);
  assert(F(player, OBJ_SCALE) == 1 && moved == 3);
  F(player, OBJ_SCALE) = 1.5f; /* the game's own change is left alone */
  TICK(player);
  assert(F(player, OBJ_SCALE) == 1.5f && moved == 3);
  F(player, OBJ_SCALE) = 1;

  /* Teleport. */
  press(PAD_CIRCLE), go_to(1), press(PAD_CROSS);
  assert(s->page == P_TELEPORT);
  go_to(1), press(PAD_CROSS), TICK(player); /* nothing saved yet */
  go_to(2), press(PAD_CROSS), TICK(player);
  assert(moved == 3);
  go_to(0), press(PAD_CROSS), TICK(player);
  assert(s->have_spot && s->spot_state == SPOT_SAVED && moved == 3);
  F(player, OBJ_POSITION) = 6000;
  go_to(1), press(PAD_CROSS), TICK(player);
  assert(fabsf(F(player, OBJ_POSITION) - 1000) < 1 && fabsf(F(player, OBJ_POSITION + 4) - 2000) < 1 &&
         fabsf(F(player, OBJ_POSITION + 8) - 3000) < 1 && F(player, OBJ_POSITION + 12) == 1);
  assert(s->spot_state == SPOT_DONE && moved == 4);
  TICK(player);
  assert(moved == 4); /* once per press */
  go_to(2), press(PAD_CROSS), TICK(player);
  assert(fabsf(F(player, OBJ_POSITION) - 6000) < 5 && moved == 5);
  FLAGS(player) = FLAGS_SCENE;
  go_to(1), press(PAD_CROSS), TICK(player);
  assert(s->spot_state == SPOT_BUSY && moved == 5);
  FLAGS(player) = 0;
  *(uint64_t *)(player + OBJ_PARENT) = 8, player[OBJ_ATTACHED] = 1;
  press(PAD_CROSS), TICK(player);
  assert(s->spot_state == SPOT_BUSY && moved == 5);
  *(uint64_t *)(player + OBJ_PARENT) = 0, player[OBJ_ATTACHED] = 0;
  F(player, OBJ_POSITION) = 30000;
  press(PAD_CROSS), TICK(player);
  assert(s->spot_state == SPOT_FAR && moved == 5);
  F(player, OBJ_POSITION) = __builtin_nanf("");
  press(PAD_CROSS), TICK(player);
  assert(s->spot_state == SPOT_FAR && moved == 5);
  F(player, OBJ_POSITION) = 1000;
  save_picture(argv[6], "teleport");

  /* Time of day: whole hours, wraps, not while a scene holds the clock. */
  press(PAD_CIRCLE);
  assert(s->page == P_MAIN && s->row == 1); /* back on the row it came from */
  go_to(2), press(PAD_CROSS);
  press(PAD_LEFT), press(PAD_LEFT), TICK(player);
  assert(hour_set == 8);
  CLOCK = 0.2f / 24, TICK(player), press(PAD_LEFT), TICK(player);
  assert(hour_set == 23);
  CLOCK = 19.f / 24, RATE = 0, hour_set = -1, TICK(player);
  assert(s->scene);
  press(PAD_RIGHT), TICK(player);
  assert(hour_set == -1);
  RATE = 1, TICK(player);
  go_to(1), press(PAD_CROSS), TICK(player);
  assert(RATE == 0 && !s->scene);
  RATE = 2, TICK(player); /* the game sets it again */
  assert(RATE == 0);
  TICK(player);
  save_picture(argv[6], "world");
  press(PAD_CROSS), TICK(player);
  assert(RATE == 2);
  RATE = 0, TICK(player), TICK(player);
  assert(RATE == 0); /* a scene's own stop is left alone */
  RATE = 1;

  /* Info. */
  static uint8_t tasks[45 * TASK_SIZE];
  static const int states[] = {0, 1, 1, 2, 7};
  for (int i = 0; i < 5; i++) *(int *)(tasks + i * TASK_SIZE + TASK_STATE) = states[i];
  *(void **)at(0x6e3e8f0) = tasks, *(int16_t *)at(0x6e3e902) = 5;
  press(PAD_CIRCLE), go_to(4), press(PAD_CROSS);
  F(player, OBJ_POSITION) = -240292.5f, CLOCK = 6.51f / 24;
  for (int i = 0; i < 16; i++) TICK(player);
  assert(s->info[I_HEALTH] == 60 && s->info[I_SPIRIT] == 30 && s->info[I_X] == -240292 && s->info[I_TIME] == 390);
  assert(s->info[I_LOCKED] == 1 && s->info[I_OPEN] == 2 && s->info[I_DONE] == 1);
  for (int i = 0; i < 40; i++) pad(5, 0);
  go_to(8);
  assert(s->top == 0);
  save_picture(argv[6], "info");
  *(void **)at(0x6e3e8f0) = 0;
  for (int i = 0; i < 16; i++) TICK(player);

  /* Perks: every item has a real number, and no two are the same. */
  uint32_t perks = 0;
  for (uint32_t i = 0; i < ITEMS; i++) {
    assert(!i || items[i].page >= items[i - 1].page);
    assert(strlen(items[i].name) < sizeof(items[i].name) && items[i].page < PAGES);
    if (items[i].action != A_PERK) continue;
    perks++;
    assert(items[i].arg >= 34 && items[i].arg < 437);
    for (uint32_t j = 0; j < i; j++) assert(items[j].action != A_PERK || items[j].arg != items[i].arg);
  }
  PERK(214) = PERK(250) = 1; /* the player's own */
  memcpy(before, player, sizeof(player));
  press(PAD_CIRCLE), go_to(3), press(PAD_CROSS);
  assert(s->page == P_PERKS);
  save_picture(argv[6], "perks");
  go_to(3), press(PAD_CROSS), go_to(1), press(PAD_CROSS), TICK(player);
  assert(PERK(193) == 1 && PERK(192) == 0 && PERK(194) == 0);
  PERK(193) = 0, TICK(player); /* the game rebuilds its list */
  assert(PERK(193) == 1);
  save_picture(argv[6], "stealth");
  press(PAD_CROSS), TICK(player);
  assert(!memcmp(before, player, sizeof(player)));
  /* One the player owns cannot be switched off. */
  press(PAD_CIRCLE), assert(s->page == P_PERKS && s->row == 3);
  go_to(4), press(PAD_CROSS), press(PAD_CROSS), TICK(player);
  assert(s->page == P_SURVIVAL && PERK(214) == 1);
  save_picture(argv[6], "survival");
  /* All on, then restore: exactly the bytes from before, and nothing else touched in between. */
  press(PAD_CIRCLE), go_to(7), press(PAD_CROSS), TICK(player);
  uint32_t on = 0, changed = 0;
  for (uint32_t i = 0; i < ITEMS; i++) on += items[i].action == A_PERK && PERK(items[i].arg) == 1;
  for (uint32_t i = 0; i < sizeof(player); i++) changed += player[i] != before[i];
  assert(on == perks && changed == perks - 2);
  go_to(8);
  save_picture(argv[6], "restore");
  press(PAD_CROSS), TICK(player);
  assert(!memcmp(before, player, sizeof(player)));
  /* A new player object while perks are on: they are applied again and can still be restored. */
  go_to(7), press(PAD_CROSS), TICK(player);
  static uint8_t second[0x5000];
  memcpy(second, before, sizeof(second));
  *(void **)at(OFF_PLAYER) = second;
  TICK(player), TICK(second);
  assert(second[PLAYER_PERKS + 193] == 1);
  go_to(8), press(PAD_CROSS), TICK(second);
  assert(!memcmp(before, second, sizeof(second)));

  press(PAD_CIRCLE);
  assert(s->page == P_MAIN);

  /* No clip. The camera is behind the player and looks along +x or, with the other sign, -x. */
  static uint8_t view[0x200];
#define POS(i) F(second, OBJ_POSITION + 4 * (i))
#define NO_FALL (*(int *)(second + PLAYER_NO_FALL))
#define NO_GROUND (*(int *)(second + PLAYER_NO_GROUND))
#define CLICK(n) (*(uint32_t *)at(0x462c174) += (n))
  *(void **)at(0x6ddae88) = view;
  POS(0) = 1000, POS(1) = 2000, POS(2) = 3000, NO_FALL = 2;
  F(view, VIEW_POSITION) = 500, F(view, VIEW_POSITION + 4) = 2000, F(view, VIEW_POSITION + 8) = 3000;
  F(view, VIEW_FORWARD) = 1;
  go_to(0), press(PAD_CROSS), go_to(4), press(PAD_CROSS);
  CLICK(24), TICK(second);
  assert(s->on[T_NO_CLIP] && NO_FALL == 3 && NO_GROUND == 1 && fabsf(POS(0) - 1000) < 1);
  stick = 0x0080, pad(5, 0), CLICK(144), TICK(second); /* forward for a tenth of a second at 10 m/s */
  assert(fabsf(POS(0) - 1100) < 1 && fabsf(POS(1) - 2000) < 1 && fabsf(POS(2) - 3000) < 1);
  F(view, VIEW_FORWARD) = -1, CLICK(144), TICK(second);
  assert(fabsf(POS(0) - 1200) < 1);
  CLICK(100000), TICK(second); /* a long pause does not become a long jump */
  assert(fabsf(POS(0) - 1300) < 1);
  stick = 0x80ff, pad(5, 0), CLICK(144), TICK(second); /* right: -y when looking along +x */
  assert(fabsf(POS(0) - 1300) < 1 && fabsf(POS(1) - 1900) < 2);
  F(view, VIEW_FORWARD) = 0.6f, F(view, VIEW_FORWARD + 8) = 0.8f;
  stick = 0x0080, pad(5, 0), CLICK(144), TICK(second); /* looking up goes up */
  assert(fabsf(POS(0) - 1360) < 2 && fabsf(POS(2) - 3080) < 2);
  stick = 0x8080, pad(5, 0), POS(2) = 2990, CLICK(24), TICK(second); /* gravity is undone */
  assert(fabsf(POS(2) - 3080) < 2);
  POS(0) = 9000, CLICK(24), TICK(second); /* the game's own jump is accepted */
  assert(fabsf(POS(0) - 9000) < 1);
  FLAGS(second) = FLAGS_SCENE, POS(0) = 9100, TICK(second);
  assert(NO_FALL == 2 && NO_GROUND == 0 && POS(0) == 9100);
  FLAGS(second) = 0, TICK(second);
  assert(NO_FALL == 3 && fabsf(POS(0) - 9100) < 1);
  go_to(5);
  save_picture(argv[6], "noclip");
  go_to(4), press(PAD_CROSS), TICK(second);
  assert(NO_FALL == 2 && NO_GROUND == 0);
  press(PAD_CIRCLE);

  /* Quests: three running ones of which one is only a part; finishing needs X twice. */
  patch(0x15a2b10, fake_text), patch(0x16af3f0, fake_free_text);
  patch(0x152d690, fake_event), patch(0x1312be0, fake_finish), patch(0xd9a560, fake_points);
  patch(0xd9a6b0, fake_add_points), patch(0xe31260, fake_item), patch(0xe56b20, fake_free);
  static uint8_t group[5][0x80], step_info[8][0x90];
  static void *groups[5], *step_infos[1100];
  memset(tasks, 0, sizeof(tasks)), memset(step_table, 0, sizeof(step_table));
  for (int i = 0; i < 5; i++) {
    groups[i] = group[i];
    *(int16_t *)(group[i] + GROUP_RECORD) = i;
    *(int *)(tasks + i * TASK_SIZE + TASK_STATE) = i ? 1 : 2; /* 0 is finished, 4 is not loaded */
    *(uint64_t *)(tasks + i * TASK_SIZE + TASK_RUNNING) = i < 4;
  }
  group[2][GROUP_NESTED] = 1;
  *(int16_t *)(group[1] + GROUP_FIRST) = 0, *(int16_t *)(group[1] + GROUP_END) = 5;
  *(int16_t *)(group[3] + GROUP_FIRST) = 5, *(int16_t *)(group[3] + GROUP_END) = 8;
  static const uint8_t step_states[] = {2, 1, 1, 0, 0, 1, 0, 0};
  for (int i = 0; i < 8; i++) step_infos[i] = step_info[i], *(uint32_t *)(step_table + 16 * i + 8) = 0x800 | step_states[i];
  *(void **)at(0x6e3e8f0) = tasks, *(void **)at(0x6e3e8e8) = groups;
  *(void **)at(0x6e3e8e0) = step_table, *(void **)at(0x6e3e8d8) = step_infos;
  *(uint16_t *)at(0x6e3e900) = 1100, *(int *)at(0x6e3e998) = 2, *(int *)at(0x53faee0) = 3;
  go_to(5), press(PAD_CROSS), go_to(6), press(PAD_RIGHT);
  TICK(second);
  assert(s->page == P_QUESTS && s->quest == 2 && s->quest_done == 1 && s->quest_steps == 5);
  press(PAD_RIGHT), TICK(second);
  assert(s->quest == 4 && s->quest_steps == 3);
  press(PAD_RIGHT), TICK(second);
  assert(s->quest == 2);
  press(PAD_LEFT), TICK(second);
  assert(s->quest == 4);
  press(PAD_LEFT), TICK(second);
  go_to(7), press(PAD_CROSS), TICK(second);
  assert(s->note == NOTE_SURE && !event_count);
  save_picture(argv[6], "quests");
  go_to(6), go_to(7), press(PAD_CROSS), TICK(second); /* leaving the row asks again */
  assert(s->note == NOTE_SURE && !event_count);
  go_to(6), go_to(7), press(PAD_CROSS), press(PAD_CROSS), TICK(second);
  assert(s->note == NOTE_DONE && event_count == 2);
  for (int i = 0; i < 2; i++)
    assert(*(int *)events[i] == 0 && *(void **)(events[i] + 8) == step_info[i + 1] &&
           *(uint64_t *)(events[i] + 0x38) == 0x42c6d1f0cb5396b && *(int *)(events[i] + 0x40) == -1);
  TICK(second);
  assert(event_count == 2); /* once per press */
  *(int *)at(0x6e3e998) = 1, press(PAD_CROSS), press(PAD_CROSS), TICK(second);
  assert(event_count == 2 && s->note == NOTE_BUSY);
  *(int *)at(0x6e3e998) = 2;
  for (int i = 0; i < 5; i++) *(uint64_t *)(tasks + i * TASK_SIZE + TASK_RUNNING) = 0;
  press(PAD_CROSS), press(PAD_CROSS), TICK(second);
  assert(event_count == 2 && s->note == NOTE_NOTHING && !s->quest);

  /* The lists. The functions that send the events are the game's own. */
  enum { QUESTS = 45 };
  static uint8_t quest[QUESTS][0x80], quest_step[QUESTS][0x98];
  static void *quests[QUESTS];
  static const struct { uint8_t kind, state; uint64_t title; } about[] = {
      {0, 2, 20}, {0, 1, 24} /* nested */, {0, 0, 21}, {0, 1, 21}, {0x26, 1, 22}, {0, 1, 5}, {0, 1, 9},
      {0, 1, 0x11b9af100ae4d09e}, {0, 1, 25} /* another mode */, {1, 0, 23}, {0, 1, ~0ull}, {0xee, 1, 26}};
  for (int i = 0; i < QUESTS; i++) {
    int known = i < (int)(sizeof(about) / sizeof(about[0]));
    if (i == 30) continue; /* no group there */
    quests[i] = quest[i], step_infos[i] = quest_step[i];
    *(int16_t *)(quest[i] + GROUP_RECORD) = i, *(int16_t *)(quest[i] + GROUP_LAST) = i;
    *(uint64_t *)(quest[i] + GROUP_TITLE) = known ? about[i].title : 40 + (uint64_t)i;
    quest[i][GROUP_KIND] = known ? about[i].kind : 4, quest[i][GROUP_KIND + 1] = 7;
    *(int16_t *)(quest_step[i] + 8) = i, *(int16_t *)(quest_step[i] + 10) = i;
    quest_step[i][STEP_AREA] = i == 8 ? 1 : i & 1 ? 4 : 0xff;
    *(int *)(tasks + i * TASK_SIZE + TASK_STATE) = known ? about[i].state : 0;
  }
  quest[1][GROUP_NESTED] = 1;
  *(uint32_t *)at(0x6e3e8b0 + GRAPH_AREAS) = 0x11;
  *(void **)at(0x6e3e8e8) = quests, *(int16_t *)at(0x6e3e902) = QUESTS;
#define TICKS(n) ({ for (int i_ = 0; i_ < (n); i_++) TICK(second); })
#define SHOWN(k, r, state, text) (s->gear_shown[k].row == (r) && s->gear_shown[k].has == (state) && !strcmp(s->gear_shown[k].name, text))
  event_count = 0, memset(events, 0, sizeof(events));
  go_to(0), press(PAD_CROSS);
  assert(s->page == P_TASKS && s->list == 1);
  press(PAD_CROSS), press(PAD_CROSS); /* nothing is known yet */
  assert(!s->quest_ask && !s->note);
  TICKS(12), pad(5, 0);
  assert(s->quest_scan == QUESTS && s->quest_rows[1] == 2 && s->quest_rows[2] == 1 && s->quest_rows[3] == 32);
  assert(s->quest_rows[4] + s->quest_rows[5] + s->quest_rows[6] + s->quest_rows[0] == 0 && !text_open);
  assert(SHOWN(0, 1 | 1 << 16, 2, "The Tale of Story 20") && SHOWN(1, 2 | 1 << 16, 1, "The Tale of Story 21"));
  press(PAD_CROSS), TICKS(4), pad(5, 0);
  assert(s->note == NOTE_SURE && !event_count);
  save_picture(argv[6], "questsure");
  press(PAD_DOWN), press(PAD_CROSS), TICKS(4); /* another row asks again */
  assert(s->note == NOTE_SURE && !event_count);
  press(PAD_CROSS), press(PAD_CROSS), TICKS(4);
  assert(event_count == 2 && !s->note); /* both parts, and the extra press was ignored */
  for (int i = 0; i < 2; i++)
    assert(*(int *)events[i] == 1 && *(void **)(events[i] + 8) == quest_step[2 + i] && *(int *)(events[i] + 0x20) == 2 &&
           *(uint64_t *)(events[i] + 0x38) == 0x27f8a302f && !*(int *)(events[i] + 0x40) && !(events[i][0x44] & 1));
  for (int i = 2; i < 4; i++) *(int *)(tasks + i * TASK_SIZE + TASK_STATE) = 2;
  TICKS(4), pad(5, 0);
  assert(s->gear_shown[1].has == 2);
  press(PAD_UP), press(PAD_CROSS), press(PAD_CROSS), TICKS(4);
  assert(event_count == 3 && *(int *)events[2] == 4 && *(void **)(events[2] + 0x10) == quest[0]);
  FLAGS(second) = FLAGS_SCENE, press(PAD_CROSS), press(PAD_CROSS), TICKS(4);
  assert(event_count == 3 && s->note == NOTE_BUSY);
  FLAGS(second) = 0;
  press(PAD_CIRCLE), assert(s->page == P_QUESTS && s->row == 0 && !s->note);
  go_to(2), press(PAD_CROSS), TICKS(4), pad(5, 0);
  assert(SHOWN(0, 1 | 3 << 16, 0, "The Tale of Story 52"));
  press(PAD_CROSS), press(PAD_RIGHT), assert(s->row == ROWS && !s->note);
  press(PAD_CROSS), press(PAD_CROSS), assert(!s->quest_ask); /* not before the name is on screen */
  TICKS(4), pad(5, 0);
  assert(SHOWN(11, 13 | 3 << 16, 0, "The Tale of Story 64"));
  save_picture(argv[6], "questlist");
  press(PAD_CROSS), press(PAD_CROSS), TICKS(4);
  assert(event_count == 4 && *(void **)(events[3] + 8) == quest_step[24]);
  press(PAD_CIRCLE), assert(s->page == P_QUESTS && s->row == 2);
  *(uint32_t *)at(0x6e3e8b0 + GRAPH_AREAS) = 0x13, TICKS(12); /* another area is on: looked at again */
  assert(s->quest_rows[1] == 3 && s->quest_rows[3] == 32);
  press(PAD_CIRCLE);

  /* The map: lists of 2, 0, 3 and 1 places. */
  patch(0x167ee00, fake_fog), patch(0xe412e0, fake_can_discover), patch(0xe43130, fake_discover);
  static uint64_t entry[6][4], *lists[4] = {entry[0], 0, entry[2], entry[5]};
  for (int i = 0; i < 6; i++) entry[i][1] = i == 3 ? 0 : (uint64_t)place[i]; /* one is gone */
  entry[0][3] = (uint64_t)entry[1], entry[2][3] = (uint64_t)entry[3], entry[3][3] = (uint64_t)entry[4];
  *(uint32_t *)(place[0] + PLACE_KNOWN) = 0x4a, place[4][0] = 1; /* 4 cannot be found */
  *(uint32_t *)at(0x6e3e8b0 + GRAPH_PLACES) = 4, *(void **)at(0x6e3e8b0 + GRAPH_PLACES + 8) = lists;
  *(int *)(fog_table + FOG_REGIONS) = 2;
  go_to(2), press(PAD_CROSS), go_to(2), press(PAD_CROSS), TICKS(2);
  assert(s->page == P_WORLD && s->note == NOTE_SURE && !fog_calls);
  save_picture(argv[6], "map");
  *(void **)at(0x71744f0) = 0, press(PAD_CROSS), TICKS(2);
  assert(s->note == NOTE_BUSY && !s->todo && !found);
  *(void **)at(0x71744f0) = fog_table, press(PAD_CROSS), press(PAD_CROSS), TICK(second);
  assert(s->note == NOTE_WAIT && fog_calls == 2 && found == 1);
  TICKS(5);
  assert(s->note == NOTE_DONE && !s->todo && !s->left && fog_calls == 2 && found == 4);
  assert(*(uint32_t *)(place[0] + PLACE_KNOWN) == 0x6a && *(uint32_t *)(place[2] + PLACE_KNOWN) == 0x20 && !place[4][PLACE_KNOWN]);
  press(PAD_CIRCLE);

  /* Upgrades: 0 skill for points, 1 opens after it, 2 lacks materials, 3 not available, 4 gear. */
  static uint8_t upg[5][0x120], up_info[5][0x140];
  *(uint64_t *)at(0x1cdd7f0 + 0x1a8) = *(uint64_t *)at(0x1cdaed8 + 0x1a8) = (uint64_t)up_available;
  *(uint64_t *)at(0x1cdd7f0 + 0x1b0) = *(uint64_t *)at(0x1cdaed8 + 0x1b0) = (uint64_t)up_materials;
  *(uint64_t *)at(0x1cdd7f0 + 0x1b8) = *(uint64_t *)at(0x1cdaed8 + 0x1b8) = (uint64_t)up_can_buy;
  for (int i = 0; i < 5; i++) {
    *(uint64_t *)upg[i] = BASE + (i == 4 ? 0x1cdaed8 : 0x1cdd7f0);
    *(void **)(upg[i] + UPGRADE_INFO) = up_info[i];
    *(int *)(up_info[i] + 0xbc) = i, *(int *)(up_info[i] + 0xb8) = i == 4 ? 0 : 3;
    upg[i][0x101] = i != 0, upg[i][0x100] = i == 3;
    *(void **)(step_table + 16 * (1090 - 200 * i)) = upg[i];
    *(uint32_t *)(step_table + 16 * (1090 - 200 * i) + 8) = 1;
  }
  points[1] = 1;
  go_to(6), press(PAD_CROSS), go_to(1), press(PAD_CROSS), TICK(second);
  assert(s->page == P_ITEMS && s->note == NOTE_SURE && !bought && !bought_free);
  upg[2][0x100] = 1;
  press(PAD_CROSS);
  for (int i = 0; i < 20 && s->todo; i++) TICK(second);
  assert(s->note == NOTE_DONE && !s->todo && bought == 1 && bought_free == 1 && points[0] == 3 && points[1] == 3 && !points[3]);
  materials_owned = 0, upg[2][0x100] = 0;
  press(PAD_CROSS), press(PAD_CROSS);
  for (int i = 0; i < 20 && s->todo; i++) TICK(second);
  assert(s->note == NOTE_NOTHING && bought == 1 && points[2] == 0); /* the points were taken back */
  materials_owned = 1;
  go_to(2), press(PAD_CROSS), press(PAD_CROSS);
  for (int i = 0; i < 20 && s->todo; i++) TICK(second);
  assert(s->note == NOTE_DONE && bought == 2);
  go_to(0), press(PAD_CROSS), TICK(second);
  assert(points[0] == 8 && points[4] == 5 && !points[5]);

  /* Items: up to the player's own maximum. */
  int *own = (int *)at(0x4ff61d0 + SAVE_ITEMS), *most = (int *)(second + PLAYER_ITEM_MAX);
  for (int i = 0; i < 44; i++) own[i] = 5, most[i] = 30;
  most[38] = 100000, own[28] = 30, own[29] = 40, most[39] = most[40] = 999999, own[40] = 2000, own[42] = 30;
  go_to(3), press(PAD_CROSS), TICK(second);
  assert(s->note == NOTE_DONE && item_calls == 9 && own[39] == 999 && own[40] == 2000 && own[41] == 30 && own[42] == 30 && own[38] == 5 && own[43] == 5 && own[27] == 30 && own[29] == 40 && own[35] == 30 && own[26] == 5 && own[36] == 5);
  go_to(4), press(PAD_CROSS), TICK(second);
  assert(own[38] == 1005);
  go_to(5), press(PAD_CROSS), TICK(second);
  assert(own[36] == 25 && own[37] == 5);
  go_to(6), press(PAD_CROSS);
  for (int i = 0; i < 32; i++) TICK(second);
  assert(own[0] == 30 && own[26] == 30 && own[37] == 5);
  own[0] = 29;
  for (int i = 0; i < 32; i++) TICK(second);
  assert(own[0] == 30);
  save_picture(argv[6], "items");
  press(PAD_CROSS), press(PAD_CIRCLE);

  /* Gear. 0 is the player's own, 1 is for another world, 2 has no name, 3 fits only a slot that is not in
     use, 4 is in other letters, 5 has a long name. */
  patch(0xdc0390, fake_acquire), patch(0xdc1bc0, fake_apply), patch(0xdb9a30, fake_look), patch(0xdbd860, fake_wear);
  uint32_t enabled = 0;
  for (int i = 0; i < 28; i++) enabled |= (uint32_t)(at(0x5092730)[0xb8 + i] == 1) << i;
  assert(enabled == 0xffffc3f);
  *(int *)at(0x6e3d598) = 2;
  for (int i = 0; i < GEARS; i++) {
    *(void **)(gear_table + i * GEAR_RECORD) = gear_def[i];
    *(uint64_t *)(gear_def[i] + GEAR_ID) = 1000 + i;
    *(uint64_t *)(gear_def[i] + GEAR_TITLE) = i == 2 ? 5 : i == 4 ? 6 : i == 5 ? 7 : 8;
    *(uint32_t *)(gear_def[i] + GEAR_FITS) = i == 3 ? 1 << 7 : 1 << 11;
    gear_def[i][GEAR_WORLD] = i == 1 ? 1 : i & 1 ? 2 : -1;
  }
  /* 20 to 22 are the Dragonfly armor, helmet and mask, 23 a hat of no set. */
  for (int i = 20; i < 24; i++) {
    *(uint64_t *)(gear_def[i] + GEAR_ID) = 0x770000 + (uint64_t)i * 0x100000000 + (uint32_t[]){0xd6aa, 0x5c40, 0x6e6b, 7}[i - 20];
    *(uint32_t *)(gear_def[i] + GEAR_FITS) = (uint32_t[]){8, 1, 2, 1}[i - 20];
  }
  gear_table[0x20] = 1;
  *(void **)at(0x5092730) = gear_table, *(int *)at(0x5092738) = GEARS;
  /* The game itself loads the list from this field (0xe31da8), it is not the list. */
  assert(!memcmp(at(0xe31da8), "\x48\x8b\xbb\x20\x3c\0\0", 7));
  static uint8_t mod[2][0x58];
  *(uint64_t *)mod[0] = *(uint64_t *)mod[1] = BASE + 0x1cdabf8, mod[0][0x50] = mod[1][0x50] = 1;
  *(void **)(second + PLAYER_GEAR) = gear_owner = mod[0], second[PLAYER_GEAR_READY] = 1;
  memcpy(before, second, sizeof(before));
  TICK(second);
  assert(!s->gear_scan); /* nothing is looked at before the page is opened */
  /* A weapon's skills wait for gear 5. */
  static uint8_t root_info[0x98];
  *(uint32_t *)(step_table + 16 * 1090 + 8) = 1, *(uint64_t *)(up_info[0] + SKILL_GEAR) = 1005, step_infos[1090] = root_info;
  event_count = 0;
  go_to(7), press(PAD_CROSS), go_to(1), press(PAD_CROSS);
  assert(s->page == P_SETS);
  save_picture(argv[6], "gearwait");
  go_to(ARMORS + 7), press(PAD_CROSS), assert(s->page == P_LIST);
  for (int i = 0; i < 60; i++) TICK(second);
  assert(s->gear_rows == GEARS - 3 && s->sect_count[ARMORS + 7] == GEARS - 7 && !gear_calls && freed && !text_open);
  pad(5, 0);
  assert(!strcmp(s->gear_shown[2].name, "No 5") && !strcmp(s->gear_shown[3].name, "Saint's Yotei Armor of a very l"));
  go_to(1), press(PAD_CROSS), TICK(second); /* the player's own is not touched */
  for (int i = 0; i < 8; i++) TICK(second);
  assert(!gear_calls);
  go_to(3), press(PAD_CROSS);
  for (int i = 0; i < 8; i++) TICK(second);
  assert(gear_calls == 1 && gear_table[5 * GEAR_RECORD + 0x20] == 1 && s->gear_shown[3].has == 2);
  assert(event_count == 1 && !*(int *)events[0] && *(void **)(events[0] + 8) == root_info);
  *(uint32_t *)(step_table + 16 * 1090 + 8) = 2;
  pad(5, 0);
  save_picture(argv[6], "gearlist");
  press(PAD_CROSS);
  for (int i = 0; i < 8; i++) TICK(second);
  assert(gear_calls == 2 && !gear_live && !gear_table[5 * GEAR_RECORD + 0x20]);
  assert(!memcmp(before, second, sizeof(before))); /* nothing in the player object changes */
  mod[0][0] ^= 1, press(PAD_CROSS); /* not a gear list: hands off */
  for (int i = 0; i < 8; i++) TICK(second);
  assert(gear_calls == 2);
  mod[0][0] ^= 1, press(PAD_CROSS);
  for (int i = 0; i < 8; i++) TICK(second);
  assert(gear_calls == 2);
  press(PAD_RIGHT), assert(s->row == 3 + ROWS);
  press(PAD_LEFT), press(PAD_LEFT), assert(s->row == 0);
  press(PAD_UP), assert(s->row == GEARS - 7);
  press(PAD_RIGHT), assert(s->row == GEARS - 7);
  TICKS(4), assert(s->gear_shown[ROWS - 1].record == GEARS);
  press(PAD_CIRCLE), assert(s->page == P_SETS && s->row == ARMORS + 7);

  /* A set as a whole. */
#define SECT(k, n, own, all) (s->gear_shown[k].row == (((n) + 1) | 64 << 16) && s->gear_shown[k].has == ((own) | (all) << 16))
  TICKS(4), pad(5, 0), assert(SECT(11, ARMORS + 7, 1, GEARS - 7) && SECT(7, ARMORS + 3, 0, 1) && SECT(8, ARMORS + 4, 0, 0));
  save_picture(argv[6], "sections");
  go_to(1), TICKS(4), pad(5, 0), assert(SECT(0, 0, 0, 0) && SECT(1, 1, 0, 3));
  save_picture(argv[6], "sets");
  gear_calls = gear_live = 0;
#define WAIT() (TICKS(40), pad(5, 0))
#define DRAGON(a, b, c) (gear_table[20 * GEAR_RECORD + 0x20] == (a) && gear_table[21 * GEAR_RECORD + 0x20] == (b) && gear_table[22 * GEAR_RECORD + 0x20] == (c))
  press(PAD_CROSS), WAIT(), assert(s->page == P_LIST && s->sect == 1);
  press(PAD_CROSS), WAIT(), assert(DRAGON(1, 1, 1) && gear_live == 3 && s->gear_shown[0].has == 1);
  save_picture(argv[6], "set");
  go_to(2), press(PAD_CROSS), WAIT(), assert(DRAGON(1, 0, 1) && !s->gear_shown[0].has && s->gear_shown[2].has == 0);
  go_to(0), press(PAD_CROSS), WAIT(), assert(DRAGON(1, 1, 1)); /* one was missing */
  press(PAD_CROSS), WAIT(), assert(DRAGON(0, 0, 0) && !gear_live && !s->gear_wanted);
  gear_table[21 * GEAR_RECORD + 0x20] = 1; /* the player's own stays */
  press(PAD_CROSS), WAIT(), assert(DRAGON(1, 1, 1) && gear_live == 2 && s->gear_shown[2].has == 1);
  press(PAD_CROSS), WAIT(), assert(DRAGON(0, 1, 0) && !gear_live);
  gear_table[21 * GEAR_RECORD + 0x20] = 0;
  press(PAD_CIRCLE), assert(s->page == P_SETS && s->row == 1);
  press(PAD_CIRCLE), assert(s->page == P_GEAR && s->row == 1);
  go_to(0), press(PAD_CROSS);
  applied = 0;
  for (int i = 0; i < 40; i++) TICK(second);
  assert(s->gear_wanted == GEARS - 4 && s->gear_given >= 72 && s->gear_given <= 88 && applied == (int)s->gear_given / 8); /* eight every fourth update */
  FLAGS(second) = FLAGS_SCENE, gear_calls = 0;
  for (int i = 0; i < 20; i++) TICK(second);
  assert(!gear_calls);
  FLAGS(second) = 0;
  save_picture(argv[6], "gear");
  for (int i = 0; i < 1000; i++) TICK(second);
  assert(gear_live == GEARS - 4 && s->gear_given == GEARS - 4);
  assert(!gear_table[1 * GEAR_RECORD + 0x20] && !gear_table[2 * GEAR_RECORD + 0x20] && !gear_table[3 * GEAR_RECORD + 0x20]);
  /* A new player object after a load: the game's list is new, so all of it is given again. */
  static uint8_t third[0x5000];
  memcpy(third, second, sizeof(third));
  for (int i = 1; i < GEARS; i++) gear_table[i * GEAR_RECORD + 0x20] = 0;
  gear_live = 0, gear_owner = *(void **)(third + PLAYER_GEAR) = mod[1], *(void **)at(OFF_PLAYER) = third;
  third[PLAYER_GEAR_READY] = 0;
  for (int i = 0; i < 8; i++) TICK(third);
  assert(!gear_live); /* not before the game is ready */
  third[PLAYER_GEAR_READY] = 1;
  for (int i = 0; i < 1000; i++) TICK(third);
  assert(gear_live == GEARS - 4);
  go_to(3), press(PAD_CROSS);
  for (int i = 0; i < 1000; i++) TICK(third);
  assert(!gear_live && !s->gear_wanted && gear_table[0x20] == 1);

  /* Dyes, with the game's own function and check (0x155ba10). 10 to 13 are armor, hat, mask, sword; 14 and 15 have none. */
  static uint64_t canary = 0x1122334455667700, nothing;
  static uint8_t look[7][0x58], looks[4][0x70];
  static void *look_at[7], *look_list[4][4], *looks_at[4];
  static const int8_t wears[4][4] = {{0, 1, 2, -1}, {2, 3, -1}, {4, -1}, {5, 0, -1}}; /* 2 is on two pieces */
#define LOOK(i) (0x9e3779b97f4a7c15ull * ((i) + 1))
#define OWNED(i) (((uint64_t(*)(uint8_t *, uint64_t))at(0x155ba10))(at(0x6e3e8b0), LOOK(i)) & 1)
#define DYES (*(int *)at(0x6e3fce0 + 0x1c))
#define ADD(i, n) (*((int *(*)(uint8_t *, uint32_t, uint64_t *, int *))at(0x5cb430))(at(0x6e3fce0), (uint32_t)(LOOK(i) >> 32) ^ (uint32_t)LOOK(i), &(uint64_t){LOOK(i)}, &(int){0}) = (n))
  *(void **)at(0x1e793a0) = &canary;
  patch(0x16af2a0, malloc), patch(0x16ad470, fake_block), patch(0x16ad670, free), patch(0x17e7a30, memset);
  memset(at(0x6e3fce0), 0, 0x30);
  for (int i = 0; i < 7; i++) look_at[i] = look[i], *(uint64_t *)(look[i] + LOOK_ID) = LOOK(i);
  for (int g = 0; g < 4; g++) {
    int n = 0;
    for (; wears[g][n] >= 0; n++) look_list[g][n] = &look_at[wears[g][n]];
    looks_at[g] = looks[g], *(void **)(looks[g] + LOOKS_LIST) = look_list[g], *(int *)(looks[g] + LOOKS_LIST + 8) = n;
    *(void **)(gear_def[10 + g] + GEAR_LOOKS) = &looks_at[g];
    *(uint32_t *)(gear_def[10 + g] + GEAR_FITS) = (uint32_t[]){8, 1, 2, 1 << 11}[g];
  }
  *(uint32_t *)(gear_def[14] + GEAR_FITS) = *(uint32_t *)(gear_def[15] + GEAR_FITS) = 8, *(void **)(gear_def[15] + GEAR_LOOKS) = &nothing;
  at_line = __LINE__, TICK(third);
  assert(!DYES);
  ADD(1, 1), ADD(6, 1);
  go_to(2), press(PAD_CROSS), at_line = __LINE__, TICK(third);
  assert(s->on[T_DYES] && DYES == 6);
  for (int i = 0; i < 7; i++) assert(OWNED(i) == (i != 5)); /* 5 is only on the sword */
  save_picture(argv[6], "dyes");
  /* A load: the game empties its table, and finished quests put theirs back. */
  memset(at(0x6e3fce0), 0, 0x30), ADD(1, 1), at_line = __LINE__, TICK(third), TICK(third);
  assert(DYES == 5 && OWNED(0) && OWNED(1) && OWNED(4) && !OWNED(5));
  /* Off: only the player's own stay, also one that a quest gave meanwhile. */
  for (uint64_t e = (*(uint64_t **)at(0x6e3fce0 + 0x20))[((uint32_t)(LOOK(3) >> 32) ^ (uint32_t)LOOK(3)) % *(uint32_t *)at(0x6e3fce0 + 0x18)]; e; e = *(uint64_t *)(e + 16))
    if (*(uint64_t *)e == LOOK(3)) ++*(int *)(e + 8);
  press(PAD_CROSS), TICK(third), TICK(third);
  for (int i = 0; i < 7; i++) assert(OWNED(i) == (i == 1 || i == 3));
  /* As many as the game has, so that its table must grow. */
  static uint8_t more[455][0x58];
  static void *more_at[455], *more_list[455];
  for (int i = 0; i < 455; i++) more_at[i] = more[i], more_list[i] = &more_at[i], *(uint64_t *)(more[i] + LOOK_ID) = LOOK(100 + i);
  *(void **)(looks[0] + LOOKS_LIST) = more_list, *(int *)(looks[0] + LOOKS_LIST + 8) = 455;
  press(PAD_CROSS), at_line = __LINE__, TICK(third);
  for (int i = 0; i < 455; i++) assert(OWNED(100 + i));
  press(PAD_CROSS), TICK(third);
  for (int i = 0; i < 455; i++) assert(!OWNED(100 + i));
  assert(OWNED(1) && OWNED(3));

  /* A load that builds the player again at the same address: menu gear and dyes come back and are worn again. */
  static void *of11[] = {piece[0]}, *of12[] = {piece[2], piece[1]};
#define PIECES(i, list) (*(void **)(gear_table + (i) * GEAR_RECORD + 8) = list, *(int *)(gear_table + (i) * GEAR_RECORD + 16) = sizeof(list) / 8)
#define P_AT(i) (*(int *)(piece[i] + PIECE_SLOT))
#define P_LOOKS(i) (*(uint64_t *)(piece[i] + PIECE_LOOK))
#define RUN(n) ({ for (int i_ = 0; i_ < (n); i_++) TICK(third); })
#define LOAD() (memset(at(0x6e3fce0), 0, 0x30), ADD(1, 1), ADD(3, 1), P_AT(0) = 0, P_AT(1) = -1, P_LOOKS(0) = LOOK(3), \
                memset(mod[1] + 0x38, 0, 0x18), *(int *)(mod[1] + 0x44) = 0x73, mod[1][0x50] = 1, gear_live = 0, ({ for (int i_ = 1; i_ < GEARS; i_++) gear_table[i_ * GEAR_RECORD + 0x20] = 0; }))
  *(void **)(piece[0] + PIECE_OWNER) = *(void **)(piece[1] + PIECE_OWNER) = third, *(void **)(piece[2] + PIECE_OWNER) = second;
  *(int *)(piece[0] + PIECE_TIER) = 3, P_AT(2) = 5, P_LOOKS(1) = P_LOOKS(2) = LOOK(4);
  PIECES(11, of11), PIECES(12, of12);
  gear_table[11 * GEAR_RECORD + 0x20] = 1; /* the hat is the player's own */
  press(PAD_CROSS), go_to(0), press(PAD_CROSS), RUN(400);
  assert(s->on[T_DYES] && gear_live == GEARS - 5 && !s->restore && !looks_set && !worn);
  P_AT(0) = 0, P_AT(1) = 1, P_LOOKS(0) = LOOK(2), RUN(16); /* the player wears a menu dye and a menu mask */
  assert(!looks_set && !worn && s->kept_slot[1] == 13 && !s->kept_slot[0] && !s->kept_slot[5] && s->kept_look[11] == 1);
  uint32_t given = s->gear_given;
  LOAD(), *(int *)at(0x6e3e8b0 + GRAPH_READY) = 0, third[PLAYER_GEAR_READY] = 0, *(int *)at(0x5092738) = 0, RUN(20); /* nothing is there yet */
  assert(!looks_set && !worn && !gear_live && s->kept_slot[1] == 13 && s->kept_look[11] == 1);
  *(int *)at(0x5092738) = GEARS, RUN(20), third[PLAYER_GEAR_READY] = 1, RUN(20);
  assert(!looks_set && !worn);
  *(int *)at(0x6e3e8b0 + GRAPH_READY) = 2, gear_table[11 * GEAR_RECORD + 0x20] = 1, RUN(400);
  assert(s->gear_given == given && gear_live == (int)given && looks_set == 1 && worn == 1 && P_AT(1) == 1 && P_LOOKS(0) == LOOK(2) && !s->restore);
  /* The player's later choice wins: own dye, no mask. */
  P_LOOKS(0) = LOOK(3), P_AT(1) = -1, RUN(16), LOAD(), gear_table[11 * GEAR_RECORD + 0x20] = 1, RUN(400);
  assert(looks_set == 1 && worn == 1 && P_LOOKS(0) == LOOK(3) && P_AT(1) == -1 && gear_live == (int)given && !s->restore);
  /* Something that cannot be put on is given up. */
  P_AT(1) = 1, RUN(16), LOAD(), *(void **)(piece[1] + PIECE_OWNER) = second, RUN(800);
  assert(worn == 1 && !s->restore);
  go_to(3), press(PAD_CROSS), go_to(2), press(PAD_CROSS), RUN(400);
  assert(!gear_live && !s->on[T_DYES]);

  *(int *)at(0x5092738) = 10, TICK(third); /* a smaller table: start over */
  assert(s->gear_rows <= 8 && s->gear_count == 10);
  press(PAD_CIRCLE);
  go_to(3), press(PAD_CROSS);

  /* Every page draws completely, and O leads back out of all of them. */
  for (uint32_t i = 0; i < ITEMS; i++) {
    if (items[i].action != A_PAGE || items[i].page != P_PERKS) continue;
    uint32_t row = i;
    while (row && items[row - 1].page == P_PERKS) row--;
    go_to(i - row), press(PAD_CROSS);
    assert(s->page == items[i].arg);
    uint32_t start = s->row;
    do press(PAD_DOWN); while (s->row != start);
    press(PAD_UP);
    save_picture(argv[6], "page");
    press(PAD_CIRCLE);
  }
  press(PAD_CIRCLE);
  save_picture(argv[6], "main");
  {
  /* Spawning: every row asks for its own cast entry and puts the character in front of the player, on the enemies' side. */
  for (uint32_t i = 160; i < ITEMS; i++) assert(items[i].action != A_PERK);
  patch(0xabbd00, fake_role), patch(0x10d7660, fake_fill), patch(0x1241c20, fake_loaded), patch(0x1686520, fake_move);
  *(uint64_t *)at(0x4628330) = *(uint64_t *)at(0x53ee1d0) = 0; /* pointers into the console's memory */
  static uint64_t node[2][4], lists[1], entry[8], camera[0x40];
  uint8_t *who = *(uint8_t **)at(OFF_PLAYER);
  *(void **)at(0x462ac50) = cast_list, *(int *)((uint8_t *)cast_list + CAST_LISTS) = 1;
  cast_list[CAST_LISTS / 8 + 1] = (uint64_t)lists, lists[0] = (uint64_t)node[0];
  node[0][0] = 77, node[0][3] = (uint64_t)node[1], node[1][1] = (uint64_t)entry;
  memcpy(camera, *(void **)at(0x6ddae88), sizeof(camera)), *(void **)at(0x6ddae88) = camera;
  float *look = (float *)((uint8_t *)camera + VIEW_POSITION), *there = (float *)(who + OBJ_POSITION);
  look[0] = there[0] - 500, look[1] = there[1], look[2] = there[2] + 200;
  go_to(8), press(PAD_CROSS), assert(s->page == P_SPAWN);
  save_picture(argv[6], "spawn");
  static uint8_t used[256];
  int all = 0;
  for (int page = 0; page < 5; page++) {
    go_to(page), press(PAD_CROSS), assert(s->page == (uint32_t)P_FOES + page);
    uint32_t first_row = 0, i;
    while (items[first_row].page != s->page) first_row++;
    for (i = first_row; items[i].page == s->page; i++) {
      go_to(i - first_row);
      uint32_t n = items[i].arg & 255, metres = items[i].arg >> 8;
      assert(items[i].action == A_SPAWN && n < sizeof(spawn_key) / 8 && !used[n]++ && metres > 3 && metres < 16);
      node[1][0] = want_name = spawn_key[n], entry[CAST_SITE / 8] = want_site = 0x1000 + n;
      press(PAD_CROSS), TICK(who);
      assert(people == ++all && s->note == NOTE_DONE && s->spawned == (uint32_t)all && s->spawn_last == (uint64_t)person);
      assert(*(int *)(person + 0x2308) == SIDE_ENEMY && *(int *)(person + 0x230c) == SIDE_ENEMY && !roles);
      assert(fabsf(put_at[0] - there[0] - metres * 100) < 0.1f && put_at[1] == there[1] && put_at[2] == there[2] + 100 && put_at[3] == 1);
      TICK(who), assert(people == all); /* once for each press */
    }
    if (page < 2) save_picture(argv[6], page ? "bosses" : "foes");
    if (!page) {
      go_to(1), node[1][0] = want_name = spawn_key[1], assert(want_name == hash_of("bandit_archer"));
#define REFUSED() (press(PAD_CROSS), TICK(who), assert(people == all && s->note == NOTE_BUSY && !roles))
      node[1][0] = 78, REFUSED(), node[1][0] = want_name; /* not in the cast list */
      not_loaded = 1, REFUSED(), not_loaded = 0;          /* its file is not loaded: the game would crash */
      make_fails = 1, REFUSED(), make_fails = 0;
      *(void **)at(0x462ac50) = 0, REFUSED(), *(void **)at(0x462ac50) = cast_list;
      *(void **)at(0x6ddae88) = 0, REFUSED(), *(void **)at(0x6ddae88) = camera;
      uint32_t flags = FLAGS(who);
      FLAGS(who) |= FLAG_IGNORE_DEATH | FLAG_INVULNERABLE, REFUSED(), FLAGS(who) = flags; /* a scene */
      MODE = 1, press(PAD_CROSS), TICK(who), assert(people == all), MODE = 0, TICK(who), assert(people == ++all);
    }
    press(PAD_CIRCLE), assert(s->page == P_SPAWN && s->row == (uint32_t)page);
  }
  assert(all == sizeof(spawn_key) / 8 + 1);
  press(PAD_CIRCLE), assert(s->page == P_MAIN && s->row == 8);

  /* Play as */
  patch(0x10f6f80, fake_body), patch(0x14cee40, fake_use);
  patch(0x101f850, fake_manifest), patch(0x14ad6d0, fake_blink), patch(0x14ad8a0, fake_saccade);
  patch(0x101a140, fake_lip), patch(0x101a1c0, fake_neck), patch(0xd3b1f0, fake_gadget), patch(0xe25e90, fake_snap);
#define WEARS (*(uint8_t **)(who + PLAYER_BODY))
  WEARS = 0, who[PLAYER_GEAR_READY] = 1;
  go_to(9), press(PAD_CROSS), assert(s->page == P_BODY);
  for (int round = 0; round < 2; round++)
    for (int i = 1; i < 6; i++) {
      go_to(i), press(PAD_CROSS), TICK(who);
      assert(s->note == NOTE_DONE && s->body == (uint32_t)i && WEARS == bodies[i] && *(int *)(bodies[i] + 8) == 1);
    }
  save_picture(argv[6], "bodies");
  body_calls = 0;
  for (int i = 0; i < 64; i++) TICK(who);
  assert(!body_calls);
  WEARS = 0; /* a load */
  for (int i = 0; i < 32; i++) TICK(who);
  assert(body_calls == 1 && WEARS == bodies[5]);
  {
#define NOW (*(uint32_t *)(who + PLAYER_STANCE))
#define NEXT (*(uint32_t *)(who + PLAYER_STANCE_NEXT))
#define ASKED (*(uint32_t *)(who + PLAYER_STANCE_ASK))
#define HIS (*(uint32_t *)(who + PLAYER_PERKS + PERK_STONE))
#define SOON() ({ for (int k = 0; k < 16; k++) TICK(who); })
#define SAVED (*(uint32_t *)at(0x4ff6450 + 0xc90))
    static const uint32_t pick[] = {0, 1, 2, 3, 4, 9}, gives[] = {5, 7, 2, 6, 8, 9};
    assert(!gadget_kinds && !HIS && face_got[0] == 0x27338b185a55f0);
    *(void **)(who + PLAYER_GADGETS) = gadgets, NOW = NEXT = 0, ASKED = -1, SAVED = 3;
    go_to(1), press(PAD_CROSS), SOON();
    assert(face_got[0] == 0x657b30ef6315b45d && face_got[4] == 0x3095577bf4c3389d && *(float *)(who + PLAYER_FACE_FLOAT) == 0.5f);
    assert(gadget_kinds == 0x3c0 && HIS == 0x01010101 && NOW == 5 && NEXT == 5 && snaps == 1);
    for (int i = 0; i < 6; i++) {
      NOW = pick[i]; SOON(); assert(NOW == gives[i]);
      NOW = NEXT = pick[i]; SOON(); assert(NOW == gives[i] && SAVED < 5);
    }
    NOW = 5, NEXT = 1; SOON(); assert(NOW == 7 && NEXT == 7);
    snaps = 0, snap_waits = 1, NOW = 0; SOON(); assert(snaps == 1 && ASKED == 5); /* asks once while it waits */
    snap_waits = 0, ASKED = -1; SOON(); assert(NOW == 5);
    snaps = 0; SOON(); assert(!snaps);
    int32_t world = *(int32_t *)at(0x6e3d598);
    *(int32_t *)at(0x6e3d598) = 3, go_to(0), press(PAD_CROSS), SOON();
    assert(!HIS && !NOW && !NEXT && !s->jin && !SAVED && face_got[0] == 0x581638efea322872);
    HIS = 7, SOON(), assert(HIS == 7 && snaps == 1), HIS = 0; /* leaves Atsu alone */
    *(int32_t *)at(0x6e3d598) = 2, press(PAD_CROSS), TICK(who), assert(face_got[0] == 0x27338b185a55f0);
    *(int32_t *)at(0x6e3d598) = world, go_to(5), press(PAD_CROSS), TICK(who), assert(s->body == 5);
  }
  body_gone = 1, go_to(1), press(PAD_CROSS), TICK(who), assert(s->note == NOTE_BUSY && WEARS == bodies[5] && s->body == 5), body_gone = 0;
  uint64_t parent = *(uint64_t *)(who + OBJ_PARENT); uint8_t attached = who[OBJ_ATTACHED];
  *(uint64_t *)(who + OBJ_PARENT) = 1, who[OBJ_ATTACHED] = 1; /* on a horse */
  int32_t carry = s->flying;
  press(PAD_CROSS), TICK(who), assert(s->note == NOTE_BUSY && s->body == 5 && carry == (int32_t)s->flying);
  *(uint64_t *)(who + OBJ_PARENT) = parent, who[OBJ_ATTACHED] = attached;
  uint32_t was = FLAGS(who);
  FLAGS(who) |= FLAG_IGNORE_DEATH | FLAG_INVULNERABLE, WEARS = 0, body_calls = 0; /* a scene */
  for (int i = 0; i < 64; i++) TICK(who);
  press(PAD_CROSS), TICK(who), assert(s->note == NOTE_BUSY && !body_calls), FLAGS(who) = was;
  go_to(0), press(PAD_CROSS), TICK(who), assert(s->note == NOTE_DONE && !s->body && !WEARS);
  body_calls = 0;
  for (int i = 0; i < 64; i++) TICK(who);
  assert(!body_calls), press(PAD_CIRCLE), assert(s->page == P_MAIN && s->row == 9);
  }
  press(PAD_CIRCLE);
  assert(!s->visible);
  assert(event_count == 1);
  printf("%u perks, ok\n", perks);
  return 0;
}

/* Onryo loader: waits for Ghost of Yotei, installs the hooks, reports and exits.
   Hold R3 and press D-pad Left to open the menu. */
#include <sys/stat.h>

#include "../common/game.h"
#include "hook_blob.h"
#include "shared.h"

#define WAIT_SEC 600

static int write_game(pid_t pid, uint64_t addr, const void *src, size_t len) {
  static uint8_t back[CONST_SIZE];
  if (len > sizeof(back) || kernel_proc_copyin(pid, src, addr, len)) return -1;
  return read_game(pid, addr, back, len) || memcmp(src, back, len) ? -1 : 0;
}

static int is_zero(pid_t pid, uint64_t addr, size_t len) {
  static uint8_t buf[CONST_SIZE];
  if (len > sizeof(buf) || read_game(pid, addr, buf, len)) return 0;
  for (size_t i = 0; i < len; i++)
    if (buf[i]) return 0;
  return 1;
}

/* The unused function that the menu's second part replaces must be the one we know. */
static int is_far(pid_t pid, uint64_t addr) {
  static uint8_t buf[FAR_SIZE];
  uint64_t hash = 0xcbf29ce484222325ull;
  if (read_game(pid, addr, buf, FAR_SIZE)) return 0;
  for (size_t i = 0; i < FAR_SIZE; i++) hash = (hash ^ buf[i]) * 0x100000001b3ull;
  return hash == FAR_HASH;
}

static uint64_t symbol(pid_t pid, const char *lib, const char *name) {
  uint32_t handle = 0;
  return kernel_dynlib_handle(pid, lib, &handle) ? 0 : kernel_dynlib_dlsym(pid, handle, name);
}

/* Returns NULL on success, or why it stopped. Nothing is written until every check passes. */
static const char *install(pid_t pid, uint64_t base) {
  uint64_t cave = base + OFF_CAVE;
  /* The hook for slot i is the entry point at cave + 16 * i. */
  const uint64_t slot[HOOKS] = {base + OFF_SLOT_PAD, base + OFF_SLOT_FLIP, base + OFF_SLOT_HEALTH,
                           base + OFF_SLOT_ENEMY, base + OFF_SLOT_TICK};
  const uint64_t want[HOOKS] = {symbol(pid, "libScePad.sprx", "scePadReadState"),
                           symbol(pid, "libSceAgc.sprx", "sceAgcDcbSetFlip"),
                           base + OFF_SET_HEALTH, base + OFF_SET_ENEMY, base + OFF_TICK};
  uint64_t old[HOOKS] = {0};
  for (int i = 0; i < HOOKS; i++) {
    if (read_game(pid, slot[i], &old[i], 8)) return "cannot read the game";
    if (old[i] == cave + 16 * i) return "already loaded, restart the game first";
    if (!old[i] || old[i] != want[i]) return "wrong game version (needs 02.002.000)";
  }
  if (!is_zero(pid, cave, CAVE_SIZE) || !is_zero(pid, base + OFF_CONST, CONST_SIZE) ||
      !is_zero(pid, base + OFF_TABLE, TABLE_SIZE) || !is_zero(pid, base + OFF_STATE, 0x1000))
    return "the spare memory is in use, restart the game first";

  if (!is_far(pid, base + OFF_FAR)) return "a part of the game's code is not as expected";

  state_t st = {.magic = STATE_MAGIC,
                .orig_pad = old[0],
                .orig_flip = old[1],
                .orig_health = old[2],
                .orig_enemy = old[3],
                .orig_tick = old[4],
                .size = NORMAL_SIZE,
                .speed = 1,
                .stick = 0x8080,
                .alloc_direct = symbol(pid, "libkernel.sprx", "sceKernelAllocateMainDirectMemory"),
                .map_direct = symbol(pid, "libkernel.sprx", "sceKernelMapDirectMemory"),
                .map_flexible = symbol(pid, "libkernel.sprx", "sceKernelMapFlexibleMemory")};
  if (!st.alloc_direct || !st.map_direct || !st.map_flexible)
    return "cannot find the memory functions";
  if (write_game(pid, base + OFF_STATE, &st, sizeof(st))) return "cannot write the state";
  if (write_game(pid, base + OFF_CONST, const_blob, sizeof(const_blob)))
    return "cannot write the font";
  if (write_game(pid, base + OFF_TABLE, table_blob, sizeof(table_blob))) return "cannot write the tables";
  if (write_game(pid, base + OFF_FAR, far_blob, sizeof(far_blob))) return "cannot write the second part";
  if (write_game(pid, cave, hook_blob, sizeof(hook_blob))) return "cannot write the hooks";

  /* The hooks are complete now, so switching each slot is one 8-byte write.
     The controller goes last: without it the menu cannot open. */
  for (int i = HOOKS - 1; i >= 0; i--) {
    uint64_t hook = cave + 16 * i;
    if (!write_game(pid, slot[i], &hook, 8)) continue;
    for (; i < HOOKS; i++) kernel_proc_copyin(pid, &old[i], slot[i], 8);
    return "cannot install the hooks";
  }
  return NULL;
}

int main(void) {
  pid_t pid = -1;
  uint32_t handle = 0;
  state_t st = {0};

  mkdir(OUT_DIR, 0777);
  unlink(OUT_DIR "/onryo.log"); /* an earlier run may still hold the old file open */
  g_log = fopen(OUT_DIR "/onryo.log", "w");
  for (int t = 0; (pid = find_game(t % 60 == 0)) < 0; t += 2) {
    if (!t) report(1, "Onryo: waiting for Ghost of Yotei");
    if (t >= WAIT_SEC) {
      report(1, "Onryo: game not started, giving up");
      return 1;
    }
    sleep(2);
  }

  /* The renderer is up once it has a command buffer. */
  uint64_t base = 0, dcb = 0;
  for (int t = 0; !dcb; t += 2) {
    if (!kernel_dynlib_handle(pid, "eboot.bin", &handle))
      base = kernel_dynlib_mapbase_addr(pid, handle);
    if (base) read_game(pid, base + OFF_RENDERER + R_DCB, &dcb, 8);
    if (!dcb && (t >= 120 || find_game(0) != pid)) {
      report(1, "Onryo: the game did not finish starting");
      return 1;
    }
    if (!dcb) sleep(2);
  }
  report(0, "pid %d base %#lx", pid, base);

  const char *error = install(pid, base);
  if (error) {
    report(1, "Onryo: %s", error);
    return 1;
  }
  report(1, "Onryo loaded: hold R3, press D-pad Left");

  for (int t = 0; t < 300 && find_game(0) == pid; t += 5) {
    sleep(5);
    if (read_game(pid, base + OFF_STATE, &st, sizeof(st))) break;
    uint64_t player = 0;
    float health[2] = {0}; /* maximum, current */
    if (!read_game(pid, base + OFF_PLAYER, &player, 8) && player)
      mdbg_copyout(pid, player + PLAYER_MAX_HEALTH, health, sizeof(health));
    report(0, "health %.1f of %.1f god %u blocked %u kills %u ticks %u scene %u spot %u", health[1],
           health[0], st.on[0], st.blocked, st.kills, st.ticks, st.scene, st.spot_state);
    report(0, "pad %u flip %u visible %u drawn %u skipped %u row %u panel %#lx", st.pad_calls,
           st.flip_calls, st.visible, st.drawn, st.skipped, st.row, st.panel);
    if (st.alloc_error) {
      report(1, "Onryo: no graphics memory for the menu (%#x)", st.alloc_error);
      return 1;
    }
  }
  return 0;
}

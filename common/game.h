/* Helpers shared by the dumper and the menu loader. */
#pragma once
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <unistd.h>

#include <ps5/kernel.h>
#include <ps5/klog.h>
#include <ps5/mdbg.h>

#define TITLE_ID "PPSA26344"
#define OUT_DIR  "/data/onryo"

/* The SDK's ps sample puts title_id at 20; firmware 14.42 returns it at 16. */
typedef struct {
  uint32_t app_id;
  char unknown1[12];
  char title_id[10];
  char unknown2[0x46];
} app_info_t;
_Static_assert(offsetof(app_info_t, title_id) == 16, "title_id offset");

typedef struct {
  char unused[45];
  char message[3075];
} notify_request_t;

int sceKernelGetAppInfo(pid_t pid, app_info_t *info);
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

static FILE *g_log;

static void report(int toast, const char *fmt, ...) {
  static notify_request_t req;
  va_list ap;
  memset(&req, 0, sizeof(req));
  va_start(ap, fmt);
  vsnprintf(req.message, sizeof(req.message), fmt, ap);
  va_end(ap);
  klog_printf("onryo: %s\n", req.message);
  if (g_log) {
    fprintf(g_log, "%s\n", req.message);
    fflush(g_log);
  }
  if (toast) sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

static void *query(int what, int arg, size_t *len) {
  int mib[4] = {CTL_KERN, KERN_PROC, what, arg};
  if (sysctl(mib, 4, NULL, len, NULL, 0) || !*len) return NULL;
  *len += *len / 4; /* the list can grow between the two calls */
  void *buf = malloc(*len);
  if (buf && sysctl(mib, 4, buf, len, NULL, 0)) {
    free(buf);
    buf = NULL;
  }
  return buf;
}

static pid_t find_game(int verbose) {
  size_t len = 0;
  pid_t pid = -1;
  int seen = 0;
  char *buf = query(KERN_PROC_PROC, 0, &len);
  if (!buf) {
    if (verbose) report(0, "process list failed: errno %d, size %zu", errno, len);
    return -1;
  }
  for (char *p = buf; p < buf + len;) {
    struct kinfo_proc *ki = (struct kinfo_proc *)p;
    app_info_t info = {0};
    if (ki->ki_structsize <= 0) break;
    seen++;
    if (!strcmp(ki->ki_comm, "eboot.bin")) {
      int rc = sceKernelGetAppInfo(ki->ki_pid, &info);
      if (verbose)
        report(0, "eboot.bin pid %d: app info rc %#x title '%.10s'", ki->ki_pid, rc,
               info.title_id);
      if (!rc && !strncmp(info.title_id, TITLE_ID, sizeof(info.title_id))) pid = ki->ki_pid;
    }
    p += ki->ki_structsize;
  }
  if (verbose) report(0, "process list: %d entries, %zu bytes", seen, len);
  free(buf);
  return pid;
}

/* Only for addresses known to be mapped. The fallback reads through the kernel's page tables,
   and an unmapped address there crashed the console. For pointers found in the game, use
   mdbg_copyout alone: it just fails. */
static inline int read_game(pid_t pid, uint64_t addr, void *dst, size_t len) {
  if (!mdbg_copyout(pid, addr, dst, len)) return 0;
  return kernel_proc_copyout(pid, addr, dst, len);
}

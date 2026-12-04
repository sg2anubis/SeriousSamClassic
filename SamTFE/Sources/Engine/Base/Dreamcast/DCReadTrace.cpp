/* Dreamcast file and GD-ROM timing diagnostics. GPL v2, as the engine. */
#include <arch/irq.h>
#include <arch/timer.h>
#include <dc/cdrom.h>
#include <kos/dbgio.h>
#include <kos/fs.h>
#include <kos/thread.h>
#include <sys/select.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

extern "C" int dc_bOptLogReads;
extern "C" int dc_bOptDiscSectors;
extern "C" file_t __real_fs_open(const char *name, int mode);
extern "C" int __real_fs_close(file_t fd);
extern "C" int __real_cdrom_read_sectors_ex(void *buffer, int sector, int count, int mode);
ssize_t DCReadFile(file_t fd, void *buffer, size_t count);

struct ReadPath {
  char *name;
  char *member;
};

static ReadPath *_paths;
static bool _gameplay;

extern "C" void DCReadTrace_LevelLoading(void)
{
  _gameplay = false;
}

extern "C" void DCReadTrace_GameplayFrame(void)
{
  if (dc_bOptLogReads && !_gameplay) {
    _gameplay = true;
    dbgio_printf("SSDC: logreads begin sectors=%d\n", dc_bOptDiscSectors);
  }
}

static ReadPath *FindPath(file_t fd)
{
  return _paths && fd >= 0 && fd < FD_SETSIZE ? &_paths[fd] : NULL;
}

// A sector read belongs to the innermost open/read on its own KOS thread.
// Threads can yield while waiting for the drive, so a single global timer
// would attribute another thread's reads to the wrong asset.
struct ReadScope {
  ReadScope *next;
  kthread_t *owner;
  uint64_t start;
  unsigned driveUs = 0;
  unsigned commands = 0;
  unsigned sectors = 0;

  ReadScope();
  unsigned Stop();
};

static ReadScope *_scopes;

ReadScope::ReadScope() : owner(thd_get_current()), start(timer_us_gettime64())
{
  const irq_mask_t old = irq_disable();
  next = _scopes;
  _scopes = this;
  irq_restore(old);
}

unsigned ReadScope::Stop()
{
  const unsigned elapsed = (unsigned)(timer_us_gettime64() - start);
  const irq_mask_t old = irq_disable();
  ReadScope **link = &_scopes;
  while (*link != this) link = &(*link)->next;
  *link = next;
  irq_restore(old);
  return elapsed;
}

extern "C" int __wrap_cdrom_read_sectors_ex(void *buffer, int sector, int count, int mode)
{
  if (!dc_bOptLogReads || !_gameplay)
    return __real_cdrom_read_sectors_ex(buffer, sector, count, mode);

  const kthread_t *owner = thd_get_current();
  const irq_mask_t old = irq_disable();
  ReadScope *scope = _scopes;
  while (scope && scope->owner != owner) scope = scope->next;
  irq_restore(old);
  const uint64_t start = timer_us_gettime64();
  const int result = __real_cdrom_read_sectors_ex(buffer, sector, count, mode);
  const unsigned elapsed = (unsigned)(timer_us_gettime64() - start);
  if (scope) {
    scope->driveUs += elapsed;
    scope->commands++;
    scope->sectors += count;
  } else {
    const int saved = errno;
    dbgio_printf("SSDC: logreads unbound sectors=%d drive_us=%u result=%d\n",
      count, elapsed, result);
    errno = saved;
  }
  return result;
}

extern "C" file_t __wrap_fs_open(const char *name, int mode)
{
  if (!dc_bOptLogReads) return __real_fs_open(name, mode);

  ReadScope scope;
  const file_t fd = __real_fs_open(name, mode);
  const int saved = errno;
  const unsigned elapsed = scope.Stop();
  if (fd >= 0 && fd < FD_SETSIZE) {
    if (!_paths) _paths = (ReadPath *)calloc(FD_SETSIZE, sizeof(ReadPath));
    ReadPath *path = FindPath(fd);
    if (path) {
      free(path->name);
      free(path->member);
      *path = {strdup(name), NULL};
    }
  }
  if (_gameplay) {
    dbgio_printf("SSDC: logreads open fd=%d us=%u drive_us=%u commands=%u sectors=%u path=%s\n",
      (int)fd, elapsed, scope.driveUs, scope.commands, scope.sectors, name);
  }
  errno = saved;
  return fd;
}

extern "C" void DCReadTrace_ArchiveMember(int fd, const char *member)
{
  ReadPath *path = FindPath(fd);
  if (!path) return;
  const int saved = errno;
  free(path->member);
  path->member = strdup(member);
  if (_gameplay) dbgio_printf("SSDC: logreads member fd=%d name=%s\n", fd, member);
  errno = saved;
}

extern "C" int __wrap_fs_close(file_t fd)
{
  ReadPath *path = FindPath(fd);
  if (path) {
    const int saved = errno;
    free(path->name);
    free(path->member);
    *path = {NULL, NULL};
    errno = saved;
  }
  return __real_fs_close(fd);
}

extern "C" ssize_t __wrap_fs_read(file_t fd, void *buffer, size_t requested)
{
  if (!dc_bOptLogReads || !_gameplay) return DCReadFile(fd, buffer, requested);

  ReadScope scope;
  const ssize_t bytes = DCReadFile(fd, buffer, requested);
  const int saved = errno;
  const unsigned elapsed = scope.Stop();
  const ReadPath *path = FindPath(fd);
  dbgio_printf("SSDC: logreads read fd=%d bytes=%ld want=%lu us=%u drive_us=%u commands=%u sectors=%u path=%s%s%s\n",
    (int)fd, (long)bytes, (unsigned long)requested, elapsed, scope.driveUs, scope.commands,
    scope.sectors, path && path->name ? path->name : "?",
    path && path->member ? "|" : "", path && path->member ? path->member : "");
  errno = saved;
  return bytes;
}

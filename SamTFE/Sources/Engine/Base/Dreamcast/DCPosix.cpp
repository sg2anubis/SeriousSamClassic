/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Small POSIX functions that newlib declares but KallistiOS doesn't implement.

#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

// access(): the engine only uses it to check whether a file exists (F_OK).
// Everything readable on the Dreamcast is readable by everyone, so an existing
// file passes any R_OK/F_OK check; W_OK only holds on the RAM disk.
extern "C" int access(const char *path, int mode)
{
  struct stat st;
  if (path == NULL || stat(path, &st) != 0) {
    errno = ENOENT;
    return -1;
  }
  if ((mode & W_OK) && !(path[0] == '/' && path[1] == 'r' && path[2] == 'a' && path[3] == 'm')) {
    errno = EACCES;
    return -1;
  }
  return 0;
}

// Startup beacon: runs before any other global constructor (priority 101 is
// the earliest available to programs), so the serial log shows when the C++
// constructor phase begins - crashes before main() happen in that phase.
#include <kos/dbgio.h>
static void DCConstructorsStarting(void) __attribute__((constructor(101)));
static void DCConstructorsStarting(void)
{
  dbgio_printf("SSDC: global constructors starting\n");
}

// Crash reporting. A C++ exception nobody catches, or a call to abort() or
// exit(), ends the program without a word, and on a Dreamcast without a
// debugger attached that looks like a sudden reboot. Report it on the serial
// console with a stack trace, then stop (instead of rebooting) so the screen
// and log stay as they were.
#include <exception>
#include <stdlib.h>
#include <arch/stack.h>
#include <kos/thread.h>

static void DCHalt(const char *strWhy)
{
  dbgio_printf("\n*** SSDC: %s - stack trace follows (addresses: use sh-elf-addr2line -e serioussam.elf)\n", strWhy);
  arch_stk_trace(0);
  dbgio_printf("*** SSDC: halted\n");
  for (;;) thd_sleep(1000);
}

static void DCTerminate(void)
{
  // say what was thrown, if it was one of the engine's error strings
  try {
    std::exception_ptr pe = std::current_exception();
    if (pe) std::rethrow_exception(pe);
  } catch (const char *str) {
    dbgio_printf("*** SSDC: uncaught exception: %s\n", str);
  } catch (const std::exception &e) {
    dbgio_printf("*** SSDC: uncaught exception: %s\n", e.what());
  } catch (...) {
    dbgio_printf("*** SSDC: uncaught exception of unknown type\n");
  }
  DCHalt("std::terminate called");
}

extern "C" void abort(void)
{
  DCHalt("abort() called");
  for (;;) {}
}

static void DCAtExit(void)
{
  dbgio_printf("*** SSDC: exit() called - program is ending\n");
  arch_stk_trace(0);
}

static void DCInstallCrashHandlers(void) __attribute__((constructor(102)));
static void DCInstallCrashHandlers(void)
{
  std::set_terminate(DCTerminate);
  atexit(DCAtExit);
}

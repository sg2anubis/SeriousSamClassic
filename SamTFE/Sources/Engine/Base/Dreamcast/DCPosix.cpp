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

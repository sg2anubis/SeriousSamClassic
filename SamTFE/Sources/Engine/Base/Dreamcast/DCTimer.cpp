/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast replacement for Base/SDL/SDLTimer.cpp.
//
// Everything else in the timer already works on KallistiOS: with
// SINGLE_THREADED the engine polls its timer instead of using an interrupt,
// and on non-x86 CPUs it reads time with clock_gettime(CLOCK_MONOTONIC),
// which KOS implements on the SH-4's TMU hardware timer.

#include <kos/thread.h>

#include <Engine/Engine.h>
#include <Engine/Base/Timer.h>

void CTimer::Sleep(DWORD milliseconds)
{
  thd_sleep((unsigned int) milliseconds);
}

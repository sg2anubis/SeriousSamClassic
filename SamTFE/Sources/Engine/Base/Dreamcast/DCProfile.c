/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation. */

// Dreamcast sampling profiler ("profile" in DCOPTS.TXT).
//
// A small high-priority thread wakes up about every 2 ms. Each time, the game
// thread is switched out, so its saved registers say exactly where it was: the
// program counter is counted in a table. If the game thread is blocked instead
// (waiting for the PowerVR, a disc read, a semaphore) the sample is counted
// under what it waits for. Every 30 seconds the busiest addresses go to the
// serial log and the counts start again:
//
//   SSDC: profile: 30.0 s, 14890 samples (496/s), 61% running, 39% waiting
//   SSDC: profile: wait 4120 (27.7%) pvr_wait_ready
//   SSDC: profile: pc 8c0a1234 812 (5.5%)  pr 8c0a0f10
//
// dreamcast/profile_report.py turns the addresses into function names with
// sh-elf-addr2line and adds them up per function. Costs ~24 KB of RAM and a
// percent or two of CPU, only while the switch is on.

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <kos/thread.h>
#include <arch/irq.h>
#include <arch/timer.h>

int dbgio_printf(const char *fmt, ...);

#define PROF_PCS_BITS 11
#define PROF_PCS      (1 << PROF_PCS_BITS)   // distinct addresses kept per window
#define PROF_WAITS    16           // distinct wait reasons
#define PROF_TOP      40           // addresses printed per window
#define PROF_WINDOW_MS 30000
#define PROF_SLEEP_MS 2

typedef struct { uint32_t pc, pr, ct; } ProfPC;
typedef struct { const char *msg; uint32_t ct; } ProfWait;

static ProfPC *_apc;
static ProfWait _await[PROF_WAITS];
static uint32_t _ctSamples, _ctRunning, _ctWaiting, _ctOverflow;
static kthread_t *_pthdTarget;

// A busy game touches more distinct addresses than the table holds, so when
// the 16 slots an address may use are all taken, it replaces the least
// counted one and inherits its count plus one ("space saving"): addresses
// that really are busy always make it into the table, and a count is at
// most the evicted count too high.
static void CountPC(uint32_t pc, uint32_t pr)
{
  const uint32_t i = ((pc >> 1) * 2654435761u) >> (32 - PROF_PCS_BITS);
  ProfPC *pMin = NULL;
  for (int n = 0; n < 16; n++) {
    ProfPC *p = &_apc[(i + n) & (PROF_PCS - 1)];
    if (p->pc == pc && p->ct != 0) { p->ct++; p->pr = pr; return; }
    if (p->ct == 0) { p->pc = pc; p->pr = pr; p->ct = 1; return; }
    if (pMin == NULL || p->ct < pMin->ct) pMin = p;
  }
  _ctOverflow++;
  pMin->pc = pc;
  pMin->pr = pr;
  pMin->ct++;
}

static void CountWait(const char *msg)
{
  if (msg == NULL) msg = "(blocked)";
  for (int i = 0; i < PROF_WAITS; i++) {
    if (_await[i].msg == msg) { _await[i].ct++; return; }
    if (_await[i].msg == NULL) { _await[i].msg = msg; _await[i].ct = 1; return; }
  }
  _ctOverflow++;
}

static double Pct(uint32_t ct) { return _ctSamples ? 100.0 * ct / _ctSamples : 0.0; }

static void Report(uint64_t msWindow)
{
  dbgio_printf("SSDC: profile: %.1f s, %lu samples (%lu/s), %.0f%% running, %.0f%% waiting%s\n",
               msWindow / 1000.0, (unsigned long)_ctSamples,
               (unsigned long)(msWindow ? _ctSamples * 1000ull / msWindow : 0),
               Pct(_ctRunning), Pct(_ctWaiting),
               _ctOverflow ? " (rare addresses merged)" : "");
  for (int i = 0; i < PROF_WAITS && _await[i].msg != NULL; i++) {
    dbgio_printf("SSDC: profile: wait %lu (%.1f%%) %s\n",
                 (unsigned long)_await[i].ct, Pct(_await[i].ct), _await[i].msg);
  }
  // the busiest addresses: pick the largest PROF_TOP times (cheap enough
  // every 30 s, and needs no extra memory)
  for (int n = 0; n < PROF_TOP; n++) {
    ProfPC *pBest = NULL;
    for (int i = 0; i < PROF_PCS; i++) {
      if (_apc[i].ct != 0 && (pBest == NULL || _apc[i].ct > pBest->ct)) pBest = &_apc[i];
    }
    if (pBest == NULL) break;
    dbgio_printf("SSDC: profile: pc %08lx %lu (%.1f%%)  pr %08lx\n",
                 (unsigned long)pBest->pc, (unsigned long)pBest->ct, Pct(pBest->ct),
                 (unsigned long)pBest->pr);
    pBest->ct = 0;
  }
  memset(_apc, 0, PROF_PCS * sizeof(ProfPC));
  memset(_await, 0, sizeof(_await));
  _ctSamples = _ctRunning = _ctWaiting = _ctOverflow = 0;
}

static void *ProfileThread(void *pParam)
{
  (void)pParam;
  uint64_t msStart = timer_ms_gettime64();
  for (;;) {
    thd_sleep(PROF_SLEEP_MS);
    // the game thread is not running while this one is (one CPU), so its
    // saved context is where it stopped
    const irq_mask_t iOld = irq_disable();
    const kthread_state_t state = _pthdTarget->state;
    const uint32_t pc = _pthdTarget->context.pc;
    const uint32_t pr = _pthdTarget->context.pr;
    const char *msg = _pthdTarget->wait_msg;
    irq_restore(iOld);
    if (state == STATE_FINISHED || state == STATE_ZOMBIE) break;
    _ctSamples++;
    if (state == STATE_WAIT) {
      _ctWaiting++;
      CountWait(msg);
    } else {
      _ctRunning++;
      CountPC(pc, pr);
    }
    const uint64_t msNow = timer_ms_gettime64();
    if (msNow - msStart >= PROF_WINDOW_MS) {
      Report(msNow - msStart);
      msStart = timer_ms_gettime64();   // the report itself isn't counted
    }
  }
  return NULL;
}

// Start sampling a thread (the game thread); call once, from main().
void DCProfile_Start(kthread_t *pthd)
{
  if (pthd == NULL || _apc != NULL) return;
  _apc = (ProfPC *)calloc(PROF_PCS, sizeof(ProfPC));
  if (_apc == NULL) {
    dbgio_printf("SSDC: profile: no RAM for the sample table\n");
    return;
  }
  _pthdTarget = pthd;
  kthread_attr_t attr;
  memset(&attr, 0, sizeof(attr));
  attr.stack_size = 4096;
  attr.prio = PRIO_DEFAULT - 1;   // must be able to interrupt the game thread
  attr.label = "profiler";
  attr.create_detached = 1;
  if (thd_create_ex(&attr, ProfileThread, NULL) == NULL) {
    dbgio_printf("SSDC: profile: could not start the sampling thread\n");
    return;
  }
  dbgio_printf("SSDC: profile: sampling the game thread every %d ms, report every %d s\n",
               PROF_SLEEP_MS, PROF_WINDOW_MS / 1000);
}

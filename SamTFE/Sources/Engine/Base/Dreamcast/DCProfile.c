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
// under what it waits for, and under the return addresses on its stack, which
// say who called the wait. Every 30 seconds the busiest addresses go to the
// serial log and the counts start again:
//
//   SSDC: profile: 30.0 s, 14890 samples (496/s), 61% running, 39% waiting
//   SSDC: profile: wait 4120 (27.7%) pvr_wait_ready
//   SSDC: profile: waitstack 3900 (26.2%) sem_wait: 8c1e9440 8c0213aa 8c0a5512 ...
//   SSDC: profile: pc 8c0a1234 812 (5.5%)  pr 8c0a0f10
//   SSDC: profile: incl 8c0b2210 6120 (41.1%)
//
// "incl" lines are for "inclusive" time: while the game thread runs, the code
// addresses on its stack (return addresses: who called whom to get here) are
// counted too, once per sample. An address in CSessionState::HandleTimers
// counted in 30% of samples means 30% of the time went to entity timers and
// everything they called. The stack is searched for anything that looks like
// a return address (a code address right after a call instruction). Old
// return addresses left in not-yet-used local variables still pass that
// test, so an address near the top of the stack (the main loop, say) can
// show up in nearly every sample. Read the table with that in mind.
//
// dreamcast/profile_report.py turns the addresses into function names with
// sh-elf-addr2line and adds them up per function. Costs ~32 KB of RAM and a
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
#define PROF_CHAINS   32           // distinct "who is waiting" call chains
#define PROF_DEPTH    8            // code addresses kept per chain
#define PROF_SCAN     128          // stack words searched for them
#define PROF_INCL_BITS 10
#define PROF_INCL     (1 << PROF_INCL_BITS)  // distinct "on the stack" addresses kept
#define PROF_INCL_TOP 80           // of them printed per window
#define PROF_DEEP     1536         // stack words searched while running (6 KB)
#define PROF_DEEP_MAX 48           // distinct code addresses kept per sample

typedef struct { uint32_t pc, pr, ct; } ProfPC;
typedef struct { const char *msg; uint32_t ct; } ProfWait;
typedef struct { uint32_t addr, ct; } ProfIncl;

typedef struct { const char *msg; uint32_t aAddr[PROF_DEPTH]; uint32_t ct; } ProfChain;

// the program's code, to tell return addresses from other data on the stack
extern char _executable_start, end;
extern char etext __attribute__((weak));

static ProfChain _achain[PROF_CHAINS];
static ProfPC *_apc;
static ProfIncl *_aincl;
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

// A real return address is 4 bytes after a call (jsr @Rn, bsr, bsrf: the
// call, then its delay slot). Data that only happens to point into the code
// (function pointers, constants) mostly fails this test.
static int IsReturnAddress(uint32_t ul, uint32_t ulLo, uint32_t ulHi)
{
  if (ul < ulLo + 4 || ul >= ulHi || (ul & 1) != 0) return 0;
  const uint16_t op = *(const uint16_t *)(uintptr_t)(ul - 4);
  return (op & 0xF0FF) == 0x400B || (op & 0xF000) == 0xB000 || (op & 0xF0FF) == 0x0003;
}

// one more sample with this address on the stack (space saving, as CountPC)
static void CountIncl(uint32_t addr)
{
  const uint32_t i = ((addr >> 1) * 2654435761u) >> (32 - PROF_INCL_BITS);
  ProfIncl *pMin = NULL;
  for (int n = 0; n < 16; n++) {
    ProfIncl *p = &_aincl[(i + n) & (PROF_INCL - 1)];
    if (p->addr == addr && p->ct != 0) { p->ct++; return; }
    if (p->ct == 0) { p->addr = addr; p->ct = 1; return; }
    if (pMin == NULL || p->ct < pMin->ct) pMin = p;
  }
  pMin->addr = addr;
  pMin->ct++;
}

// Every code address on a running thread's stack, each once. Called with the
// game thread switched out: this thread has the higher priority and there is
// one CPU, so its stack can't change under us (interrupts don't use it).
static void CountStack(const kthread_t *pthd, uint32_t sp, uint32_t pc, uint32_t pr)
{
  const uint32_t ulLo = (uint32_t)(uintptr_t)&_executable_start;
  const uint32_t ulHi = (uint32_t)(uintptr_t)(&etext != NULL ? &etext : &end);
  const uint32_t ulStackLo = (uint32_t)(uintptr_t)pthd->stack;
  const uint32_t ulStackHi = ulStackLo + (uint32_t)pthd->stack_size;
  // the function it's in, and (for a leaf function) its caller, which may
  // only be in pr
  uint32_t aSeen[PROF_DEEP_MAX];
  int ctSeen = 0;
  aSeen[ctSeen++] = pc;
  CountIncl(pc);
  if (pr != pc && IsReturnAddress(pr, ulLo, ulHi)) { aSeen[ctSeen++] = pr; CountIncl(pr); }
  if (sp < ulStackLo || sp >= ulStackHi || (sp & 3) != 0) return;
  const uint32_t *pul = (const uint32_t *)(uintptr_t)sp;
  for (int i = 0; i < PROF_DEEP && ctSeen < PROF_DEEP_MAX; i++, pul++) {
    if ((uint32_t)(uintptr_t)pul >= ulStackHi) break;
    const uint32_t ul = *pul;
    if (!IsReturnAddress(ul, ulLo, ulHi)) continue;
    int n = 0;
    while (n < ctSeen && aSeen[n] != ul) n++;
    if (n < ctSeen) continue;
    aSeen[ctSeen++] = ul;
    CountIncl(ul);
  }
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

// Who is waiting: the first code addresses found on the waiting thread's
// stack (return addresses, nearest first). The waits themselves all look the
// same (sem_wait, genwait), this tells which part of the game called them.
static void CountChain(const char *msg, const uint32_t *aAddr)
{
  ProfChain *pMin = NULL;
  for (int i = 0; i < PROF_CHAINS; i++) {
    ProfChain *p = &_achain[i];
    if (p->ct != 0 && p->msg == msg && memcmp(p->aAddr, aAddr, sizeof(p->aAddr)) == 0) { p->ct++; return; }
    if (p->ct == 0) { p->msg = msg; memcpy(p->aAddr, aAddr, sizeof(p->aAddr)); p->ct = 1; return; }
    if (pMin == NULL || p->ct < pMin->ct) pMin = p;
  }
  pMin->msg = msg;   // space saving, as in CountPC
  memcpy(pMin->aAddr, aAddr, sizeof(pMin->aAddr));
  pMin->ct++;
}

static void ReadChain(const kthread_t *pthd, uint32_t sp, uint32_t *aAddr)
{
  memset(aAddr, 0, PROF_DEPTH * sizeof(uint32_t));
  const uint32_t ulLo = (uint32_t)(uintptr_t)&_executable_start;
  const uint32_t ulHi = (uint32_t)(uintptr_t)(&etext != NULL ? &etext : &end);
  const uint32_t ulStackLo = (uint32_t)(uintptr_t)pthd->stack;
  const uint32_t ulStackHi = ulStackLo + (uint32_t)pthd->stack_size;
  if (sp < ulStackLo || sp >= ulStackHi || (sp & 3) != 0) return;
  const uint32_t *pul = (const uint32_t *)(uintptr_t)sp;
  int ct = 0;
  for (int i = 0; i < PROF_SCAN && ct < PROF_DEPTH; i++, pul++) {
    if ((uint32_t)(uintptr_t)pul >= ulStackHi) break;
    const uint32_t ul = *pul;
    if (IsReturnAddress(ul, ulLo, ulHi)) aAddr[ct++] = ul;
  }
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
  for (int n = 0; n < 12; n++) {
    ProfChain *pBest = NULL;
    for (int i = 0; i < PROF_CHAINS; i++) {
      if (_achain[i].ct != 0 && (pBest == NULL || _achain[i].ct > pBest->ct)) pBest = &_achain[i];
    }
    if (pBest == NULL) break;
    dbgio_printf("SSDC: profile: waitstack %lu (%.1f%%) %s:",
                 (unsigned long)pBest->ct, Pct(pBest->ct), pBest->msg ? pBest->msg : "(blocked)");
    for (int d = 0; d < PROF_DEPTH && pBest->aAddr[d] != 0; d++) {
      dbgio_printf(" %08lx", (unsigned long)pBest->aAddr[d]);
    }
    dbgio_printf("\n");
    pBest->ct = 0;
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
  // the addresses most often on the stack while running
  for (int n = 0; n < PROF_INCL_TOP; n++) {
    ProfIncl *pBest = NULL;
    for (int i = 0; i < PROF_INCL; i++) {
      if (_aincl[i].ct != 0 && (pBest == NULL || _aincl[i].ct > pBest->ct)) pBest = &_aincl[i];
    }
    if (pBest == NULL) break;
    dbgio_printf("SSDC: profile: incl %08lx %lu (%.1f%%)\n",
                 (unsigned long)pBest->addr, (unsigned long)pBest->ct, Pct(pBest->ct));
    pBest->ct = 0;
  }
  memset(_aincl, 0, PROF_INCL * sizeof(ProfIncl));
  memset(_apc, 0, PROF_PCS * sizeof(ProfPC));
  memset(_await, 0, sizeof(_await));
  memset(_achain, 0, sizeof(_achain));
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
    const uint32_t sp = _pthdTarget->context.r[15];
    uint32_t aChain[PROF_DEPTH];
    if (state == STATE_WAIT) ReadChain(_pthdTarget, _pthdTarget->context.r[15], aChain);
    irq_restore(iOld);
    if (state == STATE_FINISHED || state == STATE_ZOMBIE) break;
    _ctSamples++;
    if (state == STATE_WAIT) {
      _ctWaiting++;
      CountWait(msg);
      CountChain(msg ? msg : "(blocked)", aChain);
    } else {
      _ctRunning++;
      CountPC(pc, pr);
      CountStack(_pthdTarget, sp, pc, pr);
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
  _aincl = (ProfIncl *)calloc(PROF_INCL, sizeof(ProfIncl));
  if (_apc == NULL || _aincl == NULL) {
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

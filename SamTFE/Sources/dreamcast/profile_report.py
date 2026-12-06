#!/usr/bin/env python3
"""Turn the profiler's lines in a Dreamcast log into a table of functions.

Boot a disc with "profile" in DCOPTS.TXT, play the part you want to measure,
save the log (Flycast's console output, or the serial log), then:

    python profile_report.py SeriousSam.log serioussam.elf
    python profile_report.py SeriousSam.log serioussam.elf --top 30 --each

The .elf must be the one from the same build as the disc (make_disc.cmd copies
it next to the .cdi). Addresses are named with sh-elf-addr2line; pass
--addr2line if it isn't on the PATH, e.g.
    --addr2line D:/DreamSDK/opt/toolchains/dc/sh-elf/bin/sh-elf-addr2line.exe

Each 30-second window in the log lists how much of the time the game thread
was running or waiting (and for what), and its busiest code addresses. This
adds the addresses up per function: by default over all windows together,
with --each also per window. Only the busiest addresses of each window are
in the log, so the "listed" column says how much of the running time the
table covers.

Builds from 2026-12-04 on also log "inclusive" time: how often each function
was anywhere on the game thread's stack while it ran, i.e. the time spent in
it and everything it called. The report then starts with a breakdown by area
(entity thinking/AI, movement and collision, rendering, GLdc, sound, ...),
and a list of functions by inclusive time (--inclusive N sets how many). Areas overlap (the
game tick contains thinking and movement), so they don't add up to 100%.
"""
import argparse
import collections
import re
import shutil
import subprocess
import sys

# KOS functions a thread sits in while blocked, or right after waking up: a
# sample there is waiting, not work (the resume PC after thd_block_now can be
# sampled while the thread is ready to run again)
WAIT_PLUMBING = {"_irq_scoped_cleanup", "genwait_wait", "thd_block_now", "thd_block",
                 "sem_wait", "sem_wait_timed", "mutex_lock", "mutex_lock_timed",
                 "cond_wait", "cond_wait_timed", "thd_pass", "irq_restore"}

RE_HEAD = re.compile(r"SSDC: profile: ([\d.]+) s, (\d+) samples .*?, (\d+)% running, (\d+)% waiting")
RE_WAIT = re.compile(r"SSDC: profile: wait (\d+) \(([\d.]+)%\) (.*)$")
RE_CHAIN = re.compile(r"SSDC: profile: waitstack (\d+) \(([\d.]+)%\) (.*?):((?: [0-9a-fA-F]{8})*)\s*$")
RE_INCL = re.compile(r"SSDC: profile: incl ([0-9a-fA-F]{8}) (\d+) \(")
RE_PC = re.compile(r"SSDC: profile: pc ([0-9a-fA-F]{8}) (\d+) \(([\d.]+)%\)\s+pr ([0-9a-fA-F]{8})")


def read_windows(path):
    windows = []
    cur = None
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = RE_HEAD.search(line)
            if m:
                cur = {"seconds": float(m.group(1)), "samples": int(m.group(2)),
                       "running": int(m.group(3)), "waiting": int(m.group(4)),
                       "waits": collections.Counter(), "pcs": [], "chains": [], "incl": []}
                windows.append(cur)
                continue
            if cur is None:
                continue
            m = RE_WAIT.search(line)
            if m:
                cur["waits"][m.group(3).strip()] += int(m.group(1))
                continue
            m = RE_CHAIN.search(line)
            if m:
                addrs = tuple(int(a, 16) for a in m.group(4).split())
                cur["chains"].append((m.group(3).strip(), addrs, int(m.group(1))))
                continue
            m = RE_INCL.search(line)
            if m:
                cur["incl"].append((int(m.group(1), 16), int(m.group(2))))
                continue
            m = RE_PC.search(line)
            if m:
                cur["pcs"].append((int(m.group(1), 16), int(m.group(2)), int(m.group(4), 16)))
    return windows


def name_addresses(addresses, elf, addr2line):
    """{address: (function, "file:line")} from one sh-elf-addr2line call."""
    addresses = sorted(set(addresses))
    if not addresses:
        return {}
    cmd = [addr2line, "-f", "-C", "-e", elf] + ["%08x" % a for a in addresses]
    try:
        out = subprocess.run(cmd, capture_output=True, text=True, check=True).stdout.splitlines()
    except (OSError, subprocess.CalledProcessError) as e:
        sys.exit("could not run %s: %s" % (addr2line, e))
    names = {}
    for i, a in enumerate(addresses):
        func = out[2 * i].strip() if 2 * i < len(out) else "??"
        where = out[2 * i + 1].strip() if 2 * i + 1 < len(out) else "??:?"
        # LTO/clone suffixes make one function look like several
        func = re.sub(r"\.(constprop|isra|part|lto_priv|cold)\.\d+", "", func)
        func = re.sub(r" \[clone [^\]]*\]", "", func)
        where = where.split(" (discriminator")[0]
        where = re.sub(r".*[\\/](SamTFE[\\/]Sources[\\/])", "", where)
        names[a] = (func, where)
    demangle(names, addr2line)
    return names


def demangle(names, addr2line):
    """Some sh-elf-addr2line builds leave C++ names mangled (and drop the
    leading underscore): run those through c++filt."""
    mangled = sorted({f for f, _ in names.values() if re.match(r"^_?_Z", f) or re.match(r"^Z[NL]?\d", f)})
    if not mangled:
        return
    tool = re.sub(r"addr2line(\.exe)?$", r"c++filt\1", addr2line)
    for cand in (tool, shutil.which("sh-elf-c++filt"), shutil.which("c++filt")):
        if not cand:
            continue
        fixed = ["_" + m if m.startswith("Z") else m for m in mangled]
        try:
            out = subprocess.run([cand] + fixed, capture_output=True, text=True, check=True).stdout.splitlines()
        except (OSError, subprocess.CalledProcessError):
            continue
        if len(out) != len(mangled):
            continue
        plain = dict(zip(mangled, (o.strip() for o in out)))
        for a, (f, w) in list(names.items()):
            if f in plain:
                names[a] = (plain[f], w)
        return


# Areas of the engine, by function name. An area's time is that of its
# biggest matching function (they nest, so adding them would count twice).
AREAS = [
    ("Game tick (all game logic)", [r"^CSessionState::ProcessGameTick"]),
    ("  Entity thinking / AI (timers)", [r"^CSessionState::HandleTimers"]),
    ("  Entity events", [r"^CEntity::HandleSentEvents"]),
    ("  Movement and physics", [r"^CSessionState::HandleMovers", r"^CMovableEntity::(Pre|Do|Post)Moving"]),
    ("    Collision", [r"^CWorld::ClipMove", r"^CClipMove::"]),
    ("Rendering the view", [r"^RenderView", r"^CRenderer::Render\b"]),
    ("  Models", [r"^CModelObject::Render", r"^RM_RenderModel", r"^CRenderer::RenderModels"]),
    ("  Particles", [r"^CRenderer::RenderParticles", r"^Particle"]),
    ("  Lighting and shadows", [r"^CLayerMixer", r"^CBrushShadowMap::", r"^CShadowMap::"]),
    ("GLdc (OpenGL to PowerVR)", [r"^gl[A-Z]", r"^generateElements", r"^_gl"]),
    ("Sound", [r"^CSoundLibrary::", r"^CSoundObject::", r"^DCVoices"]),
    ("Disc and files", [r"^CTStream::", r"^CTFileStream::", r"^UNZ", r"^inflate", r"^fs_read", r"^iso_read"]),
]


def print_inclusive(windows, names, top):
    samples = sum(w["samples"] for w in windows)
    running = sum(w["samples"] * w["running"] / 100.0 for w in windows)
    if not running or not any(w["incl"] for w in windows):
        return
    funcs = collections.Counter()
    where = {}
    for w in windows:
        for addr, ct in w["incl"]:
            func, loc = names.get(addr, ("??", "??:?"))
            if func == "??":
                continue
            funcs[func] += ct
            where.setdefault(func, loc.rsplit(":", 1)[0])
    for func in funcs:
        funcs[func] = min(funcs[func], running)
    print("   where the running time went (inclusive: the function and what it calls):")
    for label, patterns in AREAS:
        best = max((ct for f, ct in funcs.items() if any(re.search(p, f) for p in patterns)), default=0)
        print("   %5.1f%% of running  %s" % (100.0 * best / running, label))
    if top:
        print("   inclusive  function                                          file")
        for func, ct in funcs.most_common(top):
            if func in WAIT_PLUMBING:
                continue
            print("   %6.1f%%  %-48s  %s" % (100.0 * ct / running, func[:48], where.get(func, "")))


def print_table(title, windows, names, top, inclusive=0):
    samples = sum(w["samples"] for w in windows)
    if samples == 0:
        return
    seconds = sum(w["seconds"] for w in windows)
    running = sum(w["samples"] * w["running"] / 100.0 for w in windows)
    waits = collections.Counter()
    funcs = collections.Counter()
    where = {}
    callers = collections.defaultdict(collections.Counter)
    listed = 0
    for w in windows:
        waits.update(w["waits"])
        for pc, ct, pr in w["pcs"]:
            func, loc = names.get(pc, ("??", "??:?"))
            if func in WAIT_PLUMBING and func != "irq_restore":
                waits["just woken / blocking (%s)" % func] += ct
                listed += ct
                continue
            funcs[func] += ct
            where.setdefault(func, loc.rsplit(":", 1)[0])
            if pr:
                callers[func][names.get(pr, ("??", ""))[0]] += ct
            listed += ct
    print("== %s: %.0f s, %d samples, %.0f%% running" % (title, seconds, samples, 100.0 * running / samples))
    for msg, ct in waits.most_common():
        print("   waiting %5.1f%%  %s" % (100.0 * ct / samples, msg))
    chains = collections.Counter()
    for w in windows:
        for msg, chain, ct in w["chains"]:
            # name the chain by its functions, skipping KOS's own wait plumbing
            funcs_in = []
            for a in chain:
                fn = names.get(a, ("??", ""))[0]
                if fn in WAIT_PLUMBING or fn == "??" or (funcs_in and funcs_in[-1] == fn):
                    continue
                funcs_in.append(fn)
            chains[(msg, " <- ".join(funcs_in[:3]) or "?")] += ct
    if chains:
        print("   who waits (nearest caller first):")
        for (msg, chain), ct in chains.most_common(8):
            print("   %5.1f%%  %s: %s" % (100.0 * ct / samples, msg, chain))
    print_inclusive(windows, names, inclusive)
    print("   (the functions below cover %.0f%% of the running time)" % (100.0 * listed / running if running else 0))
    print("   %time  function                                          file / most common caller")
    for func, ct in funcs.most_common(top):
        caller = callers[func].most_common(1)
        hint = where.get(func, "")
        if caller and caller[0][0] not in ("??", func):
            hint += "  <- " + caller[0][0]
        print("   %5.1f  %-48s  %s" % (100.0 * ct / samples, func[:48], hint))
    print()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("log")
    ap.add_argument("elf")
    ap.add_argument("--top", type=int, default=25, help="functions to list (default 25)")
    ap.add_argument("--inclusive", type=int, default=25, metavar="N",
                    help="functions to list by inclusive time (default 25, 0 for none)")
    ap.add_argument("--each", action="store_true", help="also a table for every 30 s window")
    ap.add_argument("--addr2line", default=shutil.which("sh-elf-addr2line") or "sh-elf-addr2line")
    args = ap.parse_args()

    windows = read_windows(args.log)
    if not windows:
        sys.exit("no profiler lines in %s - was \"profile\" in DCOPTS.TXT?" % args.log)
    addresses = [pc for w in windows for pc, _, _ in w["pcs"]]
    addresses += [pr for w in windows for _, _, pr in w["pcs"] if pr]
    addresses += [a for w in windows for _, chain, _ in w["chains"] for a in chain]
    addresses += [a for w in windows for a, _ in w["incl"]]
    names = name_addresses(addresses, args.elf, args.addr2line)
    if args.each:
        for i, w in enumerate(windows):
            print_table("window %d" % (i + 1), [w], names, args.top, args.inclusive)
    print_table("all %d windows" % len(windows), windows, names, args.top, args.inclusive)


if __name__ == "__main__":
    main()

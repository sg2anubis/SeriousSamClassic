#!/bin/bash
# Build a bootable Dreamcast disc image (.cdi) of Serious Sam.
#
#   ./make_disc.sh <folder with your .gro files>
#
# Run from a DreamSDK / KallistiOS shell (environ.sh sourced) after building
# build/serioussam.elf. Output: build/serioussam.cdi (load it in Flycast, or
# burn it to a CD-R).
#
# Disc layout (the game looks for 1_00c.gro in the disc root):
#   1ST_READ.BIN            the game (scrambled binary)
#   1_00c.gro ...           your Serious Sam Classic: TFE data
#   SE1_10b.gro, Controls/, Data/, Scripts/ ...  small files from this repo
#
# PREPARED_GRO=<file> puts that 1_00c.gro on the disc instead of the data
# folder's (make_disc.ps1 -Prepared makes one with prepare_stock_ram_gro.py).
# EXTRA_OPTS="switch1 switch2" adds switches to the disc's DCOPTS.TXT.

set -e

GRO_DIR="$1"
HERE="$(cd "$(dirname "$0")" && pwd)"
GAME_DIR="$(cd "$HERE/../.." && pwd)"          # SamTFE/
BUILD="$HERE/build"
ELF="$BUILD/serioussam.elf"
ROOT="$BUILD/disc_root"
CDI="$BUILD/serioussam.cdi"

die() { echo "ERROR: $*" >&2; exit 1; }

[ -n "$GRO_DIR" ] || die "usage: $0 <folder with your .gro files>"
GRO_DIR="$(cygpath -u "$GRO_DIR" 2>/dev/null || echo "$GRO_DIR")"
[ -f "$GRO_DIR/1_00c.gro" ] || die "1_00c.gro not found in $GRO_DIR"
[ -f "$ELF" ] || die "$ELF not found - build the game first"
[ -n "$KOS_BASE" ] || die "KallistiOS environment not set (source environ.sh)"

# find a tool on PATH or in the usual KallistiOS / DreamSDK places
find_tool() {
  local t
  for t in "$@"; do
    command -v "$t" >/dev/null 2>&1 && { command -v "$t"; return 0; }
    for d in "$DC_TOOLS_BASE" "$KOS_BASE/utils/$t" "$KOS_BASE/bin" /opt/toolchains/dc/bin /usr/local/bin; do
      [ -n "$d" ] || continue
      [ -x "$d/$t" ] && { echo "$d/$t"; return 0; }
      [ -x "$d/$t.exe" ] && { echo "$d/$t.exe"; return 0; }
    done
  done
  return 1
}

OBJCOPY="$(find_tool sh-elf-objcopy kos-objcopy)" || die "sh-elf-objcopy not found"
SCRAMBLE="$(find_tool scramble)"   || die "scramble not found (KallistiOS utils/scramble)"
MAKEIP="$(find_tool makeip)"       || die "makeip not found (KallistiOS utils/makeip)"
MKISOFS="$(find_tool mkisofs genisoimage xorrisofs)" || die "mkisofs not found"
CDI4DC="$(find_tool cdi4dc)"       || die "cdi4dc not found (img4dc)"

echo "== Staging disc contents in $ROOT"
rm -rf "$ROOT"
mkdir -p "$ROOT"

# 1. the game: ELF -> raw binary -> scrambled 1ST_READ.BIN (needed to boot from CD-R)
"$OBJCOPY" -R .stack -O binary "$ELF" "$BUILD/serioussam.bin"
"$SCRAMBLE" "$BUILD/serioussam.bin" "$ROOT/1ST_READ.BIN"

# 2. small data from the repo (engine defaults, controls, scripts, menus)
for item in Controls Data Demos Help Levels Players Scripts SE1_10b.gro ModEXT.txt; do
  [ -e "$GAME_DIR/$item" ] && cp -r "$GAME_DIR/$item" "$ROOT/"
done

# 2b. Dreamcast-only menu and script files (dreamcast/disc/), e.g. the VMU
#     screen option, kept out of the PC game's Scripts/
cp -r "$HERE/disc/." "$ROOT/"

# 3. your game data
echo "== Copying .gro files from $GRO_DIR"
for gro in "$GRO_DIR"/*.gro; do
  case "$(basename "$gro")" in
    1_00_ExtraTools.gro) continue ;;   # editor tools, not needed
  esac
  if [ "$(basename "$gro")" = 1_00c.gro ] && [ -n "$PREPARED_GRO" ]; then
    PREPARED_GRO="$(cygpath -u "$PREPARED_GRO" 2>/dev/null || echo "$PREPARED_GRO")"
    [ -f "$PREPARED_GRO" ] || die "prepared archive not found: $PREPARED_GRO"
    cp "$PREPARED_GRO" "$ROOT/1_00c.gro"
    echo "   1_00c.gro (prepared: $PREPARED_GRO)"
    continue
  fi
  cp "$gro" "$ROOT/"
  echo "   $(basename "$gro")"
done

# 3b. loose folders from the game install. The First Encounter keeps its
#     levels in a plain Levels/ folder next to the .gro files, not in a .gro.
for dir in Levels Help; do
  if [ -d "$GRO_DIR/$dir" ]; then
    echo "== Copying $dir/ from $GRO_DIR"
    mkdir -p "$ROOT/$dir"
    cp -r "$GRO_DIR/$dir/." "$ROOT/$dir/"
  fi
done
[ -f "$ROOT/Levels/01_Hatshepsut.wld" ] || \
  echo "WARNING: Levels/01_Hatshepsut.wld not found - copy the Levels folder from the game into $GRO_DIR"

# 3c. switches (see Engine/Base/Dreamcast/DCPosix.cpp): the data folder's
#     DCOPTS.TXT, or the repository's, which has the tested 16 MB settings
OPTS_SRC="$HERE/DCOPTS.TXT"
for opt in DCOPTS.TXT dcopts.txt DCOPTS.txt; do
  if [ -f "$GRO_DIR/$opt" ]; then OPTS_SRC="$GRO_DIR/$opt"; break; fi
done
if [ -f "$OPTS_SRC" ]; then
  cp "$OPTS_SRC" "$ROOT/DCOPTS.TXT"
  echo "== Switches from $OPTS_SRC: $(tr -d '\r' < "$OPTS_SRC" | sed -e 's/#.*//' | tr -s ' \n\t' ' ')"
fi

if [ -n "$EXTRA_OPTS" ]; then
  { echo; echo "# added by make_disc (EXTRA_OPTS)"; for opt in $EXTRA_OPTS; do echo "$opt"; done; } >> "$ROOT/DCOPTS.TXT"
  echo "== Extra switches: $EXTRA_OPTS"
fi

# 3d. per-level settings: the data folder's DCLEVELS.TXT, or the repository's
LEVELS_SRC="$HERE/DCLEVELS.TXT"
for opt in DCLEVELS.TXT dclevels.txt DCLEVELS.txt; do
  if [ -f "$GRO_DIR/$opt" ]; then LEVELS_SRC="$GRO_DIR/$opt"; break; fi
done
if [ -f "$LEVELS_SRC" ]; then
  cp "$LEVELS_SRC" "$ROOT/DCLEVELS.TXT"
  echo "== Per-level settings from $LEVELS_SRC:"
  tr -d '\r' < "$LEVELS_SRC" | sed -e 's/#.*//' -e '/^[[:space:]]*$/d' -e 's/^/     /'
fi

# 4. boot sector
echo "== Making IP.BIN"
rm -f "$BUILD/IP.BIN"   # makeip refuses to overwrite an existing file
# its own product number (makeip's default T-00000 is shared by most
# homebrew): devices that keep a memory card per game, like the VMU Pro,
# go by it
( cd "$BUILD" && "$MAKEIP" -g "SERIOUS SAM" -c "PORT" -n "T-SSAM1" IP.BIN >/dev/null 2>&1 ) \
  || ( cd "$BUILD" && "$MAKEIP" IP.BIN >/dev/null ) \
  || die "makeip failed"

# 5. ISO (second session starting at sector 11702, standard for CD-R selfboot)
echo "== Building ISO"
"$MKISOFS" -C 0,11702 -V SERIOUSSAM -G "$BUILD/IP.BIN" -r -J -l -joliet-long \
  -o "$BUILD/serioussam.iso" "$ROOT" 2>&1 | grep -v "^Warning\|^I: -input-charset" || true

# 6. CDI image for Flycast / burning
echo "== Building CDI"
rm -f "$CDI"
"$CDI4DC" "$BUILD/serioussam.iso" "$CDI" >/dev/null
rm -f "$BUILD/serioussam.iso" "$BUILD/serioussam.bin"

echo
echo "Done: $CDI ($(du -h "$CDI" | cut -f1))"

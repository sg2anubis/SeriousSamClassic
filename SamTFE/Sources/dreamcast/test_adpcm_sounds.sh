#!/bin/sh
# Builds the console's ADPCM encoder (Engine/Sound/Dreamcast/DCAicaSound.c)
# for this PC and checks that adpcm_sounds.py makes the same bytes, for mono,
# stereo, 8 and 16-bit, short and long (resampled) sounds, and that the
# pre-encoded upload path stores them unchanged. Needs gcc and python3.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC="$HERE/../Engine/Sound/Dreamcast"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/dc/sound"
: > "$TMP/dc/sound/sound.h"; : > "$TMP/dc/sound/aica_comm.h"; : > "$TMP/dc/spu.h"
{
  cat <<'C'
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "DCAicaSound.h"
static uint8_t spuram[1 << 20]; static uint32_t spunext = 64;
uint32_t snd_mem_malloc(size_t n) { uint32_t a = spunext; spunext += (n + 31) & ~31u; return a; }
void snd_mem_free(uint32_t a) { (void)a; }
void spu_memload(uintptr_t dst, void *src, size_t n) { memcpy(spuram + dst, src, n); }
long dc_slSoundSpuBytes = 0;
static int _bInitted = 1;
#define DCAICA_MAX_SAMPLES 65534
C
  # the encoder and upload code, without the KallistiOS init and channel parts
  sed -n '/^static inline int Clamp/,/^static void SendChannel/p' "$SRC/DCAicaSound.c" | sed '$d'
  cat <<'C'
int main(int c, char **v)
{
  DCAicaUpload up; DCAicaSample smp; FILE *f = fopen(v[2], "rb");
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
  if (v[1][0] == 'e') {   /* e raw frames channels rate out: encode on "the console" */
    int16_t *s = malloc(n + 2);
    if (fread(s, 1, n, f) != (size_t)n) return 1;
    int frames = atoi(v[3]), ch = atoi(v[4]), rate = atoi(v[5]);
    if (DCAica_BeginUpload(&up, frames, ch, rate)) return 1;
    for (long i = 0; i < (long)frames * ch; i++) DCAica_AppendSample(&up, s[i]);
    if (DCAica_FinishUpload(&up, &smp)) return 1;
  } else {                /* p adpcm samples rate out: load a pre-encoded sound */
    if (DCAica_BeginEncoded(&up, atoi(v[3]), atoi(v[4]), n)) return 1;
    for (long d = 0; d < n; ) {
      long p = n - d < 1024 ? n - d : 1024;
      if (fread(up.block, 1, p, f) != (size_t)p) return 1;
      DCAica_AppendEncoded(&up, p); d += p;
    }
    if (DCAica_FinishEncoded(&up, &smp)) return 1;
  }
  fclose(f);
  f = fopen(v[c - 1], "wb"); fwrite(spuram + smp.spu, 1, smp.bytes, f); fclose(f);
  printf("%u %u %u\n", smp.samples, smp.rate, smp.bytes);
  return 0;
}
C
} > "$TMP/host.c"
gcc -O1 -I"$SRC" -I"$TMP" "$TMP/host.c" -o "$TMP/host"
python3 "$HERE/tests/adpcm_compare.py" "$TMP/host" "$TMP"

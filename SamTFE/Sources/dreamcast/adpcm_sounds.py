#!/usr/bin/env python3
"""Pre-encode the game's WAV sounds to AICA ADPCM for the Dreamcast disc.

On the console every WAV is read as 16-bit PCM and encoded to 4-bit Yamaha
ADPCM while the level loads (Engine/Sound/Dreamcast/DCAicaSound.c). Doing the
encoding here instead means the disc holds a quarter of the bytes and the
console just copies them into sound RAM.

The output keeps the .wav name and starts with the WAV's own header, up to
and including the data chunk's length, so the engine reads the sound's length
and format exactly as before. Then come:

    "SSDCADP1"                 8 bytes
    samples, rate, adpcm bytes 3 x little-endian uint32
    ADPCM data                 (samples+1)/2 bytes, zero padded to 32

The encoding mirrors DCAica_BeginUpload / DCAica_AppendSample bit for bit
(mono mix, resample to at most 65534 samples, encoder, nibble order), so a
pre-encoded sound sounds the same as one encoded on the console. Check it
with dreamcast/test_adpcm_sounds.sh, which runs the real C code on the same WAVs.

Only sounds the console would load at their own rate are converted: PCM,
8 or 16-bit, 1 or 2 channels, at most 44100 Hz (the engine's default mixing
rate; above it the engine shrinks the sound first). Anything else is left as
a plain WAV and loads the old way.

  adpcm_sounds.py FILE_OR_DIR...      convert in place
  adpcm_sounds.py --check FILE...     only report what would change
"""

import os
import struct
import sys

MAGIC = b"SSDCADP1"
MAX_SAMPLES = 65534
MAX_RATE = 44100
_TABLE = (230, 230, 230, 230, 307, 409, 512, 614)


def _clamp(v, lo, hi):
    return lo if v < lo else hi if v > hi else v


def _cdiv(a, b):
    """C integer division (truncates toward zero)."""
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q


def _s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def parse_wav(data):
    """Return (header_end, format_tag, channels, rate, bits, data_bytes) the
    way PCMWaveInput::LoadInfo_t reads it, or None if it isn't a RIFF WAVE."""
    if len(data) < 12 or data[0:4] != b"RIFF" or data[8:12] != b"WAVE":
        return None
    pos = 12
    if data[pos:pos + 4] != b"fmt ":
        return None
    fmt_len, = struct.unpack_from("<i", data, pos + 4)
    pos += 8
    tag, channels, rate, _avg, _align, bits = struct.unpack_from("<HHIIHH", data, pos)
    pos += 16
    if fmt_len > 16:
        pos += fmt_len - 16
    if data[pos:pos + 4] == b"fact":
        skip, = struct.unpack_from("<i", data, pos + 4)
        pos += 8 + skip
    if data[pos:pos + 4] != b"data":
        return None
    data_bytes, = struct.unpack_from("<I", data, pos + 4)
    pos += 8
    return pos, tag, channels, rate, bits, data_bytes


def pcm_samples(data, start, channels, bits, frames):
    """Interleaved 16-bit samples, as PCMWaveInput::GetData_t/StoreData
    produce them."""
    count = frames * channels
    if bits == 8:
        return [_s16((b - 128) << 8) for b in data[start:start + count]]
    return list(struct.unpack_from("<%dh" % count, data, start))


class _Encoder:
    def __init__(self):
        self.history = 0
        self.step = 127
        self.codes = []

    def add(self, sample):
        step = (sample & -8) - self.history
        code = _clamp(_cdiv(abs(step) * 4, self.step), 0, 7)
        if step < 0:
            code |= 8
        delta = code & 7
        diff = _clamp(((1 + (delta << 1)) * self.step) >> 3, 0, 32767)
        new = self.history - diff if code & 8 else self.history + diff
        self.step = _clamp((_TABLE[delta] * self.step) >> 8, 127, 24576)
        self.history = _clamp(new, -32768, 32767)
        self.codes.append(code)


def _interpolate(left, right, fraction):
    hi = (((right - left) & 0xFFFFFFFF) * fraction & 0xFFFFFFFFFFFFFFFF) & 0xFFFFFFFF
    hi >>= 16
    delta = hi if hi < 32768 else hi - 65536
    return _s16(left + delta)


def encode(samples, channels, frames, rate):
    """ADPCM for interleaved 16-bit samples, as the console's streaming
    upload makes it. Returns (sample_count, rate, bytes)."""
    target = min(frames, MAX_SAMPLES)
    out_rate = max(1, (rate * target) // frames)
    enc = _Encoder()
    previous = 0
    out = 0
    for i in range(frames):
        if channels == 2:
            mono = _cdiv(samples[2 * i] + samples[2 * i + 1], 2)
        else:
            mono = samples[i]
        if frames == target:
            enc.add(mono)
            continue
        while out < target:
            position = ((out * frames) << 16) // target
            first = position >> 16
            second = first + 1 if first + 1 < frames else first
            if second > i:
                break
            left = mono if first == i else previous
            enc.add(_interpolate(left, mono, position & 0xFFFF))
            out += 1
        previous = mono
    if len(enc.codes) != target:
        raise ValueError("resampler produced %d of %d samples" % (len(enc.codes), target))
    codes = enc.codes
    packed = bytearray((target + 1) // 2)
    for n in range(0, target, 2):
        lo = codes[n]
        hi = codes[n + 1] if n + 1 < target else 0
        packed[n // 2] = lo | (hi << 4)
    packed += bytes(((len(packed) + 31) & ~31) - len(packed))
    return target, out_rate, bytes(packed)


def convert(data):
    """Return the pre-encoded file for a WAV, or None to leave it alone."""
    if data.startswith(b"RIFF") and MAGIC in data[:256]:
        return None   # already converted
    info = parse_wav(data)
    if info is None:
        return None
    header_end, tag, channels, rate, bits, data_bytes = info
    if tag != 1 or channels not in (1, 2) or bits not in (8, 16) or not 0 < rate <= MAX_RATE:
        return None
    frames = data_bytes // (channels * bits // 8)
    if frames <= 0 or header_end + frames * channels * bits // 8 > len(data):
        return None
    samples = pcm_samples(data, header_end, channels, bits, frames)
    count, out_rate, adpcm = encode(samples, channels, frames, rate)
    return (data[:header_end] + MAGIC + struct.pack("<III", count, out_rate, len(adpcm)) + adpcm)


def convert_file(path, write=True):
    with open(path, "rb") as f:
        data = f.read()
    new = convert(data)
    if new is None:
        return None
    if write:
        tmp = path + ".adpcm.tmp"
        with open(tmp, "wb") as f:
            f.write(new)
        os.replace(tmp, path)
    return len(data), len(new)


def _wavs(paths):
    for p in paths:
        if os.path.isdir(p):
            for root, _dirs, files in os.walk(p):
                for name in sorted(files):
                    if name.lower().endswith(".wav"):
                        yield os.path.join(root, name)
        else:
            yield p


def main(argv):
    write = True
    if argv and argv[0] == "--check":
        write, argv = False, argv[1:]
    if not argv:
        print(__doc__)
        return 2
    done = skipped = before = after = 0
    for path in _wavs(argv):
        try:
            r = convert_file(path, write)
        except (OSError, struct.error, ValueError) as e:
            print("adpcm: %s: %s (left as is)" % (path, e))
            r = None
        if r is None:
            skipped += 1
            continue
        done += 1
        before += r[0]
        after += r[1]
    print("adpcm: %d sounds %s, %d left as WAV; %.1f MB -> %.1f MB"
          % (done, "converted" if write else "would convert", skipped, before / 1e6, after / 1e6))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

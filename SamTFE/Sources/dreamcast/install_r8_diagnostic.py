"""Install version-checked ActiveActions probes in the Disc B diagnostic ELF."""
import argparse
from pathlib import Path
import struct
import subprocess


def install(elf, nm):
    image = bytearray(elf.read_bytes())
    if image[:6] != b"\x7fELF\x01\x01":
        raise ValueError("Expected a 32-bit little-endian ELF")

    for label in (b"R8 trace %lu slot", b"In %08lx saved", b"Move before %08lx",
                  b"Mid %lu sound", b"Near -12/-8/-4", b"Near +4/+8/+12"):
        if label not in image:
            raise ValueError(f"Diagnostic crash-screen text missing: {label!r}")

    symbols = {}
    for line in subprocess.check_output([nm, "-S", elf], text=True).splitlines():
        fields = line.split()
        if len(fields) >= 3:
            symbols[fields[-1]] = (int(fields[0], 16), int(fields[1], 16) if len(fields) == 4 else 0)

    segments = []
    header_offset = struct.unpack_from("<I", image, 28)[0]
    header_size, header_count = struct.unpack_from("<HH", image, 42)
    for index in range(header_count):
        kind, offset, vaddr, _, file_size = struct.unpack_from(
            "<IIIII", image, header_offset + index * header_size
        )
        if kind == 1:
            segments.append((offset, vaddr, file_size))

    def locate(address, size):
        for offset, vaddr, file_size in segments:
            if vaddr <= address and address + size <= vaddr + file_size:
                return offset + address - vaddr
        raise ValueError(f"No load segment for {address:#x}")

    def read(address, size):
        offset = locate(address, size)
        return image[offset:offset + size]

    def patch(address, expected, replacement):
        offset = locate(address, len(expected))
        if read(address, len(expected)) != expected or len(expected) != len(replacement):
            raise ValueError(f"Unexpected code at {address:#x}")
        image[offset:offset + len(expected)] = replacement

    def unique(haystack, needle):
        first = haystack.find(needle)
        if first < 0 or haystack.find(needle, first + 1) >= 0:
            raise ValueError(f"Expected one occurrence of {needle.hex()}")
        return first

    def jump(address, expected, target):
        # mov.l @(1,pc),r0; jmp @r0; nop; nop; .long target
        if address & 3:
            raise ValueError(f"Unaligned jump at {address:#x}")
        patch(address, expected, bytes.fromhex("01 d0 2b 40 09 00 09 00") + struct.pack("<I", target))

    def address(name):
        return symbols[name][0]

    begin, size = symbols["__ZN7CPlayer13ActiveActionsERK13CPlayerAction"]
    code = read(begin, size)
    prologue = bytes.fromhex("86 2f 96 2f a6 2f b6 2f c6 2f d6 2f")
    epilogue = bytes.fromhex(
        "26 4f f9 ff f9 fe f9 fd f9 fc f6 6e f6 6d f6 6c f6 6b f6 6a f6 69 0b 00 f6 68"
    )
    exit_site = begin + unique(code, epilogue)
    target = struct.pack("<I", address("__ZN14CMovableEntity21SetDesiredTranslationERK6VectorIfLi3EE"))
    # The normal-ground movement call passes this and the local translation vector.
    move_site = begin + unique(code, bytes.fromhex("47 d1 83 64 f3 65 0b 41 24 75"))
    move_literal = ((move_site + 4) & ~3) + 4 * 0x47
    for offset in range(0, size - 2, 2):
        load = struct.unpack_from("<H", code, offset)[0]
        if load >> 12 == 0xd and ((begin + offset + 4) & ~3) + 4 * (load & 255) == move_literal:
            if begin + offset != move_site:
                raise ValueError("Movement target literal has an unexpected reference")

    # The two displaced instruction pairs are register-relative. The relay
    # fits in the unreachable tail of the original epilogue after its jump.
    sound = begin + unique(code, bytes.fromhex("0b 4a 8c 34 94 52 01 e1 22 31")) + 4
    animation = begin + unique(code, bytes.fromhex("f3 53 90 9b 32 68 8c 3b be 51")) + 4
    relay = exit_site + 12
    if relay & 3:
        raise ValueError("Unaligned checkpoint relay")

    def checkpoint(site, expected):
        displacement = relay - (site + 4)
        if displacement & 1 or not -4096 <= displacement <= 4094:
            raise ValueError(f"Checkpoint relay out of range at {site:#x}")
        bsr = 0xb000 | ((displacement // 2) & 0xfff)
        patch(site, expected, struct.pack("<HH", bsr, 0x0009))

    jump(begin, prologue, address("_DCR8Entry"))
    jump(exit_site, epilogue[:12], address("_DCR8Exit"))
    patch(move_literal, target, struct.pack("<I", address("_DCR8Move")))
    patch(address("_DCR8EntryResume"), bytes(4), struct.pack("<I", begin + len(prologue)))
    patch(address("_DCR8MoveTarget"), bytes(4), target)
    patch(relay, epilogue[12:24],
          bytes.fromhex("06 2f 01 d0 2b 40 09 00") + struct.pack("<I", address("_DCR8Checkpoint")))
    checkpoint(sound, bytes.fromhex("94 52 01 e1"))
    checkpoint(animation, bytes.fromhex("32 68 8c 3b"))
    patch(address("_DCR8SoundReturn"), bytes(4), struct.pack("<I", sound + 4))
    elf.write_bytes(image)
    print(f"Post-movement checkpoints: pre-sound {sound:08x}, pre-animation {animation:08x}")
    print(f"Verified R8 probes at entry {begin:08x}, exit {exit_site:08x}, movement {move_site:08x}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    parser.add_argument("nm", type=Path)
    args = parser.parse_args()
    install(args.elf, args.nm)

#!/usr/bin/env python3
"""Temporary evidence helper for Garmin 4.07 native boot services.

Usage: inspect_firmware.py <stock.iso> <group>
Reads the stock ISO, extracts the Garmin 4.07 image and prints targeted
disassembly/literal evidence. Invokes no device code.
"""
import struct
import sys
from pathlib import Path
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_THUMB

sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify_firmware_compat as compat

GROUPS = {
    'rng': (),
    'sched': (
        0x801af710, 0x801af998, 0x801b0130, 0x801b01c4, 0x801b02a5,
        0x801b06f1, 0x801b0938, 0x80688eb0, 0x80688e84,
    ),
    'mem': (
        0x8028a005, 0x8028a0fc, 0x8028a471, 0x8028a1b5, 0x80566805,
        0x8029578b, 0x80643565, 0x805698fd, 0x802013f5,
    ),
    'taskapi': (
        0x801af945, 0x801afda8, 0x8028a985, 0x80289e19,
        0x801b0141, 0x801b0231, 0x801afc9c, 0x801b039c,
    ),
}

CONSTANTS = (0x480a0000, 0x480a0004, 0x81135f18, 0x81120800)


def image_from_iso(path):
    iso = path.read_bytes()
    gcd = compat.iso_member(iso, 'Garmin/gupdate.gcd')
    image = compat.garmin_image(gcd)
    if compat.sha(image) != compat.GARMIN407_SHA256:
        raise SystemExit('Garmin 4.07 image hash mismatch')
    return image


def show_code(image, addr, limit=60):
    base = compat.GARMIN_BASE
    target = addr & ~1
    off = target - base
    if off < 0 or off + 16 > len(image):
        print('CODE 0x%x OUTSIDE' % addr)
        return
    thumb = bool(addr & 1)
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB if thumb else CS_MODE_ARM)
    print('CODE 0x%x mode=%s' % (addr, 'thumb' if thumb else 'arm'))
    count = 0
    for ins in md.disasm(image[off:off + limit * 4], target):
        print('  %08x %s %s' % (ins.address, ins.mnemonic, ins.op_str))
        count += 1
        if count >= limit or (ins.mnemonic == 'bx' and ins.op_str == 'lr'):
            break


def main(argv):
    if len(argv) != 3 or argv[2] not in GROUPS:
        print('usage: inspect_firmware.py <stock.iso> <%s>' % ','.join(GROUPS),
              file=sys.stderr)
        return 2
    image = image_from_iso(Path(argv[1]))
    group = argv[2]
    for value in CONSTANTS:
        needle = struct.pack('<I', value)
        found = []
        pos = 0
        while True:
            pos = image.find(needle, pos)
            if pos < 0:
                break
            found.append(compat.GARMIN_BASE + pos)
            pos += 1
        print('LITERAL 0x%08x count=%d at=%s' % (
            value, len(found), ','.join(hex(x) for x in found[:16])))
    if group == 'rng':
        return 0
    for addr in GROUPS[group]:
        show_code(image, addr)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

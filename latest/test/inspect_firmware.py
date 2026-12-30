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
        0x801af710, 0x801af998, 0x801b0130, 0x801b0938, 0x80688eb0,
        0x80688e84,
    ),
    'mem': (
        0x8028a005, 0x8028a0fc, 0x8028a471, 0x8028a1b5, 0x80566805,
        0x8029578b, 0x80643565, 0x805698fd, 0x802013f5,
    ),
    'taskapi': (
        0x801af945, 0x801afda8, 0x8028a985, 0x80289e19,
        0x801b0141, 0x801b0231, 0x801afc9c, 0x801b039c,
    ),
    'rngsite': (),
    'rngbytes': (),
    'taskdesc': (0x801af728,),
}

ARM_ADDRESSES = {0x801b0938, 0x801af728}
SITE = 0x808a48d6

CONSTANTS = (0x480a0000, 0x480a0004, 0x81135f18, 0x81120800)


def image_from_iso(path):
    iso = path.read_bytes()
    gcd = compat.iso_member(iso, 'Garmin/gupdate.gcd')
    image = compat.garmin_image(gcd)
    if compat.sha(image) != compat.GARMIN407_SHA256:
        raise SystemExit('Garmin 4.07 image hash mismatch')
    return image


def show_code(image, addr, limit=70, thumb=None):
    base = compat.GARMIN_BASE
    target = addr & ~1
    off = target - base
    if off < 0 or off + 16 > len(image):
        print('CODE 0x%x OUTSIDE' % addr)
        return
    if thumb is None:
        thumb = addr not in ARM_ADDRESSES
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB if thumb else CS_MODE_ARM)
    print('CODE 0x%x mode=%s' % (addr, 'thumb' if thumb else 'arm'))
    count = 0
    for ins in md.disasm(image[off:off + limit * 4], target):
        print('  %08x %s %s' % (ins.address, ins.mnemonic, ins.op_str))
        count += 1
        if count >= limit or (ins.mnemonic == 'bx' and ins.op_str == 'lr'):
            break


def find_xrefs(image, site):
    base = compat.GARMIN_BASE
    target_site = base + site
    refs = []
    for thumb in (True, False):
        md = Cs(CS_ARCH_ARM, CS_MODE_THUMB if thumb else CS_MODE_ARM)
        step = 2 if thumb else 4
        start_off = max(0, site - 0x500)
        for off in range(start_off + (start_off & 1), site, step):
            ins = next(md.disasm(image[off:off + 4], base + off, count=1), None)
            if ins is None or ins.mnemonic != 'ldr' or '[pc' not in ins.op_str:
                continue
            try:
                imm = int(ins.op_str.split('#')[1].split(']')[0], 0)
            except (IndexError, ValueError):
                continue
            pc = base + off + (4 if thumb else 8)
            if thumb:
                pc &= ~3
            if pc + imm == target_site:
                refs.append((base + off, thumb))
    return refs


def show_function_around(image, addr, thumb, limit=70):
    base = compat.GARMIN_BASE
    off = addr - base
    step = 2 if thumb else 4
    starts = []
    for back in range(0, 0x200, step):
        cand = off - back
        if cand < 0:
            break
        ins = next(Cs(CS_ARCH_ARM, CS_MODE_THUMB if thumb else CS_MODE_ARM).disasm(
            image[cand:cand + 4], base + cand, count=1), None)
        if ins is None:
            continue
        if ins.mnemonic in ('push', 'stmdb', 'sub'):
            starts.append((base + cand, ins.mnemonic + ' ' + ins.op_str))
            if len(starts) >= 3:
                break
    print('XREF 0x%x nearest_prologues=%s' % (addr, starts))
    if starts:
        show_code(image, starts[-1][0], limit, thumb=thumb)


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
    if group == 'rngsite':
        site = SITE - compat.GARMIN_BASE
        refs = find_xrefs(image, site)
        print('SITE 0x%x refs=%s' % (SITE, [(hex(a), t) for a, t in refs]))
        for addr, thumb in refs[:4]:
            show_function_around(image, addr, thumb, 50)
        return 0
    if group == 'rngbytes':
        off = SITE - compat.GARMIN_BASE
        for start in range(off - 0x80, off + 0x80, 16):
            chunk = image[start:start + 16]
            print('HEX %08x %s' % (compat.GARMIN_BASE + start,
                                   ' '.join('%02x' % b for b in chunk)))
        return 0
    if group == 'taskdesc':
        for addr in (0x807418d8, 0x807cdd08, 0x807cdd94):
            off = addr - compat.GARMIN_BASE
            chunk = image[off:off + 48]
            print('DATA 0x%x %s' % (addr, ' '.join('%02x' % b for b in chunk)))
        for addr in GROUPS[group]:
            show_code(image, addr)
        return 0
    for addr in GROUPS[group]:
        show_code(image, addr)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

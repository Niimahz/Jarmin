#!/usr/bin/env python3
"""Verify the linked receiver ELF entry point and production module linkage.

Checks that the ELF entry address is the defined jr_start407 symbol from
usb/start407.c, that every usb/*.c compilation unit is linked into the image,
and that the production receiver/assembly/boardprofile modules are present.
It records that the Garmin 4.07 boot hook is not part of this link and that
jr_start407's four arguments must be supplied by that hook."""
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

REQUIRED_SYMBOLS = (
    'jr_start407',
    'jr_receiver407_start',
    'jr_boardprofile407_start',
    'jr_assembly407_cold_start',
    'jr_provider407_prepare',
    'jr_boot407_cold_start',
    'jr_native407_prepare',
    'jr_install407_init',
    'jr_apple_auth407_init',
    'jr_display_backend407_init',
    'jr_audio_backend407_init',
    'jr_r8_board_init',
)


def defined_symbols(elf):
    result = {}
    for section in elf.iter_sections():
        if section['sh_type'] not in ('SHT_SYMTAB', 'SHT_DYNSYM'):
            continue
        for symbol in section.iter_symbols():
            if symbol.name and symbol['st_shndx'] != 'SHN_UNDEF':
                result[symbol.name] = symbol['st_value']
    return result


def map_object_ranges(map_text):
    ranges = []
    pattern = re.compile(
        r'^\s+\.text[^\s]*\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+(\S+)\s*$')
    for line in map_text.splitlines():
        match = pattern.match(line)
        if not match:
            continue
        start = int(match.group(1), 16)
        size = int(match.group(2), 16)
        ranges.append((start, start + size, match.group(3)))
    return ranges


def object_for_address(ranges, address):
    for start, end, obj in ranges:
        if start <= address < end:
            return obj
    return None


def main(argv):
    if len(argv) != 3:
        print('usage: verify_entry407.py <receiver elf> <linker map>',
              file=sys.stderr)
        return 2
    elf_path = Path(argv[1])
    map_path = Path(argv[2])
    if not elf_path.is_file() or not map_path.is_file():
        print('missing ELF or map: %s %s' % (elf_path, map_path),
              file=sys.stderr)
        return 1
    map_text = map_path.read_text(encoding='utf-8', errors='replace')
    with elf_path.open('rb') as handle:
        elf = ELFFile(handle)
        entry = elf.header['e_entry']
        symbols = defined_symbols(elf)

    if 'jr_start407' not in symbols:
        raise SystemExit('ELF has no defined jr_start407 entry symbol')
    if entry != symbols['jr_start407']:
        raise SystemExit('ELF entry 0x%x is not jr_start407 at 0x%x' % (
            entry, symbols['jr_start407']))
    missing = [name for name in REQUIRED_SYMBOLS if name not in symbols]
    if missing:
        raise SystemExit('missing production symbols: ' + ', '.join(missing))

    usb_sources = sorted(path.stem for path in Path('usb').glob('*.c'))
    missing_objects = [name + '.o' for name in usb_sources
                       if 'obj/arm/%s.o' % name not in map_text]
    if missing_objects:
        raise SystemExit('usb objects absent from link map: ' +
                         ', '.join(missing_objects))
    if 'integrated-provider.LAB.o' not in map_text:
        raise SystemExit('integrated-provider.LAB.o absent from link map')
    entry_object = object_for_address(map_object_ranges(map_text),
                                      symbols['jr_start407'])
    if entry_object != 'obj/arm/start407.o':
        raise SystemExit('jr_start407 is not in obj/arm/start407.o: %s' %
                         entry_object)

    print('PASS entry407: ELF entry=jr_start407@0x%08x object=%s '
          'usb_objects=%d production_symbols=%d boot_hook_arguments=4 '
          'physical=false' % (
              symbols['jr_start407'], entry_object, len(usb_sources),
              len(REQUIRED_SYMBOLS)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

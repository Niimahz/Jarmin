#!/usr/bin/env python3
"""Print compact ELF evidence for the integrated Garmin 4.07 provider object.

Used to determine the verified provider-side contract (symbols, relocations and
calling shapes) before wiring production boot/RTOS/memory/entropy code. Reads
only the supplied object; invokes no device code.
"""
import sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

TARGETS = (
    'j407_bind_mutex', 'j407_bind_try', 'j407_bind_unlock',
    'j407_bind_clock', 'j407_bind_wait_ticks', 'j407_register_profile',
    'j407_ready', 'j407_scope_install', 'j407_scope_current',
    'j407_platform_attach', 'j407_rng_bind', 'j407_rng_entropy',
    'j407_calibrate_ticks', 'j407_clock_sample', 'jarmin_task_start',
    'jarmin_task_create', 'jarmin_task_stop', 'rhb_prepare_runtime',
    'rhb_install_platform', 'rhb_platform_ready', 'rhb_io_ready',
    'j407_install', 'j407_entropy_read', 'jarmin_usb_open',
    'jr_front_open', 'jr_front_notice', 'jr_front_close',
)

PATTERNS = (
    'j407_', 'jarmin_', 'rhb_', 'jr_boot', 'jr_native', 'jr_provider',
)


def load_relocations(elf):
    by_section = {}
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        symtab = elf.get_section(section['sh_link'])
        entries = {}
        for rel in section.iter_relocations():
            sym = symtab.get_symbol(rel['r_info_sym']) if rel['r_info_sym'] else None
            entries[rel['r_offset']] = (
                sym.name if sym is not None else '',
                rel['r_addend'] if rel.is_RELA() else 0,
                rel['r_info_type'],
            )
        by_section[section.name] = entries
    return by_section


def main(argv):
    if len(argv) != 2:
        print('usage: inspect_provider.py <integrated-provider.LAB.o>',
              file=sys.stderr)
        return 2
    with open(argv[1], 'rb') as handle:
        elf = ELFFile(handle)
        symtab = elf.get_section_by_name('.symtab')
        relocs = load_relocations(elf)
        selected = {}
        undefined = []
        for sym in symtab.iter_symbols():
            if not sym.name:
                continue
            if sym['st_shndx'] == 'SHN_UNDEF':
                if sym.name not in undefined:
                    undefined.append(sym.name)
                continue
            if sym.name in TARGETS or sym.name.startswith(PATTERNS):
                selected[sym.name] = sym
        print('PROVIDER_UNDEFINED', ','.join(sorted(undefined)))
        for name in sorted(selected):
            sym = selected[name]
            print('SYM %s section=%s value=%d size=%d info=%s' % (
                name, sym['st_shndx'], sym['st_value'], sym['st_size'],
                sym['st_info']['type']))
        try:
            from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_THUMB
        except ImportError:
            print('CAPSTONE_UNAVAILABLE')
            return 0
        for name in TARGETS:
            sym = selected.get(name)
            if sym is None or sym['st_shndx'] in ('SHN_ABS', 'SHN_COMMON'):
                continue
            section = elf.get_section(sym['st_shndx'])
            offset = sym['st_value']
            size = sym['st_size'] or 160
            size = min(size, 320)
            data = section.data()[offset:offset + size]
            rels = relocs.get('.rel' + section.name, {})
            thumb = offset & 1
            code = data
            start = offset & ~1 if thumb else offset
            mode = CS_MODE_THUMB if thumb else CS_MODE_ARM
            md = Cs(CS_ARCH_ARM, mode)
            print('CODE %s offset=0x%x size=%d mode=%s relocs=%d' % (
                name, offset, sym['st_size'], 'thumb' if thumb else 'arm',
                len([r for r in rels if offset <= r < offset + size])))
            base = offset & ~1 if thumb else offset
            count = 0
            for ins in md.disasm(code, base):
                rel = rels.get(ins.address)
                extra = ''
                if rel is not None:
                    extra = ' ; reloc %s add=%d type=%d' % (
                        rel[0], rel[1], rel[2])
                print('  %08x %s %s%s' % (ins.address, ins.mnemonic,
                                          ins.op_str, extra))
                count += 1
                if count >= 60 or ins.mnemonic in ('bx',) and ins.op_str == 'lr':
                    break
        return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

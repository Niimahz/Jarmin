#!/usr/bin/env python3
"""Print compact ELF evidence for the integrated Garmin 4.07 provider object.

Usage: inspect_provider.py <integrated-provider.LAB.o> <group>

Groups print targeted symbols, relocations and calling shapes used to wire the
production boot/RTOS/memory/entropy provider. Reads only the supplied object;
invokes no device code.
"""
import sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

GROUPS = {
    'symbols': (),
    'bind1': ('j407_bind_mutex', 'j407_bind_try', 'j407_bind_unlock'),
    'bind2': ('j407_register_profile', 'j407_ready', 'j407_scope_install',
              'j407_scope_current', 'j407_install'),
    'platform': ('j407_platform_attach', 'rhb_install_platform'),
    'runtime': ('rhb_prepare_runtime', 'rhb_runtime_install',
                'rhb_arena_install', 'rhb_io_install'),
    'rng': ('j407_rng_bind', 'j407_rng_entropy', 'j407_calibrate_ticks'),
    'task': ('jarmin_task_start', 'jarmin_task_start_checked',
             'jarmin_task_platform_install', 'jarmin_task_current',
             'jarmin_task_create', 'jarmin_task_wait',
             'jarmin_task_destroy_finished', 'jarmin_task_yield'),
}

PREFIXES = ('jarmin_task', 'j407_rng', 'j407_platform', 'j407_bind',
            'j407_scope', 'rhb_install', 'rhb_prepare', 'rhb_runtime',
            'rhb_io', 'rhb_arena', 'jarmin_alloc', 'jarmin_mem')


def load_relocations(elf):
    by_section = {}
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        symtab = elf.get_section(section['sh_link'])
        entries = []
        for rel in section.iter_relocations():
            sym = symtab.get_symbol(rel['r_info_sym']) if rel['r_info_sym'] else None
            label = ''
            if sym is not None:
                label = sym.name
                if not label and isinstance(sym['st_shndx'], int):
                    label = elf.get_section(sym['st_shndx']).name
            entries.append((rel['r_offset'], label,
                            rel['r_addend'] if rel.is_RELA() else 0,
                            rel['r_info_type']))
        by_section[section.name] = entries
    return by_section


def main(argv):
    if len(argv) != 3 or argv[2] not in GROUPS:
        print('usage: inspect_provider.py <object> <group: %s>' %
              ','.join(GROUPS), file=sys.stderr)
        return 2
    group = argv[2]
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
            selected[sym.name] = sym
        print('PROVIDER_UNDEFINED', ','.join(sorted(undefined)))
        for name in sorted(selected):
            if group != 'symbols' and not (
                    name.startswith(PREFIXES) or
                    name in GROUPS[group]):
                continue
            if group == 'symbols' and not name.startswith(PREFIXES):
                continue
            sym = selected[name]
            print('SYM %s section=%s value=0x%x size=%d info=%s' % (
                name, sym['st_shndx'], sym['st_value'], sym['st_size'],
                sym['st_info']['type']))
        if group == 'symbols':
            return 0
        try:
            from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_THUMB
        except ImportError:
            print('CAPSTONE_UNAVAILABLE')
            return 0
        for name in GROUPS[group]:
            sym = selected.get(name)
            if sym is None or not isinstance(sym['st_shndx'], int):
                continue
            section = elf.get_section(sym['st_shndx'])
            offset = sym['st_value']
            size = sym['st_size'] or 320
            data = section.data()[offset:offset + size]
            rels = [r for r in relocs.get('.rel' + section.name, [])
                    if offset <= r[0] < offset + size]
            relmap = {r[0]: r for r in rels}
            thumb = offset & 1
            base = offset & ~1 if thumb else offset
            md = Cs(CS_ARCH_ARM, CS_MODE_THUMB if thumb else CS_MODE_ARM)
            print('CODE %s offset=0x%x size=%d mode=%s relocs=%d' % (
                name, offset, sym['st_size'], 'thumb' if thumb else 'arm',
                len(rels)))
            for r in rels:
                print('  RELOC +0x%x %s add=%d type=%d' % (
                    r[0] - offset, r[1], r[2], r[3]))
            count = 0
            for ins in md.disasm(data, base):
                rel = relmap.get(ins.address)
                extra = ''
                if rel is not None:
                    extra = ' ; reloc %s add=%d type=%d' % (
                        rel[1], rel[2], rel[3])
                print('  %x %s %s%s' % (ins.address, ins.mnemonic,
                                        ins.op_str, extra))
                count += 1
                if count >= 100:
                    break
        return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

#!/usr/bin/env python3
"""Print compact ELF evidence for the integrated Garmin 4.07 provider object.

Usage: inspect_provider.py <integrated-provider.LAB.o> <group>

Groups print targeted symbols, relocations and calling shapes used to wire the
production boot/RTOS/memory/entropy provider. Reads only the supplied object;
invokes no device code.
"""
import struct
import sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

GROUPS = {
    'symbols': (),
    'bind1': ('j407_bind_mutex', 'j407_bind_try', 'j407_bind_unlock'),
    'bind2': ('j407_register_profile', 'j407_ready', 'j407_scope_install',
              'j407_scope_current', 'j407_install'),
    'bind3': ('j407_bind_mutex', 'j407_bind_try', 'j407_bind_unlock',
              'j407_bind_clock', 'j407_bind_wait_ticks',
              'j407_bind_sem_signal'),
    'profile': ('j407_register_profile',),
    'api1': ('rhb_thread_create', 'rhb_thread_join', 'rhb_mutex_create',
             'rhb_mutex_destroy', 'rhb_mutex_lock', 'rhb_mutex_trylock',
             'rhb_mutex_unlock'),
    'api2': ('rhb_cv_create', 'rhb_cv_destroy', 'rhb_cv_wait',
             'rhb_cv_notify', 'rhb_monotonic_ms', 'rhb_sleep_ms',
             'rhb_platform_sleep_millis', 'rhb_libc_threading_ready'),
    'scope': ('j407_scope_install', 'j407_scope_current', 'j407_scope_start',
              'j407_scope_join', 'j407_scope_install_existing'),
    'platform': ('j407_platform_attach', 'rhb_install_platform',
                 'qualified', 'read32', 'delay'),
    'runtime': ('rhb_prepare_runtime', 'rhb_runtime_install',
                'rhb_arena_install', 'rhb_io_install'),
    'io': ('rhb_io_open', 'rhb_io_close', 'rhb_io_read', 'rhb_io_write',
           'rhb_io_seek', 'rhb_io_stat', 'rhb_io_fstat', 'rhb_io_isatty',
           'rhb_io_time'),
    'rng': ('j407_rng_bind', 'j407_rng_entropy', 'j407_calibrate_ticks'),
    'task': ('jarmin_task_start', 'jarmin_task_start_checked',
             'jarmin_task_join', 'run'),
    'ops': ('j407_bind_mutex', 'ops', 'j407_abi_init', 'j407_abi_try',
            'j407_abi_unlock', 'j407_abi_wait', 'j407_native_zero'),
    'newlib': ('_exit', '__cxa_pure_virtual', '_kill', '_getpid', 'getuid',
               'geteuid', 'getgid', 'getegid', '_link', '_unlink', 'truncate',
               '_fini', '__getreent'),
    'clock': ('j407_clock_enabled', 'j407_clock_sample', 'j407_time_update',
              'j407_timed', 'j407_self', 'j407_calibrate_ticks'),
    'clock2': ('j407_clock_enabled', 'j407_clock_sample'),
    'timeupdate': ('j407_time_update',),
    'scopestart': ('j407_scope_start',),
    'bootvalid': ('rhb_boot_inputs_valid',),
}

REFS = {
    'platform': ('.bss.backend', None),
    'runtime': ('.bss', (0xe014, 0xe048)),
    'arena': ('.bss', (0x30, 0x3c)),
    'io': ('.bss', (0, 0x30)),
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
        target_section = elf.get_section(section['sh_info'])
        target_data = target_section.data() if target_section else b''
        entries = []
        for rel in section.iter_relocations():
            sym = symtab.get_symbol(rel['r_info_sym']) if rel['r_info_sym'] else None
            label = ''
            if sym is not None:
                label = sym.name
                if not label and isinstance(sym['st_shndx'], int):
                    label = elf.get_section(sym['st_shndx']).name
            addend = rel['r_addend'] if rel.is_RELA() else 0
            offset = rel['r_offset']
            inline = 0
            if offset + 4 <= len(target_data):
                inline = struct.unpack_from('<I', target_data, offset)[0]
            if not rel.is_RELA() and rel['r_info_type'] in (2, 21):
                addend = inline
            entries.append((offset, label, addend, rel['r_info_type'], inline))
        by_section[section.name] = entries
    return by_section


def print_refs(elf, name):
    label, bounds = REFS[name]
    symtab = elf.get_section_by_name('.symtab')
    functions = {}
    for sym in symtab.iter_symbols():
        if not sym.name or not isinstance(sym['st_shndx'], int):
            continue
        functions.setdefault(sym['st_shndx'], []).append(
            (sym['st_value'] & ~1, sym['st_size'], sym.name))
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        target_index = section['sh_info']
        target = elf.get_section(target_index)
        if target is None:
            continue
        target_data = target.data()
        for rel in section.iter_relocations():
            sym = symtab.get_symbol(rel['r_info_sym']) if rel['r_info_sym'] else None
            if sym is None:
                continue
            label_name = sym.name or elf.get_section(sym['st_shndx']).name
            if label_name != label:
                continue
            addend = rel['r_addend'] if rel.is_RELA() else 0
            if not rel.is_RELA() and rel['r_offset'] + 4 <= len(target_data):
                addend = struct.unpack_from('<I', target_data,
                                            rel['r_offset'])[0]
            if bounds is not None and not (bounds[0] <= addend < bounds[1]):
                continue
            owner = '?'
            for start, size, func in functions.get(target_index, ()):
                if start <= rel['r_offset'] < start + max(size, 4):
                    owner = func
                    break
            print('REF group=%s owner=%s offset=0x%x target=%s add=0x%x' % (
                name, owner, rel['r_offset'], label_name, addend))


def main(argv):
    if len(argv) != 3 or (argv[2] not in GROUPS and
                          argv[2] not in ('refs', 'win', 'j407syms')):
        print('usage: inspect_provider.py <object> <group: %s,refs>' %
              ','.join(GROUPS), file=sys.stderr)
        return 2
    group = argv[2]
    with open(argv[1], 'rb') as handle:
        elf = ELFFile(handle)
        if group == 'refs':
            for name in REFS:
                print_refs(elf, name)
            return 0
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
        if group == 'j407syms':
            for name in sorted(selected):
                if name.startswith(('j407_', 'jarmin_task')):
                    sym = selected[name]
                    print('SYM %s section=%s value=0x%x size=%d info=%s' % (
                        name, sym['st_shndx'], sym['st_value'],
                        sym['st_size'], sym['st_info']['type']))
            return 0
        if group == 'win':
            for sym in sorted(selected.values(),
                              key=lambda s: s['st_value']):
                if not isinstance(sym['st_shndx'], int):
                    continue
                v = sym['st_value'] & ~1
                if (0x1f2050 <= v < 0x1f2400 or
                        0x1f1a00 <= v < 0x1f1c40):
                    print('WIN %s value=0x%x size=%d sec=%s' % (
                        sym.name, sym['st_value'], sym['st_size'],
                        sym['st_shndx']))
            text = elf.get_section_by_name('.text')
            if text is not None:
                data = text.data()
                for start, length in ((0x1f11e0, 0x90),
                                      (0x1f12e0, 0x190),
                                      (0x1f1d40, 0x50),
                                      (0x1f2080, 0x1a0)):
                    print('HEX 0x%x' % start)
                    for off in range(start, start + length, 16):
                        chunk = data[off:off + 16]
                        print('  %06x %s' % (
                            off, ' '.join('%02x' % b for b in chunk)))
            return 0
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
            raw_size = sym['st_size'] or 320
            thumb = offset & 1
            base = offset & ~1 if thumb else offset
            size = raw_size + (1 if thumb else 0)
            full = section.data()
            data = full[base:base + size]
            rels = [r for r in relocs.get('.rel' + section.name, [])
                    if base <= r[0] < base + size]
            relmap = {r[0]: r for r in rels}
            md = Cs(CS_ARCH_ARM, CS_MODE_THUMB if thumb else CS_MODE_ARM)
            print('CODE %s offset=0x%x size=%d mode=%s relocs=%d' % (
                name, offset, sym['st_size'], 'thumb' if thumb else 'arm',
                len(rels)))
            for r in rels:
                print('  RELOC +0x%x %s add=0x%x type=%d inline=0x%x' % (
                    r[0] - base, r[1], r[2], r[3], r[4]))
            count = 0
            for ins in md.disasm(data, base):
                rel = relmap.get(ins.address)
                extra = ''
                if rel is not None:
                    extra = ' ; reloc %s add=0x%x type=%d' % (
                        rel[1], rel[2], rel[3])
                print('  %x %s %s%s' % (ins.address, ins.mnemonic,
                                        ins.op_str, extra))
                count += 1
                if count >= 180:
                    break
        return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

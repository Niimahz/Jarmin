#!/usr/bin/env python3
"""Verify Garmin 4.07 fixed addresses and firmware identities against the
private stock/firmware inputs. Emits JSON evidence; invokes no device code."""
import hashlib
import json
import struct
import sys
import zipfile
from pathlib import Path

STOCK_SHA256 = 'b3c45d0b3b52cf328865aafa9e16ef026477b9a048073405ac5e2f7926222c2c'
GARMIN407_SHA256 = 'c126d6f145a8ecf04a1784ab4b81429edfc3a41d5ae5bfacbfced1bb1d301c77'
GARMIN_BASE = 0x80100000


def sha(data):
    return hashlib.sha256(data).hexdigest()


def iso_member(iso, name):
    marker = name.split('/')[-1].encode('utf-16be')
    if marker not in iso[:150000]:
        marker = name.split('/')[-1].upper().encode('utf-16be')
    pos = iso.index(marker) - 33
    if iso[pos + 32] != len(marker):
        raise ValueError('ISO directory entry mismatch for ' + name)
    start = struct.unpack_from('<I', iso, pos + 2)[0] * 2048
    size = struct.unpack_from('<I', iso, pos + 10)[0]
    return iso[start:start + size]


def gcd_profile(data):
    pos = 8
    while pos + 4 <= len(data):
        key, length = struct.unpack_from('<HH', data, pos)
        pos += 4
        if key == 7 and length == 12:
            sub = struct.unpack_from('<H', data, pos + 2)[0]
            if sub == 0x2bd:
                return struct.unpack_from('<HH', data, pos + 8)
        pos += length
    raise ValueError('Garmin profile tag missing')


def garmin_image(gcd):
    pos = 8
    image = bytearray()
    while pos + 4 <= len(gcd):
        key, length = struct.unpack_from('<HH', gcd, pos)
        pos += 4
        if key == 701:
            image.extend(gcd[pos:pos + length])
        pos += length
    return bytes(image)


def literal_count(blob, value, endian):
    needle = struct.pack(endian + 'I', value)
    count = 0
    start = 0
    while True:
        found = blob.find(needle, start)
        if found < 0:
            return count
        count += 1
        start = found + 1


ARM_FUNCTIONS = [
    ('0x801b02a5', 'mutex take/wait'),
    ('0x8028a005', 'semaphore init'),
    ('0x8028a985', 'semaphore take'),
    ('0x80289e19', 'semaphore close'),
    ('0x801b06f1', 'tick clock getter (lab helper)'),
    ('0x801b0938', 'tick advance (lab helper)'),
    ('0x801af945', 'dispatch (lab helper)'),
    ('0x801afda8', 'task signal (lab helper)'),
    ('0x801b0231', 'mutex acquire'),
    ('0x801b0141', 'mutex release'),
    ('0x8029578b', 'queue push'),
    ('0x80643565', 'event notify'),
    ('0x805698fd', 'port forward'),
    ('0x80566805', 'buffer allocate'),
    ('0x8028a471', 'buffer unmap'),
    ('0x8028a1b5', 'buffer discard'),
    ('0x802013f5', 'TX task signal'),
]

ARM_DATA = [
    ('0x81b9307c', 'RX ring queue'),
    ('0x81b930b4', 'RX ring storage'),
    ('0x81b93098', 'TX ring queue'),
    ('0x81b931b4', 'TX ring storage'),
    ('0x81b932cc', 'TX ring lock'),
    ('0x81b94b40', 'USB task handle'),
    ('0x81b94afc', 'USB task frame'),
    ('0x807cdd58', 'USB task reference'),
    ('0x80569cc0', 'RX lock object field 4 (rodata pointer)'),
    ('0x80569cd4', 'TX lock object field 4 (rodata pointer)'),
    ('0x811110a8', 'TX state guard'),
    ('0x81179ad8', 'TX state value'),
    ('0x811110a5', 'TX busy guard'),
    ('0x8111106d', 'TX guard'),
    ('0x81120802', 'USB task flag'),
]

LAB_FIXTURE_ADDRESSES = [
    '0x23012000', '0x23012100', '0x23012200', '0x23012300',
    '0x81135f18', '0x81135f28',
]

CPU0_ADDRESSES = [
    ('0x1c096c40', 'manager table row base 0'),
    ('0x1c096ec4', 'manager table row base 1'),
    ('0x1c097148', 'manager table row base 2'),
    ('0x3809954c', 'device availability table'),
    ('0x38099bdc', 'completed request table'),
]


def decode_one(code, addr, arch, mode):
    try:
        from capstone import Cs
        md = Cs(arch, mode)
        ins = next(md.disasm(code, addr, count=1), None)
        return (ins.mnemonic + ' ' + ins.op_str).strip() if ins else ''
    except ImportError:
        return 'capstone unavailable'


def thumb_check(image, addr, image511):
    target = addr & ~1
    offset = target - GARMIN_BASE
    if offset < 0 or offset + 16 > len(image):
        return {'in_image': False}
    code = image[offset:offset + 16]
    result = {
        'in_image': True,
        'entry_thumb_bit': bool(addr & 1),
        'bytes': code[:8].hex(),
    }
    try:
        from capstone import CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_THUMB
        if addr & 1:
            result['insn'] = decode_one(code[:8], target, CS_ARCH_ARM,
                                        CS_MODE_THUMB)
            result['mode'] = 'thumb'
        else:
            result['insn'] = decode_one(code[:8], target, CS_ARCH_ARM,
                                        CS_MODE_ARM)
            result['mode'] = 'arm'
    except ImportError:
        result['insn'] = 'capstone unavailable'
    result['in_511_image'] = (0 <= offset + 16 <= len(image511))
    if result['in_511_image']:
        result['same_bytes_511'] = image511[offset:offset + 16] == code
    result['snippet_in_511'] = image511.find(code)
    return result


def elf_summary(path):
    result = {'size': path.stat().st_size, 'sha256': sha(path.read_bytes())}
    try:
        from elftools.elf.elffile import ELFFile
        with path.open('rb') as handle:
            elf = ELFFile(handle)
            result['class'] = elf.elfclass
            result['little_endian'] = elf.little_endian
            result['machine'] = elf.header['e_machine']
            result['type'] = elf.header['e_type']
            sections = []
            for section in elf.iter_sections():
                if section.name in ('.text', '.data', '.bss', '.rodata',
                                    '.ARM.exidx'):
                    sections.append({'name': section.name,
                                     'size': section['sh_size']})
            result['sections'] = sections
            defined = []
            undefined = []
            for section in elf.iter_sections():
                if section['sh_type'] not in ('SHT_SYMTAB', 'SHT_DYNSYM'):
                    continue
                for sym in section.iter_symbols():
                    if not sym.name:
                        continue
                    bind = sym['st_info']['bind']
                    if sym['st_shndx'] == 'SHN_UNDEF':
                        if sym.name not in undefined:
                            undefined.append(sym.name)
                    elif bind in ('STB_GLOBAL', 'STB_WEAK'):
                        if sym.name not in defined:
                            defined.append(sym.name)
            selected = sorted(name for name in defined
                              if name.startswith(('j407_', 'rhb_', 'jr_',
                                                  'jarmin_', '__getreent')))
            hardware = sorted(name for name in defined
                              if any(token in name.lower() for token in (
                                  'usb', 'r8', 'lcd', 'display', 'touch',
                                  'pcm', 'dac', 'i2s', 'mic', 'ncm', 'mdns',
                                  'thermal', 'button', 'volume', 'bluetooth',
                                  'camera', 'carplay', 'hardware')))
            result['selected_defined_symbols'] = selected
            result['hardware_symbols'] = hardware
            result['undefined_symbols'] = sorted(undefined)
            result['defined_count'] = len(defined)
            result['undefined_count'] = len(undefined)
    except ImportError:
        result['error'] = 'pyelftools unavailable'
    return result


def main(argv):
    if len(argv) != 4:
        print('usage: verify_firmware_compat.py <stock.iso> <firmware.zip> '
              '<integrated-provider.LAB.o>', file=sys.stderr)
        return 2
    iso_path = Path(argv[1])
    firmware_path = Path(argv[2])
    provider_path = Path(argv[3])
    refs = json.loads(Path('reference-hashes.json').read_text())

    iso = iso_path.read_bytes()
    if sha(iso) != STOCK_SHA256:
        raise SystemExit('stock.iso hash mismatch')
    stock_cpu0 = iso_member(iso, 'MAIN_APL_CPU0.mbi')
    stock_gcd = iso_member(iso, 'Garmin/gupdate.gcd')
    with zipfile.ZipFile(firmware_path) as archive:
        newer_cpu0 = archive.read('MAIN_APL_CPU0.mbi')
        newer_gcd = archive.read('Garmin/gupdate.gcd')

    checks = []
    for label, cpu0, gcd in (
            ('50.00.07', stock_cpu0, stock_gcd),
            ('50.01.01', newer_cpu0, newer_gcd)):
        cpu_hash = sha(cpu0)
        gcd_hash = sha(gcd)
        profile = gcd_profile(gcd)
        expected_cpu = refs['MAIN_APL_CPU0.mbi'][label]
        expected_gcd = refs['Garmin/gupdate.gcd'][label]
        checks.append({
            'release': label,
            'cpu0_sha256': cpu_hash,
            'cpu0_hash_matches_reference': cpu_hash == expected_cpu,
            'garmin_gcd_sha256': gcd_hash,
            'garmin_gcd_hash_matches_reference': gcd_hash == expected_gcd,
            'hardware_and_version': list(profile),
        })
        if cpu_hash != expected_cpu or gcd_hash != expected_gcd:
            raise SystemExit('reference hash mismatch for ' + label)

    if gcd_profile(stock_gcd) != (1420, 407) or \
            gcd_profile(newer_gcd) != (1420, 511):
        raise SystemExit('unexpected HWID/version profile')

    garmin407 = garmin_image(stock_gcd)
    garmin511 = garmin_image(newer_gcd)
    if sha(garmin407) != GARMIN407_SHA256:
        raise SystemExit('Garmin 4.07 image hash mismatch')

    functions = []
    for text, role in ARM_FUNCTIONS:
        addr = int(text, 16)
        functions.append({
            'address': text,
            'role': role,
            'garmin407': thumb_check(garmin407, addr, garmin511),
            'literal_count_407': literal_count(garmin407, addr, '<'),
            'literal_count_511': literal_count(garmin511, addr, '<'),
        })

    data = []
    for text, role in ARM_DATA:
        addr = int(text, 16)
        data.append({
            'address': text,
            'role': role,
            'in_407_image': GARMIN_BASE <= addr < GARMIN_BASE + len(garmin407),
            'literal_count_407': literal_count(garmin407, addr, '<'),
            'literal_count_511': literal_count(garmin511, addr, '<'),
        })

    cpu0 = []
    for text, role in CPU0_ADDRESSES:
        addr = int(text, 16)
        cpu0.append({
            'address': text,
            'role': role,
            'literal_count_5007_be': literal_count(stock_cpu0, addr, '>'),
            'literal_count_5007_le': literal_count(stock_cpu0, addr, '<'),
            'literal_count_5101_be': literal_count(newer_cpu0, addr, '>'),
            'literal_count_5101_le': literal_count(newer_cpu0, addr, '<'),
        })

    fixtures = []
    for text in LAB_FIXTURE_ADDRESSES:
        addr = int(text, 16)
        fixtures.append({
            'address': text,
            'garmin407_literal': literal_count(garmin407, addr, '<'),
            'garmin511_literal': literal_count(garmin511, addr, '<'),
        })

    result = {
        'inputs': {
            'stock_is': checks[0],
            'firmware_zip': checks[1],
            'stock_iso_sha256': sha(iso),
            'stock_iso_matches_expected': True,
            'garmin407_image_sha256': sha(garmin407),
            'garmin407_image_size': len(garmin407),
            'garmin511_image_sha256': sha(garmin511),
            'garmin511_image_size': len(garmin511),
            'garmin407_magic_0ed1a247_count': literal_count(
                garmin407, 0x0ed1a247, '<'),
            'garmin511_magic_0ed1a247_count': literal_count(
                garmin511, 0x0ed1a247, '<'),
        },
        'arm_function_addresses': functions,
        'arm_data_addresses': data,
        'cpu0_addresses': cpu0,
        'lab_fixture_addresses': fixtures,
        'integrated_provider': elf_summary(provider_path),
    }
    print('COMPAT_REPORT_BEGIN')
    inp = result['inputs']
    print('INPUT stock_iso=%s' % inp['stock_iso_sha256'])
    for key in ('stock_is', 'firmware_zip'):
        row = inp[key]
        print('INPUT %s release=%s cpu0=%s cpu0_ok=%s gcd=%s gcd_ok=%s hw_ver=%s' % (
            key, row['release'], row['cpu0_sha256'],
            row['cpu0_hash_matches_reference'],
            row['garmin_gcd_sha256'],
            row['garmin_gcd_hash_matches_reference'],
            tuple(row['hardware_and_version'])))
    print('INPUT garmin407_image=%s size=%d magic_count=%d' % (
        inp['garmin407_image_sha256'], inp['garmin407_image_size'],
        inp['garmin407_magic_0ed1a247_count']))
    print('INPUT garmin511_image=%s size=%d magic_count=%d' % (
        inp['garmin511_image_sha256'], inp['garmin511_image_size'],
        inp['garmin511_magic_0ed1a247_count']))
    for row in functions:
        g = row['garmin407']
        print('FUNC %s in_image=%s in511=%s same511=%s snippet511=%s lit407=%d lit511=%d mode=%s bytes=%s insn=%r role=%r' % (
            row['address'], g.get('in_image'), g.get('in_511_image'),
            g.get('same_bytes_511'), g.get('snippet_in_511'),
            row['literal_count_407'], row['literal_count_511'],
            g.get('mode', ''), g.get('bytes', ''), g.get('insn', ''),
            row['role']))
    for row in data:
        print('DATA %s in_image=%s lit407=%d lit511=%d role=%r' % (
            row['address'], row['in_407_image'],
            row['literal_count_407'], row['literal_count_511'], row['role']))
    for row in cpu0:
        print('CPU0 %s be5007=%d le5007=%d be5101=%d le5101=%d role=%r' % (
            row['address'], row['literal_count_5007_be'],
            row['literal_count_5007_le'], row['literal_count_5101_be'],
            row['literal_count_5101_le'], row['role']))
    for row in fixtures:
        print('LAB %s lit407=%d lit511=%d' % (
            row['address'], row['garmin407_literal'],
            row['garmin511_literal']))
    prov = result['integrated_provider']
    print('PROVIDER size=%s sha=%s class=%s endian=%s machine=%s type=%s defined=%s undefined=%s' % (
        prov.get('size'), prov.get('sha256'), prov.get('class'),
        prov.get('little_endian'), prov.get('machine'), prov.get('type'),
        prov.get('defined_count'), prov.get('undefined_count')))
    print('PROVIDER sections=%s' % (prov.get('sections'),))
    print('PROVIDER selected=%s' % (','.join(prov.get('selected_defined_symbols', [])),))
    print('PROVIDER hardware_symbols=%s' % (','.join(prov.get('hardware_symbols', [])),))
    print('PROVIDER undefined_symbols=%s' % (','.join(prov.get('undefined_symbols', [])),))
    print('COMPAT_REPORT_END')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

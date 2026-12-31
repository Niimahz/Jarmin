#!/usr/bin/env python3
"""Build recovery-first Jarmin install packages for Garmin 4.07 (50.00.07).
The active target is exclusively 50.00.07 / Garmin 4.07; 50.01.01 metadata is
kept only for historical compatibility checks and is not selected by default.

Packages contain a flat Jarmin ELF image, full stock CPU0/GCD restore blobs,
hardware/version compatibility IDs and CRC32 checks matching usb/install407.c.
No flash is written by this tool; it only produces package and manifest files.
"""
import hashlib
import json
import struct
import sys
import zipfile
import zlib
from pathlib import Path

HEADER_SIZE = 128
MAGIC = 0x314D524A
FLAGS = 7
STOCK_SHA256 = 'b3c45d0b3b52cf328865aafa9e16ef026477b9a048073405ac5e2f7926222c2c'
GARMIN407_SHA256 = 'c126d6f145a8ecf04a1784ab4b81429edfc3a41d5ae5bfacbfced1bb1d301c77'
GARMIN_BASE = 0x80100000

RELEASES = {
    '50.00.07': {
        'garmin_version': 407,
        'radio_release': 500007,
        'hwid': 1420,
        'source': 'stock_iso',
        'garmin_label': '4.07',
    },
    '50.01.01': {
        'garmin_version': 511,
        'radio_release': 500101,
        'hwid': 1420,
        'source': 'firmware_zip',
        'garmin_label': '5.11',
    },
}
TARGET_RELEASE = '50.00.07'


def crc32(data):
    return zlib.crc32(data) & 0xffffffff


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def align4(value):
    return (value + 3) & ~3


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


def parse_elf32_flat(data):
    """Return {payload, load_address, entry, size} for an ELF32 LE ARM
    executable with PT_LOAD segments flattened into a byte image."""
    if len(data) < 52 or data[:4] != b'\x7fELF' or data[4] != 1 or data[5] != 1:
        raise ValueError('not a 32-bit little-endian ELF')
    e_type, e_machine = struct.unpack_from('<HH', data, 16)
    if e_type != 2 or e_machine != 40:
        raise ValueError('not an ARM ET_EXEC ELF')
    entry, phoff = struct.unpack_from('<II', data, 24)
    shoff = struct.unpack_from('<I', data, 32)[0]
    phentsize, phnum = struct.unpack_from('<HH', data, 42)
    shentsize, shnum = struct.unpack_from('<HH', data, 46)
    if phentsize != 32 or not phnum or phoff + phentsize * phnum > len(data):
        raise ValueError('invalid program header table')
    segments = []
    base = None
    end = 0
    for index in range(phnum):
        off = phoff + index * phentsize
        p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz = \
            struct.unpack_from('<IIIIII', data, off)
        if p_type != 1 or not p_memsz:
            continue
        if p_filesz > p_memsz or p_offset + p_filesz > len(data):
            raise ValueError('invalid PT_LOAD segment')
        address = p_paddr or p_vaddr
        if address + p_memsz > 0xffffffff:
            raise ValueError('PT_LOAD address overflow')
        if base is None or address < base:
            base = address
        if address + p_memsz > end:
            end = address + p_memsz
        segments.append((address, p_offset, p_filesz, p_memsz))
    if base is None:
        raise ValueError('ELF has no PT_LOAD segment')
    if base == 0:
        # GNU ld page-aligns the first PT_LOAD to file offset 0 and virtual
        # address 0 when the linked sections start at a nonzero address, so
        # the ELF headers and padding occupy the start of the segment. Use the
        # lowest allocated section as the actual image load address.
        section_base = None
        if (shoff and shnum and shentsize == 40 and
                shoff + shentsize * shnum <= len(data)):
            for index in range(shnum):
                off = shoff + index * shentsize
                sh_flags = struct.unpack_from('<I', data, off + 8)[0]
                sh_addr = struct.unpack_from('<I', data, off + 12)[0]
                sh_size = struct.unpack_from('<I', data, off + 20)[0]
                if not (sh_flags & 0x2) or not sh_size or not sh_addr:
                    continue
                if section_base is None or sh_addr < section_base:
                    section_base = sh_addr
        if section_base is not None:
            base = section_base
    if not base:
        raise ValueError('PT_LOAD has no load address')
    if base >= end:
        raise ValueError('ELF has no loadable image')
    size = end - base
    if size > 64 * 1024 * 1024:
        raise ValueError('ELF flat image too large')
    if not (base <= entry < end):
        raise ValueError('ELF entry outside loaded image')
    image = bytearray(size)
    for address, p_offset, p_filesz, p_memsz in segments:
        seg_end = address + p_memsz
        if seg_end <= base or address >= end:
            continue
        seg_start = address if address > base else base
        if seg_end > end:
            seg_end = end
        delta = seg_start - address
        if delta >= p_filesz:
            continue
        copy_len = seg_end - seg_start
        available = p_filesz - delta
        if copy_len > available:
            copy_len = available
        start = seg_start - base
        image[start:start + copy_len] = \
            data[p_offset + delta:p_offset + delta + copy_len]
    return {
        'payload': bytes(image),
        'load_address': base,
        'entry': entry,
        'size': size,
    }


def make_header(release, jarmin, cpu0, gcd, jarmin_offset, cpu0_offset,
                gcd_offset, package_size):
    info = RELEASES[release]
    header = bytearray(HEADER_SIZE)
    struct.pack_into('<I', header, 0, MAGIC)
    struct.pack_into('<H', header, 4, 1)
    struct.pack_into('<H', header, 6, HEADER_SIZE)
    struct.pack_into('<I', header, 8, info['hwid'])
    struct.pack_into('<I', header, 12, info['garmin_version'])
    struct.pack_into('<I', header, 16, info['radio_release'])
    struct.pack_into('<I', header, 20, FLAGS)
    struct.pack_into('<I', header, 24, jarmin['load_address'])
    struct.pack_into('<I', header, 28, jarmin['entry'])
    struct.pack_into('<I', header, 32, len(jarmin['payload']))
    struct.pack_into('<I', header, 36, crc32(jarmin['payload']))
    struct.pack_into('<I', header, 40, jarmin_offset)
    struct.pack_into('<I', header, 44, len(cpu0))
    struct.pack_into('<I', header, 48, crc32(cpu0))
    struct.pack_into('<I', header, 52, cpu0_offset)
    struct.pack_into('<I', header, 56, len(gcd))
    struct.pack_into('<I', header, 60, crc32(gcd))
    struct.pack_into('<I', header, 64, gcd_offset)
    struct.pack_into('<I', header, 68, package_size)
    struct.pack_into('<I', header, 72, 0)
    struct.pack_into('<I', header, 72, crc32(header))
    return bytes(header)


def build_package(release, jarmin, cpu0, gcd):
    """Build one package from a parsed Jarmin image dict and stock blobs."""
    if release not in RELEASES:
        raise ValueError('unknown release ' + release)
    if not isinstance(jarmin, dict) or 'payload' not in jarmin:
        raise ValueError('invalid Jarmin image')
    if not jarmin.get('load_address') or not jarmin.get('entry'):
        raise ValueError('invalid Jarmin load address/entry')
    if not isinstance(cpu0, (bytes, bytearray)) or not cpu0:
        raise ValueError('missing stock CPU0 blob')
    if not isinstance(gcd, (bytes, bytearray)) or not gcd:
        raise ValueError('missing stock Garmin GCD blob')
    jarmin_offset = HEADER_SIZE
    cpu0_offset = align4(jarmin_offset + len(jarmin['payload']))
    gcd_offset = align4(cpu0_offset + len(cpu0))
    package_size = gcd_offset + len(gcd)
    header = make_header(release, jarmin, bytes(cpu0), bytes(gcd),
                         jarmin_offset, cpu0_offset, gcd_offset,
                         package_size)
    package = bytearray(package_size)
    package[:HEADER_SIZE] = header
    package[jarmin_offset:jarmin_offset + len(jarmin['payload'])] = \
        jarmin['payload']
    package[cpu0_offset:cpu0_offset + len(cpu0)] = cpu0
    package[gcd_offset:gcd_offset + len(gcd)] = gcd
    info = RELEASES[release]
    manifest = {
        'format': 'jarmin-install-package-v1',
        'release': release,
        'hwid': info['hwid'],
        'garmin_version': info['garmin_version'],
        'garmin_label': info['garmin_label'],
        'radio_release': info['radio_release'],
        'package_size': package_size,
        'package_crc32': crc32(package),
        'package_sha256': sha256(package),
        'header_crc32': struct.unpack_from('<I', header, 72)[0],
        'jarmin': {
            'offset': jarmin_offset,
            'size': len(jarmin['payload']),
            'crc32': crc32(jarmin['payload']),
            'sha256': sha256(jarmin['payload']),
            'load_address': jarmin['load_address'],
            'entry': jarmin['entry'],
        },
        'stock_cpu0': {
            'offset': cpu0_offset,
            'size': len(cpu0),
            'crc32': crc32(cpu0),
            'sha256': sha256(cpu0),
        },
        'stock_gcd': {
            'offset': gcd_offset,
            'size': len(gcd),
            'crc32': crc32(gcd),
            'sha256': sha256(gcd),
        },
        'placement': {
            'mode': 'sidecar_jarmin_slot',
            'load_address': jarmin['load_address'],
            'entry': jarmin['entry'],
            'stock_garmin_load_address': GARMIN_BASE,
            'note': ('Jarmin code is written to the provider-supplied sidecar '
                     'slot and loaded at load_address; stock Garmin/CPU0 '
                     'images are not modified during install.'),
        },
        'recovery': {
            'stock_images_untouched_during_install': True,
            'stock_restore_blobs_included': True,
            'boot_record_trial_limit': 3,
            'fallback_slot': 'stock',
            'full_restore': ('select stock boot record first, then rewrite '
                             'verified stock CPU0/GCD blobs from this package'),
        },
    }
    return bytes(package), manifest


def _load_refs(script_path):
    candidates = [
        Path.cwd() / 'reference-hashes.json',
        Path(script_path).resolve().parent.parent / 'reference-hashes.json',
    ]
    for path in candidates:
        if path.exists():
            return json.loads(path.read_text(encoding='utf-8'))
    raise SystemExit('reference-hashes.json not found')


def _extract_release(release, stock_iso, firmware_zip):
    info = RELEASES[release]
    if info['source'] == 'stock_iso':
        iso = Path(stock_iso).read_bytes()
        if sha256(iso) != STOCK_SHA256:
            raise SystemExit('stock.iso hash mismatch')
        cpu0 = iso_member(iso, 'MAIN_APL_CPU0.mbi')
        gcd = iso_member(iso, 'Garmin/gupdate.gcd')
    else:
        with zipfile.ZipFile(firmware_zip) as archive:
            cpu0 = archive.read('MAIN_APL_CPU0.mbi')
            gcd = archive.read('Garmin/gupdate.gcd')
    profile = gcd_profile(gcd)
    if profile != (info['hwid'], info['garmin_version']):
        raise SystemExit('unexpected HWID/Garmin profile for ' + release)
    return cpu0, gcd


def load_stock_inputs(stock_iso, firmware_zip, release, refs=None):
    """Extract and verify the stock CPU0/GCD blobs for one release."""
    if release not in RELEASES:
        raise ValueError('unknown release ' + release)
    refs = refs or _load_refs(__file__)
    cpu0, gcd = _extract_release(release, stock_iso, firmware_zip)
    expected_cpu = refs.get('MAIN_APL_CPU0.mbi', {}).get(release)
    expected_gcd = refs.get('Garmin/gupdate.gcd', {}).get(release)
    if expected_cpu and sha256(cpu0) != expected_cpu:
        raise SystemExit('CPU0 reference hash mismatch for ' + release)
    if expected_gcd and sha256(gcd) != expected_gcd:
        raise SystemExit('GCD reference hash mismatch for ' + release)
    if release == '50.00.07' and \
            sha256(garmin_image(gcd)) != GARMIN407_SHA256:
        raise SystemExit('Garmin 4.07 image hash mismatch')
    return cpu0, gcd


def build_from_inputs(stock_iso, firmware_zip, jarmin_elf, out_dir,
                      releases=None, refs=None):
    stock_iso = Path(stock_iso)
    firmware_zip = Path(firmware_zip)
    jarmin_bytes = Path(jarmin_elf).read_bytes()
    jarmin = parse_elf32_flat(jarmin_bytes)
    refs = refs or _load_refs(__file__)
    selected = list(releases or (TARGET_RELEASE,))
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    results = {}
    for release in selected:
        if release not in RELEASES:
            raise ValueError('unknown release ' + release)
        cpu0, gcd = load_stock_inputs(stock_iso, firmware_zip, release, refs)
        package, manifest = build_package(release, jarmin, cpu0, gcd)
        package_path = out_dir / ('jarmin-install-%s.jrm' % release)
        manifest_path = out_dir / ('jarmin-install-%s.json' % release)
        package_path.write_bytes(package)
        manifest_path.write_text(json.dumps(manifest, indent=2) + '\n',
                                 encoding='utf-8')
        results[release] = {
            'package': str(package_path),
            'manifest': str(manifest_path),
            'data': manifest,
        }
    return results


def main(argv):
    if len(argv) not in (4, 5):
        print('usage: build_install_package.py <stock.iso> <firmware.zip> '
              '<receiver-407-usb.LAB.elf> [out-dir]', file=sys.stderr)
        return 2
    out_dir = argv[4] if len(argv) == 5 else '.'
    results = build_from_inputs(argv[1], argv[2], argv[3], out_dir)
    for release, item in results.items():
        data = item['data']
        print('PACKAGE release=%s hwid=%d garmin=%d radio=%d size=%d '
              'sha256=%s jarmin_load=0x%08x entry=0x%08x' % (
                  release, data['hwid'], data['garmin_version'],
                  data['radio_release'], data['package_size'],
                  data['package_sha256'], data['jarmin']['load_address'],
                  data['jarmin']['entry']))
    print('PASS install packages written to ' + out_dir)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

#!/usr/bin/env python3
import hashlib
import json
import struct
import tempfile
import zlib
from pathlib import Path

import build_install_package as b


def make_elf32(payload, load, entry):
    header = bytearray(52)
    header[0:4] = b'\x7fELF'
    header[4] = 1
    header[5] = 1
    header[6] = 1
    struct.pack_into('<HH', header, 16, 2, 40)
    struct.pack_into('<I', header, 24, entry)
    struct.pack_into('<I', header, 28, 52)
    struct.pack_into('<HH', header, 42, 32, 1)
    phdr = struct.pack('<IIIIIIII', 1, 84, load, load, len(payload),
                       len(payload), 5, 4)
    return bytes(header) + phdr + payload


def make_elf32_gapped(payload, gap, entry_offset):
    """ELF like arm-none-eabi-ld defaults: a file-offset-0 PT_LOAD at vaddr 0
    whose allocated .text section starts at a nonzero address after headers and
    padding, with a section header table."""
    header = bytearray(52)
    header[0:4] = b'\x7fELF'
    header[4] = 1
    header[5] = 1
    header[6] = 1
    struct.pack_into('<HH', header, 16, 2, 40)
    struct.pack_into('<I', header, 24, gap + entry_offset)
    struct.pack_into('<I', header, 28, 52)
    struct.pack_into('<I', header, 32, gap + len(payload))
    struct.pack_into('<HH', header, 42, 32, 1)
    struct.pack_into('<HH', header, 46, 40, 1)
    total = gap + len(payload)
    phdr = struct.pack('<IIIIIIII', 1, 0, 0, 0, total, total, 5, 4)
    body = bytes(header) + phdr
    assert len(body) <= gap
    data = bytearray(total)
    data[:len(body)] = body
    data[gap:gap + len(payload)] = payload
    data += struct.pack('<IIIIIIIIII', 0, 1, 2, gap, gap, len(payload),
                        0, 0, 4, 0)
    return bytes(data)


def make_gcd(hwid, version, image):
    out = bytearray(b'GCD1' + b'\x00\x00\x00\x00')
    # profile tag (key 7, len 12), sub 0x2bd at offset 2
    block = bytearray(12)
    struct.pack_into('<H', block, 2, 0x2bd)
    struct.pack_into('<HH', block, 8, hwid, version)
    out.extend(struct.pack('<HH', 7, 12))
    out.extend(block)
    out.extend(struct.pack('<HH', 701, len(image)))
    out.extend(image)
    return bytes(out)


def check_package(release, package, manifest, jarmin_payload, cpu0, gcd):
    info = b.RELEASES[release]
    assert len(package) == manifest['package_size']
    assert package[:4] == struct.pack('<I', b.MAGIC)
    assert struct.unpack_from('<HH', package, 4) == (1, 128)
    assert struct.unpack_from('<I', package, 8)[0] == info['hwid']
    assert struct.unpack_from('<I', package, 12)[0] == \
        info['garmin_version']
    assert struct.unpack_from('<I', package, 16)[0] == \
        info['radio_release']
    assert struct.unpack_from('<I', package, 20)[0] == b.FLAGS
    header = bytearray(package[:128])
    stored = struct.unpack_from('<I', header, 72)[0]
    struct.pack_into('<I', header, 72, 0)
    assert stored == (zlib.crc32(header) & 0xffffffff)
    assert stored == manifest['header_crc32']
    assert manifest['package_sha256'] == hashlib.sha256(package).hexdigest()
    j = manifest['jarmin']
    assert package[j['offset']:j['offset'] + j['size']] == jarmin_payload
    assert j['size'] == struct.unpack_from('<I', package, 32)[0]
    assert j['crc32'] == struct.unpack_from('<I', package, 36)[0]
    assert j['crc32'] == zlib.crc32(jarmin_payload) & 0xffffffff
    assert j['load_address'] == struct.unpack_from('<I', package, 24)[0]
    assert j['entry'] == struct.unpack_from('<I', package, 28)[0]
    for key, blob in (('stock_cpu0', cpu0), ('stock_gcd', gcd)):
        item = manifest[key]
        assert package[item['offset']:item['offset'] + item['size']] == blob
        assert item['crc32'] == zlib.crc32(blob) & 0xffffffff
        assert item['sha256'] == hashlib.sha256(blob).hexdigest()
    assert manifest['recovery']['stock_images_untouched_during_install']
    assert manifest['recovery']['stock_restore_blobs_included']
    assert manifest['recovery']['fallback_slot'] == 'stock'


def main():
    assert set(b.RELEASES) == {'50.00.07', '50.01.01'}
    assert b.RELEASES['50.00.07']['garmin_version'] == 407
    assert b.RELEASES['50.00.07']['radio_release'] == 500007
    assert b.RELEASES['50.01.01']['garmin_version'] == 511
    assert b.RELEASES['50.01.01']['radio_release'] == 500101
    assert b.RELEASES['50.00.07']['hwid'] == 1420
    assert b.RELEASES['50.01.01']['hwid'] == 1420

    payload = bytes((i * 11 + 5) & 0xff for i in range(300))
    elf = make_elf32(payload, 0x80100000, 0x80100010)
    parsed = b.parse_elf32_flat(elf)
    assert parsed['payload'] == payload
    assert parsed['load_address'] == 0x80100000
    assert parsed['entry'] == 0x80100010
    assert parsed['size'] == len(payload)
    gapped = b.parse_elf32_flat(make_elf32_gapped(payload, 0x100, 0x10))
    assert gapped['payload'] == payload
    assert gapped['load_address'] == 0x100
    assert gapped['entry'] == 0x110
    assert gapped['size'] == len(payload)
    for bad in (b'not elf', make_elf32(payload, 0x80100000, 0x90000000)):
        try:
            b.parse_elf32_flat(bad)
        except ValueError:
            pass
        else:
            raise AssertionError('accepted invalid ELF')

    gcd = make_gcd(1420, 407, b'G' * 333)
    assert b.gcd_profile(gcd) == (1420, 407)
    assert b.garmin_image(gcd) == b'G' * 333
    cpu0 = b'C' * 257

    tmp = tempfile.TemporaryDirectory()
    try:
        for release in ('50.00.07', '50.01.01'):
            package, manifest = b.build_package(
                release, parsed, cpu0, gcd)
            check_package(release, package, manifest, payload, cpu0, gcd)
            path = Path(tmp.name) / (release + '.jrm')
            path.write_bytes(package)
            assert path.read_bytes() == package
            json_path = Path(tmp.name) / (release + '.json')
            json_path.write_text(json.dumps(manifest), encoding='utf-8')
            assert json.loads(json_path.read_text())['release'] == release
    finally:
        tmp.cleanup()

    # Header/payload damage must be detectable by the CRC fields.
    package, manifest = b.build_package('50.00.07', parsed, cpu0, gcd)
    damaged = bytearray(package)
    damaged[manifest['jarmin']['offset'] + 5] ^= 1
    assert zlib.crc32(damaged[manifest['jarmin']['offset']:
                              manifest['jarmin']['offset'] +
                              manifest['jarmin']['size']]) & 0xffffffff != \
        manifest['jarmin']['crc32']
    header = bytearray(package[:128])
    stored = struct.unpack_from('<I', header, 72)[0]
    struct.pack_into('<I', header, 72, 0)
    assert stored == zlib.crc32(header) & 0xffffffff

    puts = 'PASS install_package407: 4.07/50.01.01 packages, ELF flattening, checksum/version manifests and stock recovery metadata'
    print(puts)


if __name__ == '__main__':
    main()

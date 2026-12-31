#!/usr/bin/env python3
"""Host test for the install release bundle: flattening the ARM receiver ELF,
stock blob extraction checks, package/manifest/SHA256SUMS/zip bundle layout,
and validation of the produced package through the install407 host validator
(jr_install407_load_package/validate_stock)."""
import hashlib
import json
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

import build_install_package as b
import make_release as r
from install_package407 import check_package, make_elf32, make_gcd


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def run_validator(validator, package_path, cpu0_path, gcd_path, *device):
    args = [str(validator), str(package_path), str(cpu0_path),
            str(gcd_path)] + [str(value) for value in device]
    return subprocess.run(args, capture_output=True, text=True)


def check_sums(paths):
    sums = Path(paths['sha256sums']).read_text(encoding='utf-8').splitlines()
    expected = {
        Path(paths['package']).name: sha256(Path(paths['package']).read_bytes()),
        Path(paths['flat']).name: sha256(Path(paths['flat']).read_bytes()),
        'manifest.json': sha256(Path(paths['manifest']).read_bytes()),
        'VERSION': sha256(Path(paths['version_file']).read_bytes()),
    }
    assert len(sums) == len(expected)
    seen = {}
    for line in sums:
        digest, name = line.split('  ', 1)
        seen[name] = digest
    assert seen == expected


def make_inputs():
    payload = bytes((i * 11 + 5) & 0xff for i in range(300))
    elf = make_elf32(payload, 0x80100000, 0x80100010)
    cpu0 = b'C' * 257
    gcd = make_gcd(1420, 407, b'G' * 333)
    return payload, elf, cpu0, gcd


def test_valid_bundle(validator, tmp):
    payload, elf, cpu0, gcd = make_inputs()
    out = tmp / 'release407'
    result = r.build_bundle(elf, cpu0, gcd, '50.00.07', out,
                            commit='abc123def456')
    package = out / 'jarmin-install-50.00.07.jrm'
    flat = out / 'jarmin-407.bin'
    manifest_path = out / 'manifest.json'
    version_path = out / 'VERSION'
    sums_path = out / 'SHA256SUMS'
    bundle = out / 'jarmin-4.07-release.zip'
    for path in (package, flat, manifest_path, version_path, sums_path,
                 bundle):
        assert path.is_file(), path
    assert result['version'] == '4.07' and result['release'] == '50.00.07'
    assert result['commit'] == 'abc123def456'
    assert flat.read_bytes() == payload
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
    assert manifest['bundle'] == {
        'format': 'jarmin-release-bundle-v1',
        'version': '4.07',
        'commit': 'abc123def456',
        'release': '50.00.07',
        'flat_image': 'jarmin-407.bin',
    }
    check_package('50.00.07', package.read_bytes(), manifest, payload, cpu0,
                  gcd)
    version_text = version_path.read_text(encoding='utf-8')
    assert 'version=4.07' in version_text
    assert 'release=50.00.07' in version_text
    assert 'commit=abc123def456' in version_text
    check_sums(result)
    assert result['bundle_size'] == bundle.stat().st_size
    assert result['bundle_sha256'] == sha256(bundle.read_bytes())

    expected = {'jarmin-install-50.00.07.jrm': package.read_bytes(),
                'jarmin-407.bin': flat.read_bytes(),
                'manifest.json': manifest_path.read_bytes(),
                'VERSION': version_path.read_bytes(),
                'SHA256SUMS': sums_path.read_bytes()}
    with zipfile.ZipFile(bundle) as archive:
        assert sorted(archive.namelist()) == sorted(expected)
        for name, data in expected.items():
            assert archive.read(name) == data
    run = run_validator(validator, package, result['stock_cpu0'],
                        result['stock_gcd'])
    assert run.returncode == 0, run.stdout + run.stderr
    assert 'PASS install_validate407' in run.stdout

    # The commit defaults to a repository hash or the explicit environment.
    out_default = tmp / 'release-default'
    result2 = r.build_bundle(elf, cpu0, gcd, '50.00.07', out_default,
                             commit=r.detect_commit())
    assert Path(result2['bundle']).name == 'jarmin-4.07-release.zip'
    assert result2['commit']


def test_version_mismatch(validator, tmp):
    payload, elf, cpu0, _ = make_inputs()
    gcd511 = make_gcd(1420, 511, b'H' * 333)
    out = tmp / 'release511'
    result = r.build_bundle(elf, cpu0, gcd511, '50.01.01', out,
                            commit='c0ffee')
    package = out / 'jarmin-install-50.01.01.jrm'
    assert package.is_file()
    assert (out / 'jarmin-511.bin').is_file()
    assert (out / 'jarmin-5.11-release.zip').is_file()
    manifest = json.loads((out / 'manifest.json').read_text(
        encoding='utf-8'))
    check_package('50.01.01', package.read_bytes(), manifest, payload, cpu0,
                  gcd511)
    # A 5.11 package is rejected on a 4.07 target device before any write.
    run = run_validator(validator, package, result['stock_cpu0'],
                        result['stock_gcd'])
    assert run.returncode != 0
    assert 'FAIL load_package rc=-32' in run.stdout
    # The production installer target policy rejects the historical
    # 50.01.01/5.11 pair even when the package matches that fixture.
    run = run_validator(validator, package, result['stock_cpu0'],
                        result['stock_gcd'], 511, 500101)
    assert run.returncode != 0
    assert 'FAIL init rc=-32' in run.stdout
    # Unknown release names are rejected by the release builder.
    try:
        r.build_bundle(elf, cpu0, gcd511, '99.99.99', out, commit='x')
    except ValueError:
        pass
    else:
        raise AssertionError('accepted unknown release')


def test_incomplete_corrupt_blob(validator, tmp):
    payload, elf, cpu0, gcd = make_inputs()
    for bad_cpu0, bad_gcd in ((b'', gcd), (cpu0, b'')):
        try:
            r.build_bundle(elf, bad_cpu0, bad_gcd, '50.00.07',
                           tmp / 'bad', commit='x')
        except ValueError:
            pass
        else:
            raise AssertionError('accepted empty stock blob')
    # Truncated/invalid ELF inputs are rejected while flattening.
    for bad_elf in (elf[:40], make_elf32(payload, 0x80100000, 0x90000000)):
        try:
            r.build_bundle(bad_elf, cpu0, gcd, '50.00.07', tmp / 'bad',
                           commit='x')
        except ValueError:
            pass
        else:
            raise AssertionError('accepted invalid ELF')
    out = tmp / 'valid'
    result = r.build_bundle(elf, cpu0, gcd, '50.00.07', out, commit='x')
    package = result['package']

    # Incomplete stock blob on the device: the stock region read fails.
    truncated = tmp / 'gcd-truncated.bin'
    truncated.write_bytes(gcd[:-17])
    run = run_validator(validator, package, result['stock_cpu0'], truncated)
    assert run.returncode != 0
    assert 'FAIL validate_stock rc=-35' in run.stdout

    # Corrupt stock blob on the device: stock region CRC mismatch.
    corrupt = tmp / 'gcd-corrupt.bin'
    damaged = bytearray(gcd)
    damaged[20] ^= 0x40
    corrupt.write_bytes(bytes(damaged))
    run = run_validator(validator, package, result['stock_cpu0'], corrupt)
    assert run.returncode != 0
    assert 'FAIL validate_stock rc=-33' in run.stdout

    corrupt_cpu0 = tmp / 'cpu0-corrupt.bin'
    damaged_cpu0 = bytearray(cpu0)
    damaged_cpu0[5] ^= 0x01
    corrupt_cpu0.write_bytes(bytes(damaged_cpu0))
    run = run_validator(validator, package, corrupt_cpu0,
                        result['stock_gcd'])
    assert run.returncode != 0
    assert 'FAIL validate_stock rc=-33' in run.stdout


def test_wrong_crc(validator, tmp):
    payload, elf, cpu0, gcd = make_inputs()
    out = tmp / 'crc'
    result = r.build_bundle(elf, cpu0, gcd, '50.00.07', out, commit='x')
    package = Path(result['package']).read_bytes()
    manifest = result['data']
    cpu0_path = result['stock_cpu0']
    gcd_path = result['stock_gcd']

    # Damaged payload byte inside the package: payload CRC mismatch.
    damaged = bytearray(package)
    offset = manifest['stock_cpu0']['offset']
    damaged[offset + 3] ^= 0x01
    path = tmp / 'payload-damaged.jrm'
    path.write_bytes(bytes(damaged))
    run = run_validator(validator, path, cpu0_path, gcd_path)
    assert run.returncode != 0
    assert 'FAIL load_package rc=-33' in run.stdout

    # Damaged header CRC field: header validation fails.
    damaged = bytearray(package)
    damaged[72] ^= 0x01
    path = tmp / 'header-crc.jrm'
    path.write_bytes(bytes(damaged))
    run = run_validator(validator, path, cpu0_path, gcd_path)
    assert run.returncode != 0
    assert 'FAIL load_package rc=-31' in run.stdout

    # Damaged magic or truncated package are rejected cleanly.
    damaged = bytearray(package)
    damaged[0] = ord('X')
    path = tmp / 'magic.jrm'
    path.write_bytes(bytes(damaged))
    run = run_validator(validator, path, cpu0_path, gcd_path)
    assert run.returncode != 0
    assert 'FAIL load_package rc=-31' in run.stdout
    path = tmp / 'truncated.jrm'
    path.write_bytes(package[:100])
    run = run_validator(validator, path, cpu0_path, gcd_path)
    assert run.returncode != 0
    assert 'FAIL load_package rc=-35' in run.stdout


def main(argv):
    if len(argv) != 2:
        print('usage: release_package407.py <install_validate407>',
              file=sys.stderr)
        return 2
    validator = Path(argv[1]).resolve()
    if not validator.is_file():
        print('missing validator binary: ' + str(validator),
              file=sys.stderr)
        return 2
    tmp = tempfile.TemporaryDirectory()
    try:
        temp = Path(tmp.name)
        test_valid_bundle(validator, temp)
        test_version_mismatch(validator, temp)
        test_incomplete_corrupt_blob(validator, temp)
        test_wrong_crc(validator, temp)
    finally:
        tmp.cleanup()
    print('PASS release_package407: ARM ELF flattening, stock blob checks, '
          'release bundle manifest/SHA256SUMS and install407 package '
          'validation')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

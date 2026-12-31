#!/usr/bin/env python3
"""Build the installable Jarmin 4.07 release bundle.

The ARM receiver ELF is flattened to a raw byte image, the stock CPU0/GCD
restore blobs are extracted and verified from the private stock inputs, and
the install package is built with build_install_package. One portable
jarmin-<garmin label>-release.zip bundle is written with the package, the flat
image, manifest.json, VERSION (release version and repository commit) and
SHA256SUMS. No flash is written by this tool.
"""
import hashlib
import json
import os
import subprocess
import sys
import zipfile
from pathlib import Path

import build_install_package as b
import install_provenance as install_provenance

BUNDLE_FORMAT = 'jarmin-release-bundle-v1'


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def detect_commit():
    value = os.environ.get('JR_RELEASE_COMMIT') or os.environ.get('GITHUB_SHA')
    if value:
        return value.strip()
    try:
        out = subprocess.run(
            ['git', 'rev-parse', 'HEAD'], capture_output=True, text=True,
            check=True, cwd=str(Path(__file__).resolve().parent.parent))
        commit = out.stdout.strip()
        if commit:
            return commit
    except (OSError, subprocess.CalledProcessError):
        pass
    return 'unknown'


def verify_bundle(bundle_path, entries, sums_bytes):
    expected = {name: data for name, data in entries}
    digests = {}
    for line in sums_bytes.decode('utf-8').splitlines():
        digest, name = line.split('  ', 1)
        digests[name] = digest
    if sorted(digests) != sorted(expected):
        raise ValueError('SHA256SUMS entries mismatch')
    with zipfile.ZipFile(bundle_path) as archive:
        names = archive.namelist()
        if sorted(names) != sorted(list(expected) + ['SHA256SUMS']):
            raise ValueError('release bundle entry list mismatch')
        for name, data in expected.items():
            content = archive.read(name)
            if content != data or sha256(content) != digests[name]:
                raise ValueError('release bundle content mismatch for ' +
                                 name)
        if archive.read('SHA256SUMS') != sums_bytes:
            raise ValueError('release bundle SHA256SUMS mismatch')


def build_bundle(elf_bytes, cpu0, gcd, release, out_dir, version=None,
                 commit='unknown'):
    """Build the release files and zip from a flat image source and stock
    blobs. Returns the paths, sizes and hashes of every produced file."""
    if release not in b.RELEASES:
        raise ValueError('unknown release ' + release)
    if not version:
        version = b.RELEASES[release]['garmin_label']
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    jarmin = b.parse_elf32_flat(elf_bytes)
    package, manifest = b.build_package(release, jarmin, cpu0, gcd)
    package_name = 'jarmin-install-%s.jrm' % release
    flat_name = 'jarmin-%d.bin' % manifest['garmin_version']
    flat = jarmin['payload']
    manifest = dict(manifest)
    manifest['bundle'] = {
        'format': BUNDLE_FORMAT,
        'version': version,
        'commit': commit,
        'release': release,
        'flat_image': flat_name,
    }
    if install_provenance.key_path() is not None:
        manifest = install_provenance.sign_manifest(manifest)
    manifest_bytes = (json.dumps(manifest, indent=2) + '\n').encode('utf-8')
    version_bytes = ('version=%s\nrelease=%s\ncommit=%s\n' %
                     (version, release, commit)).encode('utf-8')
    entries = [
        (package_name, package),
        (flat_name, flat),
        ('manifest.json', manifest_bytes),
        ('VERSION', version_bytes),
    ]
    for name, data in entries:
        (out / name).write_bytes(data)
    stock_dir = out / 'validation'
    stock_dir.mkdir(parents=True, exist_ok=True)
    (stock_dir / 'stock_cpu0.bin').write_bytes(bytes(cpu0))
    (stock_dir / 'stock_gcd.bin').write_bytes(bytes(gcd))
    sums_bytes = ''.join(
        '%s  %s\n' % (sha256(data), name) for name, data in entries
    ).encode('utf-8')
    (out / 'SHA256SUMS').write_bytes(sums_bytes)
    bundle_path = out / ('jarmin-%s-release.zip' % version)
    with zipfile.ZipFile(bundle_path, 'w', zipfile.ZIP_DEFLATED) as archive:
        for name, data in entries:
            archive.writestr(name, data)
        archive.writestr('SHA256SUMS', sums_bytes)
    verify_bundle(bundle_path, entries, sums_bytes)
    bundle_bytes = bundle_path.read_bytes()
    return {
        'bundle': str(bundle_path),
        'bundle_size': len(bundle_bytes),
        'bundle_sha256': sha256(bundle_bytes),
        'package': str(out / package_name),
        'package_size': len(package),
        'package_sha256': manifest['package_sha256'],
        'flat': str(out / flat_name),
        'flat_size': len(flat),
        'flat_sha256': sha256(flat),
        'manifest': str(out / 'manifest.json'),
        'version_file': str(out / 'VERSION'),
        'sha256sums': str(out / 'SHA256SUMS'),
        'stock_cpu0': str(stock_dir / 'stock_cpu0.bin'),
        'stock_gcd': str(stock_dir / 'stock_gcd.bin'),
        'release': release,
        'version': version,
        'commit': commit,
        'data': manifest,
    }


def build_release_from_inputs(stock_iso, firmware_zip, jarmin_elf, out_dir,
                              release=b.TARGET_RELEASE, version=None,
                              commit=None):
    if commit is None:
        commit = detect_commit()
    cpu0, gcd = b.load_stock_inputs(stock_iso, firmware_zip, release)
    elf_bytes = Path(jarmin_elf).read_bytes()
    return build_bundle(elf_bytes, cpu0, gcd, release, out_dir, version,
                        commit)


def usage():
    print('usage: make_release.py [--release R] [--version V] '
          '[--commit C] [--out DIR] <stock.iso> <firmware.zip> '
          '<receiver-407-usb.LAB.elf>', file=sys.stderr)


def main(argv):
    release = b.TARGET_RELEASE
    version = None
    commit = None
    out_dir = 'release'
    inputs = []
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--release', '--version', '--commit', '--out'):
            if index + 1 >= len(argv):
                usage()
                return 2
            value = argv[index + 1]
            index += 2
            if arg == '--release':
                release = value
            elif arg == '--version':
                version = value
            elif arg == '--commit':
                commit = value
            else:
                out_dir = value
        elif arg.startswith('--'):
            print('unknown option ' + arg, file=sys.stderr)
            return 2
        else:
            inputs.append(arg)
            index += 1
    if len(inputs) != 3:
        usage()
        return 2
    try:
        result = build_release_from_inputs(
            inputs[0], inputs[1], inputs[2], out_dir, release, version,
            commit)
    except ValueError as error:
        print('release build failed: %s' % error, file=sys.stderr)
        return 1
    data = result['data']
    print('RELEASE version=%s release=%s commit=%s' % (
        result['version'], result['release'], result['commit']))
    print('PACKAGE file=%s size=%d sha256=%s jarmin_load=0x%08x '
          'entry=0x%08x' % (
              result['package'], result['package_size'],
              result['package_sha256'], data['jarmin']['load_address'],
              data['jarmin']['entry']))
    print('FLAT file=%s size=%d sha256=%s' % (
        result['flat'], result['flat_size'], result['flat_sha256']))
    print('BUNDLE file=%s size=%d sha256=%s' % (
        result['bundle'], result['bundle_size'], result['bundle_sha256']))
    print('PASS release bundle written to ' + out_dir)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

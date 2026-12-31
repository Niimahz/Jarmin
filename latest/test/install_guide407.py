#!/usr/bin/env python3
"""Host test for the Persian install/recovery guide (docs/Jarmin-Install-Guide-FA.md).

Builds the same 4.07 release bundle as make-release.sh with synthetic inputs
and verifies that the file names, manifest values, make-release outputs, API
steps, pre-install check messages and radio checklist in the guide match the
actual builder output and manifest."""
import sys
import tempfile
from pathlib import Path

import build_install_package as b
import make_release as r
from install_package407 import make_elf32, make_gcd

ROOT = Path(__file__).resolve().parents[2]
LATEST = ROOT / 'latest'
GUIDE = ROOT / 'docs' / 'Jarmin-Install-Guide-FA.md'


def build_release(out_dir):
    payload = bytes((i * 11 + 5) & 0xff for i in range(300))
    elf = make_elf32(payload, 0x80100000, 0x80100010)
    cpu0 = b'C' * 257
    gcd = make_gcd(1420, 407, b'G' * 333)
    return r.build_bundle(elf, cpu0, gcd, '50.00.07', out_dir,
                          commit='abc123def456')


def check_guide_text(guide, result, release_dir):
    manifest = result['data']
    output_names = sorted({
        Path(result[key]).name
        for key in ('package', 'flat', 'manifest', 'version_file',
                    'sha256sums', 'bundle')
    })
    for name in output_names:
        assert name in guide, 'guide missing release file ' + name

    for key in ('stock_cpu0', 'stock_gcd'):
        relative = Path(result[key]).relative_to(release_dir).as_posix()
        assert relative in guide, 'guide missing validation file ' + relative
    script = (LATEST / 'make-release.sh').read_text(encoding='utf-8')
    for token in ('jarmin-install-50.00.07.jrm',
                  'jarmin-4.07-release.zip',
                  'validation/stock_cpu0.bin',
                  'validation/stock_gcd.bin',
                  'validation/install_validate407',
                  'Jarmin-Install-Guide-FA.md',
                  'Jarmin-Apple-Auth-Files-FA.md'):
        assert token in script, 'make-release.sh missing ' + token
        assert token in guide, 'guide missing make-release output ' + token

    values = [
        manifest['format'],
        manifest['release'],
        manifest['garmin_label'],
        str(manifest['hwid']),
        str(manifest['garmin_version']),
        str(manifest['radio_release']),
        manifest['bundle']['format'],
        manifest['bundle']['version'],
        manifest['bundle']['release'],
        manifest['bundle']['flat_image'],
        manifest['placement']['mode'],
        '0x%08x' % manifest['placement']['stock_garmin_load_address'],
        manifest['recovery']['fallback_slot'],
        'boot_record_trial_limit = %d' %
        manifest['recovery']['boot_record_trial_limit'],
        'version=%s' % result['version'],
        'release=%s' % result['release'],
    ]
    for value in values:
        assert value in guide, 'guide missing manifest/build value ' + value
    for key in ('package_size', 'package_crc32', 'package_sha256',
                'header_crc32', 'jarmin', 'stock_cpu0', 'stock_gcd',
                'load_address', 'entry', 'sidecar_jarmin_slot',
                'stock_images_untouched_during_install',
                'stock_restore_blobs_included', 'fallback_slot',
                'boot_record_trial_limit', 'bundle.format', 'bundle.version',
                'bundle.release', 'bundle.flat_image', 'bundle.commit',
                'commit='):
        assert key in guide, 'guide missing manifest key ' + key

    sections = [
        '## ۱. پیش‌نیاز سخت‌افزاری',
        '## ۲. کپی بسته روی USB',
        '## ۳. بررسی پیش از نصب',
        '## ۴. نصب آزمایشی',
        '## ۵. تأیید پس از بوت سالم',
        '## ۶. بازگشت کامل به استوک با install407',
        '## ۷. چک‌لیست آزمون فیزیکی روی رادیو',
    ]
    positions = [guide.find(section) for section in sections]
    assert all(pos >= 0 for pos in positions), 'guide section missing'
    assert positions == sorted(positions), 'guide sections out of order'

    required = (
        'Uconnect 430N RHB',
        'HWID 1420',
        '50.00.07',
        'Garmin 4.07',
        'بازگشت به OEM',
        'FAT32',
        '<backup_path>.jrm',
        'sha256sum -c SHA256SUMS',
        'certutil -hashfile',
        'jr_assembly407_install_check',
        'usb not configured',
        'event log unavailable',
        'ready',
        'version-mismatch',
        'checksum-mismatch',
        'incomplete-package',
        'invalid-package',
        'layout-mismatch',
        'usb-file-error',
        'not-checked',
        'jr_install407_init',
        'jr_install407_load_package',
        'jr_install407_validate_stock',
        'jr_install407_install',
        'jr_install407_boot_select',
        'jr_install407_confirm',
        'jr_install407_recover_stock',
        'restore_images',
        'CarPlay',
        'OEM',
        'قطع برق',
        'شاهد',
    )
    for token in required:
        assert token in guide, 'guide missing step value ' + token
    assert guide.count('- [ ]') >= 12, 'guide physical checklist incomplete'
    assert '50.01.01' in guide
    assert 'jarmin-install-50.01.01.jrm' not in guide
    assert 'jarmin-511.bin' not in guide


def main():
    if not GUIDE.is_file():
        print('missing guide: ' + str(GUIDE), file=sys.stderr)
        return 2
    guide = GUIDE.read_text(encoding='utf-8')
    with tempfile.TemporaryDirectory() as temporary:
        release_dir = Path(temporary) / 'release'
        result = build_release(release_dir)
        check_guide_text(guide, result, release_dir)
    print('PASS install_guide407: release file names, manifest values, '
          'pre-install check, trial/confirm/recovery steps and radio checklist')
    return 0


if __name__ == '__main__':
    sys.exit(main())

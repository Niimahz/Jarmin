#!/usr/bin/env python3
"""Host test for the standalone install-readiness report generator.

Builds a synthetic 4.07 release bundle, runs install_readiness.py on it and
verifies the HTML/Markdown report includes the manifest, payload CRC32/SHA-256,
CI gate result, verified-vs-pending status and the physical radio checklist
from docs/Jarmin-Install-Guide-FA.md. Also checks make-release.sh and the
install-release workflow attach the report next to the package."""
import html
import subprocess
import sys
import tempfile
from pathlib import Path

import build_install_package as b
import install_readiness as ir
import make_release as r
from install_package407 import make_elf32, make_gcd

ROOT = Path(__file__).resolve().parents[2]
LATEST = ROOT / 'latest'
SCRIPT = LATEST / 'test' / 'install_readiness.py'
GUIDE = ROOT / 'docs' / 'Jarmin-Install-Guide-FA.md'
WORKFLOW = ROOT / '.github' / 'workflows' / 'install-release.yml'


def make_release_dir(parent):
    payload = bytes((i * 11 + 5) & 0xff for i in range(300))
    elf = make_elf32(payload, 0x80100000, 0x80100010)
    cpu0 = b'C' * 257
    gcd = make_gcd(1420, 407, b'G' * 333)
    return r.build_bundle(elf, cpu0, gcd, '50.00.07', parent / 'release',
                          commit='abc123def456')


def run_report(release_dir, *extra):
    args = [sys.executable, '-B', str(SCRIPT), '--release',
            str(release_dir), '--guide', str(GUIDE)] + list(extra)
    run = subprocess.run(args, capture_output=True, text=True)
    assert run.returncode == 0, run.stdout + run.stderr
    return run


def check_report_text(text, result, checklist, ci_display):
    manifest = result['data']
    values = [
        manifest['format'],
        manifest['release'],
        manifest['garmin_label'],
        str(manifest['hwid']),
        str(manifest['garmin_version']),
        str(manifest['radio_release']),
        str(manifest['package_size']),
        ir.crc32_hex(manifest['package_crc32']),
        manifest['package_sha256'],
        ir.crc32_hex(manifest['header_crc32']),
        manifest['bundle']['format'],
        manifest['bundle']['commit'],
        manifest['bundle']['flat_image'],
        ir.crc32_hex(manifest['jarmin']['load_address']),
        ir.crc32_hex(manifest['jarmin']['entry']),
        ci_display,
        'abc123def456',
        'v9.99',
        Path(result['package']).name,
        'verified',
    ]
    for value in values:
        assert value in text, 'report missing ' + value
    for name in ('jarmin', 'stock_cpu0', 'stock_gcd'):
        section = manifest[name]
        for value in (name, '0x%08x' % section['offset'],
                      str(section['size']),
                      ir.crc32_hex(section['crc32']),
                      section['sha256']):
            assert value in text, 'report missing section value ' + value
    for checked, item in checklist:
        assert not checked
        assert item in text, 'report missing physical checklist item ' + item
    assert 'در انتظار آزمون فیزیکی روی RHB' in text
    assert 'تأییدشده در میزبان / CI' in text


def main():
    if not GUIDE.is_file():
        print('missing guide: ' + str(GUIDE), file=sys.stderr)
        return 2
    checklist = ir.parse_physical_checklist(GUIDE)
    assert len(checklist) >= 12, 'guide physical checklist too short'
    with tempfile.TemporaryDirectory() as temporary:
        temp = Path(temporary)
        result = make_release_dir(temp)
        release_dir = temp / 'release'
        run = run_report(release_dir, '--ci-result', 'passed',
                         '--tag', 'v9.99', '--commit', 'abc123def456')
        html_path = release_dir / 'install-readiness.html'
        md_path = release_dir / 'install-readiness.md'
        assert html_path.is_file() and md_path.is_file()
        html_text = html_path.read_text(encoding='utf-8')
        md_text = md_path.read_text(encoding='utf-8')
        assert '<!doctype html>' in html_text.lower()
        assert '<script' not in html_text.lower()
        assert '<link' not in html_text.lower()
        unescaped = html.unescape(html_text)
        check_report_text(md_text, result, checklist, 'PASS')
        check_report_text(unescaped, result, checklist, 'PASS')
        assert 'PASS install readiness' in run.stdout

        failed_html = temp / 'failed.html'
        failed_md = temp / 'failed.md'
        run_report(release_dir, '--ci-result', 'failed', '--tag', 'v9.99',
                   '--commit', 'abc123def456',
                   '--output-html', str(failed_html),
                   '--output-markdown', str(failed_md))
        failed_text = html.unescape(failed_html.read_text(encoding='utf-8'))
        assert 'FAIL' in failed_text and 'NOT READY' in failed_text
        failed_md_text = failed_md.read_text(encoding='utf-8')
        assert 'FAIL' in failed_md_text and 'NOT READY' in failed_md_text

    script_text = (LATEST / 'make-release.sh').read_text(encoding='utf-8')
    assert 'test/install_readiness.py' in script_text
    assert 'install-readiness.html' in script_text
    assert 'install-readiness.md' in script_text
    workflow_text = WORKFLOW.read_text(encoding='utf-8')
    assert 'JR_CI_GATE_RESULT: passed' in workflow_text
    assert 'install-readiness.html' in workflow_text
    assert 'install-readiness.md' in workflow_text
    print('PASS install_readiness: manifest/section hashes, CI gate result, '
          'pending physical checklist and HTML/Markdown report output')
    return 0


if __name__ == '__main__':
    sys.exit(main())

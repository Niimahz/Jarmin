#!/usr/bin/env python3
"""Build the standalone install-readiness report for a Jarmin 4.07 release.

Reads the install package and manifest produced by make-release.sh, verifies
the manifest/package CRC32 and SHA-256 values (including every payload section),
records the CI gate result and renders the remaining physical radio checklist
from docs/Jarmin-Install-Guide-FA.md as standalone HTML and Markdown reports.
"""
import argparse
import datetime
import hashlib
import html
import json
import os
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_GUIDE = ROOT / 'docs' / 'Jarmin-Install-Guide-FA.md'
REPORT_FORMAT = 'jarmin-install-readiness-v1'
SECTIONS = ('jarmin', 'stock_cpu0', 'stock_gcd')
CI_RESULTS = ('passed', 'failed', 'not-recorded')
SECTION_LABELS = {
    'jarmin': 'Jarmin flat image',
    'stock_cpu0': 'Stock CPU0 restore blob',
    'stock_gcd': 'Stock GCD restore blob',
}


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def crc32_hex(value):
    if isinstance(value, int):
        return '0x%08x' % (value & 0xffffffff)
    return str(value)


def hex_crc32(data):
    return crc32_hex(zlib.crc32(data) & 0xffffffff)


def sha256_file(path):
    return sha256_bytes(Path(path).read_bytes())


def load_manifest(release_dir):
    path = Path(release_dir) / 'manifest.json'
    if not path.is_file():
        raise SystemExit('missing manifest: ' + str(path))
    try:
        manifest = json.loads(path.read_text(encoding='utf-8'))
    except (ValueError, UnicodeDecodeError) as error:
        raise SystemExit('invalid manifest %s: %s' % (path, error))
    if not isinstance(manifest, dict):
        raise SystemExit('manifest is not a JSON object: ' + str(path))
    required = (
        'format', 'release', 'hwid', 'garmin_version', 'garmin_label',
        'radio_release', 'package_size', 'package_crc32', 'package_sha256',
        'header_crc32', 'jarmin', 'stock_cpu0', 'stock_gcd', 'placement',
        'recovery', 'bundle',
    )
    missing = [key for key in required if key not in manifest]
    if missing:
        raise SystemExit('manifest missing fields: ' + ', '.join(missing))
    if not isinstance(manifest.get('jarmin'), dict) or \
            not isinstance(manifest.get('stock_cpu0'), dict) or \
            not isinstance(manifest.get('stock_gcd'), dict):
        raise SystemExit('manifest section entries are not objects')
    for name in SECTIONS:
        section = manifest[name]
        for key in ('offset', 'size', 'crc32', 'sha256'):
            if key not in section:
                raise SystemExit('manifest %s missing %s' % (name, key))
    return manifest


def parse_physical_checklist(guide_path):
    """Return [(checked, text)] from the radio-checklist section of the guide."""
    path = Path(guide_path)
    if not path.is_file():
        return []
    lines = path.read_text(encoding='utf-8').splitlines()
    items = []
    in_section = False
    current = None
    for line in lines:
        stripped = line.strip()
        if stripped.startswith('## '):
            if in_section:
                break
            if 'چک‌لیست آزمون فیزیکی روی رادیو' in stripped or \
                    'چک ليست آزمون فيزيکي روی رادیو' in stripped:
                in_section = True
            continue
        if not in_section:
            continue
        match = None
        for marker in ('- [ ]', '- [x]', '- [X]'):
            if stripped.startswith(marker):
                match = marker
                break
        if match:
            if current is not None:
                items.append(tuple(current))
            checked = match != '- [ ]'
            current = [checked, stripped[len(match):].strip()]
        elif current is not None and stripped and line[:1] in (' ', '\t'):
            current[1] = (current[1] + ' ' + stripped).strip()
        elif current is not None and not stripped:
            items.append(tuple(current))
            current = None
    if current is not None:
        items.append(tuple(current))
    return items


def verify_package(release_dir, manifest):
    release_dir = Path(release_dir)
    package_name = 'jarmin-install-%s.jrm' % manifest['release']
    package_path = release_dir / package_name
    info = {
        'name': package_name,
        'path': str(package_path),
        'exists': package_path.is_file(),
        'expected': {
            'size': int(manifest['package_size']),
            'crc32': crc32_hex(manifest['package_crc32']),
            'sha256': str(manifest['package_sha256']),
            'header_crc32': crc32_hex(manifest['header_crc32']),
        },
        'actual': {},
        'matches_manifest': False,
    }
    sections = []
    for name in SECTIONS:
        entry = manifest[name]
        sections.append({
            'name': name,
            'label': SECTION_LABELS[name],
            'offset': int(entry['offset']),
            'size': int(entry['size']),
            'crc32': crc32_hex(entry['crc32']),
            'sha256': str(entry['sha256']),
            'status': 'pending',
        })
    if not package_path.is_file():
        for section in sections:
            section['status'] = 'missing-package'
        return info, sections
    data = package_path.read_bytes()
    actual = {
        'size': len(data),
        'crc32': hex_crc32(data),
        'sha256': sha256_bytes(data),
        'header_crc32': '',
    }
    if len(data) >= 128:
        header = bytearray(data[:128])
        header[72:76] = b'\x00\x00\x00\x00'
        actual['header_crc32'] = hex_crc32(bytes(header))
    info['actual'] = actual
    info['matches_manifest'] = (
        actual['size'] == int(manifest['package_size']) and
        actual['crc32'] == info['expected']['crc32'] and
        actual['sha256'] == info['expected']['sha256'] and
        actual['header_crc32'] == info['expected']['header_crc32']
    )
    for section in sections:
        offset = section['offset']
        size = section['size']
        part = data[offset:offset + size]
        if len(part) != size:
            section['status'] = 'mismatch'
            continue
        section['actual_crc32'] = hex_crc32(part)
        section['actual_sha256'] = sha256_bytes(part)
        if section['actual_crc32'] == section['crc32'] and \
                section['actual_sha256'] == section['sha256']:
            section['status'] = 'verified'
        else:
            section['status'] = 'mismatch'
    return info, sections


def run_context(manifest, tag, commit):
    env = os.environ
    bundle = manifest.get('bundle') if isinstance(manifest.get('bundle'),
                                                   dict) else {}
    return {
        'release': manifest['release'],
        'garmin_label': manifest['garmin_label'],
        'hwid': manifest['hwid'],
        'garmin_version': manifest['garmin_version'],
        'radio_release': manifest['radio_release'],
        'package_format': manifest['format'],
        'bundle_format': bundle.get('format', ''),
        'commit': commit or bundle.get('commit', ''),
        'tag': tag or env.get('RELEASE_TAG', ''),
        'run_id': env.get('GITHUB_RUN_ID', ''),
        'run_number': env.get('GITHUB_RUN_NUMBER', ''),
        'run_url': (
            '%s/%s/actions/runs/%s' % (
                env.get('GITHUB_SERVER_URL', 'https://github.com').rstrip('/'),
                env.get('GITHUB_REPOSITORY', ''), env.get('GITHUB_RUN_ID', ''))
            if env.get('GITHUB_REPOSITORY') and env.get('GITHUB_RUN_ID')
            else ''
        ),
        'branch': env.get('GITHUB_REF_NAME', ''),
    }


def build_report(release_dir, guide_path, ci_result, tag='', commit=''):
    if ci_result not in CI_RESULTS:
        raise SystemExit('invalid --ci-result: ' + ci_result)
    manifest = load_manifest(release_dir)
    package, sections = verify_package(release_dir, manifest)
    checklist = parse_physical_checklist(guide_path)
    pending = [text for checked, text in checklist if not checked]
    checked_count = sum(1 for checked, _ in checklist if checked)
    context = run_context(manifest, tag, commit)
    package_ok = package['matches_manifest'] and all(
        section['status'] == 'verified' for section in sections)
    if not package_ok:
        overall = 'LAB BUILD - NOT READY: package hash or section mismatch'
    elif ci_result == 'failed':
        overall = 'LAB BUILD - NOT READY: CI gate failed'
    elif pending:
        if ci_result == 'not-recorded':
            overall = ('LAB BUILD - HOST VERIFIED / CI NOT RECORDED - '
                       'PHYSICAL TEST PENDING')
        else:
            overall = ('LAB BUILD - HOST AND CI VERIFIED - '
                       'PHYSICAL TEST PENDING - NOT INSTALL-READY')
    else:
        overall = ('LAB BUILD - HOST AND CI VERIFIED - '
                   'PHYSICAL CHECKLIST COMPLETE')
    bundle = manifest.get('bundle') if isinstance(manifest.get('bundle'),
                                                   dict) else {}
    report = {
        'format': REPORT_FORMAT,
        'generated_utc': datetime.datetime.now(
            datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ'),
        'context': context,
        'ci_gate': ci_result,
        'ci_gate_display': {
            'passed': 'PASS',
            'failed': 'FAIL',
            'not-recorded': 'NOT RECORDED',
        }[ci_result],
        'overall': overall,
        'package': package,
        'manifest': {
            'format': manifest['format'],
            'release': manifest['release'],
            'garmin_label': manifest['garmin_label'],
            'hwid': manifest['hwid'],
            'garmin_version': manifest['garmin_version'],
            'radio_release': manifest['radio_release'],
            'package_size': manifest['package_size'],
            'package_crc32': crc32_hex(manifest['package_crc32']),
            'package_sha256': manifest['package_sha256'],
            'header_crc32': crc32_hex(manifest['header_crc32']),
            'placement_mode': manifest['placement'].get('mode', ''),
            'stock_garmin_load_address': crc32_hex(
                manifest['placement'].get('stock_garmin_load_address', 0)),
            'load_address': crc32_hex(
                manifest['jarmin'].get('load_address', 0)),
            'entry': crc32_hex(manifest['jarmin'].get('entry', 0)),
            'stock_images_untouched_during_install': manifest['recovery'].get(
                'stock_images_untouched_during_install'),
            'stock_restore_blobs_included': manifest['recovery'].get(
                'stock_restore_blobs_included'),
            'boot_record_trial_limit': manifest['recovery'].get(
                'boot_record_trial_limit'),
            'fallback_slot': manifest['recovery'].get('fallback_slot'),
            'bundle_format': bundle.get('format', ''),
            'bundle_version': bundle.get('version', ''),
            'bundle_release': bundle.get('release', ''),
            'bundle_flat_image': bundle.get('flat_image', ''),
            'bundle_commit': bundle.get('commit', ''),
        },
        'sections': sections,
        'checklist': {
            'total': len(checklist),
            'checked': checked_count,
            'remaining': len(pending),
            'items': [
                {'checked': checked, 'text': text}
                for checked, text in checklist
            ],
        },
    }
    return report


def render_markdown(report):
    ctx = report['context']
    m = report['manifest']
    lines = [
        '# JARMIN %s — گزارش آمادگی نصب (Install Readiness)' %
        ctx['garmin_label'],
        '',
        '- فرمت گزارش: `%s`' % report['format'],
        '- زمان تولید (UTC): `%s`' % report['generated_utc'],
        '- Release: `%s` / Garmin `%s`' % (
            ctx['release'], ctx['garmin_label']),
        '- HWID: `%s` / Garmin: `%s` / Radio: `%s`' % (
            ctx['hwid'], ctx['garmin_version'], ctx['radio_release']),
        '- Package: `%s`' % report['package']['name'],
        '- Commit: `%s`' % ctx['commit'],
        '- Release tag: `%s`' % (ctx['tag'] or '-'),
        '- دروازهٔ CI: **%s** (`%s`)' % (
            report['ci_gate_display'], report['ci_gate']),
        '- وضعیت کلی: **%s**' % report['overall'],
        '',
        '## خلاصهٔ تأییدشده و در انتظار',
        '',
        '### تأییدشده در میزبان / CI',
        '',
    ]
    if report['package']['matches_manifest']:
        lines.append(
            '- بسته و manifest: اندازه، CRC32، SHA-256 و CRC32 هدر تأیید شد '
            '(`%s`)' % report['package']['name'])
    else:
        lines.append(
            '- بسته و manifest: **عدم تطابق یا فایل گمشده** (`%s`)' %
            report['package']['name'])
    for section in report['sections']:
        lines.append(
            '- بخش `%s` (%s): offset=`0x%08x`، size=`%d`، CRC32=`%s`، '
            'SHA-256=`%s` — **%s**' % (
                section['name'], section['label'], section['offset'],
                section['size'], section['crc32'], section['sha256'],
                section['status']))
    lines.append(
        '- دروازهٔ CI (`check.sh`): **%s**' % report['ci_gate_display'])
    lines.extend([
        '',
        '### در انتظار آزمون فیزیکی روی RHB',
        '',
        '- گام‌های باقی‌مانده: **%d از %d** (برگرفته از راهنمای نصب)' % (
            report['checklist']['remaining'], report['checklist']['total']),
        '',
    ])
    for item in report['checklist']['items']:
        marker = 'x' if item['checked'] else ' '
        lines.append('- [%s] %s' % (marker, item['text']))
    lines.extend([
        '',
        '## manifest.json',
        '',
        '| Field | Value |',
        '| --- | --- |',
    ])
    for key in (
            'format', 'release', 'garmin_label', 'hwid', 'garmin_version',
            'radio_release', 'package_size', 'package_crc32',
            'package_sha256', 'header_crc32', 'placement_mode',
            'stock_garmin_load_address', 'load_address', 'entry',
            'stock_images_untouched_during_install',
            'stock_restore_blobs_included', 'boot_record_trial_limit',
            'fallback_slot', 'bundle_format', 'bundle_version',
            'bundle_release', 'bundle_flat_image', 'bundle_commit'):
        lines.append('| `%s` | `%s` |' % (key, m[key]))
    lines.extend([
        '',
        '## بخش‌های بسته (CRC32 / SHA-256)',
        '',
        '| Section | Offset | Size | CRC32 | SHA-256 | Status |',
        '| --- | ---: | ---: | --- | --- | --- |',
    ])
    for section in report['sections']:
        lines.append('| `%s` | `0x%08x` | `%d` | `%s` | `%s` | **%s** |' % (
            section['name'], section['offset'], section['size'],
            section['crc32'], section['sha256'], section['status']))
    lines.extend([
        '',
        '## بررسی بسته',
        '',
        '- فایل بسته: `%s`' % report['package']['name'],
        '- وجود فایل: `%s`' % (
            'بله' if report['package']['exists'] else 'خیر'),
        '- اندازه/CRC32/SHA-256/هدر مطابق manifest: `%s`' % (
            'بله' if report['package']['matches_manifest'] else 'خیر'),
        '',
        '## زمینهٔ CI',
        '',
        '- Branch: `%s`' % (ctx['branch'] or '-'),
        '- Commit: `%s`' % ctx['commit'],
        '- Run: `%s`' % (ctx['run_id'] or '-'),
        '- Run URL: `%s`' % (ctx['run_url'] or '-'),
        '',
    ])
    return '\n'.join(lines)


def render_html(report):
    ctx = report['context']
    m = report['manifest']
    esc = html.escape
    manifest_rows = []
    for key in (
            'format', 'release', 'garmin_label', 'hwid', 'garmin_version',
            'radio_release', 'package_size', 'package_crc32',
            'package_sha256', 'header_crc32', 'placement_mode',
            'stock_garmin_load_address', 'load_address', 'entry',
            'stock_images_untouched_during_install',
            'stock_restore_blobs_included', 'boot_record_trial_limit',
            'fallback_slot', 'bundle_format', 'bundle_version',
            'bundle_release', 'bundle_flat_image', 'bundle_commit'):
        manifest_rows.append(
            '<tr><th><code>%s</code></th><td><code>%s</code></td></tr>' % (
                esc(key), esc(str(m[key]))))
    section_rows = []
    for section in report['sections']:
        section_rows.append(
            '<tr><td><code>%s</code><br><span class="muted">%s</span></td>'
            '<td><code>0x%08x</code></td><td>%d</td><td><code>%s</code></td>'
            '<td class="hash"><code>%s</code></td><td><span class="badge %s">'
            '%s</span></td></tr>' % (
                esc(section['name']), esc(section['label']),
                section['offset'], section['size'], esc(section['crc32']),
                esc(section['sha256']), esc(section['status']),
                esc(section['status'])))
    checklist_rows = []
    for item in report['checklist']['items']:
        mark = '&#9745;' if item['checked'] else '&#9744;'
        cls = 'done' if item['checked'] else 'pending'
        checklist_rows.append(
            '<li class="%s"><span class="check">%s</span> %s</li>' % (
                cls, mark, esc(item['text'])))
    package_ok = report['package']['matches_manifest']
    ci_class = {
        'passed': 'ok', 'failed': 'fail', 'not-recorded': 'warn'
    }[report['ci_gate']]
    verified_lines = [
        '<li>بسته و manifest: <strong>%s</strong> (<code>%s</code>)</li>' % (
            'تأیید شد' if package_ok else 'عدم تطابق یا فایل گمشده',
            esc(report['package']['name'])),
    ]
    for section in report['sections']:
        verified_lines.append(
            '<li>بخش <code>%s</code>: CRC32=<code>%s</code>، '
            'SHA-256=<code>%s</code> — <strong>%s</strong></li>' % (
                esc(section['name']), esc(section['crc32']),
                esc(section['sha256']), esc(section['status'])))
    verified_lines.append(
        '<li>دروازهٔ CI: <strong>%s</strong> (<code>%s</code>)</li>' % (
            esc(report['ci_gate_display']), esc(report['ci_gate'])))
    return '''<!doctype html>
<html lang="fa" dir="rtl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>JARMIN {label} — گزارش آمادگی نصب</title>
<style>
:root {{ color-scheme: light; }}
body {{ font-family: system-ui, -apple-system, "Segoe UI", Tahoma, sans-serif;
  margin: 0; background: #f4f6f8; color: #1b2430; line-height: 1.7; }}
main {{ max-width: 1100px; margin: 0 auto; padding: 24px; }}
h1 {{ margin: 0 0 8px; font-size: 1.7rem; }}
h2 {{ margin-top: 30px; border-bottom: 2px solid #d5dde7; padding-bottom: 6px;
  font-size: 1.2rem; }}
.card {{ background: #fff; border: 1px solid #d5dde7; border-radius: 10px;
  padding: 16px 18px; margin: 14px 0; box-shadow: 0 1px 2px rgba(0,0,0,.04); }}
.meta {{ display: grid; grid-template-columns: repeat(auto-fit, minmax(210px, 1fr));
  gap: 8px 16px; margin: 0; }}
.meta div {{ padding: 4px 0; }}
.muted {{ color: #5b6878; font-size: .88rem; }}
.badge {{ display: inline-block; padding: 2px 8px; border-radius: 999px;
  font-size: .85rem; font-weight: 600; background: #e7edf4; }}
.badge.ok, .badge.verified, .badge.passed {{ background: #d9f2e2; color: #145c32; }}
.badge.fail, .badge.mismatch, .badge.missing-package {{
  background: #fde2e2; color: #8b1c1c; }}
.badge.warn {{ background: #fff0cc; color: #6b4d00; }}
table {{ width: 100%; border-collapse: collapse; background: #fff; }}
th, td {{ border: 1px solid #d5dde7; padding: 8px 10px; text-align: right;
  vertical-align: top; }}
th {{ background: #eef2f6; font-weight: 600; }}
code {{ font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
  font-size: .86em; direction: ltr; unicode-bidi: embed; }}
.hash code {{ word-break: break-all; }}
ul.checklist {{ list-style: none; padding: 0; margin: 0; }}
ul.checklist li {{ padding: 5px 0; border-bottom: 1px solid #eef2f6; }}
ul.checklist li:last-child {{ border-bottom: 0; }}
ul.checklist .check {{ display: inline-block; width: 1.3em; color: #567; }}
ul.checklist li.pending {{ color: #3a4655; }}
ul.checklist li.done {{ color: #145c32; }}
.ok {{ color: #145c32; }}
.fail {{ color: #8b1c1c; }}
</style>
</head>
<body>
<main>
<h1>JARMIN {label} — گزارش آمادگی نصب (Install Readiness)</h1>
<p class="muted">فرمت: <code>{format}</code> · تولید UTC: <code>{generated}</code></p>
<section class="card">
  <h2>خلاصهٔ وضعیت</h2>
  <p><span class="badge {ci_class}">{overall}</span></p>
  <div class="meta">
    <div>Release: <code>{release}</code></div>
    <div>Garmin: <code>{garmin_label}</code> / HWID <code>{hwid}</code></div>
    <div>Garmin version: <code>{garmin_version}</code> / Radio: <code>{radio_release}</code></div>
    <div>Package: <code>{package_name}</code></div>
    <div>Commit: <code>{commit}</code></div>
    <div>Release tag: <code>{tag}</code></div>
    <div>دروازهٔ CI: <span class="badge {ci_class}">{ci_display}</span> (<code>{ci_result}</code>)</div>
    <div>گام‌های فیزیکی باقی‌مانده: <strong>{remaining}</strong> از {total}</div>
  </div>
</section>
<section class="card">
  <h2>تأییدشده در میزبان / CI</h2>
  <ul>
    {verified}
  </ul>
  <h2>در انتظار آزمون فیزیکی روی RHB</h2>
  <p class="muted">شواهد فیزیکی روی رادیو هنوز ثبت نشده است؛ این گام‌ها مطابق راهنمای نصب باقی مانده‌اند.</p>
  <ul class="checklist">
    {checklist}
  </ul>
</section>
<section class="card">
  <h2>manifest.json</h2>
  <table>
    <thead><tr><th>Field</th><th>Value</th></tr></thead>
    <tbody>{manifest_rows}</tbody>
  </table>
</section>
<section class="card">
  <h2>بخش‌های بسته (CRC32 / SHA-256)</h2>
  <table>
    <thead><tr><th>Section</th><th>Offset</th><th>Size</th><th>CRC32</th>
      <th>SHA-256</th><th>Status</th></tr></thead>
    <tbody>{section_rows}</tbody>
  </table>
</section>
<section class="card">
  <h2>بررسی بسته و زمینهٔ CI</h2>
  <div class="meta">
    <div>فایل بسته: <code>{package_name}</code></div>
    <div>وجود فایل: <strong>{exists}</strong></div>
    <div>تطابق با manifest: <strong>{package_matches}</strong></div>
    <div>Branch: <code>{branch}</code></div>
    <div>Run: <code>{run_id}</code></div>
    <div>Run URL: <code>{run_url}</code></div>
  </div>
</section>
</main>
</body>
</html>
'''.format(
        label=esc(ctx['garmin_label']),
        format=esc(report['format']),
        generated=esc(report['generated_utc']),
        overall=esc(report['overall']),
        release=esc(ctx['release']),
        garmin_label=esc(ctx['garmin_label']),
        hwid=esc(str(ctx['hwid'])),
        garmin_version=esc(str(ctx['garmin_version'])),
        radio_release=esc(str(ctx['radio_release'])),
        package_name=esc(report['package']['name']),
        commit=esc(ctx['commit']),
        tag=esc(ctx['tag'] or '-'),
        ci_class=ci_class,
        ci_display=esc(report['ci_gate_display']),
        ci_result=esc(report['ci_gate']),
        remaining=report['checklist']['remaining'],
        total=report['checklist']['total'],
        verified='\n    '.join(verified_lines),
        checklist='\n    '.join(checklist_rows),
        manifest_rows='\n'.join(manifest_rows),
        section_rows='\n'.join(section_rows),
        exists='بله' if report['package']['exists'] else 'خیر',
        package_matches='بله' if package_ok else 'خیر',
        branch=esc(ctx['branch'] or '-'),
        run_id=esc(ctx['run_id'] or '-'),
        run_url=esc(ctx['run_url'] or '-'),
    )


def main(argv=None):
    parser = argparse.ArgumentParser(
        description='Build the Jarmin 4.07 install-readiness report')
    parser.add_argument('--release', default='release',
                        help='directory containing manifest.json and package')
    parser.add_argument('--guide', default=str(DEFAULT_GUIDE),
                        help='install guide with physical radio checklist')
    parser.add_argument('--ci-result', default='not-recorded',
                        choices=CI_RESULTS,
                        help='CI gate result to record in the report')
    parser.add_argument('--tag', default='',
                        help='release tag (defaults to RELEASE_TAG)')
    parser.add_argument('--commit', default='',
                        help='commit (defaults to GITHUB_SHA or manifest)')
    parser.add_argument('--output-html', default='',
                        help='HTML output path (default release/install-readiness.html)')
    parser.add_argument('--output-markdown', default='',
                        help='Markdown output path (default release/install-readiness.md)')
    args = parser.parse_args(argv)
    release_dir = Path(args.release)
    commit = args.commit
    report = build_report(release_dir, args.guide, args.ci_result,
                          args.tag or os.environ.get('RELEASE_TAG', ''),
                          commit)
    html_path = Path(args.output_html) if args.output_html else \
        release_dir / 'install-readiness.html'
    md_path = Path(args.output_markdown) if args.output_markdown else \
        release_dir / 'install-readiness.md'
    if html_path.parent:
        html_path.parent.mkdir(parents=True, exist_ok=True)
    if md_path.parent:
        md_path.parent.mkdir(parents=True, exist_ok=True)
    html_path.write_text(render_html(report), encoding='utf-8')
    md_path.write_text(render_markdown(report), encoding='utf-8')
    print('PASS install readiness: overall=%s ci=%s pending_physical=%d/%d' % (
        report['overall'], report['ci_gate'],
        report['checklist']['remaining'], report['checklist']['total']))
    print('HTML: ' + str(html_path))
    print('Markdown: ' + str(md_path))
    return 0


if __name__ == '__main__':
    sys.exit(main())

"""Build a standalone HTML page from the CPU0 release startup comparison."""
import html
import json
import sys
from pathlib import Path
import html_table_filter

RELEASES = ('50.00.07', '50.01.01')


def esc(value):
    if value is None:
        return ''
    return html.escape(str(value))


def fmt_value(value):
    if value is None:
        return 'null'
    if isinstance(value, bool):
        return 'true' if value else 'false'
    if isinstance(value, (dict, list)):
        return json.dumps(value, sort_keys=True, ensure_ascii=False)
    return str(value)


def render_table(headers, rows):
    lines = ['<table><thead><tr>']
    for header in headers:
        lines.append('<th>%s</th>' % esc(header))
    lines.append('</tr></thead><tbody>')
    for row in rows:
        lines.append('<tr>')
        for value in row:
            lines.append('<td>%s</td>' % value)
        lines.append('</tr>')
    lines.append('</tbody></table>')
    return lines


def stage_text(value):
    if isinstance(value, list):
        return ' &rarr; '.join(esc(item) for item in value)
    return esc(fmt_value(value))


def diff_rows(first, second):
    rows = []
    checks = [
        ('jr_start407', 'jr_start407'),
        ('jr_front_open', 'jr_front_open'),
        ('heap.address', 'heap'),
        ('heap.size', 'heap'),
        ('startup_stages', 'startup_stages'),
        ('cpu0_sha256', 'cpu0_sha256'),
        ('garmin_sha256', 'garmin_sha256'),
    ]
    for label, field in checks:
        a = first.get(field)
        b = second.get(field)
        if field == 'heap':
            a = (first.get('heap') or {}).get(label.split('.')[-1])
            b = (second.get('heap') or {}).get(label.split('.')[-1])
        same = a == b
        status = ('<span class="pass">MATCH</span>' if same
                  else '<span class="fail">MISMATCH</span>')
        if field == 'startup_stages':
            row = [esc(label), stage_text(a), stage_text(b), status]
        else:
            row = [esc(label), esc(fmt_value(a)), esc(fmt_value(b)),
                   status]
        rows.append((label, row))
    addresses_a = first.get('addresses') or {}
    addresses_b = second.get('addresses') or {}
    if isinstance(addresses_a, dict) and isinstance(addresses_b, dict):
        for key in sorted(set(addresses_a) | set(addresses_b)):
            a = addresses_a.get(key)
            b = addresses_b.get(key)
            same = a == b
            status = ('<span class="pass">MATCH</span>' if same
                      else '<span class="fail">MISMATCH</span>')
            rows.append(('addresses.' + key, [
                esc('addresses.%s' % key), esc(fmt_value(a)),
                esc(fmt_value(b)), status]))
    return [row for _label, row in rows]


def build_html(report, source_path):
    releases = report.get('releases') if isinstance(report, dict) \
        else None
    if not isinstance(releases, dict):
        releases = {}
    names = [name for name in RELEASES if name in releases]
    for name in sorted(releases):
        if name not in names:
            names.append(name)
    while len(names) < 2:
        names.append('missing-side-%d' % (len(names) + 1))
    first_name, second_name = names[0], names[1]
    first = releases.get(first_name) if isinstance(
        releases.get(first_name), dict) else {}
    second = releases.get(second_name) if isinstance(
        releases.get(second_name), dict) else {}
    comparison = report.get('comparison') if isinstance(report, dict) \
        else None
    if not isinstance(comparison, dict):
        comparison = {}
    differences = comparison.get('differences') or {}
    lines = [
        '<!doctype html>',
        '<html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width, initial-scale=1">',
        '<title>CPU0 Release Comparison</title>',
        '<style>',
        'body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;'
        'margin:24px;color:#17202a;background:#f7f9fb}',
        'h1{font-size:1.6rem;margin:0 0 12px}',
        'h2{font-size:1.15rem;margin:26px 0 8px;border-bottom:1px solid #d5dbe2;'
        'padding-bottom:4px}',
        '.cards{display:grid;grid-template-columns:repeat(auto-fit,'
        'minmax(280px,1fr));gap:12px;margin:12px 0 20px}',
        '.card{background:#fff;border:1px solid #d5dbe2;border-radius:6px;'
        'padding:12px 14px}',
        '.card-title{font-size:.9rem;font-weight:700;letter-spacing:.03em;'
        'color:#22313f;margin-bottom:6px}',
        '.badge{display:inline-block;padding:3px 8px;border-radius:4px;'
        'font-weight:700;color:#fff}',
        '.pass{background:#1e7e34;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.fail{background:#b02a37;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.warn{background:#8a6d00;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:700}',
        '.meta{font-size:.82rem;color:#4a5560}',
        'table{border-collapse:collapse;width:100%;background:#fff;'
        'font-size:.88rem;margin:8px 0 18px}',
        'th,td{border:1px solid #d5dbe2;padding:5px 7px;text-align:left;'
        'vertical-align:top;word-break:break-word}',
        'th{background:#eef2f6}',
        'code{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;'
        'font-size:.84rem}',
        html_table_filter.STYLE,
        '</style></head><body>',
        '<h1>CPU0 Release Comparison</h1>',
        html_table_filter.TOOLBAR,
    ]
    if not releases:
        lines.append('<p>No CPU0 startup comparison data was found.</p>')
    lines.append('<div class="cards">')
    for name in (first_name, second_name):
        side = releases.get(name) if isinstance(releases.get(name), dict) \
            else {}
        start_result = side.get('jr_start407')
        front_open = side.get('jr_front_open')
        start_ok = start_result == 0
        front_ok = front_open == 0
        heap = side.get('heap') if isinstance(side.get('heap'), dict) else {}
        lines.append(
            '<div class="card"><div class="card-title">%s</div>' %
            esc(name))
        lines.append(
            '<p><span class="badge %s">%s</span> jr_start407=%s</p>' % (
                'pass' if start_ok else 'fail',
                'START OK' if start_ok else 'START FAILED',
                esc(fmt_value(start_result))))
        lines.append(
            '<p><span class="badge %s">%s</span> jr_front_open=%s</p>' % (
                'pass' if front_ok else 'fail',
                'FRONT OPEN' if front_ok else 'FRONT FAILED',
                esc(fmt_value(front_open))))
        lines.append(
            '<p class="meta">Heap: <code>%s</code> (%s bytes)</p>' % (
                esc(heap.get('address') or '-'),
                esc(heap.get('size') if heap.get('size') is not None
                    else '-')))
        lines.append(
            '<p class="meta">Garmin: <code>%s</code></p>' %
            esc(str(side.get('garmin_sha256') or '-')[:16]))
        lines.append(
            '<p class="meta">CPU0: <code>%s</code></p>' %
            esc(str(side.get('cpu0_sha256') or '-')[:16]))
        lines.append('</div>')
    lines.append('</div>')
    lines.append(
        '<p class="meta">Comparison report: <code>%s</code> &middot; '
        'CPU0 releases distinct=%s &middot; same Garmin firmware=%s</p>' % (
            esc(source_path),
            esc(fmt_value(report.get('cpu0_releases_distinct')
                          if isinstance(report, dict) else None)),
            esc(fmt_value(report.get('same_garmin_firmware')
                          if isinstance(report, dict) else None))))
    if differences:
        lines.append(
            '<p><span class="warn">%d differing section(s):</span> %s</p>' % (
                len(differences),
                esc(', '.join(sorted(differences)))))
    else:
        lines.append('<p><span class="pass">No differences</span> between '
                     'the two CPU0 releases.</p>')
    lines.append('<h2>Differences</h2>')
    rows = diff_rows(first, second)
    if not rows:
        lines.append('<p>No comparison rows available.</p>')
    else:
        lines.extend(render_table(
            ['Section', 'Value %s' % first_name,
             'Value %s' % second_name, 'Status'], rows))
    lines.append(html_table_filter.SCRIPT)
    lines.append('</body></html>')
    return '\n'.join(lines) + '\n'


def main(argv):
    report_path = Path('start407-comparison.json')
    output_path = Path('start407-comparison.html')
    positionals = []
    index = 1
    while index < len(argv):
        if argv[index] == '--output' and index + 1 < len(argv):
            output_path = Path(argv[index + 1])
            index += 2
        else:
            positionals.append(argv[index])
            index += 1
    if positionals:
        report_path = Path(positionals[0])
    if len(positionals) > 1:
        output_path = Path(positionals[1])
    try:
        report = json.loads(report_path.read_text())
    except (OSError, ValueError) as error:
        print('cannot read CPU0 comparison report %s: %s' %
              (report_path, error), file=sys.stderr)
        return 2
    if not isinstance(report, dict):
        print('CPU0 comparison report is not an object', file=sys.stderr)
        return 2
    output_path.write_text(build_html(report, report_path))
    print('PASS CPU0 comparison HTML: releases=%s output=%s' % (
        ','.join(sorted((report.get('releases') or {}).keys())),
        output_path))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

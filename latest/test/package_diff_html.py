"""Build a standalone HTML page from a chain package comparison report."""
import html
import json
import sys
from pathlib import Path
import html_table_filter


def esc(value):
    if value is None:
        return ''
    return html.escape(str(value))


def fmt_value(value):
    if value is None:
        return 'null'
    if isinstance(value, (dict, list)):
        return json.dumps(value, sort_keys=True, ensure_ascii=False)
    if isinstance(value, bool):
        return 'true' if value else 'false'
    return str(value)


def fmt_seconds(value):
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        return '%.3f' % float(value)
    return '-'


def fmt_delta(value):
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        return '%+.3f' % float(value)
    return '-'


def fmt_percent(value):
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        return '%+.1f%%' % float(value)
    return '-'


def timing_budget_text(entry):
    first = entry.get('first_budget_seconds')
    second = entry.get('second_budget_seconds')
    first_text = fmt_seconds(first)
    second_text = fmt_seconds(second)
    if first_text != '-' and second_text != '-' and first_text != second_text:
        return '%s &rarr; %s' % (first_text, second_text)
    if second_text != '-':
        return second_text
    return first_text


def timing_status_text(entry):
    first = entry.get('first_budget_status')
    second = entry.get('second_budget_status')
    if first and second and first != second:
        return '%s &rarr; %s' % (esc(first), esc(second))
    if second:
        return esc(second)
    if first:
        return esc(first)
    return '-'


def timing_result_html(entry):
    if entry.get('budget_lost'):
        return '<span class="warn">WARNING: BUDGET LOST</span>'
    if entry.get('budget_exceeded'):
        return '<span class="warn">WARNING: OVER BUDGET</span>'
    if entry.get('significant_slowdown'):
        return '<span class="warn">WARNING: SLOWDOWN</span>'
    if entry.get('presence') == 'removed':
        return 'removed'
    if entry.get('presence') == 'added':
        return 'added'
    return '<span class="pass">OK</span>'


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


def build_html(report, source_path):
    first = report.get('first', {})
    second = report.get('second', {})
    added = report.get('added', [])
    removed = report.get('removed', [])
    changed = report.get('changed', [])
    summary_differences = report.get('summary_differences', {})
    warnings = report.get('warnings', [])
    signatures = report.get('signatures', {})
    status_class = 'pass' if report.get('valid') else 'fail'
    status_text = 'VALID' if report.get('valid') else 'INVALID'
    lines = [
        '<!doctype html>',
        '<html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width, initial-scale=1">',
        '<title>Package Comparison Report</title>',
        '<style>',
        'body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;'
        'margin:24px;color:#17202a;background:#f7f9fb}',
        'h1{font-size:1.6rem;margin:0 0 12px}',
        'h2{font-size:1.15rem;margin:26px 0 8px;border-bottom:1px solid #d5dbe2;'
        'padding-bottom:4px}',
        '.pass{background:#1e7e34;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.fail{background:#b02a37;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.warn{background:#8a6d00;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:700}',
        'table{border-collapse:collapse;width:100%;background:#fff;'
        'font-size:.88rem;margin:8px 0 18px}',
        'th,td{border:1px solid #d5dbe2;padding:5px 7px;text-align:left;'
        'vertical-align:top;word-break:break-word}',
        'th{background:#eef2f6}',
        'code{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;'
        'font-size:.84rem}',
        html_table_filter.STYLE,
        '</style></head><body>',
        '<h1>Package Comparison Report</h1>',
        html_table_filter.TOOLBAR,
        '<p><span class="%s">%s</span> &nbsp; '
        'has_differences=%s &nbsp; compatible=%s</p>' %
        (status_class, status_text, esc(report.get('has_differences')),
         esc(report.get('compatible'))),
        '<table><tbody>',
        '<tr><th>First package</th><td>%s</td></tr>' %
        esc(first.get('package', '')),
        '<tr><th>Second package</th><td>%s</td></tr>' %
        esc(second.get('package', '')),
        '<tr><th>Comparison report</th><td>%s</td></tr>' %
        esc(source_path),
        '<tr><th>First signature</th><td>%s</td></tr>' %
        esc((signatures.get('first') or {}).get('status', '')),
        '<tr><th>Second signature</th><td>%s</td></tr>' %
        esc((signatures.get('second') or {}).get('status', '')),
        '<tr><th>Unchanged files</th><td>%s</td></tr>' %
        esc(report.get('unchanged_files', 0)),
        '</tbody></table>',
        '<h2>Added Files (%d)</h2>' % len(added),
    ]
    if not added:
        lines.append('<p>No files were added.</p>')
    else:
        rows = []
        for item in added:
            rows.append([esc(item.get('path', '')),
                         esc(item.get('size', '')),
                         '<code>%s</code>' % esc(item.get('sha256', ''))])
        lines.extend(render_table(['Path', 'Size', 'SHA-256'], rows))
    lines.append('<h2>Removed Files (%d)</h2>' % len(removed))
    if not removed:
        lines.append('<p>No files were removed.</p>')
    else:
        rows = []
        for item in removed:
            rows.append([esc(item.get('path', '')),
                         esc(item.get('size', '')),
                         '<code>%s</code>' % esc(item.get('sha256', ''))])
        lines.extend(render_table(['Path', 'Size', 'SHA-256'], rows))
    lines.append('<h2>Changed Files (%d)</h2>' % len(changed))
    if not changed:
        lines.append('<p>No files changed.</p>')
    else:
        rows = []
        for item in changed:
            first_value = item.get('first') or {}
            second_value = item.get('second') or {}
            rows.append([
                esc(item.get('path', '')),
                esc(', '.join(str(x) for x in item.get('fields', []))),
                esc(first_value.get('size', '')),
                '<code>%s</code>' % esc(first_value.get('sha256', '')),
                esc(second_value.get('size', '')),
                '<code>%s</code>' % esc(second_value.get('sha256', '')),
            ])
        lines.extend(render_table(
            ['Path', 'Changed fields', 'First size', 'First SHA-256',
             'Second size', 'Second SHA-256'], rows))
    timing = report.get('timing_comparison')
    lines.append('<h2>Timing Comparison</h2>')
    timing_stages = (timing.get('stages')
                     if isinstance(timing, dict) else None)
    if not isinstance(timing_stages, list) or not timing_stages:
        lines.append('<p>No chain-timings.json stage timings were found in '
                     'the packages.</p>')
    else:
        if isinstance(timing, dict) and not timing.get('available'):
            lines.append('<p><span class="warn">WARNING: chain-timings.json '
                         'is missing from one of the packages; comparison is '
                         'partial.</span></p>')
        regressions = [
            entry for entry in timing_stages
            if isinstance(entry, dict) and (
                entry.get('budget_lost') or entry.get('budget_exceeded') or
                entry.get('significant_slowdown'))]
        if regressions:
            lines.append('<p><span class="warn">%d timing warning(s):</span> '
                         '%s</p>' % (
                             len(regressions),
                             esc(', '.join(str(entry.get('stage') or 'stage')
                                           for entry in regressions))))
        rows = []
        for entry in timing_stages:
            if not isinstance(entry, dict):
                continue
            rows.append([
                esc(entry.get('stage', '')),
                esc(fmt_seconds(entry.get('first_seconds'))),
                esc(fmt_seconds(entry.get('second_seconds'))),
                esc(fmt_delta(entry.get('delta_seconds'))),
                esc(fmt_percent(entry.get('percent_change'))),
                timing_budget_text(entry),
                timing_status_text(entry),
                timing_result_html(entry),
            ])
        lines.extend(render_table(
            ['Stage', 'Previous (s)', 'Current (s)', 'Delta (s)',
             'Change (%)', 'Budget (s)', 'Budget status', 'Result'], rows))
    coverage_cells = report.get('coverage_matrix_comparison')
    lines.append('<h2>Coverage Matrix Cell Changes</h2>')
    coverage_documents = (coverage_cells.get('documents')
                          if isinstance(coverage_cells, dict) else None)
    if not isinstance(coverage_documents, list) or not coverage_documents:
        lines.append('<p>No coverage matrix reports were found in the '
                     'packages.</p>')
    else:
        rows = []
        for document in coverage_documents:
            if not isinstance(document, dict):
                continue
            doc_name = document.get('document', '')
            if document.get('presence'):
                rows.append([
                    esc(doc_name), '<span class="warn">%s</span>' %
                    esc(document.get('presence')),
                    '<em>report</em>', '-', ''])
            for item in document.get('added', []) or []:
                if not isinstance(item, dict):
                    continue
                rows.append([
                    esc(doc_name), '<span class="pass">ADDED</span>',
                    esc(item.get('label', '')),
                    '<code>%s</code>' % esc(fmt_value(item.get('provenance'))),
                    esc(item.get('count', ''))])
            for item in document.get('removed', []) or []:
                if not isinstance(item, dict):
                    continue
                rows.append([
                    esc(doc_name), '<span class="warn">REMOVED</span>',
                    esc(item.get('label', '')),
                    '<code>%s</code>' % esc(fmt_value(item.get('provenance'))),
                    esc(item.get('count', ''))])
            for item in document.get('changed', []) or []:
                if not isinstance(item, dict):
                    continue
                fields = ', '.join(
                    str(field.get('field')) for field in item.get('fields', [])
                    if isinstance(field, dict))
                rows.append([
                    esc(doc_name), '<span class="warn">CHANGED</span>',
                    esc(item.get('label', '')),
                    '<code>%s</code>' % esc(fmt_value(item.get('provenance'))),
                    esc(fields)])
            for item in document.get('coverage_lost', []) or []:
                if not isinstance(item, dict):
                    continue
                rows.append([
                    esc(doc_name), '<span class="warn">COVERAGE LOST</span>',
                    '%s/%s' % (esc(item.get('dimension', '')),
                               esc(item.get('label', ''))),
                    '<code>%s</code>' % esc(fmt_value(item.get('provenance'))),
                    ''])
            for item in document.get('coverage_gained', []) or []:
                if not isinstance(item, dict):
                    continue
                rows.append([
                    esc(doc_name), '<span class="pass">COVERAGE GAINED</span>',
                    '%s/%s' % (esc(item.get('dimension', '')),
                               esc(item.get('label', ''))),
                    '<code>%s</code>' % esc(fmt_value(item.get('provenance'))),
                    ''])
        if not rows:
            lines.append('<p>No coverage matrix cell changes between the '
                         'packages.</p>')
        else:
            lines.extend(render_table(
                ['Report', 'Change', 'Cell', 'First coverage provenance',
                 'Details'], rows))
    for category in ('coverage', 'divergence', 'validation'):
        title = category.capitalize()
        entries = summary_differences.get(category, {})
        lines.append('<h2>%s Summary Differences</h2>' % title)
        if not entries:
            lines.append('<p>No %s report differences.</p>' %
                         esc(category))
            continue
        rows = []
        for report_path, entry in sorted(entries.items()):
            differences = entry.get('differences') or {}
            if not differences:
                rows.append([esc(report_path), '<em>none</em>',
                             '<em>none</em>', ''])
                continue
            for field, values in sorted(differences.items()):
                if isinstance(values, dict):
                    first_text = fmt_value(values.get('first'))
                    second_text = fmt_value(values.get('second'))
                else:
                    first_text = fmt_value(values)
                    second_text = ''
                rows.append([
                    esc(report_path), esc(field),
                    '<code>%s</code>' % esc(first_text),
                    '<code>%s</code>' % esc(second_text),
                ])
        lines.extend(render_table(
            ['Report', 'Field', 'First value', 'Second value'], rows))
    if warnings:
        lines.append('<h2>Warnings (%d)</h2>' % len(warnings))
        rows = [[esc(json.dumps(item, sort_keys=True))]
                for item in warnings]
        lines.extend(render_table(['Warning'], rows))
    lines.append(html_table_filter.SCRIPT)
    lines.append('</body></html>')
    return '\n'.join(lines) + '\n'


def main(argv):
    report_path = Path('chain-package-diff.json')
    output_path = Path('chain-package-diff.html')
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
        print('cannot read comparison report %s: %s' %
              (report_path, error), file=sys.stderr)
        return 2
    if not isinstance(report, dict):
        print('comparison report is not an object', file=sys.stderr)
        return 2
    output_path.write_text(build_html(report, report_path))
    print('PASS package comparison HTML: added=%d removed=%d changed=%d '
          'output=%s' %
          (len(report.get('added', [])), len(report.get('removed', [])),
           len(report.get('changed', [])), output_path))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

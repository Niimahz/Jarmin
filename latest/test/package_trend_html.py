"""Build a standalone HTML page from a chain package trend report."""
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


def package_columns(report):
    packages = report.get('packages')
    if not isinstance(packages, list):
        packages = []
    columns = []
    seen = set()
    for index, entry in enumerate(packages):
        if not isinstance(entry, dict):
            continue
        package = entry.get('package')
        if not isinstance(package, str) or not package:
            continue
        position = entry.get('position', index)
        try:
            position = int(position)
        except (TypeError, ValueError):
            position = index
        name = Path(package).name
        label = '%d: %s' % (position, name) if name else \
            'package %d' % position
        columns.append(dict(position=position, package=package,
                            label=label))
        seen.add(package)
    if not columns:
        reports = report.get('reports')
        if isinstance(reports, list):
            for index, entry in enumerate(reports):
                if not isinstance(entry, dict):
                    continue
                package = entry.get('to_package')
                if not isinstance(package, str) or not package or \
                        package in seen:
                    continue
                seen.add(package)
                name = Path(package).name
                columns.append(dict(
                    position=len(columns), package=package,
                    label='%d: %s' % (len(columns),
                                      name or 'package %d' % len(columns))))
    return columns


def file_change_tables(items, kind):
    lines = []
    if not isinstance(items, list) or not items:
        lines.append('<p>No files were %s.</p>' %
                     ({'added': 'added', 'removed': 'removed',
                       'changed': 'changed'}.get(kind, kind)))
        return lines
    rows = []
    if kind == 'changed':
        for item in items:
            if not isinstance(item, dict):
                continue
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
    else:
        for item in items:
            if not isinstance(item, dict):
                continue
            rows.append([
                esc(item.get('path', '')),
                esc(item.get('size', '')),
                '<code>%s</code>' % esc(item.get('sha256', '')),
            ])
        lines.extend(render_table(['Path', 'Size', 'SHA-256'], rows))
    return lines


def build_html(report, source_path):
    files_trend = report.get('trend', {})
    if not isinstance(files_trend, dict):
        files_trend = {}
    files = files_trend.get('files')
    if not isinstance(files, dict):
        files = {}
    steps = report.get('steps')
    if not isinstance(steps, list):
        steps = []
    reports = report.get('reports')
    if not isinstance(reports, list):
        reports = []
    columns = package_columns(report)
    status_class = 'pass' if report.get('valid') else 'fail'
    status_text = 'PASS' if report.get('valid') else 'FAIL'
    lines = [
        '<!doctype html>',
        '<html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width, initial-scale=1">',
        '<title>Package Trend Report</title>',
        '<style>',
        'body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;'
        'margin:24px;color:#17202a;background:#f7f9fb}',
        'h1{font-size:1.6rem;margin:0 0 12px}',
        'h2{font-size:1.15rem;margin:26px 0 8px;border-bottom:1px solid #d5dbe2;'
        'padding-bottom:4px}',
        'h3{font-size:1rem;margin:18px 0 6px}',
        '.pass{background:#1e7e34;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.fail{background:#b02a37;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        'table{border-collapse:collapse;width:100%;background:#fff;'
        'font-size:.88rem;margin:8px 0 18px}',
        'th,td{border:1px solid #d5dbe2;padding:5px 7px;text-align:left;'
        'vertical-align:top;word-break:break-word}',
        'th{background:#eef2f6}',
        'code{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;'
        'font-size:.84rem}',
        html_table_filter.STYLE,
        '</style></head><body>',
        '<h1>Package Trend Report</h1>',
        html_table_filter.TOOLBAR,
        '<p><span class="%s">%s</span> &nbsp; '
        'has_differences=%s &nbsp; compatible=%s &nbsp; '
        'summary_changed=%s</p>' %
        (status_class, status_text, esc(report.get('has_differences')),
         esc(report.get('compatible')),
         esc(files_trend.get('summary_changed'))),
        '<table><tbody>',
        '<tr><th>Trend format</th><td>%s</td></tr>' %
        esc(report.get('format', '')),
        '<tr><th>Trend report</th><td>%s</td></tr>' % esc(source_path),
        '<tr><th>Comparison reports</th><td>%d</td></tr>' % len(reports),
        '<tr><th>Packages</th><td>%d</td></tr>' % len(columns),
        '<tr><th>Cumulative added</th><td>%s</td></tr>' %
        esc(len((files.get('cumulative') or {}).get('added', []))
            if isinstance(files.get('cumulative'), dict) else 'n/a'),
        '<tr><th>Cumulative removed</th><td>%s</td></tr>' %
        esc(len((files.get('cumulative') or {}).get('removed', []))
            if isinstance(files.get('cumulative'), dict) else 'n/a'),
        '<tr><th>Cumulative changed</th><td>%s</td></tr>' %
        esc(len((files.get('cumulative') or {}).get('changed', []))
            if isinstance(files.get('cumulative'), dict) else 'n/a'),
        '</tbody></table>',
    ]

    lines.append('<h2>Packages (%d)</h2>' % len(columns))
    if not columns:
        lines.append('<p>No packages are present in the trend report.</p>')
    else:
        rows = []
        package_entries = report.get('packages')
        if not isinstance(package_entries, list):
            package_entries = []
        entry_by_package = {}
        for entry in package_entries:
            if isinstance(entry, dict) and isinstance(entry.get('package'),
                                                       str):
                entry_by_package[entry['package']] = entry
        for column in columns:
            entry = entry_by_package.get(column['package']) or {}
            rows.append([
                esc(column['position']),
                esc(column['package']),
                esc(entry.get('files', '')),
                esc(entry.get('valid', '')),
                esc(entry.get('compatible', '')),
                esc(entry.get('package_size', '')),
                '<code>%s</code>' % esc(entry.get('package_sha256', '')),
            ])
        lines.extend(render_table(
            ['Position', 'Package', 'Files', 'Valid', 'Compatible',
             'Size', 'SHA-256'], rows))

    warnings = []
    for warning in report.get('warnings', []) or []:
        if isinstance(warning, dict):
            entry = dict(warning)
            entry.setdefault('source', 'trend')
            warnings.append(entry)
    for warning in report.get('input_warnings', []) or []:
        if isinstance(warning, dict):
            entry = dict(warning)
            entry.setdefault('source', 'comparison')
            warnings.append(entry)
    if warnings:
        lines.append('<h2>Warnings (%d)</h2>' % len(warnings))
        rows = [[esc(json.dumps(item, sort_keys=True))] for item in warnings]
        lines.extend(render_table(['Warning'], rows))

    cumulative = files.get('cumulative')
    lines.append('<h2>Cumulative File Changes</h2>')
    if not isinstance(cumulative, dict):
        lines.append('<p>No cumulative file changes are present; the '
                     'comparison reports are not linked into a chain.</p>')
    else:
        lines.append(
            '<p>From <code>%s</code> to <code>%s</code>:</p>' %
            (esc(cumulative.get('from_package', '')),
             esc(cumulative.get('to_package', ''))))
        lines.append('<h3>Added Files (%d)</h3>' %
                     len(cumulative.get('added', []) or []))
        lines.extend(file_change_tables(cumulative.get('added'), 'added'))
        lines.append('<h3>Removed Files (%d)</h3>' %
                     len(cumulative.get('removed', []) or []))
        lines.extend(file_change_tables(cumulative.get('removed'), 'removed'))
        lines.append('<h3>Changed Files (%d)</h3>' %
                     len(cumulative.get('changed', []) or []))
        lines.extend(file_change_tables(cumulative.get('changed'), 'changed'))

    lines.append('<h2>Step File Changes</h2>')
    per_step = files.get('per_step')
    if not isinstance(per_step, list) or not per_step:
        lines.append('<p>No per-step file changes are recorded.</p>')
    else:
        rows = []
        for position, item in enumerate(per_step, 1):
            if not isinstance(item, dict):
                continue
            rows.append([
                esc(position),
                esc(item.get('comparison', '')),
                esc(item.get('from_package', '')),
                esc(item.get('to_package', '')),
                esc(item.get('added', 0)),
                esc(item.get('removed', 0)),
                esc(item.get('changed', 0)),
                esc(item.get('unchanged_files', '')),
            ])
        lines.extend(render_table(
            ['Step', 'Comparison', 'From package', 'To package', 'Added',
             'Removed', 'Changed', 'Unchanged files'], rows))
    if steps:
        for position, step in enumerate(steps, 1):
            if not isinstance(step, dict):
                continue
            step_index = step.get('index', position - 1)
            lines.append(
                '<h3>Step %s: %s &rarr; %s</h3>' %
                (esc(step_index), esc(step.get('from_package', '')),
                 esc(step.get('to_package', ''))))
            lines.append(
                '<p>Comparison: <code>%s</code> &nbsp; summary changes: '
                'coverage=%s divergence=%s validation=%s</p>' %
                (esc(step.get('comparison', '')),
                 esc(((step.get('summary_changes') or {}).get(
                     'coverage') or {}).get('count', 0)),
                 esc(((step.get('summary_changes') or {}).get(
                     'divergence') or {}).get('count', 0)),
                 esc(((step.get('summary_changes') or {}).get(
                     'validation') or {}).get('count', 0))))
            lines.append('<p><strong>Added (%d)</strong></p>' %
                         len(step.get('added', []) or []))
            lines.extend(file_change_tables(step.get('added'), 'added'))
            lines.append('<p><strong>Removed (%d)</strong></p>' %
                         len(step.get('removed', []) or []))
            lines.extend(file_change_tables(step.get('removed'), 'removed'))
            lines.append('<p><strong>Changed (%d)</strong></p>' %
                         len(step.get('changed', []) or []))
            lines.extend(file_change_tables(step.get('changed'), 'changed'))

    position_by_package = {}
    for column in columns:
        position_by_package[column['package']] = column['position']

    for category in ('coverage', 'divergence', 'validation'):
        title = category.capitalize()
        section = files_trend.get(category)
        if not isinstance(section, dict):
            section = {}
        documents = section.get('documents')
        if not isinstance(documents, dict):
            documents = {}
        lines.append('<h2>%s Summary Trend</h2>' % title)
        if not documents:
            lines.append('<p>No %s summary trend found.</p>' %
                         esc(category))
            continue
        lines.append(
            '<p>Changed documents: %d &nbsp; changed fields: %s</p>' %
            (len(section.get('changed_documents', []) or []),
             esc(', '.join(str(x) for x in
                           section.get('changed_fields', []) or []) or
                 'none')))
        rows = []
        for document_path in sorted(documents):
            entry = documents[document_path]
            if not isinstance(entry, dict):
                continue
            for item in entry.get('packages', []) or []:
                if not isinstance(item, dict):
                    continue
                package = item.get('package', '')
                position = position_by_package.get(package, '')
                summary = item.get('summary')
                if item.get('present') and summary is not None:
                    summary_text = '<code>%s</code>' % esc(
                        fmt_value(summary))
                else:
                    summary_text = '<em>absent</em>'
                rows.append([
                    esc(document_path),
                    esc(position),
                    esc(package),
                    esc('true' if item.get('present') else 'false'),
                    summary_text,
                ])
        if rows:
            lines.extend(render_table(
                ['Document', 'Position', 'Package', 'Present', 'Summary'],
                rows))
        change_headers = ['Document', 'Field', 'Direction']
        for column in columns:
            change_headers.append(column['label'])
        change_rows = []
        for document_path in sorted(documents):
            entry = documents[document_path]
            if not isinstance(entry, dict):
                continue
            for change in entry.get('changes', []) or []:
                if not isinstance(change, dict):
                    continue
                values_by_package = {}
                for value in change.get('values', []) or []:
                    if isinstance(value, dict):
                        values_by_package[value.get('package')] = value
                row = [
                    esc(document_path),
                    esc(change.get('field', '')),
                    esc(change.get('direction', '')),
                ]
                for column in columns:
                    value = values_by_package.get(column['package'])
                    if not isinstance(value, dict) or \
                            not value.get('present'):
                        row.append('<em>absent</em>')
                    else:
                        row.append('<code>%s</code>' % esc(
                            fmt_value(value.get('value'))))
                change_rows.append(row)
        if change_rows:
            lines.extend(render_table(change_headers, change_rows))
        else:
            lines.append('<p>No %s summary fields changed across the '
                         'packages.</p>' % esc(category))

    lines.append(html_table_filter.SCRIPT)
    lines.append('</body></html>')
    return '\n'.join(lines) + '\n'


def main(argv):
    report_path = Path('chain-package-trend.json')
    output_path = Path('chain-package-trend.html')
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
        print('cannot read trend report %s: %s' %
              (report_path, error), file=sys.stderr)
        return 2
    if not isinstance(report, dict):
        print('trend report is not an object', file=sys.stderr)
        return 2
    output_path.write_text(build_html(report, report_path))
    print('PASS package trend HTML: packages=%d reports=%d output=%s' %
          (len(report.get('packages', []) or []),
           len(report.get('reports', []) or []), output_path))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

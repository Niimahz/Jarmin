"""Build a Markdown summary of a chain package trend report for PRs."""
import json
import sys
from pathlib import Path


def md(value):
    if value is None:
        return ''
    text = str(value)
    text = text.replace('\\', '\\\\')
    text = text.replace('|', '\\|')
    text = text.replace('\r', ' ').replace('\n', '<br>')
    return text


def fmt_value(value):
    if value is None:
        return 'null'
    if isinstance(value, (dict, list)):
        return json.dumps(value, sort_keys=True, ensure_ascii=False)
    if isinstance(value, bool):
        return 'true' if value else 'false'
    return str(value)


def md_table(headers, rows):
    lines = ['| ' + ' | '.join(md(h) for h in headers) + ' |',
             '| ' + ' | '.join('---' for _ in headers) + ' |']
    for row in rows:
        lines.append('| ' + ' | '.join(md(cell) for cell in row) + ' |')
    return lines


def package_columns(report):
    packages = report.get('packages')
    if not isinstance(packages, list):
        packages = []
    columns = []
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
    return columns


def file_change_lines(items, kind):
    if not isinstance(items, list) or not items:
        return ['_No files %s._' % kind]
    if kind == 'changed':
        rows = []
        for item in items:
            if not isinstance(item, dict):
                continue
            first_value = item.get('first') or {}
            second_value = item.get('second') or {}
            rows.append([
                item.get('path', ''),
                ', '.join(str(x) for x in item.get('fields', [])),
                first_value.get('size', ''),
                first_value.get('sha256', ''),
                second_value.get('size', ''),
                second_value.get('sha256', '')])
        return md_table(
            ['Path', 'Changed fields', 'First size', 'First SHA-256',
             'Second size', 'Second SHA-256'], rows)
    rows = []
    for item in items:
        if not isinstance(item, dict):
            continue
        rows.append([item.get('path', ''), item.get('size', ''),
                     item.get('sha256', '')])
    return md_table(['Path', 'Size', 'SHA-256'], rows)


def build_markdown(report, source_path):
    trend_block = report.get('trend')
    if not isinstance(trend_block, dict):
        trend_block = {}
    files = trend_block.get('files')
    if not isinstance(files, dict):
        files = {}
    steps = report.get('steps')
    if not isinstance(steps, list):
        steps = []
    reports = report.get('reports')
    if not isinstance(reports, list):
        reports = []
    columns = package_columns(report)
    cumulative = files.get('cumulative')
    lines = [
        '# Package Trend Summary',
        '',
        '- Trend format: `%s`' % md(report.get('format', '')),
        '- Trend report: `%s`' % md(source_path),
        '- Status: **%s** (valid=%s, compatible=%s, '
        'has_differences=%s)' % (
            'PASS' if report.get('valid') else 'FAIL',
            md(report.get('valid')), md(report.get('compatible')),
            md(report.get('has_differences'))),
        '- Comparison reports: %d, packages: %d' %
        (len(reports), len(columns)),
        '- Summary changed across packages: %s' %
        md(files.get('summary_changed')),
    ]
    if isinstance(cumulative, dict):
        lines.append(
            '- Cumulative changes: added=%d, removed=%d, changed=%d' %
            (len(cumulative.get('added', []) or []),
             len(cumulative.get('removed', []) or []),
             len(cumulative.get('changed', []) or [])))
    else:
        lines.append('- Cumulative changes: not available (reports are not '
                     'linked into a chain)')
    lines.extend(['', '## Packages (%d)' % len(columns), ''])
    if columns:
        package_entries = report.get('packages')
        if not isinstance(package_entries, list):
            package_entries = []
        entry_by_package = {}
        for entry in package_entries:
            if isinstance(entry, dict) and isinstance(entry.get('package'),
                                                       str):
                entry_by_package[entry['package']] = entry
        rows = []
        for column in columns:
            entry = entry_by_package.get(column['package']) or {}
            rows.append([
                column['position'], column['package'],
                entry.get('files', ''), entry.get('valid', ''),
                entry.get('compatible', '')])
        lines.extend(md_table(
            ['Position', 'Package', 'Files', 'Valid', 'Compatible'], rows))
    else:
        lines.append('_No packages are present in the trend report._')

    warnings = []
    for warning in report.get('warnings', []) or []:
        if isinstance(warning, dict):
            warnings.append(dict(warning, source='trend'))
    for warning in report.get('input_warnings', []) or []:
        if isinstance(warning, dict):
            warnings.append(dict(warning, source='comparison'))
    if warnings:
        lines.extend(['', '## Warnings (%d)' % len(warnings), ''])
        lines.extend(md_table(
            ['Warning'],
            [[json.dumps(item, sort_keys=True)] for item in warnings]))

    lines.extend(['', '## Cumulative File Changes', ''])
    if isinstance(cumulative, dict):
        lines.append('From `%s` to `%s`.' % (
            md(cumulative.get('from_package', '')),
            md(cumulative.get('to_package', ''))))
        lines.extend(['', '### Added Files (%d)' %
                      len(cumulative.get('added', []) or [])])
        lines.extend(file_change_lines(cumulative.get('added'), 'added'))
        lines.extend(['', '### Removed Files (%d)' %
                      len(cumulative.get('removed', []) or [])])
        lines.extend(file_change_lines(cumulative.get('removed'), 'removed'))
        lines.extend(['', '### Changed Files (%d)' %
                      len(cumulative.get('changed', []) or [])])
        lines.extend(file_change_lines(cumulative.get('changed'), 'changed'))
    else:
        lines.append('_No cumulative file changes are present; the '
                     'comparison reports are not linked into a chain._')

    lines.extend(['', '## Step File Changes', ''])
    per_step = files.get('per_step')
    if not isinstance(per_step, list) or not per_step:
        lines.append('_No per-step file changes are recorded._')
    else:
        rows = []
        for position, item in enumerate(per_step, 1):
            if not isinstance(item, dict):
                continue
            rows.append([
                position, item.get('comparison', ''),
                item.get('from_package', ''), item.get('to_package', ''),
                item.get('added', 0), item.get('removed', 0),
                item.get('changed', 0),
                item.get('unchanged_files', '')])
        lines.extend(md_table(
            ['Step', 'Comparison', 'From package', 'To package', 'Added',
             'Removed', 'Changed', 'Unchanged files'], rows))
    for position, step in enumerate(steps, 1):
        if not isinstance(step, dict):
            continue
        step_index = step.get('index', position - 1)
        lines.extend([
            '',
            '### Step %s: %s -> %s' % (
                md(step_index), md(step.get('from_package', '')),
                md(step.get('to_package', ''))),
            '',
            'Comparison: `%s` (summary changes: coverage=%s, divergence=%s, '
            'validation=%s)' % (
                md(step.get('comparison', '')),
                md(((step.get('summary_changes') or {}).get('coverage') or
                    {}).get('count', 0)),
                md(((step.get('summary_changes') or {}).get('divergence') or
                    {}).get('count', 0)),
                md(((step.get('summary_changes') or {}).get('validation') or
                    {}).get('count', 0))),
            '',
            '**Added (%d)**' % len(step.get('added', []) or []),
            '',
        ])
        lines.extend(file_change_lines(step.get('added'), 'added'))
        lines.extend(['', '**Removed (%d)**' %
                      len(step.get('removed', []) or []), ''])
        lines.extend(file_change_lines(step.get('removed'), 'removed'))
        lines.extend(['', '**Changed (%d)**' %
                      len(step.get('changed', []) or []), ''])
        lines.extend(file_change_lines(step.get('changed'), 'changed'))

    position_by_package = {}
    for column in columns:
        position_by_package[column['package']] = column['position']
    for category in ('coverage', 'divergence', 'validation'):
        title = category.capitalize()
        section = trend_block.get(category)
        if not isinstance(section, dict):
            section = {}
        documents = section.get('documents')
        if not isinstance(documents, dict):
            documents = {}
        lines.extend(['', '## %s Summary Trend' % title, ''])
        if not documents:
            lines.append('_No %s summary trend found._' % category)
            continue
        lines.append('Changed documents: %d. Changed fields: %s.' % (
            len(section.get('changed_documents', []) or []),
            ', '.join('`%s`' % md(x) for x in
                      section.get('changed_fields', []) or []) or 'none'))
        summary_rows = []
        for document_path in sorted(documents):
            entry = documents[document_path]
            if not isinstance(entry, dict):
                continue
            for item in entry.get('packages', []) or []:
                if not isinstance(item, dict):
                    continue
                package = item.get('package', '')
                summary_rows.append([
                    document_path,
                    position_by_package.get(package, ''),
                    package,
                    'true' if item.get('present') else 'false',
                    fmt_value(item.get('summary'))
                    if item.get('present') else 'absent'])
        if summary_rows:
            lines.extend(md_table(
                ['Document', 'Position', 'Package', 'Present', 'Summary'],
                summary_rows))
        change_headers = ['Document', 'Field', 'Direction'] + [
            column['label'] for column in columns]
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
                row = [document_path, change.get('field', ''),
                       change.get('direction', '')]
                for column in columns:
                    value = values_by_package.get(column['package'])
                    if not isinstance(value, dict) or \
                            not value.get('present'):
                        row.append('absent')
                    else:
                        row.append(fmt_value(value.get('value')))
                change_rows.append(row)
        if change_rows:
            lines.extend(['', '### %s Summary Changes' % title, ''])
            lines.extend(md_table(change_headers, change_rows))
        else:
            lines.extend(['', '_No %s summary fields changed across the '
                          'packages._' % category])
    return '\n'.join(lines) + '\n'


def main(argv):
    report_path = Path('chain-package-trend.json')
    output_path = Path('chain-package-trend.md')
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
    output_path.write_text(build_markdown(report, report_path))
    print('PASS package trend Markdown: packages=%d reports=%d output=%s' %
          (len(report.get('packages', []) or []),
           len(report.get('reports', []) or []), output_path))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

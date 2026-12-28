"""Build a Markdown summary of a chain package comparison report for PRs."""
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


def build_markdown(report, source_path):
    first = report.get('first', {})
    second = report.get('second', {})
    added = report.get('added', [])
    removed = report.get('removed', [])
    changed = report.get('changed', [])
    summary_differences = report.get('summary_differences', {})
    signatures = report.get('signatures', {})
    first_count = len(added)
    removed_count = len(removed)
    changed_count = len(changed)
    lines = [
        '# Package Comparison Summary',
        '',
        '- First package: `%s`' % md(first.get('package', '')),
        '- Second package: `%s`' % md(second.get('package', '')),
        '- Comparison report: `%s`' % md(source_path),
        '- Status: **%s** (valid=%s, has_differences=%s)'
        % ('VALID' if report.get('valid') else 'INVALID',
           md(report.get('valid')), md(report.get('has_differences'))),
        '- Compatible with current tools/schemas: %s'
        % md(report.get('compatible')),
        '- Signatures: first=%s, second=%s' % (
            md((signatures.get('first') or {}).get('status', '')),
            md((signatures.get('second') or {}).get('status', ''))),
        '- Files: added=%d, removed=%d, changed=%d, unchanged=%s'
        % (first_count, removed_count, changed_count,
           md(report.get('unchanged_files', 0))),
        '',
        '## Added Files (%d)' % first_count,
        '',
    ]
    if added:
        lines.extend(md_table(
            ['Path', 'Size', 'SHA-256'],
            [[item.get('path', ''), item.get('size', ''),
              item.get('sha256', '')] for item in added]))
    else:
        lines.append('_No files added._')
    lines.extend(['', '## Removed Files (%d)' % removed_count, ''])
    if removed:
        lines.extend(md_table(
            ['Path', 'Size', 'SHA-256'],
            [[item.get('path', ''), item.get('size', ''),
              item.get('sha256', '')] for item in removed]))
    else:
        lines.append('_No files removed._')
    lines.extend(['', '## Changed Files (%d)' % changed_count, ''])
    if changed:
        rows = []
        for item in changed:
            first_value = item.get('first') or {}
            second_value = item.get('second') or {}
            rows.append([
                item.get('path', ''),
                ', '.join(str(x) for x in item.get('fields', [])),
                first_value.get('size', ''),
                first_value.get('sha256', ''),
                second_value.get('size', ''),
                second_value.get('sha256', '')])
        lines.extend(md_table(
            ['Path', 'Changed fields', 'First size', 'First SHA-256',
             'Second size', 'Second SHA-256'], rows))
    else:
        lines.append('_No files changed._')
    for category in ('coverage', 'divergence', 'validation'):
        title = category.capitalize()
        entries = summary_differences.get(category, {})
        lines.extend(['', '## %s Summary Differences' % title, ''])
        if not entries:
            lines.append('_No %s report differences._' % category)
            continue
        rows = []
        for report_path, entry in sorted(entries.items()):
            differences = entry.get('differences') or {}
            if not differences:
                rows.append([report_path, 'none', 'none', ''])
                continue
            for field, values in sorted(differences.items()):
                if isinstance(values, dict):
                    first_text = fmt_value(values.get('first'))
                    second_text = fmt_value(values.get('second'))
                else:
                    first_text = fmt_value(values)
                    second_text = ''
                rows.append([report_path, field, first_text, second_text])
        lines.extend(md_table(
            ['Report', 'Field', 'First value', 'Second value'], rows))
    return '\n'.join(lines) + '\n'


def main(argv):
    report_path = Path('chain-package-diff.json')
    output_path = Path('chain-package-diff.md')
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
    output_path.write_text(build_markdown(report, report_path))
    print('PASS package comparison Markdown: added=%d removed=%d changed=%d '
          'output=%s' %
          (len(report.get('added', [])), len(report.get('removed', [])),
           len(report.get('changed', [])), output_path))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

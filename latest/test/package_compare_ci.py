"""Compare the current CI chain report package with the previous successful
package, publish the JSON/HTML/Markdown comparison in the CI summary and fail
when files were removed or coverage decreased."""
import json
import os
import sys
from pathlib import Path
import package_compare

REPORT_FORMAT = 'chain-package-ci-comparison-v1'


def escape_command(value):
    return (str(value).replace('%', '%25').replace('\r', '%0D')
            .replace('\n', '%0A'))


def escape_title(value):
    return escape_command(value).replace(',', '%2C')


def md_escape(value):
    if value is None:
        return ''
    return (str(value).replace('|', '\\|')
            .replace('\r', ' ').replace('\n', '<br>'))


def load_json(path):
    try:
        return json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return None


def number(value):
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        return value
    return None


def coverage_decreases(diff_report):
    result = []
    summary = diff_report.get('summary_differences') or {}
    coverage = summary.get('coverage') or {}
    if not isinstance(coverage, dict):
        return result
    for doc_path in sorted(coverage):
        entry = coverage[doc_path] or {}
        if not isinstance(entry, dict):
            continue
        first = entry.get('first') or {}
        second = entry.get('second') or {}
        fields = entry.get('differences') or {}
        changes = []
        if 'presence' in fields and second is None and first is not None:
            changes.append(dict(field='report', previous='present',
                                current='absent'))
        if 'covered_checks' in fields:
            previous = number(first.get('covered_checks'))
            current = number(second.get('covered_checks'))
            if previous is not None and current is not None and current < previous:
                changes.append(dict(field='covered_checks',
                                    previous=previous, current=current))
        if 'uncovered_checks' in fields:
            previous = number(first.get('uncovered_checks'))
            current = number(second.get('uncovered_checks'))
            if previous is not None and current is not None and current > previous:
                changes.append(dict(field='uncovered_checks',
                                    previous=previous, current=current))
        if 'cells' in fields:
            previous = number(first.get('cells'))
            current = number(second.get('cells'))
            if previous is not None and current is not None and current < previous:
                changes.append(dict(field='cells', previous=previous,
                                    current=current))
        if ('full_coverage' in fields and
                first.get('full_coverage') is True and
                second.get('full_coverage') is False):
            changes.append(dict(field='full_coverage', previous=True,
                                current=False))
        if changes:
            result.append(dict(document=doc_path, changes=changes))
    return result


def previous_signature_only_failure(diff_report):
    if not isinstance(diff_report, dict):
        return None
    second = ((diff_report.get('second') or {}).get('validation') or {})
    first = ((diff_report.get('first') or {}).get('validation') or {})
    if not second.get('valid'):
        return None
    first_errors = first.get('errors') or []
    if not first_errors:
        return None
    for item in first_errors:
        if not isinstance(item, dict):
            return None
        if not str(item.get('reason', '')).startswith('manifest signature '):
            return None
    statuses = diff_report.get('signature_status') or {}
    return dict(
        previous_status=statuses.get('first'),
        current_status=statuses.get('second'))


def build_summary(ci_report, diff_report):
    status = 'PASS' if ci_report['valid'] else 'FAIL'
    lines = [
        '## CI Report Package Comparison',
        '',
        '- Status: **%s**' % status,
        '- Current package: `%s`' % md_escape(ci_report['current']),
        '- Previous package: %s' % (
            '`%s`' % md_escape(ci_report['previous'])
            if ci_report['previous_available'] else 'none'),
    ]
    if ci_report.get('previous_run'):
        lines.append('- Previous successful run id: `%s`' %
                     md_escape(ci_report['previous_run']))
    lines.append('')
    if not ci_report['previous_available']:
        lines.append('No previous successful report package was available; '
                     'comparison skipped.')
        return '\n'.join(lines)
    if not isinstance(diff_report, dict):
        lines.append('Package comparison report could not be read.')
    else:
        lines.extend([
            '- Files: added=%d removed=%d changed=%d unchanged=%s' % (
                ci_report['added'], ci_report['removed_count'],
                ci_report['changed'], ci_report['unchanged_files']),
            '- Compatible with current tools/schemas: %s' %
            md_escape(ci_report['compatible']),
            '- Comparison reports: `%s`, `%s`, `%s`' % (
                md_escape(str(ci_report['diff_report'])),
                md_escape(str(ci_report['diff_report']).replace(
                    '.json', '.html')),
                md_escape(str(ci_report['diff_report']).replace(
                    '.json', '.md'))),
            '',
        ])
    if ci_report['removed_files']:
        lines.extend([
            '### Removed files (%d)' % len(ci_report['removed_files']),
            '',
            '| Path | Previous size | Previous SHA-256 |',
            '| --- | --- | --- |'])
        for item in ci_report['removed_files']:
            lines.append('| %s | %s | %s |' % (
                md_escape(item.get('path', '')),
                md_escape(item.get('size', '')),
                md_escape(item.get('sha256', ''))))
        lines.append('')
    if ci_report['coverage_decreases']:
        lines.extend([
            '### Coverage decreases (%d)' %
            len(ci_report['coverage_decreases']),
            '',
            '| Document | Field | Previous | Current |',
            '| --- | --- | --- | --- |'])
        for entry in ci_report['coverage_decreases']:
            for change in entry.get('changes', []):
                lines.append('| %s | %s | %s | %s |' % (
                    md_escape(entry.get('document', '')),
                    md_escape(change.get('field', '')),
                    md_escape(change.get('previous')),
                    md_escape(change.get('current'))))
        lines.append('')
    if ci_report['errors']:
        lines.extend(['### Errors', ''])
        for item in ci_report['errors']:
            lines.append('- **%s**: %s' % (
                md_escape(item.get('kind', 'error')),
                md_escape(item.get('reason', ''))))
        lines.append('')
    if ci_report['warnings']:
        lines.extend(['### Warnings', ''])
        for item in ci_report['warnings']:
            lines.append('- **%s**: %s' % (
                md_escape(item.get('kind', 'warning')),
                md_escape(item.get('reason', ''))))
        lines.append('')
    if ci_report['valid'] and not ci_report['removed_files'] and \
            not ci_report['coverage_decreases']:
        lines.append('Package files and coverage summaries did not regress '
                     'against the previous successful run.')
    return '\n'.join(lines)


def annotations(ci_report):
    commands = []
    if not ci_report['previous_available']:
        commands.append('::notice title=Package compare::%s' % escape_command(
            'no previous successful report package was available; '
            'comparison skipped'))
        return commands
    for item in ci_report['errors']:
        commands.append('::error title=%s::%s' % (
            escape_title('Package compare: %s' % item.get('kind', 'error')),
            escape_command(item.get('reason', 'package comparison failed'))))
    for item in ci_report['warnings']:
        commands.append('::warning title=%s::%s' % (
            escape_title('Package compare: %s' %
                         item.get('kind', 'warning')),
            escape_command(item.get('reason', 'package comparison warning'))))
    return commands


def main(argv):
    positionals = []
    output_path = Path('chain-package-ci-diff.json')
    report_path = Path('chain-package-ci-summary.json')
    previous_run = ''
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--output', '--diff') and index + 1 < len(argv):
            output_path = Path(argv[index + 1])
            index += 2
        elif arg in ('--report', '--summary') and index + 1 < len(argv):
            report_path = Path(argv[index + 1])
            index += 2
        elif arg == '--previous-run' and index + 1 < len(argv):
            previous_run = argv[index + 1]
            index += 2
        else:
            positionals.append(Path(argv[index]))
            index += 1
    current_path = positionals[0] if positionals else Path('chain-reports.zip')
    previous_path = (positionals[1] if len(positionals) > 1
                     else Path('../previous/chain-reports.zip'))
    previous_available = previous_path.exists()
    errors = []
    warnings = []
    diff_report = None
    compare_code = None
    if not current_path.exists():
        errors.append(dict(
            kind='current-package',
            reason='current report package not found: %s' % current_path))
    elif previous_available:
        compare_code = package_compare.main([
            'package_compare.py', str(previous_path), str(current_path),
            str(output_path)])
        diff_report = load_json(output_path)
        if not isinstance(diff_report, dict):
            errors.append(dict(
                kind='compare-report',
                reason='comparison report was not written: %s' % output_path))
        for warning in (diff_report or {}).get('warnings', []) or []:
            if isinstance(warning, dict):
                item = dict(warning)
                item.setdefault('kind', 'package-warning')
                if 'reason' not in item:
                    item['reason'] = json.dumps(warning, sort_keys=True)
                warnings.append(item)
    removed_files = []
    decreases = []
    if isinstance(diff_report, dict):
        removed_files = [
            dict(path=item.get('path', ''), size=item.get('size'),
                 sha256=item.get('sha256'))
            for item in diff_report.get('removed', []) or []
            if isinstance(item, dict)]
        decreases = coverage_decreases(diff_report)
    for item in removed_files:
        errors.append(dict(
            kind='removed-file', path=item.get('path'),
            reason='file present in previous package is missing from '
                   'current package: %s' % item.get('path')))
    for entry in decreases:
        for change in entry.get('changes', []):
            errors.append(dict(
                kind='coverage-decrease',
                document=entry.get('document'),
                field=change.get('field'),
                previous=change.get('previous'),
                current=change.get('current'),
                reason='coverage decreased in %s (%s: %s -> %s)' % (
                    entry.get('document'), change.get('field'),
                    change.get('previous'), change.get('current'))))
    if previous_available and compare_code not in (0, None):
        tolerated = previous_signature_only_failure(diff_report)
        if tolerated:
            warnings.append(dict(
                kind='previous-signature',
                previous_signature_status=tolerated.get('previous_status'),
                current_signature_status=tolerated.get('current_status'),
                reason='previous package signature was not verified with '
                       'the current key (%s); file and coverage comparison '
                       'still ran' % (
                           tolerated.get('previous_status') or 'unknown')))
        else:
            errors.append(dict(
                kind='compare',
                reason='package comparison failed with exit code %s' %
                       compare_code))
    ci_report = dict(
        format=REPORT_FORMAT,
        current=str(current_path),
        previous=str(previous_path),
        previous_available=previous_available,
        previous_run=previous_run,
        diff_report=str(output_path),
        compare_exit_code=compare_code,
        compatible=(diff_report or {}).get('compatible'),
        added=len((diff_report or {}).get('added', []) or []),
        removed_count=len(removed_files),
        changed=len((diff_report or {}).get('changed', []) or []),
        unchanged_files=(diff_report or {}).get('unchanged_files', 0),
        removed_files=removed_files,
        coverage_decreases=decreases,
        errors=errors,
        warnings=warnings,
        valid=not errors,
        physical=False)
    report_path.write_text(json.dumps(ci_report, indent=2))
    for command in annotations(ci_report):
        print(command)
    markdown = build_summary(ci_report, diff_report)
    print(markdown)
    step_summary = os.environ.get('GITHUB_STEP_SUMMARY')
    if step_summary:
        try:
            with open(step_summary, 'a', encoding='utf-8') as handle:
                handle.write(markdown + '\n')
        except OSError as error:
            print('::warning title=Package compare::cannot write step '
                  'summary: %s' % escape_command(error))
    print('%s package CI comparison: previous=%s added=%d removed=%d '
          'changed=%d coverage_decreases=%d report=%s' % (
              'PASS' if ci_report['valid'] else 'FAIL',
              'available' if previous_available else 'none',
              ci_report['added'], ci_report['removed_count'],
              ci_report['changed'], len(decreases), report_path))
    return 0 if ci_report['valid'] else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

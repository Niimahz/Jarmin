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


def fmt_seconds(value):
    item = number(value)
    if item is None:
        return '-'
    return '%.3f' % float(item)


def fmt_delta(value):
    item = number(value)
    if item is None:
        return '-'
    return '%+.3f' % float(item)


def fmt_percent(value):
    item = number(value)
    if item is None:
        return '-'
    return '%+.1f%%' % float(item)


def coverage_cell_changes(diff_report):
    result = dict(available=False, added=0, removed=0, changed=0,
                  coverage_lost=0, coverage_gained=0, documents=[],
                  warnings=[])
    if not isinstance(diff_report, dict):
        return result
    comparison = diff_report.get('coverage_matrix_comparison')
    if not isinstance(comparison, dict):
        return result
    result['available'] = bool(comparison.get('available'))
    for key in ('added', 'removed', 'changed', 'coverage_lost',
                'coverage_gained'):
        value = number(comparison.get(key))
        result[key] = int(value) if value is not None else 0
    documents = comparison.get('documents')
    if isinstance(documents, list):
        for document in documents:
            if not isinstance(document, dict):
                continue
            entry = dict(document=document.get('document', ''))
            for key in ('added', 'removed', 'changed', 'coverage_lost',
                        'coverage_gained'):
                items = document.get(key)
                entry[key] = [item for item in (items or [])
                              if isinstance(item, dict)]
            if document.get('presence'):
                entry['presence'] = document.get('presence')
            result['documents'].append(entry)
    warnings = comparison.get('warnings')
    if isinstance(warnings, list):
        result['warnings'] = [dict(item) for item in warnings
                              if isinstance(item, dict)]
    return result


def timing_regressions(diff_report):
    result = []
    if not isinstance(diff_report, dict):
        return result
    timing = diff_report.get('timing_comparison')
    if not isinstance(timing, dict):
        return result
    stages = timing.get('stages')
    if not isinstance(stages, list):
        return result
    for entry in stages:
        if not isinstance(entry, dict):
            continue
        stage = str(entry.get('stage') or 'stage')
        previous = number(entry.get('first_seconds'))
        current = number(entry.get('second_seconds'))
        delta = number(entry.get('delta_seconds'))
        percent = number(entry.get('percent_change'))
        budget = number(entry.get('second_budget_seconds'))
        first_budget = number(entry.get('first_budget_seconds'))
        messages = []
        if entry.get('budget_lost'):
            kind = 'timing-budget-loss'
            messages.append(
                'lost its time budget (%s -> %s, budget %s)' % (
                    fmt_seconds(previous), fmt_seconds(current),
                    fmt_seconds(budget)))
        elif entry.get('budget_exceeded'):
            kind = 'timing-budget-exceeded'
            messages.append(
                'exceeds its time budget (%s > %s)' % (
                    fmt_seconds(current), fmt_seconds(budget)))
        else:
            kind = 'timing-slowdown'
        if entry.get('significant_slowdown'):
            messages.append(
                'slowed down by %s (%s): %s -> %s' % (
                    fmt_seconds(delta), fmt_percent(percent),
                    fmt_seconds(previous), fmt_seconds(current)))
        if not messages:
            continue
        issue = '; '.join(messages)
        result.append(dict(
            kind=kind,
            stage=stage,
            previous_seconds=previous,
            current_seconds=current,
            delta_seconds=delta,
            percent_change=percent,
            budget_seconds=budget,
            previous_budget_seconds=first_budget,
            budget_status=entry.get('second_budget_status'),
            previous_budget_status=entry.get('first_budget_status'),
            issue=issue,
            reason='stage %s: %s' % (stage, issue)))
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
    coverage_rows = []
    for document in (ci_report.get('coverage_cells') or {}).get(
            'documents', []) or []:
        if not isinstance(document, dict):
            continue
        doc_name = document.get('document', '')
        for item in document.get('added', []) or []:
            coverage_rows.append((
                doc_name, 'added', item.get('label', ''),
                item.get('provenance'), ''))
        for item in document.get('removed', []) or []:
            coverage_rows.append((
                doc_name, 'removed', item.get('label', ''),
                item.get('provenance'), ''))
        for item in document.get('changed', []) or []:
            fields = ', '.join(
                str(field.get('field')) for field in item.get('fields', [])
                if isinstance(field, dict))
            coverage_rows.append((
                doc_name, 'changed', item.get('label', ''),
                item.get('provenance'), fields))
        for item in document.get('coverage_lost', []) or []:
            coverage_rows.append((
                doc_name, 'coverage-lost',
                '%s/%s' % (item.get('dimension', ''),
                           item.get('label', '')),
                item.get('provenance'), ''))
        for item in document.get('coverage_gained', []) or []:
            coverage_rows.append((
                doc_name, 'coverage-gained',
                '%s/%s' % (item.get('dimension', ''),
                           item.get('label', '')),
                item.get('provenance'), ''))
        if document.get('presence'):
            coverage_rows.append((
                doc_name, str(document.get('presence')), 'report', None, ''))
    if coverage_rows:
        lines.extend([
            '### Coverage matrix cell changes (%d)' % len(coverage_rows),
            '',
            '| Document | Change | Cell | First coverage provenance | '
            'Fields |',
            '| --- | --- | --- | --- | --- |'])
        for doc_name, change, cell, provenance, fields in coverage_rows:
            lines.append('| %s | %s | %s | %s | %s |' % (
                md_escape(doc_name), md_escape(change), md_escape(cell),
                md_escape(json.dumps(provenance, sort_keys=True)
                          if provenance is not None else '-'),
                md_escape(fields)))
        lines.append('')
    timing_rows = ci_report.get('timing_regressions') or []
    if timing_rows:
        lines.extend([
            '### Timing regressions (%d)' % len(timing_rows),
            '',
            '| Stage | Previous (s) | Current (s) | Delta (s) | Change | '
            'Budget (s) | Budget status | Issue |',
            '| --- | --- | --- | --- | --- | --- | --- | --- |'])
        for item in timing_rows:
            status = item.get('budget_status')
            if item.get('kind') == 'timing-budget-loss':
                status = 'budget lost'
            lines.append('| %s | %s | %s | %s | %s | %s | %s | %s |' % (
                md_escape(item.get('stage', '')),
                md_escape(fmt_seconds(item.get('previous_seconds'))),
                md_escape(fmt_seconds(item.get('current_seconds'))),
                md_escape(fmt_delta(item.get('delta_seconds'))),
                md_escape(fmt_percent(item.get('percent_change'))),
                md_escape(fmt_seconds(item.get('budget_seconds'))),
                md_escape(status if status is not None else '-'),
                md_escape(item.get('issue') or item.get('reason', ''))))
        lines.append('')
    if ci_report['errors']:
        lines.extend(['### Errors', ''])
        for item in ci_report['errors']:
            lines.append('- **%s**: %s' % (
                md_escape(item.get('kind', 'error')),
                md_escape(item.get('reason', ''))))
        lines.append('')
    other_warnings = [
        item for item in ci_report['warnings']
        if not str(item.get('kind', '')).startswith(
            ('timing-', 'coverage-cell-'))]
    if other_warnings:
        lines.extend(['### Warnings', ''])
        for item in other_warnings:
            lines.append('- **%s**: %s' % (
                md_escape(item.get('kind', 'warning')),
                md_escape(item.get('reason', ''))))
        lines.append('')
    if ci_report['valid'] and not ci_report['removed_files'] and \
            not ci_report['coverage_decreases'] and not timing_rows and \
            not coverage_rows:
        lines.append('Package files, coverage summaries, coverage cells and '
                     'stage timings did not regress against the previous '
                     'successful run.')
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
    timing_issues = timing_regressions(diff_report)
    coverage_cells = coverage_cell_changes(diff_report)
    if isinstance(diff_report, dict):
        removed_files = [
            dict(path=item.get('path', ''), size=item.get('size'),
                 sha256=item.get('sha256'))
            for item in diff_report.get('removed', []) or []
            if isinstance(item, dict)]
        decreases = coverage_decreases(diff_report)
    for item in timing_issues:
        warnings.append(item)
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
        timing_regressions=timing_issues,
        coverage_cells=coverage_cells,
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
          'changed=%d coverage_decreases=%d coverage_cells=%d '
          'timing_regressions=%d report=%s' % (
              'PASS' if ci_report['valid'] else 'FAIL',
              'available' if previous_available else 'none',
              ci_report['added'], ci_report['removed_count'],
              ci_report['changed'], len(decreases),
              sum(len(document.get(key, []) or [])
                  for document in (coverage_cells.get('documents') or [])
                  for key in ('added', 'removed', 'changed',
                              'coverage_lost', 'coverage_gained'))
              if isinstance(coverage_cells, dict) else 0,
              len(timing_issues), report_path))
    return 0 if ci_report['valid'] else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

"""Fail the ARM divergence gate and publish the first difference and
reproducer timeline from the aggregated ARM replay report."""
import json
import os
import sys
from pathlib import Path

MAX_ITEMS = 20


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


def first_difference_text(divergence):
    if not isinstance(divergence, dict):
        return 'unknown divergence'
    kind = divergence.get('kind')
    event = divergence.get('event')
    fields = divergence.get('fields', [])
    values = divergence.get('values', {})
    parts = []
    if event is not None:
        parts.append('event=%s' % event)
    if kind:
        parts.append('kind=%s' % kind)
    if fields:
        parts.append('fields=%s' % ','.join(str(x) for x in fields))
    if isinstance(values, dict):
        for field in fields:
            value = values.get(field)
            if isinstance(value, dict):
                parts.append('%s arm=%r host=%r' % (
                    field, value.get('arm'), value.get('host')))
    cause = divergence.get('candidate_cause')
    if cause:
        parts.append('cause=%s' % cause)
    return ' '.join(parts) or 'unknown divergence'


def reproducer_paths(divergence_report):
    if not isinstance(divergence_report, str) or not divergence_report:
        return '', '', None
    report_path = Path(divergence_report)
    data = load_json(report_path)
    if not isinstance(data, dict):
        return '', '', None
    reproducer = data.get('reproducer')
    if not isinstance(reproducer, dict):
        return '', '', None
    timeline = reproducer.get('timeline', '')
    report = reproducer.get('report', '')
    replay_result = reproducer.get('replay_result')
    return str(timeline or ''), str(report or ''), replay_result


def collect_failures(report):
    failures = []
    runs = report.get('runs')
    if not isinstance(runs, list):
        return failures
    for run in runs:
        if not isinstance(run, dict):
            continue
        result = run.get('result') or {}
        divergence = run.get('divergence')
        cells_verified = run.get('cells_verified')
        failed = (result.get('status') != 'pass' or
                  result.get('all_match') is False or
                  divergence is not None or cells_verified is False)
        if not failed:
            continue
        if (run.get('scenario') == 'coverage-scenario' and
                divergence is None and
                result.get('all_match') is not False and
                cells_verified is False):
            continue
        timeline, repro_report, replay_result = reproducer_paths(
            run.get('divergence_report'))
        if not isinstance(divergence, dict) and run.get('divergence_report'):
            divergence_data = load_json(run.get('divergence_report'))
            if isinstance(divergence_data, dict):
                divergence = divergence_data.get('first_divergence')
        failures.append(dict(
            scenario=run.get('scenario', ''),
            release=run.get('release', ''),
            timeline=run.get('timeline', ''),
            divergence_report=run.get('divergence_report', ''),
            first_divergence=divergence,
            default_text=first_difference_text(divergence),
            reproducer_timeline=timeline,
            reproducer_report=repro_report,
            reproducer_replay=replay_result,
            cells_verified=cells_verified,
            cell_coverage=run.get('cell_coverage'),
            status=result.get('status', '')))
    return failures


def collect_cell_checks(report):
    checks = []
    runs = report.get('runs') if isinstance(report, dict) else []
    if not isinstance(runs, list):
        runs = []
    coverage_runs = [run for run in runs
                     if isinstance(run, dict) and
                     run.get('scenario') == 'coverage-scenario']
    if runs and not coverage_runs:
        checks.append(dict(
            release='', cell='', host_covered=False, arm_covered=False,
            matched=False, host_event=None, arm_event=None,
            host_action='', arm_action='',
            ok=False, reason='coverage-scenario run is missing'))
        return checks
    for run in coverage_runs:
        coverage = run.get('cell_coverage')
        if not isinstance(coverage, dict):
            coverage = {}
        required = coverage.get('required')
        if not isinstance(required, list) or not required:
            required = ['PHONE_OUT/5', 'CLOSED/0']
        cells = coverage.get('cells')
        if not isinstance(cells, dict):
            cells = {}
        for label in required:
            cell = cells.get(label)
            if not isinstance(cell, dict):
                cell = {}
            host_covered = bool(cell.get('covered_in_host'))
            arm_covered = bool(cell.get('covered_in_arm'))
            matched = bool(cell.get('matched'))
            reasons = []
            if not host_covered:
                reasons.append('cell not covered in host report')
            if not arm_covered:
                reasons.append('cell not covered in ARM replay')
            if host_covered and arm_covered and not matched:
                reasons.append(
                    'cell event/action mismatch between host and ARM')
            if not reasons and run.get('cells_verified') is False:
                reasons.append(
                    'coverage scenario marked cells_verified=false')
            checks.append(dict(
                release=str(run.get('release', '')),
                cell=str(label),
                host_covered=host_covered,
                arm_covered=arm_covered,
                matched=matched,
                host_event=cell.get('host_event'),
                host_action=cell.get('host_action', '') or '',
                arm_event=cell.get('arm_event'),
                arm_action=cell.get('arm_action', '') or '',
                ok=not reasons,
                reason='; '.join(reasons)))
    return checks


def build_summary(report, failures, cells):
    summary = report.get('summary') if isinstance(report, dict) else {}
    if not isinstance(summary, dict):
        summary = {}
    cell_failures = [item for item in cells if not item['ok']]
    status = 'FAIL' if (failures or cell_failures) else 'PASS'
    lines = [
        '## ARM Replay Divergence Gate',
        '',
        '- Status: **%s**' % status,
        '- Runs: total=%s passed=%s failed=%s diverged=%s' % (
            summary.get('total_runs', '?'),
            summary.get('passed_runs', '?'),
            summary.get('failed_runs', '?'),
            summary.get('diverged_runs', '?')),
        '- Coverage cells verified: %s' % summary.get(
            'coverage_cells_verified'),
        '',
        '### Coverage Scenario Cells',
        '',
    ]
    if not cells:
        lines.extend(['No coverage-scenario cell data found.', ''])
    else:
        lines.extend([
            '| CPU0 | Cell | Host covered | ARM covered | Matched | '
            'Host event/action | ARM event/action | Status |',
            '| --- | --- | --- | --- | --- | --- | --- | --- |'])
        for item in cells:
            host_ea = 'event=%s action=%s' % (
                '-' if item['host_event'] is None else item['host_event'],
                item['host_action'] or '-')
            arm_ea = 'event=%s action=%s' % (
                '-' if item['arm_event'] is None else item['arm_event'],
                item['arm_action'] or '-')
            lines.append('| %s | %s | %s | %s | %s | %s | %s | %s |' % (
                md_escape(item['release']),
                md_escape(item['cell']),
                'true' if item['host_covered'] else 'false',
                'true' if item['arm_covered'] else 'false',
                'true' if item['matched'] else 'false',
                md_escape(host_ea), md_escape(arm_ea),
                'PASS' if item['ok'] else 'FAIL'))
        lines.append('')
        if cell_failures:
            lines.append('**Cell coverage failures:**')
            lines.append('')
            for item in cell_failures:
                lines.append('- **%s / %s**: %s' % (
                    md_escape(item['release']) if item['release'] else '-',
                    md_escape(item['cell']) if item['cell'] else '-',
                    md_escape(item['reason'] or 'coverage cell failed')))
            lines.append('')
    if failures:
        lines.extend([
            '### First differences (%d)' % len(failures),
            '',
            '| Scenario | CPU0 | Event / Fields | ARM vs Host | Cause | '
            'Reproducer timeline |',
            '| --- | --- | --- | --- | --- | --- |'])
        for failure in failures[:MAX_ITEMS]:
            divergence = failure.get('first_divergence') or {}
            values = divergence.get('values') or {}
            fields = divergence.get('fields', [])
            value_parts = []
            if isinstance(values, dict):
                for field in fields:
                    value = values.get(field)
                    if isinstance(value, dict):
                        value_parts.append('%s: arm=%s host=%s' % (
                            field, value.get('arm'), value.get('host')))
            lines.append('| %s | %s | %s %s | %s | %s | %s |' % (
                md_escape(failure['scenario']),
                md_escape(failure['release']),
                md_escape(divergence.get('event', '')),
                md_escape(','.join(str(x) for x in fields)),
                md_escape('; '.join(value_parts)),
                md_escape(divergence.get('candidate_cause', '')),
                md_escape(failure['reproducer_timeline'])))
        if len(failures) > MAX_ITEMS:
            lines.append('')
            lines.append('_%d more failing runs are in '
                         '`chain-arm-aggregate.json`._' % (
                             len(failures) - MAX_ITEMS))
        lines.extend(['', '### Reproducer details', ''])
        for failure in failures[:MAX_ITEMS]:
            lines.append('- **%s / %s**: %s' % (
                md_escape(failure['scenario']),
                md_escape(failure['release']),
                md_escape(failure['default_text'])))
            if failure['reproducer_timeline']:
                lines.append('  - Reproducer timeline: `%s`' % md_escape(
                    failure['reproducer_timeline']))
            if failure['reproducer_report']:
                lines.append('  - Reproducer report: `%s`' % md_escape(
                    failure['reproducer_report']))
            if failure['divergence_report']:
                lines.append('  - Divergence report: `%s`' % md_escape(
                    failure['divergence_report']))
            replay_result = failure.get('reproducer_replay')
            if isinstance(replay_result, dict):
                lines.append('  - Reproducer replay: status=%s' %
                             md_escape(replay_result.get('status', '')))
    elif not cell_failures:
        lines.append('All ARM replay runs matched the host reports for '
                     'both CPU0 releases.')
    return '\n'.join(lines)


def annotations(failures, cells):
    commands = []
    for failure in failures[:MAX_ITEMS]:
        timeline = failure.get('reproducer_timeline') or 'none'
        message = '%s; reproducer timeline: %s' % (
            failure['default_text'], timeline)
        commands.append('::error title=%s::%s' % (
            escape_title('ARM divergence %s %s' % (
                failure['release'], failure['scenario'])),
            escape_command(message[:1500])))
    if len(failures) > MAX_ITEMS:
        commands.append(
            '::warning title=ARM divergence::%d more failing runs are '
            'listed in the job summary' % (len(failures) - MAX_ITEMS))
    for item in cells:
        if item['ok']:
            continue
        message = ('cell=%s host(covered=%s event=%s action=%s) '
                   'arm(covered=%s event=%s action=%s) matched=%s '
                   'reason=%s' % (
                       item['cell'],
                       item['host_covered'], item['host_event'],
                       item['host_action'] or '-',
                       item['arm_covered'], item['arm_event'],
                       item['arm_action'] or '-',
                       item['matched'], item['reason']))
        commands.append('::error title=%s::%s' % (
            escape_title('ARM coverage %s %s' % (
                item['release'] or 'unknown', item['cell'] or 'missing')),
            escape_command(message[:1500])))
    return commands


def main(argv):
    report_path = Path('chain-arm-aggregate.json')
    summary_path = None
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--summary', '--output') and index + 1 < len(argv):
            summary_path = Path(argv[index + 1])
            index += 2
        else:
            report_path = Path(arg)
            index += 1
    report = load_json(report_path)
    if not isinstance(report, dict):
        message = 'cannot read ARM replay report: %s' % report_path
        print('::error title=ARM divergence::%s' % escape_command(message))
        print(message, file=sys.stderr)
        return 1
    failures = collect_failures(report)
    cells = collect_cell_checks(report)
    cell_failures = [item for item in cells if not item['ok']]
    summary = report.get('summary') if isinstance(report, dict) else {}
    if not isinstance(summary, dict):
        summary = {}
    if not failures and not cell_failures and not (
            summary.get('all_passed') and
            summary.get('coverage_cells_verified')):
        failures.append(dict(
            scenario='summary', release='',
            timeline='', divergence_report='', first_divergence=None,
            default_text='aggregate summary reports failure but no '
                         'diverging run was found',
            reproducer_timeline='', reproducer_report='',
            reproducer_replay=None, cells_verified=False,
            cell_coverage=None, status='fail'))
    for command in annotations(failures, cells):
        print(command)
    markdown = build_summary(report, failures, cells)
    print(markdown)
    if summary_path is not None:
        try:
            summary_path.write_text(markdown + '\n')
        except OSError as error:
            print('::warning title=ARM divergence::cannot write summary: '
                  '%s' % escape_command(error))
    step_summary = os.environ.get('GITHUB_STEP_SUMMARY')
    if step_summary:
        try:
            with open(step_summary, 'a', encoding='utf-8') as handle:
                handle.write(markdown + '\n')
        except OSError as error:
            print('::warning title=ARM divergence::cannot write step '
                  'summary: %s' % escape_command(error))
    return 0 if not failures and not cell_failures else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

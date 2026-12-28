"""Verify that reproducer timelines generated for ARM/host divergences
reproduced the divergence at their target event. Exits non-zero when a
diverged run has no executed reproducer or its replay did not reproduce."""
import json
import os
import sys
from pathlib import Path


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
    if not path:
        return None
    try:
        return json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return None


def verify_runs(report):
    entries = []
    skipped = 0
    runs = report.get('runs')
    if not isinstance(runs, list):
        runs = []
    for run in runs:
        if not isinstance(run, dict):
            continue
        divergence_report = run.get('divergence_report')
        divergence = run.get('divergence')
        divergence_data = load_json(divergence_report)
        if divergence is None and isinstance(divergence_data, dict):
            if divergence_data.get('diverged'):
                divergence = divergence_data.get('first_divergence')
        if divergence is None:
            skipped += 1
            continue
        reproducer = divergence_data.get('reproducer') \
            if isinstance(divergence_data, dict) else None
        timeline = ''
        repro_report = ''
        replay_result = None
        included_events = None
        complete = None
        reason = ''
        if not isinstance(reproducer, dict):
            reason = 'reproducer was not generated'
        else:
            timeline = str(reproducer.get('timeline') or '')
            repro_report = str(reproducer.get('report') or '')
            included_events = reproducer.get('included_events')
            complete = reproducer.get('complete')
            replay_result = reproducer.get('replay_result')
            if not timeline:
                reason = 'reproducer timeline path is missing'
            elif not Path(timeline).exists():
                reason = 'reproducer timeline file is missing'
            elif not repro_report:
                reason = 'reproducer report path is missing'
            elif not Path(repro_report).exists():
                reason = 'reproducer report file is missing'
            if not reason and not isinstance(replay_result, dict):
                repro_data = load_json(repro_report)
                if isinstance(repro_data, dict):
                    replay_result = repro_data.get('replay_result')
            if not reason and not isinstance(replay_result, dict):
                reason = 'reproducer replay result is missing'
        target_event = reproducer.get('first_event') \
            if isinstance(reproducer, dict) else None
        if target_event is None and isinstance(replay_result, dict):
            target_event = replay_result.get('target_event')
        if target_event is None and isinstance(divergence, dict):
            target_event = divergence.get('event')
        reproduced = False
        replay_status = 'missing'
        first_difference = None
        if isinstance(replay_result, dict):
            first_difference = replay_result.get('first_difference')
            replay_status = str(replay_result.get('status') or 'unknown')
            reproduced = bool(replay_result.get('reproduced')) and \
                replay_status == 'reproduced'
            if not reproduced and not reason:
                reason = 'reproducer replay status is %s' % replay_status
        entries.append(dict(
            scenario=run.get('scenario', ''),
            release=run.get('release', ''),
            target_event=target_event,
            reproduced=reproduced,
            status='reproduced' if reproduced else 'not-reproduced',
            replay_status=replay_status,
            timeline=timeline,
            report=repro_report,
            divergence_report=str(divergence_report or ''),
            included_events=included_events,
            complete=complete,
            reason=reason,
            first_difference=first_difference))
    return entries, skipped


def build_summary(checks, skipped, report_path):
    failures = [item for item in checks if not item['reproduced']]
    status = 'FAIL' if failures else 'PASS'
    lines = [
        '## ARM Reproducer Verification',
        '',
        '- Status: **%s**' % status,
        '- Aggregate report: `%s`' % report_path,
        '- Diverged runs checked: %d, reproduced: %d, failed: %d' % (
            len(checks), len(checks) - len(failures), len(failures)),
        '- Runs without divergence: %d' % skipped,
        '',
    ]
    if not checks:
        lines.append('No diverged ARM replay runs; no reproducer timeline '
                     'was required.')
        return '\n'.join(lines)
    lines.extend([
        '| Scenario | CPU0 | Target event | Included events | Result | '
        'Reproducer timeline | Replay status | Reason |',
        '| --- | --- | --- | --- | --- | --- | --- | --- |'])
    for item in checks:
        lines.append('| %s | %s | %s | %s | %s | %s | %s | %s |' % (
            md_escape(item['scenario']),
            md_escape(item['release']),
            md_escape(item['target_event']),
            md_escape(item['included_events']),
            md_escape(item['status']),
            md_escape(item['timeline']),
            md_escape(item['replay_status']),
            md_escape(item['reason'])))
    lines.append('')
    for item in checks:
        if item['reproduced']:
            continue
        lines.append('- **%s / %s**: %s' % (
            md_escape(item['scenario']),
            md_escape(item['release']),
            md_escape(item['reason'] or 'reproducer did not reproduce')))
        if item['timeline']:
            lines.append('  - Timeline: `%s`' % md_escape(item['timeline']))
        if item['report']:
            lines.append('  - Report: `%s`' % md_escape(item['report']))
    return '\n'.join(lines)


def main(argv):
    report_path = Path('chain-arm-aggregate.json')
    output_path = Path('reproducer-verification.json')
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--report', '--output') and index + 1 < len(argv):
            output_path = Path(argv[index + 1])
            index += 2
        else:
            report_path = Path(arg)
            index += 1
    report = load_json(report_path)
    if not isinstance(report, dict):
        message = 'cannot read ARM replay report: %s' % report_path
        print('::error title=Reproducer::%s' % escape_command(message))
        print(message, file=sys.stderr)
        return 1
    checks, skipped = verify_runs(report)
    failures = [item for item in checks if not item['reproduced']]
    for item in failures:
        message = 'target event=%s status=%s reason=%s timeline=%s' % (
            item['target_event'], item['status'],
            item['reason'] or 'reproducer did not reproduce',
            item['timeline'] or 'none')
        print('::error title=%s::%s' % (
            escape_title('Reproducer %s %s' % (
                item['release'], item['scenario'])),
            escape_command(message)))
    verification = dict(
        format='chain-reproducer-verification-v1',
        aggregate_report=str(report_path),
        entries=checks,
        summary=dict(
            checked=len(checks),
            reproduced=len(checks) - len(failures),
            failed=len(failures),
            skipped_runs=skipped,
            all_reproduced=not failures),
        physical=False)
    try:
        output_path.write_text(json.dumps(verification, indent=2))
    except OSError as error:
        print('::warning title=Reproducer::cannot write verification '
              'report: %s' % escape_command(error))
    markdown = build_summary(checks, skipped, report_path)
    print(markdown)
    step_summary = os.environ.get('GITHUB_STEP_SUMMARY')
    if step_summary:
        try:
            with open(step_summary, 'a', encoding='utf-8') as handle:
                handle.write(markdown + '\n')
        except OSError as error:
            print('::warning title=Reproducer::cannot write step summary: '
                  '%s' % escape_command(error))
    return 0 if not failures else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

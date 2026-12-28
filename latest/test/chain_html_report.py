"""Generate a standalone HTML summary from chain coverage, divergence,
validation, JUnit and coverage-provenance reports."""
import html
import json
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
import html_table_filter
import junit_report
import stage_budgets

SLOWEST_COUNT = 3


def esc(value):
    if value is None:
        return ''
    return html.escape(str(value))


def load_report(path):
    try:
        return json.loads(path.read_text())
    except (OSError, ValueError) as error:
        return {'__load_error__': str(error)}


def classify(report, path):
    if report.get('format') == 'chain-budget-config-test-v1':
        return 'budget-config'
    if ('valid' in report or 'valid_timelines' in report or
            'invalid_cases' in report):
        return 'validation'
    if 'first_divergence' in report or 'diverged' in report:
        return 'divergence'
    if 'coverage' in report or ('uncovered' in report and 'summary' in report):
        return 'coverage'
    name = path.name
    if name.endswith('-validation.json'):
        return 'validation'
    if name.endswith('-divergence.json'):
        return 'divergence'
    if name.endswith('-coverage.json'):
        return 'coverage'
    return None


def discover_reports():
    paths = []
    for pattern in ('*-validation.json', '*-divergence.json',
                    '*-coverage.json', 'budget-config-test.json'):
        for path in sorted(Path('.').glob(pattern)):
            if path not in paths:
                paths.append(path)
    junit_paths = sorted(Path('.').glob('*junit*.xml'))
    if not junit_paths and Path('chain-junit.xml').exists():
        junit_paths = [Path('chain-junit.xml')]
    return paths, junit_paths[0] if junit_paths else None


def status_cell(ok):
    if ok:
        return '<span class="pass">PASS</span>'
    return '<span class="fail">FAIL</span>'


def parse_junit(path):
    result = dict(path=str(path), available=False, tests=0, failures=0,
                  errors=0, cases=[], issue=None)
    if path is None:
        return result
    path = Path(path)
    if not path.exists():
        result['issue'] = 'JUnit report not found: %s' % path
        return result
    try:
        root = ET.fromstring(path.read_text())
    except (OSError, ET.ParseError) as error:
        result['issue'] = 'cannot parse JUnit report: %s' % error
        return result
    result['available'] = True
    result['tests'] = int(root.attrib.get('tests', '0') or 0)
    result['failures'] = int(root.attrib.get('failures', '0') or 0)
    result['errors'] = int(root.attrib.get('errors', '0') or 0)
    suites = root.findall('.//testsuite')
    if root.tag == 'testsuite' and not suites:
        suites = [root]
    for suite in suites:
        suite_name = suite.attrib.get('name', '')
        if not suite_name and suite is root:
            suite_name = path.stem
        for item in suite.findall('./testcase'):
            name = item.attrib.get('name', '')
            failure = item.find('./failure')
            error = item.find('./error')
            node = failure if failure is not None else error
            case = dict(
                suite=suite_name, name=name,
                status='FAIL' if node is not None else 'PASS',
                message='' if node is None else node.attrib.get('message', ''),
                details='' if node is None else (node.text or ''))
            result['cases'].append(case)
    return result


def load_timings(path):
    stages = []
    budget_file = dict(path='', present=False, from_env=False, warnings=[])
    if path is not None and Path(path).exists():
        try:
            data = json.loads(Path(path).read_text())
        except (OSError, ValueError):
            data = {}
        if isinstance(data, dict) and isinstance(data.get('stages'), list):
            stages = [item for item in data['stages']
                      if isinstance(item, dict)]
        if isinstance(data, dict) and isinstance(data.get('budget_file'),
                                                 dict):
            info = data['budget_file']
            warnings = info.get('warnings')
            if not isinstance(warnings, list):
                warnings = []
            budget_file = dict(
                path=str(info.get('path', '')),
                present=bool(info.get('present')),
                from_env=bool(info.get('from_env')),
                warnings=[item for item in warnings
                          if isinstance(item, dict)])
    total_seconds = 0.0
    for item in stages:
        try:
            total_seconds += float(
                item.get('duration_seconds', 0) or 0)
        except (TypeError, ValueError):
            pass
    return dict(path=str(path) if path is not None else '',
                stages=stages,
                budget_file=budget_file,
                total_seconds=round(total_seconds, 3),
                total_ms=int(round(total_seconds * 1000.0)))


def build_html(report_paths, junit_path, output_path,
               timings_path=Path('chain-timings.json')):
    timings = load_timings(timings_path)
    timing_stages = timings['stages']
    budget_file = timings.get('budget_file') or dict(
        path='', present=False, from_env=False, warnings=[])
    budget_file_warnings = [item for item in budget_file.get('warnings', [])
                            if isinstance(item, dict)]
    budget_sources = []
    budget_warnings = []
    for item in timing_stages:
        info = stage_budgets.stage_budget(item)
        budget_sources.append(info)
        if info['exceeded']:
            budget_warnings.append(info)
    file_budget_count = sum(1 for info in budget_sources
                            if info.get('source') == 'file')
    default_budget_count = len(budget_sources) - file_budget_count
    issues = []
    validation_rows = []
    divergence_rows = []
    coverage_rows = []
    provenance_rows = []
    budget_config_rows = []
    junit = parse_junit(junit_path)
    if junit['issue']:
        issues.append(dict(kind='junit',source=str(junit_path),
                           name='junit-report',message=junit['issue'],
                           details=''))
    junit_failures = [item for item in junit['cases']
                      if item['status'] == 'FAIL']
    if not issues and junit_failures:
        first = junit_failures[0]
        issues.append(dict(kind='junit',source=str(junit_path),
                           name=first['name'],message=first['message'],
                           details=first['details']))

    for path in report_paths:
        report = load_report(path)
        if '__load_error__' in report:
            issues.append(dict(kind='report',source=str(path),name=path.name,
                               message='cannot read report: %s' %
                               report['__load_error__'],details=''))
            continue
        kind = classify(report, path)
        if kind is None:
            continue
        cases = junit_report.report_cases(report, path)
        for item in cases:
            failure = item['failure']
            if failure is not None:
                issues.append(dict(kind=kind,source=str(path),
                                   name=item['name'],
                                   message=failure['message'],
                                   details=failure['details']))
        if kind == 'validation':
            for item in cases:
                failure = item['failure']
                validation_rows.append(dict(
                    report=str(path), name=item['name'],
                    status='FAIL' if failure is not None else 'PASS',
                    message='' if failure is None else failure['message']))
        elif kind == 'budget-config':
            for entry in report.get('cases', []) or []:
                if not isinstance(entry, dict):
                    continue
                checks = entry.get('checks', []) or []
                passed_checks = sum(1 for check_item in checks
                                    if check_item.get('ok'))
                errors = entry.get('errors', []) or []
                budget_config_rows.append(dict(
                    report=str(path), name=entry.get('name', ''),
                    status='PASS' if entry.get('ok') else 'FAIL',
                    checks='%d/%d' % (passed_checks, len(checks)),
                    message='; '.join(str(error) for error in errors)))
        elif kind == 'divergence':
            first = report.get('first_divergence')
            failed = (bool(report.get('diverged')) or
                      report.get('status') == 'fail' or
                      report.get('ci', {}).get('status') == 'fail' or
                      (first is not None and report.get('status') != 'pass'))
            row = dict(
                report=str(path), failed=failed,
                timeline=report.get('timeline', ''),
                status='FAIL' if failed else 'PASS',
                message=(junit_report.divergence_message(report)
                         if failed else 'matched'))
            if isinstance(first, dict):
                row['event'] = first.get('event')
                row['fields'] = ','.join(str(x) for x in
                                         first.get('fields', []))
                row['cause'] = first.get('candidate_cause', '')
            divergence_rows.append(row)
        elif kind == 'coverage':
            summary = report.get('summary', {})
            uncovered = report.get('uncovered', [])
            coverage_rows.append(dict(
                report=str(path),
                required=summary.get('required_checks', ''),
                covered=summary.get('covered_checks', ''),
                uncovered=len(uncovered),
                full=bool(summary.get('full_coverage',
                                      not uncovered)),
                first_uncovered=(junit_report.cell_text(uncovered[0])
                                 if uncovered else '')))
            for entry in report.get('matrix', []):
                provenance = entry.get('first_covered_by') or {}
                provenance_rows.append(dict(
                    report=str(path),
                    route=entry.get('route', ''),
                    auth=entry.get('auth', ''),
                    pnd_state=entry.get('pnd_state', ''),
                    capacity=entry.get('capacity', ''),
                    ack=entry.get('ack', ''),
                    error_cause=entry.get('error_cause', ''),
                    count=entry.get('count', ''),
                    sources=', '.join(entry.get('sources', [])),
                    first_report=provenance.get('report', ''),
                    first_event=provenance.get('event', ''),
                    first_timeline=provenance.get('timeline', '')))

    overall = not issues
    first_problem = issues[0] if issues else None
    lines = [
        '<!doctype html>',
        '<html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width, initial-scale=1">',
        '<title>Jarmin Chain Report</title>',
        '<style>',
        'body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;'
        'margin:24px;color:#17202a;background:#f7f9fb}',
        'h1{font-size:1.6rem;margin:0 0 12px}',
        'h2{font-size:1.15rem;margin:26px 0 8px;border-bottom:1px solid #d5dbe2;'
        'padding-bottom:4px}',
        '.badge{display:inline-block;padding:4px 10px;border-radius:4px;'
        'font-weight:700;color:#fff}',
        '.pass{background:#1e7e34;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.fail{background:#b02a37;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.slow{background:#b26a00;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:700}',
        '.warn{background:#8a6d00;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:700}',
        '.box{padding:12px 14px;border-radius:5px;margin:12px 0}',
        '.box.ok{background:#e8f5e9;border:1px solid #a5d6a7}',
        '.box.problem{background:#fdecea;border:1px solid #ef9a9a}',
        'table{border-collapse:collapse;width:100%;background:#fff;'
        'font-size:.88rem;margin:8px 0 18px}',
        'th,td{border:1px solid #d5dbe2;padding:5px 7px;text-align:left;'
        'vertical-align:top;word-break:break-word}',
        'th{background:#eef2f6}',
        'code{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;'
        'font-size:.84rem}',
        html_table_filter.STYLE,
        '</style></head><body>',
        '<h1>Jarmin Chain Report</h1>',
        html_table_filter.TOOLBAR,
        '<p><span class="badge %s">%s</span></p>' %
        ('pass' if overall else 'fail', 'PASS' if overall else 'FAIL'),
    ]
    if budget_warnings:
        lines.append(
            '<p><span class="warn">%d stage(s) over time budget</span></p>' %
            len(budget_warnings))
    if first_problem is None:
        lines.append('<div class="box ok"><strong>First problem:</strong> '
                     'none — all recorded checks passed and no coverage cell '
                     'is uncovered.</div>')
    else:
        lines.append(
            '<div class="box problem"><strong>First problem:</strong> '
            '[%s] %s<br><small>source: %s · check: %s</small></div>' %
            (esc(first_problem['kind']), esc(first_problem['message']),
             esc(first_problem['source']), esc(first_problem['name'])))
    lines.append('<h2>Validation</h2>')
    if not validation_rows:
        lines.append('<p>No validation report entries found.</p>')
    else:
        lines.append('<table><thead><tr><th>Report</th><th>Check</th>'
                     '<th>Status</th><th>Message</th></tr></thead><tbody>')
        for row in validation_rows:
            lines.append('<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td>'
                         '</tr>' % (esc(row['report']), esc(row['name']),
                                    status_cell(row['status'] == 'PASS'),
                                    esc(row['message'])))
        lines.append('</tbody></table>')
    lines.append('<h2>ARM/Host Divergence</h2>')
    if not divergence_rows:
        lines.append('<p>No divergence reports found.</p>')
    else:
        lines.append('<table><thead><tr><th>Report</th><th>Status</th>'
                     '<th>Timeline</th><th>First event</th><th>Fields</th>'
                     '<th>Candidate cause</th><th>Message</th></tr></thead>'
                     '<tbody>')
        for row in divergence_rows:
            lines.append(
                '<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td>'
                '<td>%s</td><td>%s</td><td>%s</td></tr>' % (
                    esc(row['report']), status_cell(not row['failed']),
                    esc(row.get('timeline', '')),
                    esc(row.get('event', '')),
                    esc(row.get('fields', '')),
                    esc(row.get('cause', '')),
                    esc(row.get('message', ''))))
        lines.append('</tbody></table>')
    lines.append('<h2>Coverage</h2>')
    if not coverage_rows:
        lines.append('<p>No coverage report found.</p>')
    else:
        lines.append('<table><thead><tr><th>Report</th><th>Required</th>'
                     '<th>Covered</th><th>Uncovered</th><th>Status</th>'
                     '<th>First uncovered cell</th></tr></thead><tbody>')
        for row in coverage_rows:
            lines.append(
                '<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td>'
                '<td>%s</td><td>%s</td></tr>' % (
                    esc(row['report']), esc(row['required']),
                    esc(row['covered']), esc(row['uncovered']),
                    status_cell(row['full']),
                    esc(row['first_uncovered'])))
        lines.append('</tbody></table>')
    lines.append('<h2>Coverage Provenance (first coverage of each cell)</h2>')
    if not provenance_rows:
        lines.append('<p>No cell provenance is present in the coverage '
                     'matrix.</p>')
    else:
        lines.append('<table><thead><tr><th>Report</th><th>Route</th>'
                     '<th>Auth</th><th>PND state</th><th>Capacity</th>'
                     '<th>Ack</th><th>Error cause</th><th>Count</th>'
                     '<th>First report</th><th>First event</th>'
                     '<th>First timeline</th></tr></thead><tbody>')
        for row in provenance_rows:
            lines.append(
                '<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td>'
                '<td>%s</td><td>%s</td><td>%s</td><td>%s</td>'
                '<td>%s</td><td>%s</td><td>%s</td></tr>' % (
                    esc(row['report']), esc(row['route']), esc(row['auth']),
                    esc(row['pnd_state']), esc(row['capacity']),
                    esc(row['ack']), esc(row['error_cause']),
                    esc(row['count']), esc(row['first_report']),
                    esc(row['first_event']), esc(row['first_timeline'])))
        lines.append('</tbody></table>')
    lines.append('<h2>Budget Configuration Test</h2>')
    if not budget_config_rows:
        lines.append('<p>No budget configuration test report found.</p>')
    else:
        lines.append(
            '<table><thead><tr><th>Report</th><th>Case</th>'
            '<th>Status</th><th>Checks passed</th><th>Message</th>'
            '</tr></thead><tbody>')
        for row in budget_config_rows:
            lines.append(
                '<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td>'
                '<td>%s</td></tr>' %
                (esc(row['report']), esc(row['name']),
                 status_cell(row['status'] == 'PASS'),
                 esc(row['checks']), esc(row['message'])))
        lines.append('</tbody></table>')
    lines.append('<h2>Budget Configuration</h2>')
    lines.append(
        '<p>Budget file: <code>%s</code> — present=%s, from_env=%s, '
        'file budgets=%d, default budgets=%d, warnings=%d</p>' %
        (esc(budget_file.get('path', '')),
         'true' if budget_file.get('present') else 'false',
         'true' if budget_file.get('from_env') else 'false',
         file_budget_count, default_budget_count,
         len(budget_file_warnings)))
    if not budget_file_warnings:
        lines.append('<p>No budget file warnings.</p>')
    else:
        lines.append(
            '<table><thead><tr><th>Kind</th><th>Stage</th><th>Reason</th>'
            '<th>Path</th><th>Value</th></tr></thead><tbody>')
        for warning in budget_file_warnings:
            value = warning.get('value')
            if isinstance(value, (dict, list)):
                value_text = json.dumps(value, sort_keys=True)
            elif value is None:
                value_text = ''
            else:
                value_text = str(value)
            lines.append(
                '<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td>'
                '<td>%s</td></tr>' %
                (esc(warning.get('kind', '')),
                 esc(warning.get('stage', '')),
                 esc(warning.get('reason', '')),
                 esc(warning.get('path', '')),
                 esc(value_text)))
        lines.append('</tbody></table>')
    lines.append('<h2>Time Budget Warnings</h2>')
    if not budget_warnings:
        lines.append('<p>No stage exceeded its time budget.</p>')
    else:
        lines.append(
            '<table><thead><tr><th>Stage</th><th>Duration (s)</th>'
            '<th>Budget (s)</th><th>Budget source</th>'
            '<th>Over budget (s)</th><th>Warning</th>'
            '</tr></thead><tbody>')
        for info in budget_warnings:
            lines.append(
                '<tr><td>%s</td><td>%.3f</td><td>%.3f</td><td>%s</td>'
                '<td>%.3f</td><td><span class="warn">WARNING</span> %s</td>'
                '</tr>' %
                (esc(info['name']), info['duration_seconds'],
                 info['budget_seconds'], esc(info.get('source', '')),
                 info['over_budget_seconds'], esc(info['message'])))
        lines.append('</tbody></table>')
    def timing_seconds(item):
        try:
            return float(item.get('duration_seconds', 0) or 0)
        except (TypeError, ValueError):
            return 0.0

    slowest_indices = sorted(
        range(len(timing_stages)),
        key=lambda i: (-timing_seconds(timing_stages[i]),
                       str(timing_stages[i].get('name', ''))))[:SLOWEST_COUNT]
    slowest_rank = {index: rank
                    for rank, index in enumerate(slowest_indices, 1)}
    lines.append('<h2>Slowest Tests</h2>')
    if not timing_stages:
        lines.append('<p>No stage timing report found.</p>')
    else:
        lines.append(
            '<table><thead><tr><th>Rank</th><th>Test / Stage</th>'
            '<th>Duration (s)</th><th>Duration (ms)</th></tr></thead><tbody>')
        for rank, index in enumerate(slowest_indices, 1):
            item = timing_stages[index]
            seconds = timing_seconds(item)
            try:
                milliseconds = int(item.get('duration_ms',
                                            round(seconds * 1000.0)))
            except (TypeError, ValueError):
                milliseconds = 0
            lines.append(
                '<tr><td><span class="slow">SLOWEST #%d</span></td>'
                '<td>%s</td><td>%.3f</td><td>%d</td></tr>' %
                (rank, esc(item.get('name', '')), seconds, milliseconds))
        lines.append('</tbody></table>')
    lines.append('<h2>Stage Timings</h2>')
    if not timing_stages:
        lines.append('<p>No stage timing report found.</p>')
    else:
        lines.append(
            '<p>Total stage time: <strong>%.3f s</strong> (%d ms) from '
            '<code>%s</code></p>' %
            (timings['total_seconds'], timings['total_ms'],
             esc(timings['path'])))
        lines.append(
            '<table><thead><tr><th>Stage</th><th>Duration (s)</th>'
            '<th>Duration (ms)</th><th>Budget (s)</th><th>Budget source</th>'
            '<th>Budget status</th><th>Status</th><th>Slowest</th>'
            '</tr></thead><tbody>')
        for index, item in enumerate(timing_stages):
            seconds = timing_seconds(item)
            try:
                milliseconds = int(item.get('duration_ms',
                                            round(seconds * 1000.0)))
            except (TypeError, ValueError):
                milliseconds = 0
            exit_code = item.get('exit_code', 0)
            status = item.get('status')
            if status is None:
                status = 'PASS' if exit_code in (0, None) else 'FAIL'
            ok = str(status).lower() == 'pass' and exit_code in (0, None)
            rank = slowest_rank.get(index)
            slow_mark = ('<span class="slow">SLOWEST #%d</span>' % rank
                         if rank else '')
            budget = budget_sources[index] if index < len(budget_sources) \
                else stage_budgets.stage_budget(item)
            if budget['exceeded']:
                budget_mark = ('<span class="warn">OVER BUDGET +%.3fs'
                               '</span>' % budget['over_budget_seconds'])
            else:
                budget_mark = 'OK'
            lines.append(
                '<tr><td>%s</td><td>%.3f</td><td>%d</td><td>%.3f</td>'
                '<td>%s</td><td>%s</td><td>%s</td><td>%s</td></tr>' %
                (esc(item.get('name', '')), seconds, milliseconds,
                 budget['budget_seconds'], esc(budget.get('source', '')),
                 budget_mark, status_cell(ok), slow_mark))
        lines.append('</tbody></table>')
    lines.append('<h2>JUnit</h2>')
    if not junit['available']:
        lines.append('<p>%s</p>' % esc(junit.get('issue') or
                                       'No JUnit report found.'))
    else:
        lines.append('<p>JUnit report: <code>%s</code> — tests=%d '
                     'failures=%d errors=%d</p>' %
                     (esc(junit['path']), junit['tests'], junit['failures'],
                      junit['errors']))
        lines.append('<table><thead><tr><th>Suite</th><th>Testcase</th>'
                     '<th>Status</th><th>Message</th></tr></thead><tbody>')
        for item in junit['cases']:
            lines.append(
                '<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td></tr>' % (
                    esc(item['suite']), esc(item['name']),
                    status_cell(item['status'] == 'PASS'),
                    esc(item['message'])))
        lines.append('</tbody></table>')
    lines.append(html_table_filter.SCRIPT)
    lines.append('</body></html>')
    output_path = Path(output_path)
    output_path.write_text('\n'.join(lines) + '\n')
    return overall, first_problem, output_path


def main(argv):
    output_path = Path('chain-report.html')
    junit_path = None
    timings_path = Path('chain-timings.json')
    report_paths = []
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg == '--output' and index + 1 < len(argv):
            output_path = Path(argv[index + 1])
            index += 2
        elif arg == '--junit' and index + 1 < len(argv):
            junit_path = Path(argv[index + 1])
            index += 2
        elif arg == '--timings' and index + 1 < len(argv):
            timings_path = Path(argv[index + 1])
            index += 2
        else:
            path = Path(arg)
            if path.suffix == '.xml':
                junit_path = path
            else:
                report_paths.append(path)
            index += 1
    discovered_junit = None
    if not report_paths:
        report_paths, discovered_junit = discover_reports()
    if junit_path is None:
        junit_path = discovered_junit
    if junit_path is None and Path('chain-junit.xml').exists():
        junit_path = Path('chain-junit.xml')
    overall, first_problem, output_path = build_html(
        report_paths, junit_path, output_path, timings_path)
    print('%s chain HTML report: status=%s output=%s' %
          ('PASS' if overall else 'FAIL',
           'PASS' if overall else 'FAIL', output_path))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

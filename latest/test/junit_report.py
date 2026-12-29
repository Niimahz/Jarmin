"""Convert validation, divergence and coverage JSON reports into one JUnit XML
file. Each check becomes a testcase; failure messages come from the first
divergence or the first uncovered coverage cell.

Stage time budget overruns are warnings by default; with --fail-on-budget or
JR_BUDGET_FAIL=1 they become failures so the CI gate exits non-zero."""
import json
import os
import sys
from pathlib import Path
from xml.sax.saxutils import escape, quoteattr
import stage_budgets


def case(name, message=None, details=None):
    return dict(
        name=str(name),
        failure=None if message is None else dict(
            message=str(message),
            details='' if details is None else str(details)),
    )


def validation_cases(report):
    if 'valid_timelines' in report or 'invalid_cases' in report:
        cases = []
        for item in report.get('valid_timelines', []):
            name = 'valid:%s' % item.get('file', 'timeline')
            if item.get('valid'):
                cases.append(case(name))
            else:
                cases.append(case(
                    name,
                    'invalid timeline: %s' % item.get('file', 'timeline'),
                    json.dumps(item)))
        for item in report.get('invalid_cases', []):
            name = 'invalid:%s' % item.get('name', 'case')
            errors = item.get('errors', [])
            if errors:
                cases.append(case(name))
            else:
                cases.append(case(
                    name,
                    'malformed timeline was not rejected: %s' %
                    item.get('name', 'case'),
                    json.dumps(item)))
        summary = report.get('summary', {})
        if summary.get('all_invalid_rejected') is False:
            cases.append(case(
                'summary',
                'invalid timeline cases were not all rejected',
                json.dumps(summary)))
        if not cases:
            cases.append(case('validation'))
        return cases
    name = 'validate:%s' % report.get('file', 'timeline')
    if report.get('valid'):
        return [case(name)]
    errors = report.get('errors', [])
    if errors:
        first = errors[0]
        message = 'validation failed at line %s: %s' % (
            first.get('line', 0), first.get('reason', 'unknown'))
    else:
        message = 'validation failed'
    return [case(name, message, json.dumps(errors))]


def divergence_message(report):
    first = report.get('first_divergence')
    if isinstance(first, dict):
        event = first.get('event')
        fields = first.get('fields', [])
        cause = first.get('candidate_cause', 'unknown')
        values = first.get('values', {})
        parts = []
        for field in fields:
            value = values.get(field, {})
            if isinstance(value, dict):
                parts.append('%s arm=%r host=%r' % (
                    field, value.get('arm'), value.get('host')))
        message = 'first divergence'
        if event is not None:
            message += ' at event %s' % event
        if fields:
            message += ' fields=%s' % ','.join(str(x) for x in fields)
        message += ' candidate_cause=%s' % cause
        if parts:
            message += ' values=(%s)' % '; '.join(parts)
        return message
    summary = report.get('ci', {}).get('summary')
    return summary or 'ARM/host replay diverged'


def divergence_cases(report):
    name = 'arm-vs-host:%s' % (report.get('timeline') or 'timeline')
    failed = (bool(report.get('diverged')) or
              report.get('status') == 'fail' or
              report.get('ci', {}).get('status') == 'fail' or
              (report.get('first_divergence') is not None and
               report.get('status') != 'pass'))
    if not failed:
        return [case(name)]
    detail = report.get('first_divergence')
    if detail is None:
        detail = report.get('ci', {})
    return [case(name, divergence_message(report), json.dumps(detail))]


def cell_text(value):
    if isinstance(value, list):
        return '/'.join(str(x) for x in value)
    if isinstance(value, dict):
        if 'cell' in value:
            return cell_text(value['cell'])
        if 'state' in value and 'capacity' in value:
            return '%s/%s' % (value['state'], value['capacity'])
    return str(value)


def coverage_cases(report):
    sections = report.get('coverage')
    if isinstance(sections, dict) and sections:
        cases = []
        for dimension in sorted(sections):
            section = sections.get(dimension) or {}
            uncovered = section.get('uncovered', [])
            name = 'coverage:%s' % dimension
            if not uncovered:
                cases.append(case(name))
            else:
                cases.append(case(
                    name,
                    'uncovered cell: %s' % cell_text(uncovered[0]),
                    json.dumps(section)))
        summary = report.get('summary', {})
        if (summary.get('full_coverage') is False and
                all(item['failure'] is None for item in cases)):
            uncovered = report.get('uncovered', [])
            first = uncovered[0] if uncovered else 'unknown'
            cases.append(case(
                'coverage:summary',
                'coverage incomplete; uncovered cell: %s' % cell_text(first),
                json.dumps(uncovered)))
        return cases
    uncovered = report.get('uncovered', [])
    summary = report.get('summary', {})
    complete = summary.get('full_coverage', not uncovered)
    if complete:
        return [case('coverage:all')]
    first = uncovered[0] if uncovered else 'unknown'
    return [case('coverage:all',
                 'uncovered cell: %s' % cell_text(first),
                 json.dumps(uncovered))]


def budget_config_cases(report):
    cases = []
    for entry in report.get('cases', []) or []:
        if not isinstance(entry, dict):
            continue
        name = 'budget-config:%s' % entry.get('name', 'case')
        if entry.get('ok'):
            cases.append(case(name))
        else:
            errors = entry.get('errors', [])
            message = errors[0] if errors else 'budget config test failed'
            cases.append(case(name, message, json.dumps(entry)))
    if not cases:
        cases.append(case('budget-config'))
    return cases


def long_cycle_cases(report):
    cases = []
    for entry in report.get('cases', []) or []:
        if not isinstance(entry, dict):
            continue
        name = 'cycle:%s' % entry.get('cycle', '?')
        if entry.get('ok'):
            cases.append(case(name))
        else:
            errors = entry.get('errors', [])
            message = errors[0] if errors else 'long cycle failed'
            cases.append(case(name, message, json.dumps(entry)))
    if not cases:
        cases.append(case('long-cycle', 'no cycles recorded',
                          json.dumps(report.get('summary', {}))))
        return cases
    summary = report.get('summary', {})
    failed = summary.get('failed')
    if failed not in (None, 0):
        cases.append(case('long-cycle:summary',
                          'long cycle failures reported: %s' % failed,
                          json.dumps(summary)))
    return cases


def report_cases(report, path):
    if report.get('format') == 'chain-long-cycle-test-v1':
        return long_cycle_cases(report)
    if report.get('format') == 'chain-budget-config-test-v1':
        return budget_config_cases(report)
    if ('valid' in report or 'valid_timelines' in report or
            'invalid_cases' in report):
        return validation_cases(report)
    if 'first_divergence' in report or 'diverged' in report:
        return divergence_cases(report)
    if 'coverage' in report or ('uncovered' in report and 'summary' in report):
        return coverage_cases(report)
    if path.name.endswith('-validation.json'):
        return validation_cases(report)
    if path.name.endswith('-divergence.json'):
        return divergence_cases(report)
    if path.name.endswith('-coverage.json'):
        return coverage_cases(report)
    return []


def discover_reports():
    paths = []
    for pattern in ('*-validation.json', '*-divergence.json',
                    '*-coverage.json', 'budget-config-test.json',
                    'long-cycle.json'):
        for path in sorted(Path('.').glob(pattern)):
            if path not in paths:
                paths.append(path)
    return paths


def unit_time(item):
    try:
        return float(item.get('time', 0) or 0)
    except (TypeError, ValueError):
        return 0.0


def build_xml(suites):
    total = sum(len(suite['cases']) for suite in suites)
    failures = sum(1 for suite in suites for item in suite['cases']
                   if item['failure'])
    budget_warnings = sum(1 for suite in suites for item in suite['cases']
                          if item.get('budget_exceeded'))
    total_time = sum(unit_time(item) for suite in suites
                     for item in suite['cases'])
    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        '<testsuites name="chain-ci" tests="%d" failures="%d" errors="0" '
        'time="%.3f" warnings="%d">' %
        (total, failures, total_time, budget_warnings),
    ]
    for suite in suites:
        suite_failures = sum(1 for item in suite['cases']
                             if item['failure'])
        suite_warnings = sum(1 for item in suite['cases']
                             if item.get('budget_exceeded'))
        suite_time = sum(unit_time(item) for item in suite['cases'])
        lines.append(
            '  <testsuite name=%s tests="%d" failures="%d" errors="0" '
            'time="%.3f" warnings="%d">' %
            (quoteattr(suite['name']), len(suite['cases']),
             suite_failures, suite_time, suite_warnings))
        if (suite.get('slowest') or suite.get('budget_warnings') or
                suite.get('budget')):
            lines.append('    <properties>')
            if suite.get('slowest'):
                lines.append(
                    '      <property name="slowest" value=%s/>' %
                    quoteattr(','.join(str(x) for x in suite['slowest'])))
                lines.append(
                    '      <property name="slowest_count" value="%d"/>' %
                    len(suite['slowest']))
            if suite.get('budget_warnings'):
                lines.append(
                    '      <property name="budget_exceeded" value=%s/>' %
                    quoteattr(','.join(str(x)
                                       for x in suite['budget_warnings'])))
                lines.append(
                    '      <property name="budget_exceeded_count" value="%d"/>'
                    % len(suite['budget_warnings']))
            budget = suite.get('budget')
            if isinstance(budget, dict):
                source_file = budget.get('source_file') or []
                source_default = budget.get('source_default') or []
                budget_warnings_file = budget.get('warnings') or []
                lines.append(
                    '      <property name="budget_file" value=%s/>' %
                    quoteattr(str(budget.get('path', ''))))
                lines.append(
                    '      <property name="budget_file_present" value="%s"/>'
                    % ('true' if budget.get('present') else 'false'))
                lines.append(
                    '      <property name="budget_file_from_env" value="%s"/>'
                    % ('true' if budget.get('from_env') else 'false'))
                lines.append(
                    '      <property name="budget_source_file" value=%s/>' %
                    quoteattr(','.join(str(x) for x in source_file)))
                lines.append(
                    '      <property name="budget_source_file_count" '
                    'value="%d"/>' % len(source_file))
                lines.append(
                    '      <property name="budget_source_default_count" '
                    'value="%d"/>' % len(source_default))
                lines.append(
                    '      <property name="budget_file_warning_count" '
                    'value="%d"/>' % len(budget_warnings_file))
                for index, warning in enumerate(budget_warnings_file):
                    lines.append(
                        '      <property name="budget_file_warning_%d" '
                        'value=%s/>' %
                        (index, quoteattr(json.dumps(warning,
                                                     sort_keys=True))))
            lines.append('    </properties>')
        for item in suite['cases']:
            attrs = 'classname=%s name=%s' % (
                quoteattr(suite['name']), quoteattr(item['name']))
            if 'time' in item:
                attrs += ' time="%.3f"' % unit_time(item)
            if item.get('slowest'):
                attrs += ' slowest="true" slowest_rank="%d"' % int(
                    item.get('slowest_rank', 0))
            if item.get('budget_exceeded'):
                try:
                    budget_seconds = float(item.get('budget_seconds', 0) or 0)
                except (TypeError, ValueError):
                    budget_seconds = 0.0
                attrs += (' budget_exceeded="true" budget_seconds="%.3f"' %
                          budget_seconds)
            failure = item['failure']
            warning = (item.get('budget_message')
                       if item.get('budget_exceeded') else None)
            if failure is None and warning is None:
                lines.append('    <testcase %s/>' % attrs)
            else:
                lines.append('    <testcase %s>' % attrs)
                if failure is not None:
                    lines.append(
                        '      <failure message=%s type=%s>%s'
                        '</failure>' %
                        (quoteattr(failure['message']),
                         quoteattr(failure.get('type', 'failure')),
                         escape(failure['details'])))
                if warning is not None:
                    lines.append('      <system-out>%s</system-out>' %
                                 escape(warning))
                lines.append('    </testcase>')
        lines.append('  </testsuite>')
    lines.append('</testsuites>')
    return ('\n'.join(lines) + '\n', total, failures, budget_warnings)


SLOWEST_COUNT = 3


def load_budget_metadata(path=Path('chain-timings.json')):
    result = dict(path='', present=False, from_env=False, warnings=[])
    if not path.exists():
        return result
    try:
        data = json.loads(path.read_text())
    except (OSError, ValueError):
        return result
    if not isinstance(data, dict):
        return result
    info = data.get('budget_file')
    if not isinstance(info, dict):
        return result
    warnings = info.get('warnings')
    if not isinstance(warnings, list):
        warnings = []
    return dict(
        path=str(info.get('path', '')),
        present=bool(info.get('present')),
        from_env=bool(info.get('from_env')),
        warnings=[item for item in warnings if isinstance(item, dict)])


def budget_gate_enabled():
    value = os.environ.get('JR_BUDGET_FAIL', '').strip().lower()
    return value in ('1', 'true', 'yes', 'on')


def load_stage_timings(path=Path('chain-timings.json'),
                       fail_on_budget=False):
    if not path.exists():
        return []
    try:
        data = json.loads(path.read_text())
    except (OSError, ValueError):
        return []
    if not isinstance(data, dict):
        return []
    stages = data.get('stages', [])
    if not isinstance(stages, list):
        return []
    cases = []
    for stage in stages:
        if not isinstance(stage, dict):
            continue
        name = str(stage.get('name', 'stage'))
        try:
            seconds = float(stage.get('duration_seconds', 0) or 0)
        except (TypeError, ValueError):
            seconds = 0.0
        exit_code = stage.get('exit_code', 0)
        failure = None
        if exit_code not in (0, None):
            failure = dict(
                message='stage exited with code %s' % exit_code,
                details=json.dumps(stage))
        budget = stage_budgets.stage_budget(stage)
        entry = dict(name=name, failure=failure, time=seconds,
                     budget_source=budget.get('source', 'default'))
        if budget['exceeded']:
            entry['budget_exceeded'] = True
            entry['budget_seconds'] = budget['budget_seconds']
            entry['budget_message'] = budget['message']
            if fail_on_budget:
                if failure is None:
                    failure = dict(message=budget['message'],
                                   details=json.dumps(stage),
                                   type='budget')
                    entry['failure'] = failure
                else:
                    failure['message'] = '%s; %s' % (failure['message'],
                                                     budget['message'])
        cases.append(entry)
    order = sorted(range(len(cases)),
                   key=lambda i: (-float(cases[i].get('time', 0) or 0),
                                  cases[i]['name']))
    for rank, index in enumerate(order[:SLOWEST_COUNT], 1):
        cases[index]['slowest'] = True
        cases[index]['slowest_rank'] = rank
    return cases


def main(argv):
    output = Path('chain-junit.xml')
    paths = []
    gate_flag = False
    index = 1
    while index < len(argv):
        if argv[index] == '--output' and index + 1 < len(argv):
            output = Path(argv[index + 1])
            index += 2
        elif argv[index] in ('--fail-on-budget', '--budget-gate'):
            gate_flag = True
            index += 1
        else:
            paths.append(Path(argv[index]))
            index += 1
    gate = gate_flag or budget_gate_enabled()
    if not paths:
        paths = discover_reports()
    suites = []
    for path in paths:
        try:
            report = json.loads(path.read_text())
        except (OSError, ValueError) as error:
            cases = [case(path.name,
                          'cannot read report: %s' % error, str(error))]
        else:
            cases = report_cases(report, path)
        if cases:
            suites.append(dict(name=path.stem, cases=cases))
    timing_cases = load_stage_timings(fail_on_budget=gate)
    if timing_cases:
        budget_meta = load_budget_metadata()
        budget_meta['source_file'] = [
            item['name'] for item in timing_cases
            if item.get('budget_source') == 'file']
        budget_meta['source_default'] = [
            item['name'] for item in timing_cases
            if item.get('budget_source') != 'file']
        suites.append(dict(
            name='stage-timings', cases=timing_cases,
            slowest=[item['name'] for item in timing_cases
                     if item.get('slowest')],
            budget_warnings=[item['name'] for item in timing_cases
                             if item.get('budget_exceeded')],
            budget=budget_meta))
    xml, total, failures, warnings = build_xml(suites)
    output.write_text(xml)
    print('%s JUnit chain gate: tests=%d failures=%d warnings=%d '
          'budget_gate=%s output=%s' %
          ('PASS' if failures == 0 else 'FAIL', total, failures, warnings,
           'fail' if gate else 'warn', output))
    return 0 if failures == 0 else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

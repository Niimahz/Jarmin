"""Publish a chain JUnit XML report as GitHub Actions annotations and a
readable Markdown job summary so failing tests and stages are visible on the
pull request or commit without opening the uploaded artifacts."""
import os
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

MAX_ANNOTATIONS = 10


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


def parse_xml(path):
    root = ET.fromstring(path.read_text())
    if root.tag == 'testsuites':
        suites = root.findall('./testsuite')
    elif root.tag == 'testsuite':
        suites = [root]
    else:
        suites = []
    cases = []
    for suite in suites:
        suite_name = suite.attrib.get('name', path.stem)
        for item in suite.findall('./testcase'):
            failure = item.find('./failure')
            error = item.find('./error')
            skipped = item.find('./skipped')
            node = failure if failure is not None else error
            if node is not None:
                status = 'FAIL'
            elif skipped is not None:
                status = 'SKIP'
            else:
                status = 'PASS'
            system_out = item.find('./system-out')
            cases.append(dict(
                suite=suite_name,
                name=item.attrib.get('name', ''),
                status=status,
                message='' if node is None else node.attrib.get('message', ''),
                type='' if node is None else node.attrib.get('type', ''),
                details='' if node is None else (node.text or ''),
                system_out='' if system_out is None
                else (system_out.text or ''),
                budget_exceeded=item.attrib.get('budget_exceeded') == 'true',
                budget_seconds=item.attrib.get('budget_seconds', '')))
    return cases


def annotations(cases):
    commands = []
    failures = [item for item in cases if item['status'] == 'FAIL']
    for item in failures[:MAX_ANNOTATIONS]:
        detail = item['message'] or item['details'] or 'test failed'
        if item['message'] and item['details']:
            detail = '%s %s' % (item['message'], item['details'])
        detail = ' '.join(str(detail).split())[:1000]
        commands.append('::error title=JUnit %s::%s' % (
            escape_title('%s: %s' % (item['suite'], item['name'])),
            escape_command(detail)))
    if len(failures) > MAX_ANNOTATIONS:
        commands.append(
            '::warning title=JUnit::%d more failing tests are listed in '
            'the job summary' % (len(failures) - MAX_ANNOTATIONS))
    budget = [item for item in cases
              if item['budget_exceeded'] and item['status'] != 'FAIL']
    for item in budget[:MAX_ANNOTATIONS]:
        message = item['system_out'] or (
            'time budget exceeded: %s s' % item['budget_seconds'])
        commands.append('::warning title=%s::%s' % (
            escape_title('Budget exceeded: %s' % item['name']),
            escape_command(message[:1000])))
    if len(budget) > MAX_ANNOTATIONS:
        commands.append(
            '::warning title=Budget::%d more time budget warnings are '
            'listed in the job summary' % (len(budget) - MAX_ANNOTATIONS))
    return commands


def build_summary(report_path, cases, note=None):
    failures = [item for item in cases if item['status'] == 'FAIL']
    skipped = [item for item in cases if item['status'] == 'SKIP']
    budget = [item for item in cases if item['budget_exceeded']]
    status = 'FAIL' if failures else 'PASS'
    lines = [
        '## Chain JUnit Summary',
        '',
        '- JUnit report: `%s`' % report_path,
        '- Status: **%s**' % status,
        '- Tests: %d, failures: %d, skipped: %d, budget warnings: %d' %
        (len(cases), len(failures), len(skipped), len(budget)),
        '',
    ]
    if note:
        lines.extend(['> %s' % note, ''])
    if failures:
        lines.extend([
            '### Failed tests and stages (%d)' % len(failures),
            '',
            '| Suite | Test / Stage | Type | Message |',
            '| --- | --- | --- | --- |'])
        for item in failures[:50]:
            message = item['message'] or item['details'][:300]
            lines.append('| %s | %s | %s | %s |' % (
                md_escape(item['suite']), md_escape(item['name']),
                md_escape(item['type'] or 'failure'),
                md_escape(message[:500])))
        if len(failures) > 50:
            lines.append('')
            lines.append('_%d more failures are in `%s`._' %
                         (len(failures) - 50, report_path))
        lines.append('')
    else:
        lines.extend(['All %d JUnit tests passed.' % len(cases), ''])
    if budget:
        lines.extend([
            '### Time budget warnings (%d)' % len(budget),
            '',
            '| Suite | Stage | Budget (s) | Warning |',
            '| --- | --- | --- | --- |'])
        for item in budget[:50]:
            warning = item['system_out'] or 'time budget exceeded'
            lines.append('| %s | %s | %s | %s |' % (
                md_escape(item['suite']), md_escape(item['name']),
                md_escape(item['budget_seconds']),
                md_escape(warning[:300])))
        if len(budget) > 50:
            lines.append('')
            lines.append('_%d more budget warnings are in `%s`._' %
                         (len(budget) - 50, report_path))
        lines.append('')
    return '\n'.join(lines)


def main(argv):
    report_path = Path('chain-junit.xml')
    summary_path = None
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--summary', '--output') and index + 1 < len(argv):
            summary_path = Path(argv[index + 1])
            index += 2
        elif arg in ('--junit', '--input') and index + 1 < len(argv):
            report_path = Path(argv[index + 1])
            index += 2
        else:
            report_path = Path(arg)
            index += 1
    note = None
    cases = []
    if not report_path.exists():
        note = 'JUnit report not found: %s' % report_path
    else:
        try:
            cases = parse_xml(report_path)
        except (OSError, ET.ParseError) as error:
            note = 'cannot parse JUnit report: %s' % error
    if note:
        print('::warning title=JUnit::%s' % escape_command(note))
        summary = build_summary(report_path, [], note)
    else:
        for command in annotations(cases):
            print(command)
        summary = build_summary(report_path, cases)
    print(summary)
    if summary_path is not None:
        try:
            summary_path.write_text(summary + '\n')
        except OSError as error:
            print('::warning title=JUnit::cannot write summary file: %s' %
                  escape_command(error))
    step_summary = os.environ.get('GITHUB_STEP_SUMMARY')
    if step_summary:
        try:
            with open(step_summary, 'a', encoding='utf-8') as handle:
                handle.write(summary + '\n')
        except OSError as error:
            print('::warning title=JUnit::cannot write step summary: %s' %
                  escape_command(error))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

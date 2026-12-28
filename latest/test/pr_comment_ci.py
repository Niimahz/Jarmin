"""Publish a summary comment on pull requests from the chain gate workflow.

When the workflow fails on a pull request the script creates or updates one
comment (identified by a hidden marker) with the overall status, JUnit test
failures and the first ARM divergence or report error. When the workflow
succeeds the previously posted comment is removed."""
import json
import os
import sys
import urllib.error
import urllib.request
import xml.etree.ElementTree as ET
from pathlib import Path
from urllib.parse import quote

MARKER = '<!-- jarmin-chain-gate-pr-summary -->'
MAX_JUNIT_FAILURES = 20
MAX_MESSAGE = 500
MAX_BODY = 60000


def escape_command(value):
    return (str(value).replace('%', '%25').replace('\r', '%0D')
            .replace('\n', '%0A'))


def text(value, limit=MAX_MESSAGE):
    if value is None:
        return ''
    result = ' '.join(str(value).split())
    if len(result) > limit:
        result = result[:limit - 3].rstrip() + '...'
    return result


def code_span(value, limit=MAX_MESSAGE):
    if value is None:
        return '`-`'
    result = text(value, limit).replace('`', "'")
    return '`%s`' % result


def load_json_file(path):
    if path is None:
        return None
    try:
        data = json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return None
    return data if isinstance(data, dict) else None


def json_files(root, pattern):
    root = Path(root)
    if not root.is_dir():
        return []
    return [path for path in sorted(root.rglob(pattern)) if path.is_file()]


def resolve_report(root, reference, base_dir=None):
    if not reference:
        return None
    root = Path(root)
    name = Path(str(reference)).name
    if not name:
        return None
    candidates = []
    if base_dir is not None:
        candidates.append(Path(base_dir) / name)
    candidates.extend([Path(str(reference)), root / name])
    for candidate in candidates:
        try:
            if candidate.is_file():
                return candidate
        except OSError:
            continue
    if root.is_dir():
        for candidate in sorted(root.rglob(name)):
            if candidate.is_file():
                return candidate
    return None


def divergence_text(divergence):
    if not isinstance(divergence, dict):
        return 'divergence reported'
    parts = []
    if divergence.get('event') is not None:
        parts.append('event=%s' % divergence.get('event'))
    kind = divergence.get('kind')
    if kind:
        parts.append('kind=%s' % kind)
    fields = divergence.get('fields')
    if isinstance(fields, list) and fields:
        parts.append('fields=%s' % ','.join(str(item) for item in fields))
    values = divergence.get('values')
    if isinstance(values, dict):
        field_names = fields if isinstance(fields, list) else sorted(values)
        for field in field_names:
            value = values.get(field)
            if isinstance(value, dict) and ('arm' in value or 'host' in value):
                parts.append('%s arm=%r host=%r' % (
                    field, value.get('arm'), value.get('host')))
    cause = divergence.get('candidate_cause')
    if cause:
        parts.append('cause=%s' % cause)
    return ' '.join(parts) or 'divergence reported'


def cell_issue_text(cell_coverage):
    if not isinstance(cell_coverage, dict):
        return None
    cells = cell_coverage.get('cells')
    if not isinstance(cells, dict):
        cells = {}
    required = cell_coverage.get('required')
    if not isinstance(required, list) or not required:
        required = sorted(cells)
    for label in required:
        cell = cells.get(label)
        if not isinstance(cell, dict):
            continue
        host_covered = bool(cell.get('covered_in_host'))
        arm_covered = bool(cell.get('covered_in_arm'))
        matched = bool(cell.get('matched'))
        if host_covered and arm_covered and matched:
            continue
        reasons = []
        if not host_covered:
            reasons.append('not covered in host report')
        if not arm_covered:
            reasons.append('not covered in ARM replay')
        if host_covered and arm_covered and not matched:
            reasons.append('event/action mismatch')
        return ('cell=%s host(covered=%s event=%s action=%s) '
                'arm(covered=%s event=%s action=%s) matched=%s reason=%s' % (
                    label, host_covered, cell.get('host_event'),
                    cell.get('host_action') or '-',
                    arm_covered, cell.get('arm_event'),
                    cell.get('arm_action') or '-',
                    matched, '; '.join(reasons)))
    return None


def error_reason(item):
    if isinstance(item, str):
        return text(item)
    if not isinstance(item, dict):
        return ''
    parts = []
    for key in ('file', 'path', 'stage', 'line', 'scenario', 'cell',
                'field', 'kind'):
        value = item.get(key)
        if value not in (None, ''):
            parts.append('%s=%s' % (key, value))
    reason = item.get('reason') or item.get('message') or ''
    if reason:
        parts.append(str(reason))
    if parts:
        return text(' '.join(parts))
    return text(json.dumps(item, sort_keys=True))


def first_error_reason(errors):
    if not isinstance(errors, list):
        return ''
    for item in errors:
        reason = error_reason(item)
        if reason:
            return reason
    return ''


def find_arm_issue(root):
    for path in json_files(root, 'chain-arm-aggregate-*.json'):
        data = load_json_file(path)
        if not isinstance(data, dict):
            continue
        runs = data.get('runs')
        if isinstance(runs, list):
            for run in runs:
                if not isinstance(run, dict):
                    continue
                divergence = run.get('divergence')
                if divergence is None and run.get('divergence_report'):
                    report_path = resolve_report(
                        root, run.get('divergence_report'),
                        base_dir=path.parent)
                    report_data = load_json_file(report_path)
                    if isinstance(report_data, dict) and (
                            report_data.get('diverged') or
                            report_data.get('first_divergence') is not None):
                        divergence = report_data.get('first_divergence')
                        if not isinstance(divergence, dict):
                            report_ci = report_data.get('ci')
                            if not isinstance(report_ci, dict):
                                report_ci = {}
                            divergence = dict(
                                kind='divergence',
                                candidate_cause=report_ci.get('summary') or
                                'ARM/host replay diverged')
                result = run.get('result')
                if not isinstance(result, dict):
                    result = {}
                cells_verified = run.get('cells_verified')
                failed = (result.get('status') != 'pass' or
                          result.get('all_match') is False or
                          divergence is not None or
                          cells_verified is False)
                if not failed:
                    continue
                subject = '%s / %s' % (
                    run.get('scenario') or 'scenario',
                    run.get('release') or 'release')
                if isinstance(divergence, dict):
                    return dict(
                        kind='ARM divergence', source=path.name,
                        subject=subject, reason=divergence_text(divergence))
                cell_text = cell_issue_text(run.get('cell_coverage'))
                if cell_text:
                    return dict(
                        kind='ARM coverage', source=path.name,
                        subject=subject, reason=cell_text)
                if cells_verified is False:
                    return dict(
                        kind='ARM coverage', source=path.name,
                        subject=subject,
                        reason='coverage scenario marked cells_verified=false')
                if (result.get('status') != 'pass' or
                        result.get('all_match') is False):
                    return dict(
                        kind='ARM replay', source=path.name,
                        subject=subject,
                        reason='status=%s all_match=%s cells_verified=%s' % (
                            result.get('status'), result.get('all_match'),
                            cells_verified))
        summary = data.get('summary')
        if isinstance(summary, dict) and (
                summary.get('all_passed') is False or
                summary.get('coverage_cells_verified') is False):
            return dict(
                kind='ARM aggregate', source=path.name,
                subject=path.stem,
                reason='all_passed=%s coverage_cells_verified=%s' % (
                    summary.get('all_passed'),
                    summary.get('coverage_cells_verified')))
    for path in json_files(root, '*-divergence.json'):
        data = load_json_file(path)
        if not isinstance(data, dict):
            continue
        first = data.get('first_divergence')
        ci = data.get('ci') if isinstance(data.get('ci'), dict) else {}
        failed = (bool(data.get('diverged')) or
                  data.get('status') == 'fail' or
                  ci.get('status') == 'fail' or
                  (first is not None and data.get('status') != 'pass'))
        if not failed:
            continue
        if isinstance(first, dict):
            reason = divergence_text(first)
        else:
            reason = str(ci.get('summary') or 'ARM/host replay diverged')
        return dict(
            kind='ARM divergence', source=path.name,
            subject=str(data.get('timeline') or path.stem), reason=reason)
    for path in json_files(root, 'reproducer-verification-*.json'):
        data = load_json_file(path)
        if not isinstance(data, dict):
            continue
        entries = data.get('entries')
        if not isinstance(entries, list):
            continue
        for item in entries:
            if not isinstance(item, dict) or item.get('reproduced'):
                continue
            subject = '%s / %s' % (
                item.get('scenario') or 'scenario',
                item.get('release') or 'release')
            reason = item.get('reason') or 'reproducer did not reproduce'
            return dict(
                kind='reproducer', source=path.name, subject=subject,
                reason='target event=%s status=%s reason=%s' % (
                    item.get('target_event'), item.get('status'), reason))
    return None


def find_chain_issue(root):
    for path in json_files(root, '*-validation.json'):
        data = load_json_file(path)
        if not isinstance(data, dict):
            continue
        if 'valid_timelines' in data or 'invalid_cases' in data:
            timelines = data.get('valid_timelines')
            if not isinstance(timelines, list):
                timelines = []
            invalid_cases = data.get('invalid_cases')
            if not isinstance(invalid_cases, list):
                invalid_cases = []
            for item in timelines:
                if isinstance(item, dict) and item.get('valid') is False:
                    return dict(
                        kind='timeline validation', source=path.name,
                        subject=str(item.get('file') or path.stem),
                        reason=first_error_reason(item.get('errors')) or
                        'timeline is invalid')
            for item in invalid_cases:
                if isinstance(item, dict) and not item.get('errors'):
                    return dict(
                        kind='timeline validation', source=path.name,
                        subject=str(item.get('name') or path.stem),
                        reason='malformed timeline was not rejected')
            summary = data.get('summary')
            if isinstance(summary, dict) and \
                    summary.get('all_invalid_rejected') is False:
                return dict(
                    kind='timeline validation', source=path.name,
                    subject=path.stem,
                    reason='invalid timeline cases were not all rejected')
        elif data.get('valid') is False:
            return dict(
                kind='timeline validation', source=path.name,
                subject=str(data.get('file') or path.stem),
                reason=first_error_reason(data.get('errors')) or
                'validation failed')
    for path in json_files(root, 'chain-package-signature-ci.json'):
        data = load_json_file(path)
        if isinstance(data, dict) and data.get('valid') is False:
            signature = data.get('signature')
            if not isinstance(signature, dict):
                signature = {}
            return dict(
                kind='package signature', source=path.name,
                subject=str(data.get('package') or path.stem),
                reason=first_error_reason(data.get('errors')) or
                'signature status=%s' % (
                    signature.get('status') or 'unknown'))
    for path in json_files(root, 'chain-package-ci-summary.json'):
        data = load_json_file(path)
        if isinstance(data, dict) and data.get('valid') is False:
            return dict(
                kind='package comparison', source=path.name,
                subject=str(data.get('current') or path.stem),
                reason=first_error_reason(data.get('errors')) or
                'package comparison failed')
    for path in json_files(root, 'report-schema-check.json'):
        data = load_json_file(path)
        if isinstance(data, dict):
            reason = first_error_reason(data.get('errors'))
            if reason:
                return dict(
                    kind='schema validation', source=path.name,
                    subject=path.stem, reason=reason)
    for path in json_files(root, '*-divergence.json'):
        data = load_json_file(path)
        if not isinstance(data, dict):
            continue
        first = data.get('first_divergence')
        ci = data.get('ci') if isinstance(data.get('ci'), dict) else {}
        failed = (bool(data.get('diverged')) or
                  data.get('status') == 'fail' or
                  ci.get('status') == 'fail' or
                  (first is not None and data.get('status') != 'pass'))
        if not failed:
            continue
        if isinstance(first, dict):
            reason = divergence_text(first)
        else:
            reason = str(ci.get('summary') or 'ARM/host replay diverged')
        return dict(
            kind='divergence', source=path.name,
            subject=str(data.get('timeline') or path.stem), reason=reason)
    return None


def parse_junit_file(path):
    entry = dict(path=str(path), tests=None, cases=[], error=None)
    try:
        tree = ET.parse(str(path))
    except (ET.ParseError, OSError) as error:
        entry['error'] = 'cannot parse JUnit XML: %s' % error
        return entry
    root = tree.getroot()
    try:
        if root.attrib.get('tests') is not None:
            entry['tests'] = int(root.attrib.get('tests'))
    except (TypeError, ValueError):
        entry['tests'] = None
    for suite in root.iter('testsuite'):
        suite_name = suite.get('name') or Path(path).stem
        for case in suite.findall('testcase'):
            node = case.find('failure')
            if node is None:
                node = case.find('error')
            if node is None:
                continue
            message = node.get('message') or ''
            details = (node.text or '').strip()
            if not message and details:
                message = details.splitlines()[0]
            entry['cases'].append(dict(
                suite=suite_name,
                name=case.get('name') or 'case',
                type=node.get('type') or 'failure',
                message=text(message or 'test failed')))
    return entry


def collect_junit(root):
    root = Path(root)
    entries = []
    if not root.is_dir():
        return entries
    for path in sorted(root.rglob('chain-junit.xml')):
        if not path.is_file():
            continue
        entry = parse_junit_file(path)
        try:
            entry['path'] = str(path.relative_to(root))
        except ValueError:
            pass
        entries.append(entry)
    return entries


def junit_first_issue(junit_entries):
    for entry in junit_entries:
        if entry.get('error'):
            return dict(
                kind='JUnit report',
                source=entry.get('path') or 'chain-junit.xml',
                subject='', reason=entry['error'])
        cases = entry.get('cases') or []
        if cases:
            case = cases[0]
            return dict(
                kind='JUnit failure',
                source=entry.get('path') or 'chain-junit.xml',
                subject='%s / %s' % (
                    case.get('suite') or 'suite',
                    case.get('name') or 'case'),
                reason=case.get('message') or 'test failed')
    return None


def build_comment(results, failed, junit_entries, first_issue, run_url,
                  marker=MARKER, heading='Chain Gate PR Summary',
                  extra_lines=None):
    lines = [
        marker,
        '## %s' % heading,
        '',
        '- Overall status: **%s**' % ('FAIL' if failed else 'PASS'),
    ]
    if run_url:
        lines.append('- Workflow run: [View run and logs](%s)' % run_url)
    job_parts = ['%s=%s' % (name, value)
                 for name, value in results.items() if value]
    if job_parts:
        lines.append('- Jobs: %s' % ', '.join(job_parts))
    if extra_lines:
        lines.extend(extra_lines)
    lines.append('')
    lines.append('### JUnit failures')
    lines.append('')
    total_failures = sum(len(entry.get('cases') or [])
                         for entry in junit_entries)
    parse_errors = [entry for entry in junit_entries if entry.get('error')]
    if not junit_entries:
        lines.append('No `chain-junit.xml` was found in the report artifacts.')
    elif total_failures == 0 and not parse_errors:
        lines.append('No JUnit test failures were recorded.')
    else:
        for entry in junit_entries:
            if entry.get('error'):
                lines.append('- %s: %s' % (
                    code_span(entry.get('path') or 'JUnit'),
                    text(entry['error'])))
                continue
            cases = entry.get('cases') or []
            if not cases:
                continue
            lines.append('')
            lines.append('**%s** (%d failure%s)' % (
                code_span(entry.get('path') or 'chain-junit.xml'),
                len(cases), '' if len(cases) == 1 else 's'))
            lines.append('')
            for case in cases[:MAX_JUNIT_FAILURES]:
                lines.append('- %s / %s: %s' % (
                    code_span(case.get('suite'), 120),
                    code_span(case.get('name'), 160),
                    text(case.get('message'))))
            if len(cases) > MAX_JUNIT_FAILURES:
                lines.append('- _%d more failures are in the artifact._' % (
                    len(cases) - MAX_JUNIT_FAILURES))
    lines.append('')
    lines.append('### First divergence / error')
    lines.append('')
    if first_issue:
        subject = first_issue.get('subject')
        subject_text = ' (%s)' % text(subject, 200) if subject else ''
        lines.append('- **%s**%s from %s: %s' % (
            first_issue.get('kind', 'error'), subject_text,
            code_span(first_issue.get('source') or 'report'),
            text(first_issue.get('reason') or 'unknown error', 800)))
    else:
        lines.append('No divergence or error report was found in the '
                     'downloaded artifacts.')
    return '\n'.join(lines)


def trim_body(body):
    if len(body) <= MAX_BODY:
        return body
    cut = body[:MAX_BODY]
    if '\n' in cut:
        cut = cut.rsplit('\n', 1)[0]
    return (cut.rstrip() + '\n\n'
            '_Comment truncated; see the workflow run for the full report._')


def api_request(method, url, token, payload=None):
    headers = {
        'Authorization': 'Bearer %s' % token,
        'Accept': 'application/vnd.github+json',
        'X-GitHub-Api-Version': '2022-11-28',
        'User-Agent': 'jarmin-chain-gate',
    }
    data = None
    if payload is not None:
        data = json.dumps(payload).encode('utf-8')
        headers['Content-Type'] = 'application/json'
    request = urllib.request.Request(
        url, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            raw = response.read().decode('utf-8')
            return response.status, (json.loads(raw) if raw.strip() else None)
    except urllib.error.HTTPError as error:
        raw = error.read().decode('utf-8', 'replace')
        raise RuntimeError(
            'GitHub API %s %s failed: HTTP %s %s' % (
                method, url, error.code, raw[:300]))
    except urllib.error.URLError as error:
        raise RuntimeError(
            'GitHub API %s %s failed: %s' % (method, url, error.reason))


def find_summary_comment(api_url, repository, pr_number, token):
    base = api_url.rstrip('/')
    quote_repo = quote(repository, safe='/')
    quote_pr = quote(str(pr_number), safe='')
    page = 1
    while page <= 10:
        url = ('%s/repos/%s/issues/%s/comments?per_page=100&page=%d' %
               (base, quote_repo, quote_pr, page))
        _, data = api_request('GET', url, token)
        if not isinstance(data, list):
            return None
        for item in data:
            if (isinstance(item, dict) and
                    MARKER in str(item.get('body') or '')):
                return item
        if len(data) < 100:
            break
        page += 1
    return None


def main(argv):
    reports_root = Path('pr-reports')
    arm_root = Path('pr-arm-reports')
    results = {}
    pr_value = os.environ.get('PR_NUMBER', '')
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--reports', '--chain-reports') and \
                index + 1 < len(argv):
            reports_root = Path(argv[index + 1])
            index += 2
        elif arg in ('--arm-reports', '--arm') and index + 1 < len(argv):
            arm_root = Path(argv[index + 1])
            index += 2
        elif arg == '--key-result' and index + 1 < len(argv):
            results['package-key'] = argv[index + 1]
            index += 2
        elif arg == '--chain-result' and index + 1 < len(argv):
            results['chain-gate'] = argv[index + 1]
            index += 2
        elif arg == '--arm-result' and index + 1 < len(argv):
            results['arm-divergence'] = argv[index + 1]
            index += 2
        elif arg == '--pr' and index + 1 < len(argv):
            pr_value = argv[index + 1]
            index += 2
        else:
            index += 1
    junit_entries = collect_junit(reports_root)
    first_issue = (find_arm_issue(arm_root) or
                   find_chain_issue(reports_root) or
                   junit_first_issue(junit_entries))
    failed = (any(value and value != 'success'
                  for value in results.values()) or
              bool(first_issue) or
              any(entry.get('cases') or entry.get('error')
                  for entry in junit_entries))
    server = os.environ.get('GITHUB_SERVER_URL') or 'https://github.com'
    repository = os.environ.get('GITHUB_REPOSITORY') or ''
    run_id = os.environ.get('GITHUB_RUN_ID') or ''
    run_url = ''
    if repository and run_id:
        run_url = '%s/%s/actions/runs/%s' % (
            server.rstrip('/'), repository, run_id)
    token = os.environ.get('GITHUB_TOKEN') or \
        os.environ.get('GH_TOKEN') or ''
    api_url = os.environ.get('GITHUB_API_URL') or 'https://api.github.com'
    if not token or not repository or not pr_value:
        print('::warning title=CI PR comment::missing GitHub token, '
              'repository or pull request number; comment skipped')
        if failed:
            print(trim_body(build_comment(
                results, failed, junit_entries, first_issue, run_url)))
        return 0
    base = api_url.rstrip('/')
    quote_repo = quote(repository, safe='/')
    quote_pr = quote(str(pr_value), safe='')
    try:
        existing = find_summary_comment(
            api_url, repository, pr_value, token)
        if failed:
            body = trim_body(build_comment(
                results, failed, junit_entries, first_issue, run_url))
            if isinstance(existing, dict) and existing.get('id') is not None:
                url = '%s/repos/%s/issues/comments/%s' % (
                    base, quote_repo, existing['id'])
                api_request('PATCH', url, token, {'body': body})
                print('PASS PR summary comment updated: comment=%s' %
                      existing['id'])
            else:
                url = '%s/repos/%s/issues/%s/comments' % (
                    base, quote_repo, quote_pr)
                _, created = api_request('POST', url, token, {'body': body})
                comment_id = (created.get('id')
                              if isinstance(created, dict) else '?')
                print('PASS PR summary comment created: comment=%s' %
                      comment_id)
            print(body)
        elif isinstance(existing, dict) and existing.get('id') is not None:
            url = '%s/repos/%s/issues/comments/%s' % (
                base, quote_repo, existing['id'])
            api_request('DELETE', url, token)
            print('PASS PR summary comment removed: comment=%s' %
                  existing['id'])
        else:
            print('PASS PR summary comment not needed: workflow succeeded')
    except RuntimeError as error:
        print('::warning title=CI PR comment::%s' %
              escape_command(error))
        if failed:
            print(trim_body(build_comment(
                results, failed, junit_entries, first_issue, run_url)))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

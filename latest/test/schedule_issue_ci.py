"""Create, update or close the repository issue that tracks failures of the
scheduled chain gate workflow. The summary content comes from the PR failure
summary logic in pr_comment_ci."""
import os
import sys
from pathlib import Path
from urllib.parse import quote
import pr_comment_ci

ISSUE_MARKER = '<!-- jarmin-chain-gate-schedule-issue -->'
ISSUE_TITLE = 'Scheduled chain gate failure'
FAILURE_HEADING = 'Scheduled Chain Gate Failure'
SUCCESS_HEADING = 'Scheduled Chain Gate Success'


def escape_command(value):
    return pr_comment_ci.escape_command(value)


def artifact_line(reports_root, arm_root, run_url):
    names = []
    for root in (reports_root, arm_root):
        root = Path(root)
        if not root.is_dir():
            continue
        for child in sorted(root.iterdir()):
            if child.is_dir():
                names.append(child.name)
    names = sorted(dict.fromkeys(names))
    if run_url and names:
        return ('- Artifacts: %s — download from the [workflow run]'
                '(%s).' % (
                    ', '.join(pr_comment_ci.code_span(name, 120)
                              for name in names), run_url))
    if run_url:
        return ('- Artifacts: [view and download artifacts on the '
                'workflow run](%s).' % run_url)
    if names:
        return '- Artifacts: %s.' % ', '.join(
            pr_comment_ci.code_span(name, 120) for name in names)
    return ''


def success_body(results, run_url, artifacts):
    lines = [
        ISSUE_MARKER,
        '## %s' % SUCCESS_HEADING,
        '',
        '- Overall status: **PASS**',
    ]
    if run_url:
        lines.append('- Workflow run: [View run and logs](%s)' % run_url)
    job_parts = ['%s=%s' % (name, value)
                 for name, value in results.items() if value]
    if job_parts:
        lines.append('- Jobs: %s' % ', '.join(job_parts))
    if artifacts:
        lines.append(artifacts)
    lines.extend([
        '',
        'The scheduled chain gate and ARM divergence checks passed; this '
        'issue was closed automatically.',
    ])
    return '\n'.join(lines)


def find_issue(api_url, repository, token):
    base = api_url.rstrip('/')
    quote_repo = quote(repository, safe='/')
    page = 1
    while page <= 10:
        url = ('%s/repos/%s/issues?state=all&per_page=100&page=%d' %
               (base, quote_repo, page))
        _, data = pr_comment_ci.api_request('GET', url, token)
        if not isinstance(data, list):
            return None
        for item in data:
            if not isinstance(item, dict) or item.get('pull_request'):
                continue
            body = str(item.get('body') or '')
            if (item.get('title') == ISSUE_TITLE or
                    ISSUE_MARKER in body):
                return item
        if len(data) < 100:
            break
        page += 1
    return None


def create_issue(api_url, repository, token, body):
    base = api_url.rstrip('/')
    quote_repo = quote(repository, safe='/')
    url = '%s/repos/%s/issues' % (base, quote_repo)
    _, created = pr_comment_ci.api_request(
        'POST', url, token, {'title': ISSUE_TITLE, 'body': body})
    return created


def update_issue(api_url, repository, token, number, payload):
    base = api_url.rstrip('/')
    quote_repo = quote(repository, safe='/')
    url = '%s/repos/%s/issues/%s' % (base, quote_repo, number)
    _, updated = pr_comment_ci.api_request('PATCH', url, token, payload)
    return updated


def main(argv):
    reports_root = Path('schedule-reports')
    arm_root = Path('schedule-arm-reports')
    results = {}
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
        else:
            index += 1
    junit_entries = pr_comment_ci.collect_junit(reports_root)
    first_issue = (pr_comment_ci.find_arm_issue(arm_root) or
                   pr_comment_ci.find_chain_issue(reports_root) or
                   pr_comment_ci.junit_first_issue(junit_entries))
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
    artifacts = artifact_line(reports_root, arm_root, run_url)
    extra_lines = [artifacts] if artifacts else None
    token = os.environ.get('GITHUB_TOKEN') or \
        os.environ.get('GH_TOKEN') or ''
    api_url = os.environ.get('GITHUB_API_URL') or 'https://api.github.com'
    if not token or not repository:
        print('::warning title=CI schedule issue::missing GitHub token or '
              'repository; issue skipped')
        if failed:
            print(pr_comment_ci.trim_body(pr_comment_ci.build_comment(
                results, True, junit_entries, first_issue, run_url,
                marker=ISSUE_MARKER, heading=FAILURE_HEADING,
                extra_lines=extra_lines)))
        return 0
    try:
        existing = find_issue(api_url, repository, token)
        if failed:
            body = pr_comment_ci.trim_body(pr_comment_ci.build_comment(
                results, True, junit_entries, first_issue, run_url,
                marker=ISSUE_MARKER, heading=FAILURE_HEADING,
                extra_lines=extra_lines))
            if isinstance(existing, dict) and \
                    existing.get('number') is not None:
                update_issue(
                    api_url, repository, token, existing['number'],
                    {'title': ISSUE_TITLE, 'body': body, 'state': 'open'})
                print('PASS scheduled failure issue updated: issue=%s' %
                      existing['number'])
            else:
                created = create_issue(api_url, repository, token, body)
                number = (created.get('number')
                          if isinstance(created, dict) else '?')
                print('PASS scheduled failure issue created: issue=%s' %
                      number)
            print(body)
        elif isinstance(existing, dict) and \
                existing.get('number') is not None:
            if existing.get('state') == 'closed':
                print('PASS scheduled failure issue already closed: issue=%s' %
                      existing['number'])
            else:
                body = pr_comment_ci.trim_body(success_body(
                    results, run_url, artifacts))
                update_issue(
                    api_url, repository, token, existing['number'],
                    {'body': body, 'state': 'closed'})
                print('PASS scheduled failure issue closed: issue=%s' %
                      existing['number'])
                print(body)
        else:
            print('PASS scheduled failure issue not needed: scheduled run '
                  'succeeded')
    except RuntimeError as error:
        print('::warning title=CI schedule issue::%s' %
              escape_command(error))
        if failed:
            print(pr_comment_ci.trim_body(pr_comment_ci.build_comment(
                results, True, junit_entries, first_issue, run_url,
                marker=ISSUE_MARKER, heading=FAILURE_HEADING,
                extra_lines=extra_lines)))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

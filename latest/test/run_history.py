"""Record a summary for each chain gate workflow run and build a standalone
run history HTML page for GitHub Pages from the collected summaries."""
import html
import io
import json
import os
import sys
import urllib.error
import urllib.request
import zipfile
from datetime import datetime, timezone
from pathlib import Path
from urllib.parse import quote, urlparse
import html_table_filter
import pr_comment_ci

SUMMARY_FORMAT = 'chain-gate-run-summary-v1'
HISTORY_FORMAT = 'chain-gate-run-history-v1'
SUMMARY_ARTIFACT = 'chain-run-summary'
WORKFLOW_FILE = 'chain-gate.yml'
DEFAULT_HISTORY_LIMIT = 30

USAGE = (
    'usage: run_history.py summary --reports DIR --arm-reports DIR '
    '--output FILE [--key-result R --chain-result R --arm-result R]\n'
    '       run_history.py history --output-json FILE --output-html FILE '
    '[--limit N] [--current-summary FILE]\n'
    '       run_history.py render --history FILE --output-html FILE')


def esc(value):
    if value is None:
        return ''
    return html.escape(str(value))


def utc_now():
    return datetime.now(timezone.utc).replace(
        microsecond=0).isoformat().replace('+00:00', 'Z')


def to_int(value, default=0):
    try:
        return int(value)
    except (TypeError, ValueError):
        return default


def run_url_for(run_id):
    server = os.environ.get('GITHUB_SERVER_URL') or 'https://github.com'
    repository = os.environ.get('GITHUB_REPOSITORY') or ''
    if not repository or not run_id:
        return ''
    return '%s/%s/actions/runs/%s' % (
        server.rstrip('/'), repository, run_id)


def extract_junit(reports_root):
    entries = pr_comment_ci.collect_junit(reports_root)
    if not entries:
        return dict(reports=0, failures=None, parse_errors=0)
    failures = sum(len(entry.get('cases') or []) for entry in entries)
    parse_errors = sum(1 for entry in entries if entry.get('error'))
    return dict(reports=len(entries), failures=failures,
                parse_errors=parse_errors)


def extract_coverage(reports_root):
    paths = pr_comment_ci.json_files(reports_root, 'chain-coverage.json')
    if not paths:
        paths = pr_comment_ci.json_files(reports_root, '*-coverage.json')
    for path in paths:
        data = pr_comment_ci.load_json_file(path)
        if not isinstance(data, dict):
            continue
        summary = data.get('summary')
        if not isinstance(summary, dict):
            continue
        if ('required_checks' not in summary and
                'covered_checks' not in summary):
            continue
        return dict(
            covered=to_int(summary.get('covered_checks')),
            required=to_int(summary.get('required_checks')),
            uncovered=to_int(summary.get('uncovered_checks')),
            full=bool(summary.get('full_coverage')))
    return None


def fallback_artifact_names(reports_root, arm_root):
    names = []
    for root in (reports_root, arm_root):
        root = Path(root)
        if not root.is_dir():
            continue
        for child in sorted(root.iterdir()):
            if child.is_dir():
                names.append(child.name)
    return sorted(dict.fromkeys(names))


def artifact_links(reports_root, arm_root, run_url):
    token = os.environ.get('GITHUB_TOKEN') or \
        os.environ.get('GH_TOKEN') or ''
    repository = os.environ.get('GITHUB_REPOSITORY') or ''
    server = os.environ.get('GITHUB_SERVER_URL') or 'https://github.com'
    api_url = os.environ.get('GITHUB_API_URL') or 'https://api.github.com'
    run_id = os.environ.get('GITHUB_RUN_ID') or ''
    if token and repository and run_id:
        url = ('%s/repos/%s/actions/runs/%s/artifacts?per_page=100' %
               (api_url.rstrip('/'), quote(repository, safe='/'),
                quote(str(run_id), safe='')))
        try:
            _, data = pr_comment_ci.api_request('GET', url, token)
            if isinstance(data, dict) and \
                    isinstance(data.get('artifacts'), list):
                result = []
                for item in data['artifacts']:
                    if not isinstance(item, dict):
                        continue
                    name = item.get('name')
                    if not name or item.get('expired'):
                        continue
                    artifact_id = item.get('id')
                    link = run_url
                    if artifact_id is not None:
                        link = ('%s/%s/actions/runs/%s/artifacts/%s' % (
                            server.rstrip('/'), repository, run_id,
                            artifact_id))
                    result.append(dict(name=str(name), url=link))
                if result:
                    return sorted(result, key=lambda item: item['name'])
        except RuntimeError as error:
            print('::warning title=Run summary::cannot list artifacts: %s' %
                  pr_comment_ci.escape_command(error))
    return [dict(name=name, url=run_url) for name in
            fallback_artifact_names(reports_root, arm_root)]


def build_summary(reports_root, arm_root, results):
    run_id = os.environ.get('GITHUB_RUN_ID') or ''
    run_number_raw = os.environ.get('GITHUB_RUN_NUMBER') or ''
    branch = (os.environ.get('JR_RUN_BRANCH') or
              os.environ.get('GITHUB_HEAD_REF') or
              os.environ.get('GITHUB_REF_NAME') or '')
    run_url = run_url_for(run_id)
    junit = extract_junit(reports_root)
    coverage = extract_coverage(reports_root)
    artifacts = artifact_links(reports_root, arm_root, run_url)
    jobs = {}
    for name in ('package-key', 'chain-gate', 'arm-divergence'):
        value = results.get(name, '')
        if value:
            jobs[name] = value
    failed = any(value not in ('success', 'skipped')
                 for value in jobs.values())
    if junit.get('failures'):
        failed = True
    return dict(
        format=SUMMARY_FORMAT,
        run_id=str(run_id),
        run_number=to_int(run_number_raw, run_number_raw),
        run_url=run_url,
        event=os.environ.get('GITHUB_EVENT_NAME') or '',
        branch=branch,
        commit=os.environ.get('GITHUB_SHA') or '',
        time=utc_now(),
        result='failure' if failed else 'success',
        jobs=jobs,
        junit_failures=junit.get('failures'),
        junit_reports=junit.get('reports'),
        coverage=coverage,
        artifacts=artifacts,
        physical=False)


class SameHostAuthRedirect(urllib.request.HTTPRedirectHandler):
    """Drop the GitHub Authorization header when an artifact download
    redirects to storage; the signed storage URL rejects extra auth headers."""

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        new_request = super().redirect_request(
            req, fp, code, msg, headers, newurl)
        if new_request is None:
            return None
        if (urlparse(req.full_url).netloc != urlparse(newurl).netloc):
            new_request.remove_header('Authorization')
        return new_request


def download_bytes(url, token):
    headers = {
        'Authorization': 'Bearer %s' % token,
        'Accept': 'application/vnd.github+json',
        'X-GitHub-Api-Version': '2022-11-28',
        'User-Agent': 'jarmin-chain-gate',
    }
    request = urllib.request.Request(url, headers=headers)
    opener = urllib.request.build_opener(SameHostAuthRedirect())
    try:
        with opener.open(request, timeout=60) as response:
            return response.read()
    except urllib.error.HTTPError as error:
        raise RuntimeError(
            'GitHub API download %s failed: HTTP %s' % (url, error.code))
    except urllib.error.URLError as error:
        raise RuntimeError(
            'GitHub API download %s failed: %s' % (url, error.reason))


def summary_from_zip(payload):
    try:
        with zipfile.ZipFile(io.BytesIO(payload), 'r') as archive:
            names = archive.namelist()
            target = None
            if SUMMARY_ARTIFACT + '.json' in names:
                target = SUMMARY_ARTIFACT + '.json'
            else:
                for name in names:
                    if name.endswith('.json'):
                        target = name
                        break
            if target is None:
                return None
            value = json.loads(archive.read(target).decode('utf-8'))
            return value if isinstance(value, dict) else None
    except (OSError, ValueError, zipfile.BadZipFile, UnicodeDecodeError):
        return None


def minimal_entry(run_item):
    run_id = str(run_item.get('id') or '')
    conclusion = run_item.get('conclusion')
    return dict(
        format=SUMMARY_FORMAT,
        run_id=run_id,
        run_number=to_int(run_item.get('run_number'), ''),
        run_url=run_item.get('html_url') or run_url_for(run_id),
        event=run_item.get('event') or '',
        branch=run_item.get('head_branch') or '',
        commit=run_item.get('head_sha') or '',
        time=run_item.get('updated_at') or run_item.get('created_at') or '',
        result='success' if conclusion == 'success' else 'failure',
        jobs={},
        junit_failures=None,
        junit_reports=0,
        coverage=None,
        artifacts=[],
        summary_available=False,
        physical=False)


def history_entry(run_item, token, api_url, repository):
    run_id = str(run_item.get('id') or '')
    base = api_url.rstrip('/')
    quote_repo = quote(repository, safe='/')
    archive_url = ''
    try:
        url = ('%s/repos/%s/actions/runs/%s/artifacts?per_page=100' %
               (base, quote_repo, quote(run_id, safe='')))
        _, data = pr_comment_ci.api_request('GET', url, token)
        artifacts = data.get('artifacts') if isinstance(data, dict) else None
        if isinstance(artifacts, list):
            for item in artifacts:
                if not isinstance(item, dict):
                    continue
                if item.get('name') != SUMMARY_ARTIFACT:
                    continue
                if item.get('expired'):
                    continue
                archive_url = item.get('archive_download_url') or ''
                if not archive_url and item.get('id') is not None:
                    archive_url = ('%s/repos/%s/actions/artifacts/%s/zip' % (
                        base, quote_repo, item.get('id')))
                break
        summary = None
        if archive_url:
            summary = summary_from_zip(download_bytes(archive_url, token))
        if isinstance(summary, dict) and \
                summary.get('format') == SUMMARY_FORMAT:
            summary = dict(summary)
            summary['run_id'] = str(summary.get('run_id') or run_id)
            if not summary.get('run_url'):
                summary['run_url'] = run_item.get('html_url') or \
                    run_url_for(run_id)
            summary['summary_available'] = True
            return summary
    except RuntimeError as error:
        print('::warning title=Run history::cannot read summary for run %s: '
              '%s' % (run_id, pr_comment_ci.escape_command(error)))
    return minimal_entry(run_item)


def history_sort_key(entry):
    number = to_int(entry.get('run_number'), None)
    if number is None:
        number = -1
    return (number, str(entry.get('time') or ''),
            str(entry.get('run_id') or ''))


def collect_history(limit, current_summary):
    token = os.environ.get('GITHUB_TOKEN') or \
        os.environ.get('GH_TOKEN') or ''
    repository = os.environ.get('GITHUB_REPOSITORY') or ''
    api_url = os.environ.get('GITHUB_API_URL') or 'https://api.github.com'
    runs_by_id = {}
    if token and repository:
        base = api_url.rstrip('/')
        url = ('%s/repos/%s/actions/workflows/%s/runs?per_page=%d' % (
            base, quote(repository, safe='/'), WORKFLOW_FILE,
            max(1, min(limit, 100))))
        try:
            _, data = pr_comment_ci.api_request('GET', url, token)
            items = data.get('workflow_runs') if isinstance(data, dict) \
                else None
            if isinstance(items, list):
                for item in items[:limit]:
                    if not isinstance(item, dict) or item.get('id') is None:
                        continue
                    entry = history_entry(item, token, api_url, repository)
                    runs_by_id[str(entry.get('run_id') or '')] = entry
        except RuntimeError as error:
            print('::warning title=Run history::cannot list workflow runs: '
                  '%s' % pr_comment_ci.escape_command(error))
    if current_summary:
        current = pr_comment_ci.load_json_file(current_summary)
        if isinstance(current, dict) and \
                current.get('format') == SUMMARY_FORMAT:
            current = dict(current)
            current['summary_available'] = True
            runs_by_id[str(current.get('run_id') or '')] = current
    runs = list(runs_by_id.values())
    runs.sort(key=history_sort_key, reverse=True)
    return runs


def run_link_html(run):
    run_url = str(run.get('run_url') or '')
    number = run.get('run_number')
    label = ('run #%s' % number if number not in (None, '')
             else 'run %s' % (run.get('run_id') or ''))
    if run_url:
        return '<a href="%s">%s</a>' % (esc(run_url), esc(label))
    return esc(label)


def run_details_html(run):
    parts = [run_link_html(run)]
    jobs = run.get('jobs')
    if isinstance(jobs, dict) and jobs:
        parts.append('<span class="meta">Jobs: %s</span>' % esc(
            ', '.join('%s=%s' % (name, value)
                      for name, value in jobs.items())))
    failures = run.get('junit_failures')
    if failures is not None:
        parts.append('<span class="meta">JUnit failures: %s</span>' %
                     esc(failures))
    artifacts = run.get('artifacts')
    links = []
    if isinstance(artifacts, list):
        for item in artifacts:
            if not isinstance(item, dict) or not item.get('name'):
                continue
            name = str(item.get('name'))
            url = str(item.get('url') or '')
            if url:
                links.append('<a href="%s">%s</a>' % (esc(url), esc(name)))
            else:
                links.append('<code>%s</code>' % esc(name))
    if links:
        parts.append('Artifacts: ' + ', '.join(links))
    if run.get('summary_available') is False:
        parts.append('<span class="meta">No run summary artifact was '
                     'available for this run.</span>')
    return '<br>'.join(parts)


def build_history_html(history):
    runs = history.get('runs') if isinstance(history, dict) else []
    if not isinstance(runs, list):
        runs = []
    runs = [run for run in runs if isinstance(run, dict)]
    total = len(runs)
    passed = sum(1 for run in runs if run.get('result') == 'success')
    rate = (100.0 * passed / total) if total else 0.0
    if total:
        rate_text = '%.1f%%' % rate
        if rate_text.endswith('.0%'):
            rate_text = rate_text[:-3] + '%'
    else:
        rate_text = '-'
    latest = runs[0] if runs else None
    lines = [
        '<!doctype html>',
        '<html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width, initial-scale=1">',
        '<title>Chain Gate Run History</title>',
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
        '.cards{display:grid;grid-template-columns:repeat(auto-fit,'
        'minmax(260px,1fr));gap:12px;margin:12px 0 20px}',
        '.card{background:#fff;border:1px solid #d5dbe2;border-radius:6px;'
        'padding:12px 14px}',
        '.card-title{font-size:.85rem;font-weight:700;text-transform:uppercase;'
        'letter-spacing:.04em;color:#4a5560;margin-bottom:6px}',
        '.metric{font-size:1.7rem;font-weight:700;margin:4px 0}',
        '.meta{font-size:.8rem;color:#4a5560}',
        'table{border-collapse:collapse;width:100%;background:#fff;'
        'font-size:.88rem;margin:8px 0 18px}',
        'th,td{border:1px solid #d5dbe2;padding:5px 7px;text-align:left;'
        'vertical-align:top;word-break:break-word}',
        'th{background:#eef2f6}',
        'code{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;'
        'font-size:.84rem}',
        html_table_filter.STYLE,
        '</style></head><body>',
        '<h1>Chain Gate Run History</h1>',
        '<div class="cards">',
    ]
    if latest is None:
        lines.append(
            '<div class="card"><div class="card-title">Latest run</div>'
            '<p>No completed runs recorded yet.</p></div>')
    else:
        ok = latest.get('result') == 'success'
        label = ('PASS' if ok else 'FAIL')
        coverage = latest.get('coverage')
        if isinstance(coverage, dict) and coverage.get('required') is not None:
            coverage_text = '%s/%s' % (
                coverage.get('covered', 0), coverage.get('required', 0))
        else:
            coverage_text = '-'
        failures = latest.get('junit_failures')
        failures_text = '-' if failures is None else str(failures)
        lines.append('<div class="card"><div class="card-title">Latest run'
                     '</div>')
        lines.append('<p><span class="badge %s">%s</span> %s</p>' % (
            'pass' if ok else 'fail', label, run_link_html(latest)))
        lines.append('<p class="meta">%s · %s · %s</p>' % (
            esc(latest.get('time') or '-'),
            esc(latest.get('event') or '-'),
            esc(latest.get('branch') or '-')))
        lines.append('<p class="meta">Commit: <code>%s</code></p>' %
                     esc(str(latest.get('commit') or '')[:12] or '-'))
        lines.append('<p class="meta">JUnit failures: %s · Coverage: %s</p>'
                     % (esc(failures_text), esc(coverage_text)))
        lines.append('</div>')
    lines.append('<div class="card"><div class="card-title">Success rate</div>'
                 '<div class="metric">%s</div>'
                 '<p class="meta">%d of %d runs passed</p></div>' % (
                     esc(rate_text), passed, total))
    lines.append('</div>')
    lines.append(
        '<div class="filter-bar" id="table-filter-bar">'
        '<input type="search" id="table-search" '
        'placeholder="Search runs..." aria-label="Search runs">'
        '<select id="table-status-filter" aria-label="Filter by result">'
        '<option value="">All results</option>'
        '<option value="PASS">PASS</option>'
        '<option value="FAIL">FAIL</option>'
        '</select>'
        '<span class="filter-count" id="table-filter-count"></span>'
        '</div>')
    lines.append('<h2>Runs</h2>')
    if total == 0:
        lines.append('<p>No runs recorded yet.</p>')
    else:
        lines.append(
            '<table><thead><tr><th>Time</th><th>Event</th><th>Branch</th>'
            '<th>Commit</th><th>Result</th><th>Coverage</th>'
            '<th>Details</th></tr></thead><tbody>')
        for run in runs:
            ok = run.get('result') == 'success'
            result_cell = ('<span class="pass">PASS</span>' if ok
                           else '<span class="fail">FAIL</span>')
            coverage = run.get('coverage')
            if isinstance(coverage, dict) and \
                    coverage.get('required') is not None:
                coverage_cell = '%s/%s' % (
                    esc(coverage.get('covered', 0)),
                    esc(coverage.get('required', 0)))
                if coverage.get('uncovered'):
                    coverage_cell += (
                        ' <span class="fail">%s uncovered</span>' %
                        esc(coverage.get('uncovered')))
            else:
                coverage_cell = '-'
            commit = str(run.get('commit') or '')
            commit_cell = ('<code title="%s">%s</code>' % (
                esc(commit), esc(commit[:7])) if commit else '-')
            lines.append(
                '<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td>'
                '<td>%s</td><td>%s</td><td>%s</td></tr>' % (
                    esc(run.get('time') or '-'),
                    esc(run.get('event') or '-'),
                    esc(run.get('branch') or '-'),
                    commit_cell, result_cell, coverage_cell,
                    run_details_html(run)))
        lines.append('</tbody></table>')
    lines.append('<p class="meta">Generated %s from workflow run summaries.'
                 '</p>' % esc(history.get('generated_at') or ''))
    lines.append(html_table_filter.SCRIPT)
    lines.append('</body></html>')
    return '\n'.join(lines) + '\n'


def write_text(path, text):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)


def command_summary(argv):
    reports_root = Path('summary-reports')
    arm_root = Path('summary-arm-reports')
    output_path = Path('chain-run-summary.json')
    results = {}
    index = 0
    while index < len(argv):
        arg = argv[index]
        if arg in ('--reports', '--chain-reports') and \
                index + 1 < len(argv):
            reports_root = Path(argv[index + 1])
            index += 2
        elif arg in ('--arm-reports', '--arm') and index + 1 < len(argv):
            arm_root = Path(argv[index + 1])
            index += 2
        elif arg in ('--output', '-o') and index + 1 < len(argv):
            output_path = Path(argv[index + 1])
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
    entry = build_summary(reports_root, arm_root, results)
    write_text(output_path, json.dumps(entry, indent=2) + '\n')
    coverage = entry.get('coverage')
    coverage_text = ('%s/%s' % (coverage.get('covered'),
                                coverage.get('required'))
                     if isinstance(coverage, dict) else '-')
    print('PASS run summary: run=%s result=%s junit_failures=%s '
          'coverage=%s artifacts=%d output=%s' % (
              entry.get('run_id') or '-', entry.get('result'),
              entry.get('junit_failures'), coverage_text,
              len(entry.get('artifacts') or []), output_path))
    return 0


def command_history(argv):
    output_json = Path('chain-gate-history.json')
    output_html = Path('chain-gate-history.html')
    limit = DEFAULT_HISTORY_LIMIT
    current_summary = None
    index = 0
    while index < len(argv):
        arg = argv[index]
        if arg in ('--output-json', '--json') and index + 1 < len(argv):
            output_json = Path(argv[index + 1])
            index += 2
        elif arg in ('--output-html', '--html') and index + 1 < len(argv):
            output_html = Path(argv[index + 1])
            index += 2
        elif arg == '--limit' and index + 1 < len(argv):
            limit = max(1, to_int(argv[index + 1], DEFAULT_HISTORY_LIMIT))
            index += 2
        elif arg in ('--current-summary', '--current') and \
                index + 1 < len(argv):
            current_summary = Path(argv[index + 1])
            index += 2
        else:
            index += 1
    runs = collect_history(limit, current_summary)
    history = dict(
        format=HISTORY_FORMAT,
        generated_at=utc_now(),
        runs=runs,
        physical=False)
    write_text(output_json, json.dumps(history, indent=2) + '\n')
    write_text(output_html, build_history_html(history))
    print('PASS run history: runs=%d passed=%d output_json=%s '
          'output_html=%s' % (
              len(runs),
              sum(1 for item in runs if item.get('result') == 'success'),
              output_json, output_html))
    return 0


def command_render(argv):
    history_path = Path('chain-gate-history.json')
    output_html = Path('chain-gate-history.html')
    index = 0
    while index < len(argv):
        arg = argv[index]
        if arg in ('--history', '--input') and index + 1 < len(argv):
            history_path = Path(argv[index + 1])
            index += 2
        elif arg in ('--output-html', '--html', '--output') and \
                index + 1 < len(argv):
            output_html = Path(argv[index + 1])
            index += 2
        else:
            index += 1
    history = pr_comment_ci.load_json_file(history_path)
    if not isinstance(history, dict):
        print('FAIL run history: cannot read %s' % history_path,
              file=sys.stderr)
        return 1
    write_text(output_html, build_history_html(history))
    print('PASS run history render: runs=%d output=%s' % (
        len(history.get('runs') or []), output_html))
    return 0


def main(argv):
    if len(argv) < 2:
        print(USAGE, file=sys.stderr)
        return 2
    command = argv[1]
    if command == 'summary':
        return command_summary(argv[2:])
    if command == 'history':
        return command_history(argv[2:])
    if command == 'render':
        return command_render(argv[2:])
    print(USAGE, file=sys.stderr)
    return 2


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

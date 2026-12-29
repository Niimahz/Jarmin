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
    '[--output-timings-html FILE] [--limit N] [--current-summary FILE]\n'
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


def extract_stage_timings(reports_root):
    paths = pr_comment_ci.json_files(reports_root, 'chain-timings.json')
    if not paths:
        paths = pr_comment_ci.json_files(reports_root, '*-timings.json')
    stages = {}
    sources = []
    for path in paths:
        data = pr_comment_ci.load_json_file(path)
        if not isinstance(data, dict) or \
                not isinstance(data.get('stages'), list):
            continue
        relative = str(path)
        try:
            relative = str(Path(path).relative_to(Path(reports_root)))
        except ValueError:
            pass
        sources.append(relative)
        for item in data.get('stages') or []:
            if not isinstance(item, dict):
                continue
            name = item.get('name')
            if not isinstance(name, str) or not name:
                continue
            try:
                seconds = max(0.0, float(item.get('duration_seconds', 0) or 0))
            except (TypeError, ValueError):
                seconds = 0.0
            try:
                budget = item.get('budget_seconds')
                budget = None if budget is None else float(budget)
            except (TypeError, ValueError):
                budget = None
            exceeded = item.get('budget_exceeded')
            if not isinstance(exceeded, bool):
                exceeded = (seconds > budget
                            if budget is not None else False)
            source = item.get('budget_source')
            if source not in ('file', 'default'):
                source = None
            current = stages.get(name)
            if current is None:
                stages[name] = dict(
                    name=name, duration_seconds=round(seconds, 3),
                    budget_seconds=(None if budget is None
                                    else round(budget, 3)),
                    budget_exceeded=exceeded,
                    budget_status='warning' if exceeded else 'ok',
                    budget_source=source, samples=1)
            else:
                current['duration_seconds'] = round(
                    max(current['duration_seconds'], seconds), 3)
                current['samples'] += 1
                if exceeded:
                    current['budget_exceeded'] = True
                    current['budget_status'] = 'warning'
                if current.get('budget_seconds') is None and \
                        budget is not None:
                    current['budget_seconds'] = round(budget, 3)
                if current.get('budget_source') is None and source:
                    current['budget_source'] = source
    ordered = [stages[name] for name in sorted(stages)]
    total = sum(item['duration_seconds'] for item in ordered)
    return dict(
        format='chain-stage-timing-summary-v1',
        sources=sources,
        stages=ordered,
        total_seconds=round(total, 3),
        over_budget=[item['name'] for item in ordered
                     if item['budget_exceeded']],
        physical=False)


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
    stage_timings = extract_stage_timings(reports_root)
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
        stage_timings=stage_timings,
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
        stage_timings=None,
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


def timing_runs(history):
    runs = history.get('runs') if isinstance(history, dict) else []
    if not isinstance(runs, list):
        runs = []
    result = []
    for run in runs:
        if not isinstance(run, dict):
            continue
        timings = run.get('stage_timings')
        if not isinstance(timings, dict):
            continue
        stages = timings.get('stages')
        if not isinstance(stages, list):
            continue
        parsed = []
        for item in stages:
            if not isinstance(item, dict):
                continue
            name = item.get('name')
            if not isinstance(name, str) or not name:
                continue
            try:
                seconds = max(0.0, float(
                    item.get('duration_seconds', 0) or 0))
            except (TypeError, ValueError):
                seconds = 0.0
            try:
                budget = item.get('budget_seconds')
                budget = None if budget is None else float(budget)
            except (TypeError, ValueError):
                budget = None
            exceeded = item.get('budget_exceeded')
            if not isinstance(exceeded, bool):
                exceeded = (seconds > budget
                            if budget is not None else False)
            parsed.append(dict(name=name, seconds=seconds, budget=budget,
                               exceeded=exceeded))
        if parsed:
            result.append((run, parsed))
    result.reverse()
    return result


def stage_timing_summary(timing_runs_list):
    stages = {}
    for run, items in timing_runs_list:
        for item in items:
            entry = stages.setdefault(item['name'], dict(
                values=[], budgets=[], exceeded=0, latest_exceeded=False))
            entry['values'].append(item['seconds'])
            if item['budget'] is not None:
                entry['budgets'].append(item['budget'])
            if item['exceeded']:
                entry['exceeded'] += 1
            entry['latest_exceeded'] = item['exceeded']
    rows = []
    for name, entry in stages.items():
        values = entry['values']
        if not values:
            continue
        latest = values[-1]
        budgets = entry['budgets']
        budget = budgets[-1] if budgets else None
        rows.append(dict(
            name=name,
            current=latest,
            average=round(sum(values) / len(values), 3),
            maximum=max(values),
            budget=budget,
            exceeded=bool(entry['latest_exceeded']),
            over_budget_runs=entry['exceeded'],
            runs=len(values)))
    rows.sort(key=lambda item: (-item['current'], item['name']))
    return rows


def build_timing_trends_html(history):
    timing_runs_list = timing_runs(history)
    rows = stage_timing_summary(timing_runs_list)
    runs = [run for run, _items in timing_runs_list]
    latest = runs[-1] if runs else None
    slowest = rows[0] if rows else None
    latest_over = 0
    if timing_runs_list:
        latest_over = sum(
            1 for item in timing_runs_list[-1][1] if item['exceeded'])
    chart_runs = []
    stage_names = [row['name'] for row in rows]
    series = {}
    for name in stage_names:
        series[name] = [None] * len(timing_runs_list)
    for index, (run, items) in enumerate(timing_runs_list):
        label = ('run #%s' % run.get('run_number')
                 if run.get('run_number') not in (None, '')
                 else 'run %s' % (run.get('run_id') or index + 1))
        chart_runs.append(dict(
            label=label, time=str(run.get('time') or ''),
            url=str(run.get('run_url') or '')))
        for item in items:
            if item['name'] in series:
                series[item['name']][index] = round(item['seconds'], 3)
    budgets = {}
    for row in rows:
        budgets[row['name']] = row.get('budget')
    chart_data = dict(
        runs=chart_runs,
        stages=[dict(name=name, values=series[name],
                     budget=budgets.get(name))
                for name in stage_names])
    data_json = json.dumps(chart_data, sort_keys=True,
                           ensure_ascii=False).replace('</', '<\\/')
    lines = [
        '<!doctype html>',
        '<html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width, initial-scale=1">',
        '<title>Chain Stage Timing Trends</title>',
        '<style>',
        'body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;'
        'margin:24px;color:#17202a;background:#f7f9fb}',
        'h1{font-size:1.6rem;margin:0 0 12px}',
        'h2{font-size:1.15rem;margin:26px 0 8px;border-bottom:1px solid #d5dbe2;'
        'padding-bottom:4px}',
        '.cards{display:grid;grid-template-columns:repeat(auto-fit,'
        'minmax(220px,1fr));gap:12px;margin:12px 0 20px}',
        '.card{background:#fff;border:1px solid #d5dbe2;border-radius:6px;'
        'padding:12px 14px}',
        '.card-title{font-size:.85rem;font-weight:700;text-transform:uppercase;'
        'letter-spacing:.04em;color:#4a5560;margin-bottom:6px}',
        '.metric{font-size:1.35rem;font-weight:700;margin:4px 0}',
        '.meta{font-size:.82rem;color:#4a5560}',
        '.pass{background:#1e7e34;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.fail{background:#b02a37;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        '.warn{background:#8a6d00;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:700}',
        '.slow{background:#4a5560;color:#fff;padding:2px 6px;border-radius:3px;'
        'font-weight:600}',
        'table{border-collapse:collapse;width:100%;background:#fff;'
        'font-size:.88rem;margin:8px 0 18px}',
        'th,td{border:1px solid #d5dbe2;padding:5px 7px;text-align:left;'
        'vertical-align:top;word-break:break-word}',
        'th{background:#eef2f6}',
        'code{font-family:ui-monospace,SFMono-Regular,Menlo,monospace;'
        'font-size:.84rem}',
        '#timing-series{display:flex;flex-wrap:wrap;gap:10px 16px;'
        'margin:10px 0;padding:10px;background:#fff;border:1px solid #d5dbe2;'
        'border-radius:5px}',
        '#timing-series label{font-size:.84rem;display:inline-flex;'
        'align-items:center;gap:5px}',
        '#timing-chart{background:#fff;border:1px solid #d5dbe2;border-radius:5px;'
        'padding:10px;overflow-x:auto}',
        '#timing-chart svg{display:block;max-width:100%;height:auto}',
        '.chart-empty{color:#4a5560;font-size:.85rem;margin:8px}',
        html_table_filter.STYLE,
        '</style></head><body>',
        '<h1>Chain Stage Timing Trends</h1>',
        html_table_filter.TOOLBAR,
        '<div class="cards">',
    ]
    if slowest is None:
        lines.append(
            '<div class="card"><div class="card-title">Slowest stage</div>'
            '<p>No stage timing data recorded yet.</p></div>')
    else:
        lines.append(
            '<div class="card"><div class="card-title">Slowest stage</div>'
            '<div class="metric">%s</div>'
            '<p class="meta">%.3f s in the latest run</p></div>' % (
                esc(slowest['name']), slowest['current']))
    lines.append(
        '<div class="card"><div class="card-title">Over-budget stages</div>'
        '<div class="metric">%d</div>'
        '<p class="meta">in the latest run</p></div>' % latest_over)
    lines.append(
        '<div class="card"><div class="card-title">Runs tracked</div>'
        '<div class="metric">%d</div>'
        '<p class="meta">%s</p></div>' % (
            len(timing_runs_list),
            ('latest: ' + esc(latest.get('time') or '-'))
            if latest else 'no run summaries with stage timings'))
    lines.append('</div>')
    lines.append(
        '<div class="filter-bar"><strong>Stages on chart:</strong>'
        '<div id="timing-series"></div></div>')
    lines.append('<h2>Stage Trends</h2>')
    lines.append(
        '<div id="timing-chart" data-runs="%d"></div>' % len(timing_runs_list))
    lines.append('<h2>Stage Summary</h2>')
    if not rows:
        lines.append('<p>No stage timing data recorded yet.</p>')
    else:
        lines.append(
            '<table><thead><tr><th>Stage</th><th>Current (s)</th>'
            '<th>Average (s)</th><th>Max (s)</th><th>Budget (s)</th>'
            '<th>Status</th><th>Over budget runs</th></tr></thead><tbody>')
        for row in rows:
            budget = row.get('budget')
            budget_text = '-' if budget is None else '%.3f' % budget
            if row['exceeded']:
                status = ('<span class="warn">WARNING: OVER BUDGET</span>')
            else:
                status = '<span class="pass">PASS</span>'
            stage_cell = esc(row['name'])
            if slowest is not None and row['name'] == slowest['name']:
                stage_cell = ('<span class="slow">SLOWEST</span> ' +
                              stage_cell)
            lines.append(
                '<tr><td>%s</td><td>%.3f</td><td>%.3f</td><td>%.3f</td>'
                '<td>%s</td><td>%s</td><td>%d</td></tr>' % (
                    stage_cell, row['current'], row['average'],
                    row['maximum'], esc(budget_text), status,
                    row['over_budget_runs']))
        lines.append('</tbody></table>')
    lines.append('<p class="meta">Generated %s from workflow run summaries.'
                 '</p>' % esc(history.get('generated_at') or ''))
    lines.append('<script>window.__STAGE_TIMING_DATA__ = %s;</script>' %
                 data_json)
    lines.append(r'''<script>
(function(){
  var data = window.__STAGE_TIMING_DATA__ || {runs:[], stages:[]};
  var controls = document.getElementById('timing-series');
  var container = document.getElementById('timing-chart');
  if(!controls || !container) return;
  var palette = ['#1f5fa8','#b03a2e','#1e7e34','#8a6d00','#6c3483',
                 '#117a65','#a04000','#2e4053','#7d6608','#512e5f'];
  function draw(){
    container.innerHTML = '';
    var selected = [];
    Array.prototype.forEach.call(
      controls.querySelectorAll('input[type=checkbox]'), function(box){
        if(!box.checked) return;
        var stage = data.stages[parseInt(box.value, 10)];
        if(stage) selected.push(stage);
      });
    if(!data.runs.length || !selected.length){
      var empty = document.createElement('div');
      empty.className = 'chart-empty';
      empty.textContent = data.runs.length
        ? 'Select at least one stage to draw the trend chart.'
        : 'No stage timing runs recorded yet.';
      container.appendChild(empty);
      return;
    }
    var width = Math.max(640, 120 + data.runs.length * 70);
    var height = 320, left = 62, right = 24, top = 20, bottom = 68;
    var plotW = width - left - right, plotH = height - top - bottom;
    var maxValue = 1;
    selected.forEach(function(stage){
      stage.values.forEach(function(value){
        if(typeof value === 'number' && value > maxValue) maxValue = value;
      });
      if(typeof stage.budget === 'number' && stage.budget > maxValue)
        maxValue = stage.budget;
    });
    var ns = 'http://www.w3.org/2000/svg';
    var svg = document.createElementNS(ns, 'svg');
    svg.setAttribute('viewBox', '0 0 ' + width + ' ' + height);
    svg.setAttribute('width', width);
    svg.setAttribute('height', height);
    svg.setAttribute('role', 'img');
    svg.setAttribute('aria-label', 'Stage timing trends chart');
    function add(name, attrs, text){
      var node = document.createElementNS(ns, name);
      Object.keys(attrs || {}).forEach(function(key){
        node.setAttribute(key, attrs[key]);
      });
      if(text !== undefined) node.textContent = text;
      svg.appendChild(node);
      return node;
    }
    function xFor(index){
      if(data.runs.length === 1) return left + plotW / 2;
      return left + (plotW * index) / (data.runs.length - 1);
    }
    function yFor(value){
      return top + plotH - (plotH * value / maxValue);
    }
    for(var g = 0; g <= 4; g += 1){
      var value = maxValue * g / 4;
      var y = yFor(value);
      add('line', {x1: left, y1: y, x2: left + plotW, y2: y,
                   stroke: '#e1e6eb', 'stroke-width': 1});
      add('text', {x: left - 8, y: y + 4, 'text-anchor': 'end',
                   'font-size': 11, fill: '#4a5560'}, value.toFixed(2));
    }
    add('line', {x1: left, y1: top, x2: left, y2: top + plotH,
                 stroke: '#9aa7b4', 'stroke-width': 1});
    add('line', {x1: left, y1: top + plotH, x2: left + plotW,
                 y2: top + plotH, stroke: '#9aa7b4', 'stroke-width': 1});
    data.runs.forEach(function(run, index){
      var x = xFor(index);
      var text = add('text', {x: x, y: top + plotH + 18,
        'text-anchor': 'end', 'font-size': 10, fill: '#4a5560'},
        run.label);
      text.setAttribute('transform', 'rotate(-35 ' + x + ' ' +
                        (top + plotH + 18) + ')');
    });
    selected.forEach(function(stage, index){
      var color = palette[index % palette.length];
      var points = [];
      stage.values.forEach(function(value, runIndex){
        if(typeof value !== 'number') return;
        points.push([xFor(runIndex), yFor(value)]);
      });
      if(points.length > 1){
        add('polyline', {
          points: points.map(function(point){
            return point[0].toFixed(1) + ',' + point[1].toFixed(1);
          }).join(' '),
          fill: 'none', stroke: color, 'stroke-width': 2.2});
      }
      points.forEach(function(point){
        add('circle', {cx: point[0], cy: point[1], r: 3.2, fill: color});
      });
      var legendY = top + 14 + index * 18;
      add('line', {x1: left + plotW - 150, y1: legendY - 4,
                   x2: left + plotW - 122, y2: legendY - 4,
                   stroke: color, 'stroke-width': 2.2});
      add('text', {x: left + plotW - 116, y: legendY,
                   'font-size': 11, fill: '#17202a'}, stage.name);
    });
    container.appendChild(svg);
  }
  data.stages.forEach(function(stage, index){
    var label = document.createElement('label');
    var box = document.createElement('input');
    box.type = 'checkbox';
    box.value = String(index);
    box.checked = index < 3;
    box.addEventListener('change', draw);
    label.appendChild(box);
    label.appendChild(document.createTextNode(stage.name));
    controls.appendChild(label);
  });
  draw();
})();
</script>''')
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
    output_timings_html = Path('chain-stage-timings.html')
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
        elif arg in ('--output-timings-html', '--timings-html') and \
                index + 1 < len(argv):
            output_timings_html = Path(argv[index + 1])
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
    write_text(output_timings_html, build_timing_trends_html(history))
    print('PASS run history: runs=%d passed=%d output_json=%s '
          'output_html=%s output_timings_html=%s' % (
              len(runs),
              sum(1 for item in runs if item.get('result') == 'success'),
              output_json, output_html, output_timings_html))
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

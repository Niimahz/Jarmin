"""Publish the scheduled chain report package and HTML reports to a fixed
GitHub Release, replacing its assets when the release already exists. Any
failure is reported as a warning so publishing problems do not fail the gate."""
import json
import os
import sys
import urllib.error
import urllib.request
from pathlib import Path
from urllib.parse import quote
import pr_comment_ci

DEFAULT_TAG = 'chain-reports-latest'
DEFAULT_TITLE = 'Chain reports (latest)'
ASSET_TYPES = {
    '.zip': 'application/zip',
    '.html': 'text/html; charset=utf-8',
}


def escape_command(value):
    return pr_comment_ci.escape_command(value)


def collect_assets(assets_dir):
    root = Path(assets_dir)
    if not root.is_dir():
        return []
    assets = []
    for path in sorted(root.iterdir()):
        if not path.is_file():
            continue
        if path.suffix.lower() not in ASSET_TYPES:
            continue
        assets.append(path)
    return assets


def run_context():
    server = os.environ.get('GITHUB_SERVER_URL') or 'https://github.com'
    repository = os.environ.get('GITHUB_REPOSITORY') or ''
    run_id = os.environ.get('GITHUB_RUN_ID') or ''
    run_number = os.environ.get('GITHUB_RUN_NUMBER') or ''
    run_url = ''
    if repository and run_id:
        run_url = '%s/%s/actions/runs/%s' % (
            server.rstrip('/'), repository, run_id)
    return dict(
        server=server,
        repository=repository,
        run_id=run_id,
        run_number=run_number,
        run_url=run_url,
        sha=os.environ.get('GITHUB_SHA') or '',
        branch=os.environ.get('GITHUB_REF_NAME') or '',
        api_url=os.environ.get('GITHUB_API_URL') or 'https://api.github.com',
        token=os.environ.get('GITHUB_TOKEN') or
        os.environ.get('GH_TOKEN') or '')


def release_body(tag, assets, context):
    lines = [
        'Scheduled chain gate reports published automatically.',
        '',
    ]
    if context.get('run_url'):
        lines.append('- Run: [#%s](%s)' % (
            context.get('run_number') or '', context['run_url']))
    else:
        lines.append('- Run: #%s' % (context.get('run_number') or '-'))
    lines.append('- Commit: `%s`' % (context.get('sha') or '-'))
    lines.append('- Branch: `%s`' % (context.get('branch') or '-'))
    lines.append('- Tag: `%s`' % tag)
    lines.extend(['', 'Assets:'])
    for path in assets:
        lines.append('- `%s`' % path.name)
    return '\n'.join(lines) + '\n'


def find_release(api_url, repository, tag, token):
    base = api_url.rstrip('/')
    url = '%s/repos/%s/releases/tags/%s' % (
        base, quote(repository, safe='/'), quote(tag, safe=''))
    try:
        _, data = pr_comment_ci.api_request('GET', url, token)
    except RuntimeError as error:
        if 'HTTP 404' in str(error):
            return None
        raise
    return data if isinstance(data, dict) else None


def ensure_release(context, tag, title, body, existing):
    base = context['api_url'].rstrip('/')
    repository = context['repository']
    token = context['token']
    quote_repo = quote(repository, safe='/')
    if existing is None:
        payload = dict(
            tag_name=tag,
            name=title,
            body=body,
            draft=False,
            prerelease=False)
        if context.get('sha'):
            payload['target_commitish'] = context['sha']
        _, created = pr_comment_ci.api_request(
            'POST', '%s/repos/%s/releases' % (base, quote_repo),
            token, payload)
        if not isinstance(created, dict) or created.get('id') is None:
            raise RuntimeError('GitHub did not return the created release')
        return created
    release_id = existing.get('id')
    if release_id is None:
        raise RuntimeError('existing release has no id')
    url = '%s/repos/%s/releases/%s' % (base, quote_repo, release_id)
    _, updated = pr_comment_ci.api_request(
        'PATCH', url, token,
        dict(name=title, body=body, draft=False, prerelease=False))
    if isinstance(updated, dict):
        return updated
    return existing


def list_assets(context, release_id):
    base = context['api_url'].rstrip('/')
    url = '%s/repos/%s/releases/%s/assets?per_page=100' % (
        base, quote(context['repository'], safe='/'), release_id)
    _, data = pr_comment_ci.api_request('GET', url, context['token'])
    return data if isinstance(data, list) else []


def delete_asset(context, asset_id):
    base = context['api_url'].rstrip('/')
    url = '%s/repos/%s/releases/assets/%s' % (
        base, quote(context['repository'], safe='/'), asset_id)
    pr_comment_ci.api_request('DELETE', url, context['token'])


def upload_asset(context, release, path):
    upload_url = str(release.get('upload_url') or '')
    if upload_url:
        upload_url = upload_url.split('{', 1)[0]
    else:
        upload_url = (
            'https://uploads.github.com/repos/%s/releases/%s/assets' % (
                context['repository'], release.get('id')))
    url = '%s?name=%s' % (
        upload_url.rstrip('/'), quote(path.name, safe=''))
    data = path.read_bytes()
    headers = {
        'Authorization': 'Bearer %s' % context['token'],
        'Accept': 'application/vnd.github+json',
        'X-GitHub-Api-Version': '2022-11-28',
        'User-Agent': 'jarmin-chain-gate',
        'Content-Type': ASSET_TYPES.get(
            path.suffix.lower(), 'application/octet-stream'),
        'Content-Length': str(len(data)),
    }
    request = urllib.request.Request(
        url, data=data, headers=headers, method='POST')
    try:
        with urllib.request.urlopen(request, timeout=120) as response:
            raw = response.read().decode('utf-8')
            return json.loads(raw) if raw.strip() else None
    except urllib.error.HTTPError as error:
        raw = error.read().decode('utf-8', 'replace')
        raise RuntimeError(
            'upload %s failed: HTTP %s %s' % (
                path.name, error.code, raw[:300]))
    except urllib.error.URLError as error:
        raise RuntimeError(
            'upload %s failed: %s' % (path.name, error.reason))


def add_step_summary(tag, release_url, published, failures, context):
    summary_path = os.environ.get('GITHUB_STEP_SUMMARY')
    if not summary_path:
        return
    lines = [
        '### Chain Report GitHub Release',
        '',
        '- Release: [%s](%s)' % (tag, release_url),
        '- Tag: `%s`' % tag,
    ]
    if context.get('run_url'):
        lines.append('- Run: [#%s](%s)' % (
            context.get('run_number') or '', context['run_url']))
    if published:
        lines.append('- Assets: %s' % ', '.join(
            '`%s`' % name for name in published))
    if failures:
        lines.append('- Upload failures: %s' % ', '.join(
            '`%s`' % name for name in failures))
    lines.append('')
    try:
        with open(summary_path, 'a', encoding='utf-8') as handle:
            handle.write('\n'.join(lines) + '\n')
    except OSError as error:
        print('::warning title=Chain release::cannot write step summary: %s'
              % escape_command(error))


def main(argv):
    assets_dir = Path('release-assets')
    tag = os.environ.get('RELEASE_TAG') or DEFAULT_TAG
    title = DEFAULT_TITLE
    index = 0
    while index < len(argv):
        arg = argv[index]
        if arg in ('--assets', '--dir') and index + 1 < len(argv):
            assets_dir = Path(argv[index + 1])
            index += 2
        elif arg == '--tag' and index + 1 < len(argv):
            tag = argv[index + 1]
            index += 2
        elif arg in ('--title', '--name') and index + 1 < len(argv):
            title = argv[index + 1]
            index += 2
        else:
            index += 1
    try:
        context = run_context()
        if not context.get('token') or not context.get('repository'):
            print('::warning title=Chain release::missing GitHub token or '
                  'repository; release skipped')
            return 0
        assets = collect_assets(assets_dir)
        if not assets:
            print('::warning title=Chain release::no release assets found '
                  'in %s; release skipped' % assets_dir)
            return 0
        existing = find_release(
            context['api_url'], context['repository'], tag,
            context['token'])
        body = release_body(tag, assets, context)
        release = ensure_release(context, tag, title, body, existing)
        release_id = release.get('id')
        release_url = str(release.get('html_url') or '')
        existing_assets = {}
        for item in list_assets(context, release_id):
            if isinstance(item, dict) and item.get('id') is not None and \
                    item.get('name'):
                existing_assets[str(item['name'])] = item['id']
        published = []
        failures = []
        for path in assets:
            try:
                if path.name in existing_assets:
                    delete_asset(context, existing_assets[path.name])
                upload_asset(context, release, path)
                published.append(path.name)
            except RuntimeError as error:
                failures.append(path.name)
                print('::warning title=Chain release::%s' %
                      escape_command(error))
        add_step_summary(tag, release_url, published, failures, context)
        print('::notice title=Chain release::%s' % escape_command(
            'tag=%s assets=%d failed=%d' % (
                tag, len(published), len(failures))))
        print('%s chain release: tag=%s assets=%d failed=%d release=%s' % (
            'PASS' if not failures else 'WARN', tag, len(published),
            len(failures), release_url))
    except Exception as error:
        print('::warning title=Chain release::%s' % escape_command(error))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

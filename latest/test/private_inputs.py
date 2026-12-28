"""Fetch the private build inputs for CI runs.

The stock ISO, newer CPU0 firmware ZIP, integrated-provider object and
reference hashes are not committed to the public repository. When they are not
already present in latest/, this helper retrieves them from a private GitHub
repository using a fine-grained token (JR_PRIVATE_INPUTS_TOKEN), extracts only
the known input files into latest/ and validates them.

Inputs are read from a release asset (preferred; the default asset name is
Jarmin-407-Private-Inputs.zip) or, when no release exists, from repository
contents. The private repository is selected with JR_PRIVATE_INPUTS_REPO
(owner/name), the optional release tag or ref with JR_PRIVATE_INPUTS_REF and
the asset name with JR_PRIVATE_INPUTS_ASSET."""
import hashlib
import json
import os
import pathlib
import shutil
import sys
import tempfile
import urllib.error
import urllib.parse
import urllib.request
import zipfile

STOCK_SHA256 = 'b3c45d0b3b52cf328865aafa9e16ef026477b9a048073405ac5e2f7926222c2c'
INPUTS = (
    'stock.iso',
    'firmware.zip',
    'integrated-provider.LAB.o',
    'reference-hashes.json',
)
DEFAULT_ASSET = 'Jarmin-407-Private-Inputs.zip'
API = 'https://api.github.com'
USER_AGENT = 'jarmin-ci-private-inputs'


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def annotate(level, title, message):
    clean = (str(message).replace('%', '%25').replace('\r', '%0D')
             .replace('\n', '%0A'))
    print('::{0} title={1}::{2}'.format(level, title, clean))


def summarize(lines):
    print('\n'.join(lines))
    summary = os.environ.get('GITHUB_STEP_SUMMARY')
    if not summary:
        return
    with open(summary, 'a', encoding='utf-8') as handle:
        handle.write('## Private Build Inputs\n\n')
        handle.write('\n'.join(lines))
        handle.write('\n\n')


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def api_get(url, token):
    request = urllib.request.Request(url, headers={
        'Accept': 'application/vnd.github+json',
        'Authorization': 'Bearer ' + token,
        'X-GitHub-Api-Version': '2022-11-28',
        'User-Agent': USER_AGENT,
    })
    with urllib.request.urlopen(request, timeout=120) as response:
        return json.loads(response.read().decode('utf-8'))


def download(url, token, destination, accept):
    """Download url, following one redirect without the token header."""
    request = urllib.request.Request(url, headers={
        'Accept': accept,
        'Authorization': 'Bearer ' + token,
        'X-GitHub-Api-Version': '2022-11-28',
        'User-Agent': USER_AGENT,
    })
    opener = urllib.request.build_opener(NoRedirect)
    try:
        response = opener.open(request, timeout=300)
    except urllib.error.HTTPError as error:
        location = error.headers.get('Location') if error.headers else None
        if error.code not in (301, 302, 303, 307, 308) or not location:
            raise
        plain = urllib.request.Request(
            location, headers={'User-Agent': USER_AGENT})
        response = urllib.request.urlopen(plain, timeout=300)
    with response, open(destination, 'wb') as out:
        shutil.copyfileobj(response, out, 1024 * 1024)


def release_assets(repo, ref, token):
    if ref:
        url = '{0}/repos/{1}/releases/tags/{2}'.format(
            API, repo, urllib.parse.quote(ref, safe=''))
    else:
        url = '{0}/repos/{1}/releases/latest'.format(API, repo)
    data = api_get(url, token)
    assets = data.get('assets') if isinstance(data, dict) else None
    return assets if isinstance(assets, list) else []


def download_asset(asset, token, destination):
    download(asset['url'], token, destination, 'application/octet-stream')


def download_contents(repo, path, ref, token, destination):
    url = '{0}/repos/{1}/contents/{2}'.format(
        API, repo, urllib.parse.quote(path))
    if ref:
        url += '?ref=' + urllib.parse.quote(ref, safe='')
    download(url, token, destination, 'application/vnd.github.raw+json')


def extract_archive(archive_path, latest_dir):
    extracted = []
    with zipfile.ZipFile(archive_path) as archive:
        for entry in archive.infolist():
            if entry.is_dir():
                continue
            name = entry.filename.replace('\\', '/')
            parts = [part for part in name.split('/') if part not in ('', '.')]
            if not parts or '..' in parts or name.startswith('/'):
                continue
            if parts[-1] not in INPUTS:
                continue
            target = latest_dir / parts[-1]
            with archive.open(entry) as source, open(target, 'wb') as out:
                shutil.copyfileobj(source, out, 1024 * 1024)
            if parts[-1] not in extracted:
                extracted.append(parts[-1])
    return extracted


def validate(latest_dir):
    errors = []
    stock = latest_dir / 'stock.iso'
    if stock.exists():
        actual = sha256_file(stock)
        if actual != STOCK_SHA256:
            errors.append(
                'stock.iso sha256 mismatch: expected {0}, got {1}'.format(
                    STOCK_SHA256, actual))
    firmware = latest_dir / 'firmware.zip'
    if firmware.exists() and not zipfile.is_zipfile(firmware):
        errors.append('firmware.zip is not a valid ZIP archive')
    provider = latest_dir / 'integrated-provider.LAB.o'
    if provider.exists() and provider.stat().st_size == 0:
        errors.append('integrated-provider.LAB.o is empty')
    hashes = latest_dir / 'reference-hashes.json'
    if hashes.exists():
        try:
            data = json.loads(hashes.read_text(encoding='utf-8'))
        except (ValueError, UnicodeDecodeError) as error:
            errors.append('reference-hashes.json is not valid JSON: {0}'.format(
                error))
        else:
            if not isinstance(data, dict) or not data:
                errors.append('reference-hashes.json is not a non-empty object')
    return errors


def describe(latest_dir):
    lines = []
    for name in INPUTS:
        path = latest_dir / name
        if path.exists():
            lines.append('- `{0}`: {1} bytes, sha256 `{2}`'.format(
                name, path.stat().st_size, sha256_file(path)))
        else:
            lines.append('- `{0}`: missing'.format(name))
    return lines


def fetch_missing(latest_dir, missing, repo, ref, token, asset_name):
    fetched = []
    notes = []
    with tempfile.TemporaryDirectory() as temporary:
        temp = pathlib.Path(temporary)
        assets = None
        asset_error = None
        try:
            assets = release_assets(repo, ref, token)
        except urllib.error.HTTPError as error:
            asset_error = error
        except urllib.error.URLError as error:
            asset_error = error
        if assets is not None:
            archive_asset = None
            for asset in assets:
                if asset.get('name') == asset_name:
                    archive_asset = asset
                    break
            if archive_asset is None:
                for asset in assets:
                    if str(asset.get('name', '')).lower().endswith('.zip'):
                        archive_asset = asset
                        break
            if archive_asset is not None:
                archive_path = temp / 'inputs.zip'
                download_asset(archive_asset, token, archive_path)
                if not zipfile.is_zipfile(archive_path):
                    raise SystemExit(
                        'downloaded asset {0} is not a ZIP archive'.format(
                            archive_asset.get('name')))
                fetched += extract_archive(archive_path, latest_dir)
                notes.append('release asset `{0}`'.format(
                    archive_asset.get('name')))
            else:
                by_name = {asset.get('name'): asset for asset in assets}
                for name in missing:
                    if name in fetched:
                        continue
                    if name in by_name:
                        download_asset(by_name[name], token, latest_dir / name)
                        fetched.append(name)
                if fetched:
                    notes.append('release assets of `{0}`'.format(repo))
        still_missing = [name for name in missing if name not in fetched]
        if still_missing:
            source_ref = ref or 'main'
            for name in still_missing:
                target = latest_dir / name
                for candidate in ('latest/' + name, name):
                    try:
                        download_contents(
                            repo, candidate, source_ref, token, target)
                    except urllib.error.HTTPError:
                        continue
                    fetched.append(name)
                    break
            if any(name in fetched for name in still_missing):
                notes.append('repository contents of `{0}` at `{1}`'.format(
                    repo, source_ref))
        if not fetched:
            detail = ''
            if asset_error is not None:
                detail = ' ({0})'.format(asset_error)
            raise SystemExit(
                'no private inputs could be downloaded from {0}{1}'.format(
                    repo, detail))
    return fetched, notes


def main(argv):
    latest_dir = pathlib.Path('.')
    args = list(argv[1:])
    while args:
        argument = args.pop(0)
        if argument == '--dir' and args:
            latest_dir = pathlib.Path(args.pop(0))
        else:
            print(__doc__)
            return 2
    latest_dir = latest_dir.resolve()
    missing = [name for name in INPUTS
               if not (latest_dir / name).exists()]
    notes = []
    if missing:
        repo = os.environ.get('JR_PRIVATE_INPUTS_REPO', '').strip()
        token = os.environ.get('JR_PRIVATE_INPUTS_TOKEN', '').strip()
        ref = os.environ.get('JR_PRIVATE_INPUTS_REF', '').strip()
        asset_name = (os.environ.get('JR_PRIVATE_INPUTS_ASSET', '').strip()
                      or DEFAULT_ASSET)
        if not repo or not token:
            message = (
                'missing private build inputs: {0}. Set the repository '
                'variable JR_PRIVATE_INPUTS_REPO to a private repository '
                'holding {1} and the secret JR_PRIVATE_INPUTS_TOKEN to a '
                'fine-grained token with contents:read for it.').format(
                    ', '.join(missing), asset_name)
            print('ERROR ' + message)
            summarize(['- Missing: ' + ', '.join('`%s`' % name
                                                 for name in missing),
                       '- Private inputs were not fetched: ' + message])
            annotate('error', 'Private build inputs', message)
            return 1
        print('Fetching private inputs from {0} ({1})'.format(
            repo, ref or 'latest release'))
        fetched, download_notes = fetch_missing(
            latest_dir, missing, repo, ref, token, asset_name)
        notes += download_notes
        missing = [name for name in INPUTS
                   if not (latest_dir / name).exists()]
    errors = validate(latest_dir)
    lines = []
    if notes:
        lines.append('- Source: ' + ', '.join(notes))
    lines += describe(latest_dir)
    summarize(lines)
    if missing:
        message = 'private build inputs still missing: ' + ', '.join(missing)
        annotate('error', 'Private build inputs', message)
        print('ERROR ' + message)
        return 1
    if errors:
        for error in errors:
            annotate('error', 'Private build inputs', error)
            print('ERROR ' + error)
        return 1
    print('PASS private build inputs present in {0}'.format(latest_dir))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

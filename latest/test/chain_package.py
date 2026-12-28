"""Package chain JSON reports, JUnit XML, timelines and the trend, budget test
and package comparison/delta reports into one portable ZIP with a manifest of
file sizes and SHA-256 digests, and verify that manifest when opening the
package."""
import fnmatch
import hashlib
import json
import sys
import zipfile
from pathlib import Path, PurePosixPath
import package_signature
import package_trust
import report_version

MANIFEST_NAME = 'manifest.json'
PACKAGE_FORMAT = 'chain-report-package-v1'
EXTRA_ARTIFACT_PATTERNS = (
    'chain-package-trend.json',
    'chain-package-trend.html',
    'chain-package-trend.md',
    'chain-package-diff.json',
    'chain-package-diff.html',
    'chain-package-diff.md',
    'chain-package-delta.json',
    'chain-package-applied.json',
    'budget-config-test.json',
)


def discover_inputs():
    paths = []
    patterns = ('*.json', '*.xml', '*.timeline') + EXTRA_ARTIFACT_PATTERNS
    for pattern in patterns:
        for path in sorted(Path('.').glob(pattern)):
            if (path.name in (MANIFEST_NAME, 'chain-package-verification.json')
                    or path in paths or not path.is_file()):
                continue
            paths.append(path)
    fixture = Path('test/chain-session.timeline')
    if fixture.exists() and fixture not in paths:
        paths.append(fixture)
    return paths


def archive_name(path):
    path = Path(path)
    try:
        name = path.resolve().relative_to(Path('.').resolve()).as_posix()
    except ValueError:
        name = path.name
    if name == MANIFEST_NAME:
        name = 'input-' + name
    return name


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def build_package(output_path, inputs, key_path=None):
    entries = []
    by_name = {}
    for path in inputs:
        path = Path(path)
        data = path.read_bytes()
        name = archive_name(path)
        if name in by_name:
            if by_name[name] == data:
                continue
            raise ValueError('duplicate archive path: %s' % name)
        by_name[name] = data
        entries.append(dict(path=name, size=len(data),
                            sha256=sha256_bytes(data), data=data))
    entries.sort(key=lambda item: item['path'])
    manifest = dict(
        format=PACKAGE_FORMAT,
        files=[dict(path=item['path'], size=item['size'],
                    sha256=item['sha256']) for item in entries],
        summary=dict(files=len(entries),
                     total_size=sum(item['size'] for item in entries)),
        physical=False)
    manifest.update(report_version.current_metadata())
    key_bytes, key_file = package_signature.resolve_key(
        key_path, create=True)
    if key_bytes is not None:
        manifest = package_signature.sign_manifest(manifest, key_bytes)
    output_path = Path(output_path)
    with zipfile.ZipFile(output_path, 'w', zipfile.ZIP_DEFLATED) as archive:
        for item in entries:
            archive.writestr(item['path'], item['data'])
        archive.writestr(MANIFEST_NAME,
                         json.dumps(manifest, indent=2) + '\n')
    return manifest


def verify_package(package_path, key_path=None, trust_path=None):
    package_path = Path(package_path)
    errors = []
    files_verified = 0
    manifest_entries = 0
    report = dict(
        package=str(package_path),
        valid=False,
        compatible=False,
        package_size=0,
        package_sha256=None,
        manifest_entries=0,
        files_verified=0,
        warnings=[],
        errors=errors,
        signature=dict(
            present=False, status='unsigned', valid=None, algorithm=None,
            key_id=None, declared_key_id=None, key_file=None, reason=None),
        key_id=None,
        key_name=None,
        signature_status='unsigned',
        trust=dict(
            key_id=None, name=None, entry=None, trusted=None,
            status='unsigned', store=None, evidence=None, warnings=[]),
        physical=False)
    if not package_path.exists():
        errors.append(dict(path=str(package_path),
                           reason='package does not exist'))
        return report
    raw_package = package_path.read_bytes()
    report['package_size'] = len(raw_package)
    report['package_sha256'] = sha256_bytes(raw_package)
    try:
        archive = zipfile.ZipFile(package_path, 'r')
    except zipfile.BadZipFile as error:
        errors.append(dict(path=str(package_path),
                           reason='invalid zip archive: %s' % error))
        return report
    with archive:
        try:
            manifest = json.loads(
                archive.read(MANIFEST_NAME).decode('utf-8'))
        except KeyError:
            errors.append(dict(path=MANIFEST_NAME,
                               reason='missing manifest'))
            return report
        except (UnicodeDecodeError, ValueError) as error:
            errors.append(dict(path=MANIFEST_NAME,
                               reason='invalid manifest JSON: %s' % error))
            return report
        if not isinstance(manifest, dict):
            errors.append(dict(path=MANIFEST_NAME,
                               reason='manifest is not an object'))
            return report
        if manifest.get('format') != PACKAGE_FORMAT:
            errors.append(dict(path=MANIFEST_NAME,
                               reason='unsupported manifest format: %s' %
                               manifest.get('format')))
        compatibility_warnings = report_version.compatibility_warnings(
            manifest)
        report['warnings'] = compatibility_warnings
        report['compatible'] = not compatibility_warnings
        key_bytes, key_file = package_signature.resolve_key(
            key_path, create=False)
        signature = package_signature.verify_manifest_signature(
            manifest, key_bytes, key_file)
        report['signature'] = signature
        report['key_id'] = signature.get('key_id')
        report['signature_status'] = signature.get('status')
        trust_key_id = (signature.get('declared_key_id') or
                        signature.get('key_id')) \
            if signature.get('present') else None
        trust = package_trust.check_key(trust_key_id, trust_path)
        if isinstance(trust.get('evidence'), dict):
            trust['evidence']['key_file'] = signature.get('key_file')
        report['trust'] = trust
        report['key_name'] = trust.get('name')
        report['warnings'].extend(trust.get('warnings', []))
        if signature.get('present'):
            if signature.get('status') == 'key-missing':
                report['warnings'].append(dict(
                    kind='signature',
                    reason=signature.get('reason'),
                    declared_key_id=signature.get('declared_key_id'),
                    key_file=signature.get('key_file')))
            elif signature.get('status') != 'valid':
                errors.append(dict(
                    path=MANIFEST_NAME,
                    reason='manifest signature %s: %s' %
                    (signature.get('status'),
                     signature.get('reason', 'verification failed'))))
        files = manifest.get('files')
        if not isinstance(files, list):
            errors.append(dict(path=MANIFEST_NAME,
                               reason='manifest files list is missing'))
            return report
        manifest_entries = len(files)
        expected_names = set()
        declared_size = 0
        for item in files:
            if not isinstance(item, dict):
                errors.append(dict(path=MANIFEST_NAME,
                                   reason='manifest file entry is not an object'))
                continue
            name = item.get('path')
            size = item.get('size')
            digest = item.get('sha256')
            if not isinstance(name, str) or not name:
                errors.append(dict(path=MANIFEST_NAME,
                                   reason='manifest entry has no path'))
                continue
            if name in expected_names:
                errors.append(dict(path=name,
                                   reason='duplicate manifest entry'))
                continue
            expected_names.add(name)
            if not isinstance(size, int) or size < 0:
                errors.append(dict(path=name,
                                   reason='invalid manifest size'))
                continue
            declared_size += size
            if not isinstance(digest, str) or len(digest) != 64:
                errors.append(dict(path=name,
                                   reason='invalid manifest sha256'))
                continue
            try:
                data = archive.read(name)
            except KeyError:
                errors.append(dict(path=name,
                                   reason='file missing from package'))
                continue
            if len(data) != size:
                errors.append(dict(path=name, reason='size mismatch',
                                   expected=size, actual=len(data)))
                continue
            actual_digest = sha256_bytes(data)
            if actual_digest != digest.lower():
                errors.append(dict(path=name, reason='sha256 mismatch',
                                   expected=digest, actual=actual_digest))
                continue
            files_verified += 1
        extra = sorted(set(archive.namelist()) - expected_names -
                       {MANIFEST_NAME})
        for name in extra:
            errors.append(dict(path=name,
                               reason='file is not listed in manifest'))
        summary = manifest.get('summary')
        if isinstance(summary, dict):
            if summary.get('files') != manifest_entries:
                errors.append(dict(path=MANIFEST_NAME,
                                   reason='manifest summary file count mismatch'))
            if summary.get('total_size') != declared_size:
                errors.append(dict(path=MANIFEST_NAME,
                                   reason='manifest summary total size mismatch'))
    report['manifest_entries'] = manifest_entries
    report['files_verified'] = files_verified
    report['valid'] = (not errors and files_verified == manifest_entries)
    return report


def safe_relative(name):
    if not isinstance(name, str) or not name:
        return None
    path = Path(name)
    if path.is_absolute():
        return None
    parts = []
    for part in path.parts:
        if part in ('', '.'):
            continue
        if part == '..':
            return None
        parts.append(part)
    return Path(*parts) if parts else None


def path_selected(name, patterns, paths):
    if not patterns and not paths:
        return True
    if name in paths:
        return True
    for pattern in patterns:
        if fnmatch.fnmatchcase(name, pattern):
            return True
        try:
            if PurePosixPath(name).match(pattern):
                return True
        except ValueError:
            pass
    return False


def restore_package(package_path, destination, key_path=None,
                    trust_path=None, patterns=None, paths=None):
    package_path = Path(package_path)
    destination = Path(destination)
    patterns = list(patterns or [])
    paths = set(str(item) for item in (paths or []))
    selected_requested = bool(patterns or paths)
    verification = verify_package(package_path, key_path=key_path,
                                  trust_path=trust_path)
    restored = []
    skipped = []
    selected_names = []
    unselected_names = []
    skipped_selected = 0
    manifest_entries = 0
    try:
        with zipfile.ZipFile(package_path, 'r') as archive:
            try:
                manifest = json.loads(
                    archive.read(MANIFEST_NAME).decode('utf-8'))
            except (KeyError, UnicodeDecodeError, ValueError) as error:
                manifest = None
                skipped.append(dict(
                    path=MANIFEST_NAME,
                    reason='manifest unreadable: %s' % error))
            if isinstance(manifest, dict) and isinstance(
                    manifest.get('files'), list):
                entries = manifest['files']
                manifest_entries = len(entries)
                for item in entries:
                    if not isinstance(item, dict):
                        skipped.append(dict(
                            path='<entry>',
                            reason='manifest entry is not an object'))
                        continue
                    name = item.get('path')
                    relative = safe_relative(name)
                    if relative is None:
                        skipped.append(dict(
                            path=str(name),
                            reason='unsafe or missing path'))
                        continue
                    if not path_selected(name, patterns, paths):
                        unselected_names.append(name)
                        skipped.append(dict(
                            path=name,
                            reason='not selected by path filter'))
                        continue
                    selected_names.append(name)
                    size = item.get('size')
                    digest = item.get('sha256')
                    if not isinstance(size, int) or size < 0:
                        skipped.append(dict(path=name,
                                            reason='invalid manifest size'))
                        skipped_selected += 1
                        continue
                    if not isinstance(digest, str) or len(digest) != 64:
                        skipped.append(dict(path=name,
                                            reason='invalid manifest sha256'))
                        skipped_selected += 1
                        continue
                    try:
                        data = archive.read(name)
                    except KeyError:
                        skipped.append(dict(
                            path=name, reason='file missing from package'))
                        skipped_selected += 1
                        continue
                    if len(data) != size:
                        skipped.append(dict(
                            path=name, reason='size mismatch',
                            expected=size, actual=len(data)))
                        skipped_selected += 1
                        continue
                    actual_digest = sha256_bytes(data)
                    if actual_digest != digest.lower():
                        skipped.append(dict(
                            path=name, reason='sha256 mismatch',
                            expected=digest, actual=actual_digest))
                        skipped_selected += 1
                        continue
                    target = destination / relative
                    try:
                        target.parent.mkdir(parents=True, exist_ok=True)
                        target.write_bytes(data)
                    except OSError as error:
                        skipped.append(dict(
                            path=name,
                            reason='cannot write restored file: %s' % error))
                        skipped_selected += 1
                        continue
                    restored.append(dict(
                        path=name, destination=str(target),
                        size=len(data), sha256=actual_digest))
            elif manifest is not None:
                skipped.append(dict(
                    path=MANIFEST_NAME,
                    reason='manifest files list is missing'))
    except (OSError, zipfile.BadZipFile) as error:
        skipped.append(dict(
            path=str(package_path),
            reason='cannot open package: %s' % error))
    selected_count = len(selected_names)
    if selected_requested:
        complete = bool(verification.get('valid') and
                        skipped_selected == 0 and
                        selected_count > 0 and
                        len(restored) == selected_count)
    else:
        complete = bool(verification.get('valid') and not skipped and
                        len(restored) == manifest_entries)
    if complete:
        status = 'pass'
    elif restored:
        status = 'partial'
    else:
        status = 'fail'
    return dict(
        package=str(package_path),
        destination=str(destination),
        valid=bool(verification.get('valid')),
        compatible=bool(verification.get('compatible')),
        verification=verification,
        warnings=verification.get('warnings', []),
        signature=verification.get('signature'),
        key_id=verification.get('key_id'),
        key_name=verification.get('key_name'),
        signature_status=verification.get('signature_status'),
        trust=verification.get('trust'),
        selection=dict(
            requested=selected_requested,
            patterns=patterns,
            paths=sorted(paths),
            selected_count=selected_count,
            unselected_count=len(unselected_names),
            selected_paths=selected_names,
            unselected_paths=unselected_names),
        restored=restored,
        skipped=skipped,
        counts=dict(manifest_entries=manifest_entries,
                    selected=selected_count,
                    unselected=len(unselected_names),
                    restored=len(restored), skipped=len(skipped)),
        complete=complete,
        status=status,
        physical=False)


def print_compatibility_warnings(warnings):
    for warning in warnings:
        print('WARNING package: %s' %
              json.dumps(warning, sort_keys=True), file=sys.stderr)


def create_and_verify(output_path, inputs, report_path, key_path=None,
                      trust_path=None):
    output_path = Path(output_path)
    manifest = build_package(output_path, inputs, key_path=key_path)
    report = verify_package(output_path, key_path=key_path,
                            trust_path=trust_path)
    report['manifest_summary'] = manifest.get('summary')
    Path(report_path).write_text(json.dumps(report, indent=2))
    print_compatibility_warnings(report.get('warnings', []))
    if not report['valid']:
        raise AssertionError(report['errors'])
    print('PASS chain report package: files=%d size=%d verified=%d '
          'signature=%s key_name=%s output=%s' %
          (len(manifest['files']), report['package_size'],
           report['files_verified'], report['signature_status'],
           report.get('key_name'), output_path))
    return 0


def parse_subcommand(argv, key_path):
    trust_path = None
    patterns = []
    paths = []
    paths_files = []
    positionals = []
    index = 2
    while index < len(argv):
        arg = argv[index]
        if arg in ('--key', '--key-file', '--sign-key'):
            if index + 1 >= len(argv):
                return None, None, None, None
            key_path = argv[index + 1]
            index += 2
        elif arg in ('--trust-store', '--trusted-keys', '--trust'):
            if index + 1 >= len(argv):
                return None, None, None, None
            trust_path = argv[index + 1]
            index += 2
        elif arg in ('--pattern', '--glob', '--select'):
            if index + 1 >= len(argv):
                return None, None, None, None
            patterns.append(argv[index + 1])
            index += 2
        elif arg in ('--path', '--include'):
            if index + 1 >= len(argv):
                return None, None, None, None
            paths.append(argv[index + 1])
            index += 2
        elif arg in ('--paths-file', '--path-list'):
            if index + 1 >= len(argv):
                return None, None, None, None
            paths_files.append(argv[index + 1])
            index += 2
        else:
            positionals.append(argv[index])
            index += 1
    return (positionals, key_path, trust_path,
            dict(patterns=patterns, paths=paths, paths_files=paths_files))


def load_path_listing(files):
    paths = []
    for filename in files:
        try:
            lines = Path(filename).read_text().splitlines()
        except OSError as error:
            raise ValueError('cannot read path list %s: %s' %
                             (filename, error))
        for line in lines:
            value = line.strip()
            if value and not value.startswith('#'):
                paths.append(value)
    return paths


def main(argv):
    if len(argv) > 1 and argv[1] in ('--restore', '--extract'):
        positionals, key_path, trust_path, selection = parse_subcommand(
            argv, None)
        if positionals is None or len(positionals) not in (2, 3):
            print('usage: chain_package.py --restore <package.zip> '
                  '<destination_dir> [--key keyfile] '
                  '[--trust-store store.json] [--pattern GLOB] '
                  '[--path PATH] [--paths-file FILE] [report.json]',
                  file=sys.stderr)
            return 2
        try:
            selected_paths = selection['paths'] + load_path_listing(
                selection['paths_files'])
        except ValueError as error:
            print(error, file=sys.stderr)
            return 2
        package_path = Path(positionals[0])
        destination = Path(positionals[1])
        report_path = (Path(positionals[2]) if len(positionals) == 3
                       else Path('chain-package-restore.json'))
        report = restore_package(
            package_path, destination, key_path=key_path,
            trust_path=trust_path, patterns=selection['patterns'],
            paths=selected_paths)
        report_path.write_text(json.dumps(report, indent=2))
        print_compatibility_warnings(report.get('warnings', []))
        if report['status'] == 'pass':
            print('PASS restored chain report package: files=%d '
                  'selected=%d unselected=%d destination=%s report=%s' %
                  (report['counts']['restored'],
                   report['counts'].get('selected', 0),
                   report['counts'].get('unselected', 0),
                   destination, report_path))
            return 0
        print('FAIL chain report package restore: status=%s restored=%d '
              'skipped=%d report=%s' %
              (report['status'], report['counts']['restored'],
               report['counts']['skipped'], report_path), file=sys.stderr)
        return 1
    if len(argv) > 1 and argv[1] == '--verify':
        positionals, key_path, trust_path, selection = parse_subcommand(
            argv, None)
        if positionals is None or len(positionals) not in (1, 2):
            print('usage: chain_package.py --verify <package.zip> '
                  '[--key keyfile] [--trust-store store.json] '
                  '[report.json]', file=sys.stderr)
            return 2
        package_path = Path(positionals[0])
        report_path = (Path(positionals[1]) if len(positionals) == 2
                       else Path('chain-package-verification.json'))
        report = verify_package(package_path, key_path=key_path,
                                trust_path=trust_path)
        report_path.write_text(json.dumps(report, indent=2))
        print_compatibility_warnings(report.get('warnings', []))
        if report['valid']:
            print('PASS chain report package verified: files=%d '
                  'signature=%s trust=%s key_name=%s output=%s' %
                  (report['files_verified'], report['signature_status'],
                   report['trust'].get('status'), report.get('key_name'),
                   package_path))
            return 0
        print('FAIL chain report package: %s' % report['errors'],
              file=sys.stderr)
        return 1
    output_path = Path('chain-reports.zip')
    report_path = Path('chain-package-verification.json')
    key_path = None
    trust_path = None
    inputs = []
    index = 1
    while index < len(argv):
        if argv[index] == '--output' and index + 1 < len(argv):
            output_path = Path(argv[index + 1])
            index += 2
        elif argv[index] == '--report' and index + 1 < len(argv):
            report_path = Path(argv[index + 1])
            index += 2
        elif (argv[index] in ('--key', '--key-file', '--sign-key') and
              index + 1 < len(argv)):
            key_path = argv[index + 1]
            index += 2
        elif (argv[index] in ('--trust-store', '--trusted-keys', '--trust')
              and index + 1 < len(argv)):
            trust_path = argv[index + 1]
            index += 2
        else:
            inputs.append(Path(argv[index]))
            index += 1
    if not inputs:
        inputs = discover_inputs()
    return create_and_verify(output_path, inputs, report_path,
                             key_path=key_path, trust_path=trust_path)


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

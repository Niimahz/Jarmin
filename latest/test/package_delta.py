"""Build a delta ZIP package from a chain package comparison report.

The delta contains only files added or changed in the second package, a
manifest with sizes and hashes, a reference to the base (first) package, and
an optional HMAC signature."""
import hashlib
import json
import sys
import zipfile
from pathlib import Path
import chain_package
import package_signature
import report_version

MANIFEST_NAME = chain_package.MANIFEST_NAME
PACKAGE_FORMAT = chain_package.PACKAGE_FORMAT


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def resolve_package_path(value, report_path):
    if not value:
        raise ValueError('comparison report has no package path')
    path = Path(value)
    if not path.is_absolute() and not path.exists() and report_path is not None:
        candidate = Path(report_path).parent / path
        if candidate.exists():
            path = candidate
    return path


def package_reference(entry, path):
    validation = (entry or {}).get('validation') or {}
    size = validation.get('package_size')
    digest = validation.get('package_sha256')
    if path.exists():
        data = path.read_bytes()
        if not isinstance(size, int):
            size = len(data)
        if not digest:
            digest = sha256_bytes(data)
        elif sha256_bytes(data) != digest:
            raise ValueError('package hash changed: %s' % path)
    return dict(package=str(path), name=path.name,
                size=size, sha256=digest)


def build_delta(report, report_path, output_path, key_path=None,
                trust_path=None):
    first_path = resolve_package_path(
        (report.get('first') or {}).get('package'), report_path)
    second_path = resolve_package_path(
        (report.get('second') or {}).get('package'), report_path)
    if not second_path.exists():
        raise FileNotFoundError(str(second_path))
    base_ref = package_reference(report.get('first'), first_path)
    target_ref = package_reference(report.get('second'), second_path)
    added = report.get('added', [])
    changed = report.get('changed', [])
    selected = {}
    added_paths = []
    changed_paths = []
    for item in added:
        path = item.get('path')
        if not isinstance(path, str) or not path:
            continue
        selected[path] = dict(size=item.get('size'),
                              sha256=item.get('sha256'))
        added_paths.append(path)
    for item in changed:
        path = item.get('path')
        if not isinstance(path, str) or not path:
            continue
        second_value = item.get('second') or {}
        selected[path] = dict(size=second_value.get('size'),
                              sha256=second_value.get('sha256'))
        changed_paths.append(path)
    entries = []
    target_files = []
    with zipfile.ZipFile(second_path, 'r') as source:
        for path in sorted(selected):
            expected = selected[path]
            try:
                data = source.read(path)
            except KeyError:
                raise ValueError('file missing from second package: %s' %
                                 path)
            if len(data) != expected.get('size'):
                raise ValueError('size mismatch for %s' % path)
            digest = sha256_bytes(data)
            if digest != str(expected.get('sha256', '')).lower():
                raise ValueError('sha256 mismatch for %s' % path)
            entries.append(dict(path=path, size=len(data),
                                sha256=digest, data=data))
        try:
            target_manifest = json.loads(
                source.read(MANIFEST_NAME).decode('utf-8'))
        except (KeyError, UnicodeDecodeError, ValueError):
            target_manifest = {}
        if isinstance(target_manifest, dict) and isinstance(
                target_manifest.get('files'), list):
            for item in target_manifest['files']:
                if isinstance(item, dict):
                    target_files.append(dict(
                        path=item.get('path'), size=item.get('size'),
                        sha256=item.get('sha256')))
    manifest = dict(
        format=PACKAGE_FORMAT,
        kind='delta',
        files=[dict(path=item['path'], size=item['size'],
                    sha256=item['sha256']) for item in entries],
        summary=dict(files=len(entries),
                     total_size=sum(item['size'] for item in entries)),
        base_package=base_ref['package'],
        base_package_sha256=base_ref['sha256'],
        base_package_size=base_ref['size'],
        target_package=target_ref['package'],
        target_package_sha256=target_ref['sha256'],
        target_package_size=target_ref['size'],
        delta=dict(
            source_comparison=str(report_path),
            base_package=base_ref['package'],
            base_package_sha256=base_ref['sha256'],
            target_package=target_ref['package'],
            target_package_sha256=target_ref['sha256'],
            added_paths=sorted(added_paths),
            changed_paths=sorted(changed_paths),
            removed_paths=sorted(
                item.get('path', '') for item in report.get('removed', [])),
            target_files=target_files),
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
    verification = chain_package.verify_package(
        output_path, key_path=key_path, trust_path=trust_path)
    result = dict(
        comparison_report=str(report_path),
        output_package=str(output_path),
        package_size=verification.get('package_size'),
        package_sha256=verification.get('package_sha256'),
        base=base_ref,
        target=target_ref,
        added_paths=sorted(added_paths),
        changed_paths=sorted(changed_paths),
        files=[dict(path=item['path'], size=item['size'],
                    sha256=item['sha256']) for item in entries],
        signature=verification.get('signature'),
        signature_status=verification.get('signature_status'),
        key_id=verification.get('key_id'),
        key_name=verification.get('key_name'),
        trust=verification.get('trust'),
        valid=verification.get('valid'),
        warnings=verification.get('warnings', []),
        errors=verification.get('errors', []),
        physical=False)
    return result, verification


def main(argv):
    positionals = []
    output_path = Path('chain-package-delta.zip')
    report_path_out = Path('chain-package-delta.json')
    key_path = None
    trust_path = None
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--key', '--key-file', '--sign-key') and \
                index + 1 < len(argv):
            key_path = argv[index + 1]
            index += 2
        elif arg in ('--trust-store', '--trusted-keys', '--trust') and \
                index + 1 < len(argv):
            trust_path = argv[index + 1]
            index += 2
        elif arg == '--output' and index + 1 < len(argv):
            output_path = Path(argv[index + 1])
            index += 2
        elif arg == '--report' and index + 1 < len(argv):
            report_path_out = Path(argv[index + 1])
            index += 2
        else:
            positionals.append(argv[index])
            index += 1
    if len(positionals) not in (1, 2):
        print('usage: package_delta.py <comparison.json> [output.zip] '
              '[--key keyfile] [--report report.json]', file=sys.stderr)
        return 2
    comparison_path = Path(positionals[0])
    if len(positionals) == 2:
        output_path = Path(positionals[1])
    try:
        report = json.loads(comparison_path.read_text())
        if not isinstance(report, dict):
            raise ValueError('comparison report is not an object')
        result, verification = build_delta(
            report, comparison_path, output_path, key_path=key_path,
            trust_path=trust_path)
    except (OSError, ValueError) as error:
        print('cannot build delta package: %s' % error, file=sys.stderr)
        return 1
    report_path_out.write_text(json.dumps(result, indent=2))
    if not verification.get('valid'):
        print('FAIL delta package: %s' % verification.get('errors'),
              file=sys.stderr)
        return 1
    print('PASS delta package: files=%d added=%d changed=%d base=%s '
          'output=%s' %
          (len(result['files']), len(result['added_paths']),
           len(result['changed_paths']), result['base']['name'],
           output_path))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

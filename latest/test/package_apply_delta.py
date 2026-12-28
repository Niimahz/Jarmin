"""Apply a chain report delta ZIP to its base package and build a new full
package with a fresh manifest, optional signature, and base/target checks."""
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


def resolve_reference(value, base_dir):
    if not value:
        return None
    path = Path(value)
    if not path.is_absolute() and not path.exists() and base_dir is not None:
        candidate = Path(base_dir) / path
        if candidate.exists():
            return candidate
    return path


def read_package_manifest_and_files(path):
    with zipfile.ZipFile(path, 'r') as archive:
        manifest = json.loads(
            archive.read(MANIFEST_NAME).decode('utf-8'))
        if not isinstance(manifest, dict):
            raise ValueError('package manifest is not an object: %s' % path)
        files = {}
        for item in manifest.get('files', []):
            if not isinstance(item, dict):
                raise ValueError('invalid manifest file entry in %s' % path)
            name = item.get('path')
            relative = chain_package.safe_relative(name)
            if relative is None:
                raise ValueError('unsafe path in package %s: %s' %
                                 (path, name))
            files[name] = archive.read(name)
    return manifest, files


def manifest_map(manifest):
    result = {}
    for item in (manifest or {}).get('files', []):
        if not isinstance(item, dict):
            continue
        path = item.get('path')
        if isinstance(path, str) and path:
            result[path] = (item.get('size'),
                            str(item.get('sha256', '')).lower())
    return result


def apply_delta(delta_path, base_path=None, output_path=None,
                key_path=None, trust_path=None):
    delta_path = Path(delta_path)
    delta_verification = chain_package.verify_package(
        delta_path, key_path=key_path, trust_path=trust_path)
    if not delta_verification.get('valid'):
        raise ValueError('delta package verification failed: %s' %
                         delta_verification.get('errors'))
    delta_manifest, delta_files = read_package_manifest_and_files(
        delta_path)
    if delta_manifest.get('kind') != 'delta':
        raise ValueError('package is not a delta package')
    delta_meta = delta_manifest.get('delta') or {}
    if not isinstance(delta_meta, dict):
        delta_meta = {}
    if base_path is None:
        base_reference = (delta_manifest.get('base_package') or
                          delta_meta.get('base_package'))
        base_path = resolve_reference(base_reference, delta_path.parent)
    else:
        base_path = Path(base_path)
    if base_path is None or not base_path.exists():
        raise FileNotFoundError(str(base_path))
    base_bytes = base_path.read_bytes()
    base_sha = sha256_bytes(base_bytes)
    base_size = len(base_bytes)
    expected_base_sha = (delta_manifest.get('base_package_sha256') or
                         delta_meta.get('base_package_sha256'))
    expected_base_size = delta_manifest.get('base_package_size')
    base_match = bool(
        expected_base_sha and base_sha == str(expected_base_sha).lower() and
        (expected_base_size is None or base_size == expected_base_size))
    if not base_match:
        raise ValueError('base package does not match delta reference')
    base_verification = chain_package.verify_package(base_path)
    if not base_verification.get('valid'):
        raise ValueError('base package verification failed: %s' %
                         base_verification.get('errors'))
    base_manifest, base_files = read_package_manifest_and_files(base_path)
    result_files = dict(base_files)
    removed_paths = delta_meta.get('removed_paths')
    if not isinstance(removed_paths, list):
        removed_paths = delta_manifest.get('removed_paths')
    if not isinstance(removed_paths, list):
        removed_paths = []
    applied_removed = []
    for name in removed_paths:
        if not isinstance(name, str):
            continue
        if name in result_files:
            del result_files[name]
            applied_removed.append(name)
    for name, data in delta_files.items():
        if chain_package.safe_relative(name) is None:
            raise ValueError('unsafe delta path: %s' % name)
        result_files[name] = data
    entries = []
    for name in sorted(result_files):
        data = result_files[name]
        entries.append(dict(path=name, size=len(data),
                            sha256=sha256_bytes(data), data=data))
    manifest = dict(
        format=PACKAGE_FORMAT,
        kind='package',
        files=[dict(path=item['path'], size=item['size'],
                    sha256=item['sha256']) for item in entries],
        summary=dict(files=len(entries),
                     total_size=sum(item['size'] for item in entries)),
        applied=dict(
            delta_package=str(delta_path),
            delta_package_sha256=sha256_bytes(delta_path.read_bytes()),
            base_package=str(base_path),
            base_package_sha256=base_sha,
            base_package_size=base_size,
            target_package=(delta_manifest.get('target_package') or
                            delta_meta.get('target_package')),
            target_package_sha256=(
                delta_manifest.get('target_package_sha256') or
                delta_meta.get('target_package_sha256')),
            added_paths=delta_meta.get('added_paths', []),
            changed_paths=delta_meta.get('changed_paths', []),
            removed_paths=sorted(applied_removed)),
        physical=False)
    manifest.update(report_version.current_metadata())
    key_bytes, key_file = package_signature.resolve_key(
        key_path, create=True)
    if key_bytes is not None:
        manifest = package_signature.sign_manifest(manifest, key_bytes)
    if output_path is None:
        output_path = Path('chain-package-applied.zip')
    output_path = Path(output_path)
    with zipfile.ZipFile(output_path, 'w', zipfile.ZIP_DEFLATED) as archive:
        for item in entries:
            archive.writestr(item['path'], item['data'])
        archive.writestr(MANIFEST_NAME,
                         json.dumps(manifest, indent=2) + '\n')
    output_verification = chain_package.verify_package(
        output_path, key_path=key_path, trust_path=trust_path)
    result_map = {item['path']: (item['size'], item['sha256'])
                  for item in manifest['files']}
    target_reference = (delta_manifest.get('target_package') or
                        delta_meta.get('target_package'))
    target_path = resolve_reference(target_reference, delta_path.parent)
    expected_target_sha = (
        delta_manifest.get('target_package_sha256') or
        delta_meta.get('target_package_sha256'))
    expected_target_size = delta_manifest.get('target_package_size')
    target_checked = False
    target_match = None
    target_errors = []
    target_files = delta_meta.get('target_files')
    if not isinstance(target_files, list):
        target_files = delta_manifest.get('target_files')
    if target_path is not None and target_path.exists():
        target_checked = True
        target_bytes = target_path.read_bytes()
        if (expected_target_sha and
                sha256_bytes(target_bytes) != str(expected_target_sha).lower()):
            target_errors.append('target package sha256 mismatch')
        if (expected_target_size is not None and
                len(target_bytes) != expected_target_size):
            target_errors.append('target package size mismatch')
        try:
            with zipfile.ZipFile(target_path, 'r') as target_archive:
                target_manifest = json.loads(
                    target_archive.read(MANIFEST_NAME).decode('utf-8'))
            if manifest_map(target_manifest) != result_map:
                target_errors.append(
                    'applied file list does not match target package')
        except (OSError, KeyError, UnicodeDecodeError, ValueError,
                zipfile.BadZipFile) as error:
            target_errors.append('cannot read target package manifest: %s' %
                                 error)
        target_match = not target_errors
    elif isinstance(target_files, list):
        target_checked = True
        if manifest_map(dict(files=target_files)) != result_map:
            target_errors.append(
                'applied file list does not match target manifest snapshot')
        target_match = not target_errors
    valid = bool(
        output_verification.get('valid') and base_match and
        target_match is not False)
    result = dict(
        delta_package=str(delta_path),
        delta_package_sha256=sha256_bytes(delta_path.read_bytes()),
        base_package=str(base_path),
        base_package_sha256=base_sha,
        base_match=base_match,
        target_package=str(target_path) if target_path is not None else None,
        target_checked=target_checked,
        target_match=target_match,
        target_errors=target_errors,
        output_package=str(output_path),
        output_package_size=output_verification.get('package_size'),
        output_package_sha256=output_verification.get('package_sha256'),
        replaced_paths=sorted(delta_files),
        removed_paths=sorted(applied_removed),
        files=[dict(path=item['path'], size=item['size'],
                    sha256=item['sha256']) for item in entries],
        signature=output_verification.get('signature'),
        signature_status=output_verification.get('signature_status'),
        key_id=output_verification.get('key_id'),
        key_name=output_verification.get('key_name'),
        trust=output_verification.get('trust'),
        delta_verification=delta_verification,
        base_verification=base_verification,
        output_verification=output_verification,
        valid=valid,
        physical=False)
    return result


def main(argv):
    positionals = []
    output_path = None
    base_path = None
    key_path = None
    trust_path = None
    report_path = Path('chain-package-applied.json')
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
        elif arg in ('--base', '--base-package') and \
                index + 1 < len(argv):
            base_path = argv[index + 1]
            index += 2
        elif arg == '--output' and index + 1 < len(argv):
            output_path = Path(argv[index + 1])
            index += 2
        elif arg == '--report' and index + 1 < len(argv):
            report_path = Path(argv[index + 1])
            index += 2
        else:
            positionals.append(argv[index])
            index += 1
    if len(positionals) not in (1, 2, 3):
        print('usage: package_apply_delta.py <delta.zip> [base.zip] '
              '[output.zip] [--key keyfile] [--trust-store store.json] '
              '[--report report.json]', file=sys.stderr)
        return 2
    delta_path = Path(positionals[0])
    if len(positionals) >= 2:
        base_path = base_path or positionals[1]
    if len(positionals) == 3:
        output_path = Path(positionals[2])
    try:
        result = apply_delta(delta_path, base_path=base_path,
                             output_path=output_path, key_path=key_path,
                             trust_path=trust_path)
    except (OSError, ValueError) as error:
        print('cannot apply delta package: %s' % error, file=sys.stderr)
        return 1
    report_path.write_text(json.dumps(result, indent=2))
    if not result['valid']:
        print('FAIL applied delta package: target_match=%s errors=%s' %
              (result['target_match'],
               result['output_verification'].get('errors')),
              file=sys.stderr)
        return 1
    print('PASS applied delta package: files=%d replaced=%d removed=%d '
          'target_match=%s output=%s' %
          (len(result['files']), len(result['replaced_paths']),
           len(result['removed_paths']), result['target_match'],
           result['output_package']))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

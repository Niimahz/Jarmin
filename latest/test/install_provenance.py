#!/usr/bin/env python3
"""Separate signing and trust policy for Jarmin install package manifests.

The install package uses its own key (JR_INSTALL_PACKAGE_KEY) and its own
trusted-key store, independent from chain report package signing. A release
may publish an install manifest only when its HMAC-SHA256 signature is valid
and its key_id is in the install trust store (or matches a pinned trusted
key_id supplied by the publisher)."""
import hashlib
import json
import os
import sys
from pathlib import Path

import package_signature

KEY_ENV = 'JR_INSTALL_PACKAGE_KEY'
TRUST_ENV = 'JR_INSTALL_PACKAGE_TRUST'
DEFAULT_STORE = 'install-package-trusted-keys.json'
STORE_FORMAT = 'jarmin-install-package-trust-v1'


def key_path(path=None):
    value = path if path is not None else os.environ.get(KEY_ENV)
    return Path(value) if value else None


def trust_path(path=None):
    value = path if path is not None else os.environ.get(TRUST_ENV)
    return Path(value) if value else Path(DEFAULT_STORE)


def empty_store():
    return dict(format=STORE_FORMAT, keys=[], physical=False)


def load_store(path=None):
    resolved = trust_path(path)
    if not resolved.exists():
        return empty_store(), resolved, None
    try:
        data = json.loads(resolved.read_text(encoding='utf-8'))
    except (OSError, ValueError) as error:
        return empty_store(), resolved, 'cannot read trust store: %s' % error
    if not isinstance(data, dict) or not isinstance(data.get('keys'), list):
        return empty_store(), resolved, 'trust store format is invalid'
    keys = []
    for item in data['keys']:
        if not isinstance(item, dict):
            continue
        key_id = item.get('key_id')
        if not isinstance(key_id, str) or len(key_id) != 64:
            continue
        keys.append(dict(key_id=key_id.lower(),
                         name=str(item.get('name') or ''),
                         source=item.get('source') or ''))
    return dict(format=STORE_FORMAT, keys=keys, physical=False), resolved, None


def save_store(store, path):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(store, indent=2) + '\n', encoding='utf-8')


def find_key(store, key_id):
    if not key_id:
        return None
    target = key_id.lower()
    for entry in store.get('keys', []):
        if entry.get('key_id') == target:
            return entry
    return None


def add_trusted_key(key_file, name=None, store=None):
    key_bytes, resolved = package_signature.resolve_key(key_file, create=False)
    if key_bytes is None:
        raise FileNotFoundError(str(key_file))
    key_id = package_signature.sha256_bytes(key_bytes)
    data, store_path, error = load_store(store)
    if error:
        data = empty_store()
    entry = dict(key_id=key_id, name=name if name else Path(key_file).stem,
                 source=str(Path(key_file)))
    data['keys'] = [item for item in data['keys']
                    if item.get('key_id') != key_id]
    data['keys'].append(entry)
    data['keys'].sort(key=lambda item: item.get('key_id', ''))
    save_store(data, store_path)
    return entry, store_path, data


def sign_manifest(manifest, key=None):
    path = key_path(key)
    if path is None:
        raise ValueError('install package signing key is not configured')
    key_bytes, _ = package_signature.resolve_key(path, create=False)
    if key_bytes is None:
        raise ValueError('install package signing key file is missing: %s' %
                         path)
    return package_signature.sign_manifest(dict(manifest), key_bytes)


def verify_manifest(manifest, key=None, trust_store=None,
                    trusted_key_id=None):
    path = key_path(key)
    key_bytes = None
    if path is not None:
        key_bytes, _ = package_signature.resolve_key(path, create=False)
    result = package_signature.verify_manifest_signature(
        manifest, key_bytes, path)
    store, resolved, error = load_store(trust_store)
    key_id = result.get('declared_key_id') or result.get('key_id')
    pinned = (trusted_key_id or os.environ.get(
        'JR_INSTALL_PACKAGE_TRUSTED_KEY_ID') or '').strip().lower()
    entry = find_key(store, key_id)
    trust_status = 'unsigned'
    trusted = False
    if result.get('status') != 'unsigned':
        if pinned:
            trusted = bool(key_id) and key_id.lower() == pinned
            trust_status = 'pinned' if trusted else 'untrusted'
        elif error:
            trust_status = 'store-invalid'
        elif entry is not None:
            trusted = True
            trust_status = 'trusted'
        elif not resolved.exists():
            trust_status = 'store-missing'
        else:
            trust_status = 'untrusted'
    valid = result.get('status') == 'valid'
    result.update(
        trusted=trusted and valid,
        trust_status=trust_status,
        trust_store=str(resolved),
        trust_entry=entry,
        trusted_key_id=pinned or None,
        store_error=error)
    if valid and trusted:
        result['status'] = 'trusted-valid'
    elif valid and not trusted:
        result['trust_status'] = trust_status
    return result


def require_trusted(manifest, key=None, trust_store=None, trusted_key_id=None):
    result = verify_manifest(manifest, key, trust_store, trusted_key_id)
    if not result.get('valid'):
        raise ValueError('install manifest signature invalid: %s (%s)' % (
            result.get('status'), result.get('reason')))
    if not result.get('trusted'):
        raise ValueError('install manifest signing key is not trusted: %s' %
                         result.get('trust_status'))
    return result


def main(argv):
    if len(argv) < 3 or argv[1] != 'verify':
        print('usage: install_provenance.py verify <manifest.json> '
              '[--key path] [--trust path] [--trusted-key-id id]',
              file=sys.stderr)
        return 2
    manifest_path = Path(argv[2])
    key = None
    store = None
    pinned = None
    index = 3
    while index < len(argv):
        if argv[index] == '--key' and index + 1 < len(argv):
            key = argv[index + 1]
            index += 2
        elif argv[index] == '--trust' and index + 1 < len(argv):
            store = argv[index + 1]
            index += 2
        elif argv[index] == '--trusted-key-id' and index + 1 < len(argv):
            pinned = argv[index + 1]
            index += 2
        else:
            print('unknown option ' + argv[index], file=sys.stderr)
            return 2
    try:
        manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
        result = require_trusted(manifest, key, store, pinned)
    except (OSError, ValueError) as error:
        print('FAIL install provenance: %s' % error, file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

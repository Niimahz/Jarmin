"""Local list of trusted chain package signing key IDs.

The trust store is a small JSON file mapping key_id (SHA-256 of the local
signing key bytes) to a human-readable name and evidence source. Verification
and comparison warn when a signed package uses a key outside this list."""
import json
import os
import sys
from pathlib import Path
import package_signature

STORE_FORMAT = 'chain-trusted-keys-v1'
DEFAULT_STORE = 'package-trusted-keys.json'


def store_path(path=None):
    if path is not None:
        return Path(path)
    env_path = os.environ.get('JR_PACKAGE_TRUST')
    if env_path:
        return Path(env_path)
    return Path(DEFAULT_STORE)


def empty_store():
    return dict(format=STORE_FORMAT, keys=[], physical=False)


def load_store(path=None):
    path = store_path(path)
    if not path.exists():
        return empty_store(), path, None
    try:
        data = json.loads(path.read_text())
    except (OSError, ValueError) as error:
        return empty_store(), path, 'cannot read trust store: %s' % error
    if not isinstance(data, dict) or not isinstance(data.get('keys'), list):
        return empty_store(), path, 'trust store format is invalid'
    keys = []
    for item in data['keys']:
        if not isinstance(item, dict):
            continue
        key_id = item.get('key_id')
        if not isinstance(key_id, str) or len(key_id) != 64:
            continue
        keys.append(dict(
            key_id=key_id.lower(),
            name=str(item.get('name') or ''),
            source=item.get('source') or item.get('evidence') or ''))
    return dict(format=STORE_FORMAT, keys=keys, physical=False), path, None


def save_store(store, path):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(store, indent=2))


def find_key(store, key_id):
    if not key_id:
        return None
    target = key_id.lower()
    for entry in store.get('keys', []):
        if entry.get('key_id') == target:
            return entry
    return None


def add_key(key_file, name=None, path=None):
    key_bytes, key_path = package_signature.resolve_key(key_file,
                                                        create=False)
    if key_bytes is None:
        raise FileNotFoundError(str(key_file))
    key_id = package_signature.sha256_bytes(key_bytes)
    store, path, error = load_store(path)
    if error:
        store = empty_store()
    entry = dict(
        key_id=key_id,
        name=name if name else Path(key_file).stem,
        source=str(Path(key_file)))
    store['keys'] = [item for item in store['keys']
                     if item.get('key_id') != key_id]
    store['keys'].append(entry)
    store['keys'].sort(key=lambda item: item.get('key_id', ''))
    save_store(store, path)
    return entry, path, store


def remove_key(identifier, path=None):
    store, path, error = load_store(path)
    if error:
        raise ValueError(error)
    target = str(identifier)
    kept = []
    removed = []
    for item in store.get('keys', []):
        if item.get('key_id') == target or item.get('name') == target:
            removed.append(item)
        else:
            kept.append(item)
    store['keys'] = kept
    save_store(store, path)
    return removed, path, store


def check_key(key_id, path=None):
    store, path, error = load_store(path)
    result = dict(
        key_id=key_id,
        name=None,
        entry=None,
        trusted=None,
        status='unsigned',
        store=str(path),
        evidence=None,
        warnings=[])
    if key_id:
        result['status'] = 'untrusted'
        result['trusted'] = False
        if error:
            result['status'] = 'store-invalid'
            result['warnings'].append(dict(
                kind='trust-store', reason=error, store=str(path)))
        entry = find_key(store, key_id)
        if entry is not None:
            result.update(
                name=entry.get('name'),
                entry=entry,
                trusted=True,
                status='trusted')
            result['evidence'] = dict(
                key_id=entry.get('key_id'),
                name=entry.get('name'),
                source=entry.get('source'),
                store=str(path))
        else:
            if not path.exists():
                result['status'] = 'store-missing'
            result['warnings'].append(dict(
                kind='untrusted-key',
                reason='signing key is not in the trusted key list',
                key_id=key_id,
                name=None,
                trust_store=str(path)))
            result['evidence'] = dict(
                key_id=key_id, name=None, source=None,
                store=str(path))
    return result


def main(argv):
    if len(argv) < 2:
        print('usage: package_trust.py list|add|remove ...', file=sys.stderr)
        return 2
    action = argv[1]
    path = None
    name = None
    positionals = []
    index = 2
    while index < len(argv):
        arg = argv[index]
        if arg in ('--store', '--trust-store') and index + 1 < len(argv):
            path = Path(argv[index + 1])
            index += 2
        elif arg == '--name' and index + 1 < len(argv):
            name = argv[index + 1]
            index += 2
        else:
            positionals.append(argv[index])
            index += 1
    if action == 'list':
        store, resolved, error = load_store(path)
        if error:
            print(error, file=sys.stderr)
            return 1
        print(json.dumps(dict(store=str(resolved),
                              keys=store['keys']), indent=2))
        return 0
    if action == 'add':
        if len(positionals) != 1:
            print('usage: package_trust.py add <keyfile> [--name NAME] '
                  '[--store path]', file=sys.stderr)
            return 2
        try:
            entry, resolved, store = add_key(positionals[0], name, path)
        except (OSError, ValueError) as error:
            print('cannot add trusted key: %s' % error, file=sys.stderr)
            return 1
        print('PASS trusted key added: key_id=%s name=%s store=%s' %
              (entry['key_id'], entry['name'], resolved))
        return 0
    if action == 'remove':
        if len(positionals) != 1:
            print('usage: package_trust.py remove <key_id|name> '
                  '[--store path]', file=sys.stderr)
            return 2
        try:
            removed, resolved, store = remove_key(positionals[0], path)
        except ValueError as error:
            print('cannot update trusted keys: %s' % error, file=sys.stderr)
            return 1
        print('PASS trusted keys removed=%d store=%s' %
              (len(removed), resolved))
        return 0
    print('usage: package_trust.py list|add|remove ...', file=sys.stderr)
    return 2


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

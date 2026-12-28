"""Sign and verify chain report package manifests with a local HMAC key.

The manifest signature covers the canonical JSON of the manifest without the
`signature` field, including all file sizes and SHA-256 digests."""
import hashlib
import hmac
import json
import os
from pathlib import Path

ALGORITHM = 'hmac-sha256'


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def resolve_key(key_path=None, create=False):
    path_value = key_path
    if path_value is None:
        path_value = os.environ.get('JR_PACKAGE_KEY')
    if path_value is None:
        return None, None
    path = Path(path_value)
    if path.exists():
        return path.read_bytes(), path
    if create:
        key = os.urandom(32)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(key)
        try:
            os.chmod(path, 0o600)
        except OSError:
            pass
        return key, path
    return None, path


def canonical_manifest(manifest):
    value = dict(manifest)
    value.pop('signature', None)
    return json.dumps(value, sort_keys=True,
                      separators=(',', ':')).encode('utf-8')


def sign_manifest(manifest, key_bytes):
    signed = dict(manifest)
    signed.pop('signature', None)
    value = hmac.new(key_bytes, canonical_manifest(signed),
                     hashlib.sha256).hexdigest()
    signed['signature'] = dict(
        algorithm=ALGORITHM,
        key_id=sha256_bytes(key_bytes),
        value=value)
    return signed


def verify_manifest_signature(manifest, key_bytes, key_file=None):
    result = dict(
        present=False,
        status='unsigned',
        valid=None,
        algorithm=None,
        key_id=None,
        declared_key_id=None,
        key_file=str(key_file) if key_file is not None else None,
        reason=None)
    if not isinstance(manifest, dict):
        result.update(status='malformed', valid=False,
                      reason='manifest is not an object')
        return result
    signature = manifest.get('signature')
    if signature is None:
        return result
    result['present'] = True
    if not isinstance(signature, dict):
        result.update(status='malformed', valid=False,
                      reason='signature is not an object')
        return result
    result['algorithm'] = signature.get('algorithm')
    result['declared_key_id'] = signature.get('key_id')
    result['key_id'] = signature.get('key_id')
    value = signature.get('value')
    if (signature.get('algorithm') != ALGORITHM or
            not isinstance(value, str) or len(value) != 64 or
            not isinstance(signature.get('key_id'), str)):
        result.update(status='malformed', valid=False,
                      reason='signature format is invalid')
        return result
    if key_bytes is None:
        result.update(status='key-missing', valid=None,
                      reason='no verification key available')
        return result
    current_key_id = sha256_bytes(key_bytes)
    result['key_id'] = current_key_id
    if not hmac.compare_digest(current_key_id,
                               signature.get('key_id', '')):
        result.update(status='wrong-key', valid=False,
                      reason='signature key id does not match key')
        return result
    expected = hmac.new(key_bytes, canonical_manifest(manifest),
                        hashlib.sha256).hexdigest()
    if not hmac.compare_digest(expected, value.lower()):
        result.update(status='invalid', valid=False,
                      reason='manifest signature mismatch')
        return result
    result.update(status='valid', valid=True)
    return result

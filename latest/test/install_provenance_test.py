#!/usr/bin/env python3
"""Host tests for separate install package manifest signing and trust policy."""
import json
import os
import tempfile
from pathlib import Path

import install_provenance as p
import make_release as r
from install_package407 import make_elf32, make_gcd
import build_install_package as b


def main():
    with tempfile.TemporaryDirectory() as temporary:
        temp = Path(temporary)
        key = temp / 'install-key.bin'
        key.write_bytes(bytes(range(32)))
        wrong = temp / 'wrong-key.bin'
        wrong.write_bytes(bytes(reversed(range(32))))
        manifest = {
            'format': 'jarmin-install-package-v1',
            'release': '50.00.07',
            'package_sha256': 'a' * 64,
            'bundle': {'commit': 'abc123', 'version': '4.07'},
        }
        signed = p.sign_manifest(manifest, key)
        assert signed['signature']['algorithm'] == 'hmac-sha256'
        key_id = signed['signature']['key_id']
        assert len(key_id) == 64

        # A valid signature is not trusted until its key_id is in the trust
        # store or pinned by the publisher.
        raw = p.verify_manifest(signed, key, temp / 'missing-store.json')
        assert raw['valid'] is True and raw['trusted'] is False
        assert raw['trust_status'] == 'store-missing'

        store = temp / 'install-trust.json'
        entry, path, data = p.add_trusted_key(str(key), 'release', store)
        assert entry['key_id'] == key_id and path == store
        assert data['format'] == p.STORE_FORMAT
        trusted = p.require_trusted(signed, key, store)
        assert trusted['valid'] and trusted['trusted'] and \
            trusted['status'] == 'trusted-valid'

        pinned = p.verify_manifest(signed, key, temp / 'missing-store.json',
                                   trusted_key_id=key_id.upper())
        assert pinned['trusted'] and pinned['trust_status'] == 'pinned'
        wrong_pin = p.verify_manifest(signed, key,
                                      temp / 'missing-store.json',
                                      trusted_key_id='b' * 64)
        assert wrong_pin['valid'] and not wrong_pin['trusted']

        tampered = dict(signed)
        tampered['package_sha256'] = 'b' * 64
        damaged = p.verify_manifest(tampered, key, store)
        assert damaged['valid'] is False and not damaged['trusted']
        assert damaged['status'] == 'invalid'
        wrong_key = p.verify_manifest(signed, wrong, store)
        assert wrong_key['valid'] is False and wrong_key['status'] == 'wrong-key'
        unsigned = p.verify_manifest(manifest, key, store)
        assert unsigned['status'] == 'unsigned' and not unsigned['trusted']

        bad_store = temp / 'bad-store.json'
        bad_store.write_text('{bad', encoding='utf-8')
        broken = p.verify_manifest(signed, key, bad_store)
        assert broken['valid'] and broken['trust_status'] == 'store-invalid'
        try:
            p.require_trusted(signed, key, bad_store)
        except ValueError:
            pass
        else:
            raise AssertionError('accepted invalid trust store')

        # make_release signs only when JR_INSTALL_PACKAGE_KEY is configured
        # and does not alter the unsigned default bundle contract.
        payload = bytes((i * 11 + 5) & 0xff for i in range(300))
        elf = make_elf32(payload, 0x80100000, 0x80100010)
        cpu0 = b'C' * 257
        gcd = make_gcd(1420, 407, b'G' * 333)
        old = os.environ.get(p.KEY_ENV)
        try:
            os.environ.pop(p.KEY_ENV, None)
            unsigned_result = r.build_bundle(
                elf, cpu0, gcd, '50.00.07', temp / 'unsigned',
                commit='abc123')
            assert 'signature' not in unsigned_result['data']
            os.environ[p.KEY_ENV] = str(key)
            signed_result = r.build_bundle(
                elf, cpu0, gcd, '50.00.07', temp / 'signed', commit='abc123')
            data = signed_result['data']
            assert data['signature']['key_id'] == key_id
            assert p.require_trusted(data, key, store)['valid']
        finally:
            if old is None:
                os.environ.pop(p.KEY_ENV, None)
            else:
                os.environ[p.KEY_ENV] = old

    print('PASS install_provenance: separate signing key, trusted/pinned key '
          'policy, tamper/wrong-key rejection and signed release manifests')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

"""Verify the chain report package manifest signature for CI and publish the
signature, key and unknown trusted-key results in annotations and the job
summary."""
import json
import os
import sys
from pathlib import Path
import chain_package

REPORT_FORMAT = 'chain-package-signature-ci-v1'


def escape_command(value):
    return (str(value).replace('%', '%25').replace('\r', '%0D')
            .replace('\n', '%0A'))


def escape_title(value):
    return escape_command(value).replace(',', '%2C')


def md_escape(value):
    if value is None:
        return ''
    return (str(value).replace('|', '\\|')
            .replace('\r', ' ').replace('\n', '<br>'))


def build_report(package_path, verification):
    signature = verification.get('signature') or {}
    trust = verification.get('trust') or {}
    trust_warnings = trust.get('warnings') if isinstance(
        trust, dict) else []
    if not isinstance(trust_warnings, list):
        trust_warnings = []
    unknown_keys = []
    for warning in trust_warnings:
        if not isinstance(warning, dict):
            continue
        if warning.get('kind') == 'untrusted-key':
            unknown_keys.append(dict(
                key_id=warning.get('key_id') or signature.get('key_id'),
                name=warning.get('name'),
                trust_store=warning.get('trust_store') or trust.get('store'),
                reason=warning.get('reason', 'signing key is not trusted')))
    errors = []
    warnings = []
    if not verification.get('valid'):
        errors.append(dict(
            kind='package',
            reason='package verification failed: %s' %
                   json.dumps(verification.get('errors', []))))
    status = signature.get('status') or verification.get(
        'signature_status') or 'unsigned'
    present = bool(signature.get('present'))
    if status == 'unsigned':
        warnings.append(dict(
            kind='unsigned',
            reason='package manifest is unsigned'))
    elif status == 'valid':
        pass
    elif status == 'key-missing':
        errors.append(dict(
            kind='signature',
            reason='signed package has no verification key: %s' %
                   signature.get('reason', 'key missing'),
            key_id=signature.get('declared_key_id') or
            signature.get('key_id')))
    elif status == 'wrong-key':
        errors.append(dict(
            kind='signature',
            reason='manifest signature was made with a different key',
            key_id=signature.get('declared_key_id'),
            key_file=signature.get('key_file')))
    else:
        errors.append(dict(
            kind='signature',
            reason='manifest signature %s: %s' % (
                status, signature.get('reason', 'invalid signature')),
            key_id=signature.get('key_id'),
            key_file=signature.get('key_file')))
    if present and unknown_keys:
        for item in unknown_keys:
            warnings.append(dict(
                kind='unknown-key', key_id=item.get('key_id'),
                trust_store=item.get('trust_store'),
                reason='signing key is not in the trusted key list'))
    if (present and isinstance(trust, dict) and
            trust.get('status') in ('store-missing', 'store-invalid',
                                    'untrusted')):
        if not unknown_keys:
            warnings.append(dict(
                kind='trust',
                key_id=trust.get('key_id'),
                trust_store=trust.get('store'),
                reason='trusted key list check: %s' % trust.get('status')))
    return dict(
        format=REPORT_FORMAT,
        package=str(package_path),
        valid=not errors,
        package_valid=bool(verification.get('valid')),
        signature=dict(
            present=present,
            status=status,
            valid=signature.get('valid'),
            algorithm=signature.get('algorithm'),
            key_id=signature.get('key_id'),
            declared_key_id=signature.get('declared_key_id'),
            key_file=signature.get('key_file'),
            reason=signature.get('reason')),
        key_source=os.environ.get('JR_PACKAGE_KEY_SOURCE'),
        key_id=verification.get('key_id'),
        key_name=verification.get('key_name'),
        trust=dict(
            status=trust.get('status') if isinstance(trust, dict) else None,
            trusted=trust.get('trusted') if isinstance(trust, dict) else None,
            name=trust.get('name') if isinstance(trust, dict) else None,
            store=trust.get('store') if isinstance(trust, dict) else None,
            evidence=trust.get('evidence') if isinstance(trust, dict)
            else None),
        unknown_keys=unknown_keys,
        warnings=warnings,
        errors=errors,
        physical=False)


def build_summary(report):
    status = 'PASS' if report['valid'] else 'FAIL'
    signature = report['signature']
    trust = report['trust']
    lines = [
        '## Chain Report Package Signature',
        '',
        '- Status: **%s**' % status,
        '- Package: `%s`' % md_escape(report['package']),
        '- Package validity: %s' % (
            'PASS' if report['package_valid'] else 'FAIL'),
        '- Signature: **%s** (present=%s, valid=%s)' % (
            md_escape(signature['status']),
            md_escape(signature['present']),
            md_escape(signature['valid'])),
        '- Signature algorithm: %s' % md_escape(
            signature['algorithm'] or '-'),
        '- Key id: %s' % md_escape(signature['key_id'] or '-'),
        '- Declared key id: %s' % md_escape(
            signature['declared_key_id'] or '-'),
        '- Key name: %s' % md_escape(report['key_name'] or '-'),
        '- Key source: %s' % md_escape(report.get('key_source') or '-'),
        '- Key file: %s' % md_escape(signature['key_file'] or '-'),
        '- Trust status: %s (trusted=%s, store=%s)' % (
            md_escape(trust['status'] or '-'),
            md_escape(trust['trusted']),
            md_escape(trust['store'] or '-')),
        '',
    ]
    if report['unknown_keys']:
        lines.extend([
            '### Unknown signing keys (%d)' % len(report['unknown_keys']),
            '',
            '| Key id | Name | Trust store | Reason |',
            '| --- | --- | --- | --- |'])
        for item in report['unknown_keys']:
            lines.append('| %s | %s | %s | %s |' % (
                md_escape(item.get('key_id') or '-'),
                md_escape(item.get('name') or '-'),
                md_escape(item.get('trust_store') or '-'),
                md_escape(item.get('reason') or '')))
        lines.append('')
    if report['errors']:
        lines.extend(['### Errors', ''])
        for item in report['errors']:
            lines.append('- **%s**: %s' % (
                md_escape(item.get('kind', 'error')),
                md_escape(item.get('reason', ''))))
        lines.append('')
    if report['warnings']:
        lines.extend(['### Warnings', ''])
        for item in report['warnings']:
            lines.append('- **%s**: %s' % (
                md_escape(item.get('kind', 'warning')),
                md_escape(item.get('reason', ''))))
        lines.append('')
    if not report['errors'] and not report['warnings']:
        lines.append('Manifest signature and trusted key check passed cleanly.')
    return '\n'.join(lines)


def annotations(report):
    commands = []
    for item in report['errors']:
        commands.append('::error title=%s::%s' % (
            escape_title('Package signature: %s' %
                         item.get('kind', 'error')),
            escape_command(item.get('reason', 'package signature failed'))))
    for item in report['warnings']:
        commands.append('::warning title=%s::%s' % (
            escape_title('Package signature: %s' %
                         item.get('kind', 'warning')),
            escape_command(item.get('reason', 'package signature warning'))))
    return commands


def main(argv):
    package_path = Path('chain-reports.zip')
    report_path = Path('chain-package-signature-ci.json')
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--report', '--output') and index + 1 < len(argv):
            report_path = Path(argv[index + 1])
            index += 2
        else:
            package_path = Path(arg)
            index += 1
    if not package_path.exists():
        report_path.write_text(json.dumps(dict(
            format=REPORT_FORMAT,
            package=str(package_path),
            valid=False,
            package_valid=False,
            signature=dict(present=False, status='missing', valid=False,
                           algorithm=None, key_id=None,
                           declared_key_id=None, key_file=None,
                           reason='package not found'),
            key_source=os.environ.get('JR_PACKAGE_KEY_SOURCE'),
            key_id=None, key_name=None,
            trust=dict(status=None, trusted=None, name=None, store=None,
                       evidence=None),
            unknown_keys=[],
            warnings=[],
            errors=[dict(kind='package',
                         reason='package not found: %s' % package_path)],
            physical=False), indent=2))
        print('FAIL package signature: package not found: %s' %
              package_path, file=sys.stderr)
        return 1
    verification = chain_package.verify_package(package_path)
    report = build_report(package_path, verification)
    report_path.write_text(json.dumps(report, indent=2))
    for command in annotations(report):
        print(command)
    markdown = build_summary(report)
    print(markdown)
    step_summary = os.environ.get('GITHUB_STEP_SUMMARY')
    if step_summary:
        try:
            with open(step_summary, 'a', encoding='utf-8') as handle:
                handle.write(markdown + '\n')
        except OSError as error:
            print('::warning title=Package signature::cannot write step '
                  'summary: %s' % escape_command(error))
    print('%s package signature: status=%s key=%s trust=%s unknown_keys=%d '
          'report=%s' % (
              'PASS' if report['valid'] else 'FAIL',
              report['signature']['status'],
              report['key_id'] or '-',
              report['trust']['status'] or '-',
              len(report['unknown_keys']), report_path))
    return 0 if report['valid'] else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

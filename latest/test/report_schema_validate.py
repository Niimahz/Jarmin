"""Validate the structure of chain JSON reports against the schemas
registered in report_version.

Missing fields, field type mismatches and unexpected fields are recorded with
the file name and reason in a JSON report. Package ZIP inputs are validated
through their manifest.json without extracting the archive."""
import json
import sys
import zipfile
from pathlib import Path
import report_version

REPORT_FORMAT = 'chain-report-schema-validation-v1'
DEFAULT_OUTPUT = Path('report-schema-check.json')
DISCOVER_PATTERNS = (
    '*-validation.json',
    '*-divergence.json',
    '*-coverage.json',
    'chain-timings.json',
    'budget-config-test.json',
    'chain-package-trend.json',
    'manifest.json',
)
OPTIONAL_FIELDS = {
    'package-manifest': set(['signature']),
}
FIELD_TYPES = {
    'coverage': {
        'sources': list, 'matrix': list, 'coverage': dict,
        'uncovered': list, 'summary': dict, 'physical': bool,
    },
    'divergence': {
        'timeline': (str, type(None)), 'status': str,
        'diverged': bool, 'first_divergence': (dict, type(None)),
        'checks': dict, 'final': dict, 'events': dict,
        'matched_events': int, 'ci': dict, 'physical': bool,
    },
    'validation': {
        'file': (str, type(None)), 'valid': bool,
        'version': (int, type(None)), 'header_line': (int, type(None)),
        'lines': int, 'commands': int, 'error_count': int,
        'errors': list, 'physical': bool,
    },
    'validation-suite': {
        'valid_timelines': list, 'invalid_cases': list,
        'summary': dict, 'physical': bool,
    },
    'timings': {
        'format': str, 'stages': list, 'total_seconds': (int, float),
        'total_ms': int, 'budget_file': dict,
        'budget_exceeded_count': int, 'budget_warnings': list,
        'physical': bool,
    },
    'package-manifest': {
        'format': str, 'files': list, 'summary': dict,
        'tool_version': int, 'scripts': dict, 'schemas': dict,
        'script_set_sha256': str, 'schema_set_sha256': str,
        'signature': dict, 'physical': bool,
    },
    'package-trend': {
        'format': str, 'reports': list, 'packages': list, 'steps': list,
        'trend': dict, 'warnings': list, 'valid': bool,
        'compatible': bool, 'physical': bool,
    },
    'budget-config-test': {
        'format': str, 'cases': list, 'summary': dict, 'physical': bool,
    },
}


def matches_type(value, expected):
    specs = expected if isinstance(expected, tuple) else (expected,)
    for spec in specs:
        if spec is bool:
            if isinstance(value, bool):
                return True
        elif spec is int:
            if isinstance(value, int) and not isinstance(value, bool):
                return True
        elif spec is type(None):
            if value is None:
                return True
        elif isinstance(value, spec) and not isinstance(value, bool):
            return True
    return False


def type_name(expected):
    specs = expected if isinstance(expected, tuple) else (expected,)
    return '|'.join(getattr(spec, '__name__', str(spec)) for spec in specs)


def classify(report, name):
    if not isinstance(report, dict):
        return None
    fmt = report.get('format')
    if fmt == 'chain-budget-config-test-v1':
        return 'budget-config-test'
    if fmt == 'chain-package-trend-v1':
        return 'package-trend'
    if fmt == 'chain-report-package-v1':
        return 'package-manifest'
    if fmt == 'chain-stage-timings-v1':
        return 'timings'
    if fmt == 'chain-report-schema-validation-v1':
        return 'report-schema-check'
    if 'valid_timelines' in report or 'invalid_cases' in report:
        return 'validation-suite'
    if 'first_divergence' in report or 'diverged' in report:
        return 'divergence'
    if 'coverage' in report and 'matrix' in report:
        return 'coverage'
    if ('uncovered' in report and 'summary' in report and
            'sources' in report):
        return 'coverage'
    if isinstance(report.get('files'), list) and 'scripts' in report and \
            'schemas' in report:
        return 'package-manifest'
    if isinstance(report.get('stages'), list) and 'total_seconds' in report:
        return 'timings'
    if isinstance(report.get('cases'), list) and 'summary' in report:
        return 'budget-config-test'
    if ('reports' in report and 'packages' in report and
            'steps' in report):
        return 'package-trend'
    if 'valid' in report and 'error_count' in report and \
            'errors' in report:
        return 'validation'
    if name.endswith('-coverage.json'):
        return 'coverage'
    if name.endswith('-divergence.json'):
        return 'divergence'
    if name.endswith('-validation.json'):
        return 'validation'
    return None


def validate_report(report, schema_name):
    schema = report_version.REPORT_SCHEMAS.get(schema_name)
    schema_meta = report_version.current_schemas().get(schema_name) or {}
    entry = dict(
        schema=schema_name,
        schema_version=(schema or {}).get('version'),
        schema_sha256=schema_meta.get('sha256'),
        valid=False,
        missing_fields=[],
        unexpected_fields=[],
        type_mismatches=[],
        errors=[],
        warnings=[])
    if not isinstance(schema, dict):
        entry['errors'].append(dict(
            kind='schema',
            reason='schema is not registered in report_version'))
        return entry
    if not isinstance(report, dict):
        entry['errors'].append(dict(
            kind='structure', reason='report is not a JSON object'))
        return entry
    fields = schema.get('fields')
    if not isinstance(fields, list):
        entry['errors'].append(dict(
            kind='schema', reason='schema has no fields list'))
        return entry
    optional = OPTIONAL_FIELDS.get(schema_name, set())
    missing = [field for field in fields
               if field not in report and field not in optional]
    unexpected = sorted(set(report) - set(fields))
    for field in missing:
        entry['missing_fields'].append(field)
        entry['errors'].append(dict(
            kind='missing-field', field=field,
            reason='required field is missing from the report'))
    for field in unexpected:
        entry['unexpected_fields'].append(field)
        entry['warnings'].append(dict(
            kind='unexpected-field', field=field,
            reason='field is not in the registered schema'))
    types = FIELD_TYPES.get(schema_name, {})
    for field in sorted(types):
        if field not in report:
            continue
        expected = types[field]
        value = report.get(field)
        if matches_type(value, expected):
            continue
        mismatch = dict(
            field=field, expected=type_name(expected),
            actual=type(value).__name__,
            reason='field type mismatch')
        entry['type_mismatches'].append(mismatch)
        entry['errors'].append(dict(kind='type-mismatch', **mismatch))
    entry['valid'] = not entry['errors']
    return entry


def read_zip_manifest(package_path):
    name = '%s!manifest.json' % package_path
    try:
        with zipfile.ZipFile(package_path, 'r') as archive:
            data = archive.read('manifest.json')
    except (OSError, zipfile.BadZipFile) as error:
        return name, None, 'cannot open package: %s' % error
    except KeyError:
        return name, None, 'manifest.json is missing from package'
    try:
        report = json.loads(data.decode('utf-8'))
    except (UnicodeDecodeError, ValueError) as error:
        return name, None, 'invalid manifest JSON: %s' % error
    return name, report, None


def validate_path(path):
    path = Path(path)
    entries = []
    unmatched = []
    if path.suffix.lower() == '.zip':
        name, report, error = read_zip_manifest(path)
        if error is not None:
            entry = dict(
                file=name, schema='package-manifest',
                schema_version=report_version.REPORT_SCHEMAS.get(
                    'package-manifest', {}).get('version'),
                schema_sha256=(report_version.current_schemas().get(
                    'package-manifest') or {}).get('sha256'),
                valid=False, missing_fields=[], unexpected_fields=[],
                type_mismatches=[],
                errors=[dict(kind='package', reason=error)],
                warnings=[])
            entries.append(entry)
            return entries, unmatched
        entry = validate_report(report, 'package-manifest')
        entry['file'] = name
        entries.append(entry)
        return entries, unmatched
    try:
        report = json.loads(path.read_text())
    except (OSError, ValueError) as error:
        entry = dict(
            file=str(path), schema=None, schema_version=None,
            schema_sha256=None, valid=False, missing_fields=[],
            unexpected_fields=[], type_mismatches=[],
            errors=[dict(kind='read', reason='cannot read report: %s' %
                         error)],
            warnings=[])
        entries.append(entry)
        return entries, unmatched
    schema_name = classify(report, path.name)
    if schema_name is None:
        unmatched.append(str(path))
        return entries, unmatched
    entry = validate_report(report, schema_name)
    entry['file'] = str(path)
    entries.append(entry)
    return entries, unmatched


def discover_inputs():
    paths = []
    seen = set()
    for pattern in DISCOVER_PATTERNS:
        for path in sorted(Path('.').glob(pattern)):
            if path.name == DEFAULT_OUTPUT.name or not path.is_file():
                continue
            if path in seen:
                continue
            seen.add(path)
            paths.append(path)
    return paths


def main(argv):
    output = DEFAULT_OUTPUT
    inputs = []
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--output', '--report') and index + 1 < len(argv):
            output = Path(argv[index + 1])
            index += 2
        elif arg == '--package' and index + 1 < len(argv):
            inputs.append(Path(argv[index + 1]))
            index += 2
        else:
            inputs.append(Path(arg))
            index += 1
    if not inputs:
        inputs = discover_inputs()
    entries = []
    unmatched = []
    for path in inputs:
        file_entries, file_unmatched = validate_path(path)
        entries.extend(file_entries)
        unmatched.extend(file_unmatched)
    errors = []
    warnings = []
    for entry in entries:
        for error in entry['errors']:
            item = dict(error)
            item['file'] = entry['file']
            item['schema'] = entry.get('schema')
            errors.append(item)
        for warning in entry['warnings']:
            item = dict(warning)
            item['file'] = entry['file']
            item['schema'] = entry.get('schema')
            warnings.append(item)
    valid_count = sum(1 for entry in entries if entry.get('valid'))
    report = dict(
        format=REPORT_FORMAT,
        files=entries,
        unmatched=unmatched,
        errors=errors,
        warnings=warnings,
        summary=dict(
            files=len(entries),
            valid=valid_count,
            invalid=len(entries) - valid_count,
            unmatched=len(unmatched),
            all_valid=valid_count == len(entries)),
        physical=False)
    output.write_text(json.dumps(report, indent=2))
    for error in errors:
        print('FAIL schema: %s: %s [%s]' %
              (error.get('file'), error.get('reason'),
               error.get('field', error.get('kind'))), file=sys.stderr)
    print('%s report schema validation: files=%d valid=%d invalid=%d '
          'unmatched=%d output=%s' %
          ('PASS' if report['summary']['all_valid'] else 'FAIL',
           len(entries), valid_count, len(entries) - valid_count,
           len(unmatched), output))
    return 0 if report['summary']['all_valid'] else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

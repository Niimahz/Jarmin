"""Version and schema fingerprints for chain report bundles.

The package manifest records hashes of the chain report scripts and canonical
report schema definitions so opening or comparing an old bundle can warn when
it was produced by incompatible tools or report formats."""
import hashlib
import json
from pathlib import Path

TOOL_NAME = 'jarmin-chain-reports'
TOOL_VERSION = 1
ROOT = Path(__file__).resolve().parent.parent

CHAIN_SCRIPTS = (
    'check.sh',
    'test-host.sh',
    'test/chain_coverage.py',
    'test/coverage_scenario.py',
    'test/chain_html_report.py',
    'test/junit_report.py',
    'test/junit_github_report.py',
    'test/arm_divergence_gate.py',
    'test/reproducer_verify.py',
    'test/chain_package.py',
    'test/package_compare.py',
    'test/package_compare_ci.py',
    'test/package_delta.py',
    'test/package_apply_delta.py',
    'test/package_trend.py',
    'test/package_trend_html.py',
    'test/package_trend_markdown.py',
    'test/package_diff_html.py',
    'test/package_diff_markdown.py',
    'test/package_signature.py',
    'test/package_signature_ci.py',
    'test/pr_comment_ci.py',
    'test/schedule_issue_ci.py',
    'test/run_history.py',
    'test/cpu0_compare_html.py',
    'test/release_publish.py',
    'test/package_trust.py',
    'test/report_version.py',
    'test/report_tool.py',
    'test/report_schema_validate.py',
    'test/html_table_filter.py',
    'test/stage_budgets.py',
    'test/stage_timer.py',
    'test/timeline_validate.py',
    'test/timeline_validation_test.py',
    'test/budget_config_test.py',
    'test/replay_chain_arm.py',
    'test/replay_coverage_cpu0.py',
    'test/replay_all_arm.py',
    'test/divergence_reproducer.py',
    'test/record_chain.c',
    'test/replay_chain.c',
    'test/long_cycle.c',
    'test/bridge407.c',
)

REPORT_SCHEMAS = {
    'coverage': {
        'version': 1,
        'fields': ['sources', 'matrix', 'coverage', 'uncovered',
                   'summary', 'physical'],
    },
    'divergence': {
        'version': 1,
        'fields': ['timeline', 'status', 'diverged', 'first_divergence',
                   'checks', 'final', 'events', 'matched_events', 'ci',
                   'physical'],
    },
    'validation': {
        'version': 1,
        'fields': ['file', 'valid', 'version', 'header_line', 'lines',
                   'commands', 'error_count', 'errors', 'physical'],
    },
    'validation-suite': {
        'version': 1,
        'fields': ['valid_timelines', 'invalid_cases', 'summary',
                   'physical'],
    },
    'timings': {
        'version': 1,
        'fields': ['format', 'stages', 'total_seconds', 'total_ms',
                   'budget_file', 'budget_exceeded_count',
                   'budget_warnings', 'physical'],
    },
    'package-manifest': {
        'version': 1,
        'fields': ['format', 'files', 'summary', 'tool_version',
                   'scripts', 'schemas', 'script_set_sha256',
                   'schema_set_sha256', 'signature', 'physical'],
    },
    'package-trend': {
        'version': 1,
        'fields': ['format', 'reports', 'packages', 'steps', 'trend',
                   'warnings', 'valid', 'compatible', 'physical'],
    },
    'budget-config-test': {
        'version': 1,
        'fields': ['format', 'cases', 'summary', 'physical'],
    },
    'report-schema-check': {
        'version': 1,
        'fields': ['format', 'files', 'unmatched', 'errors', 'warnings',
                   'summary', 'physical'],
    },
    'junit': {
        'version': 1,
        'fields': ['testsuites', 'testsuite', 'testcase', 'failure'],
    },
    'html': {
        'version': 1,
        'fields': ['report', 'sections', 'tables', 'standalone'],
    },
}


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def canonical_hash(value):
    data = json.dumps(value, sort_keys=True,
                      separators=(',', ':')).encode('utf-8')
    return sha256_bytes(data)


def current_scripts():
    result = {}
    for relative in CHAIN_SCRIPTS:
        path = ROOT / relative
        if path.exists():
            result[relative] = sha256_bytes(path.read_bytes())
        else:
            result[relative] = 'missing'
    return result


def current_schemas():
    result = {}
    for name, definition in sorted(REPORT_SCHEMAS.items()):
        result[name] = dict(
            version=definition['version'],
            sha256=canonical_hash(definition))
    return result


def current_metadata():
    scripts = current_scripts()
    schemas = current_schemas()
    return dict(
        tool=dict(name=TOOL_NAME, version=TOOL_VERSION),
        tool_version=TOOL_VERSION,
        scripts=scripts,
        script_set_sha256=canonical_hash(scripts),
        schemas=schemas,
        schema_set_sha256=canonical_hash(schemas))


def compatibility_warnings(manifest):
    warnings = []
    if not isinstance(manifest, dict):
        return [dict(kind='manifest',
                     reason='manifest is not a JSON object')]
    if manifest.get('tool_version') != TOOL_VERSION:
        warnings.append(dict(
            kind='tool-version',
            reason='bundle tool version differs from current tools',
            expected=TOOL_VERSION,
            actual=manifest.get('tool_version')))
    expected_scripts = current_scripts()
    bundle_scripts = manifest.get('scripts')
    if not isinstance(bundle_scripts, dict):
        warnings.append(dict(
            kind='scripts', reason='manifest has no script hashes'))
    else:
        for path in sorted(set(expected_scripts) | set(bundle_scripts)):
            if path not in bundle_scripts:
                warnings.append(dict(
                    kind='script', path=path,
                    reason='script hash missing from manifest',
                    expected=expected_scripts.get(path)))
            elif path not in expected_scripts:
                warnings.append(dict(
                    kind='script', path=path,
                    reason='script is not in the current tool set',
                    actual=bundle_scripts.get(path)))
            elif bundle_scripts.get(path) != expected_scripts.get(path):
                warnings.append(dict(
                    kind='script', path=path,
                    reason='script hash mismatch',
                    expected=expected_scripts.get(path),
                    actual=bundle_scripts.get(path)))
    expected_schemas = current_schemas()
    bundle_schemas = manifest.get('schemas')
    if not isinstance(bundle_schemas, dict):
        warnings.append(dict(
            kind='schemas', reason='manifest has no schema hashes'))
    else:
        for name in sorted(set(expected_schemas) | set(bundle_schemas)):
            expected = expected_schemas.get(name)
            actual = bundle_schemas.get(name)
            if actual is None:
                warnings.append(dict(
                    kind='schema', schema=name,
                    reason='schema hash missing from manifest',
                    expected=expected))
                continue
            if expected is None:
                warnings.append(dict(
                    kind='schema', schema=name,
                    reason='schema is not in the current tool set',
                    actual=actual))
                continue
            if not isinstance(actual, dict):
                warnings.append(dict(
                    kind='schema', schema=name,
                    reason='schema entry is not an object',
                    expected=expected, actual=actual))
            elif (actual.get('version') != expected.get('version') or
                  actual.get('sha256') != expected.get('sha256')):
                warnings.append(dict(
                    kind='schema', schema=name,
                    reason='schema hash or version mismatch',
                    expected=expected, actual=actual))
    return warnings

"""Compare two chain report ZIP packages: validate both, diff their files by
size and SHA-256, and compare coverage, divergence, validation and stage
timing summaries."""
import json
import sys
import zipfile
from pathlib import Path
import chain_package
import package_diff_html
import package_diff_markdown

TIMINGS_NAME = 'chain-timings.json'
SLOWDOWN_PERCENT = 25.0
SLOWDOWN_SECONDS = 0.5


def read_documents(package_path):
    documents = {}
    try:
        with zipfile.ZipFile(package_path, 'r') as archive:
            for name in archive.namelist():
                if not name.endswith('.json') or name == 'manifest.json':
                    continue
                try:
                    documents[name] = json.loads(
                        archive.read(name).decode('utf-8'))
                except (KeyError, UnicodeDecodeError, ValueError):
                    continue
    except (OSError, zipfile.BadZipFile):
        return {}
    return documents


def manifest_entries(package_path):
    try:
        with zipfile.ZipFile(package_path, 'r') as archive:
            manifest = json.loads(
                archive.read('manifest.json').decode('utf-8'))
    except (OSError, KeyError, UnicodeDecodeError, ValueError,
            zipfile.BadZipFile):
        return {}
    files = manifest.get('files') if isinstance(manifest, dict) else None
    if not isinstance(files, list):
        return {}
    result = {}
    for item in files:
        if not isinstance(item, dict):
            continue
        path = item.get('path')
        if isinstance(path, str) and path:
            result[path] = dict(size=item.get('size'),
                                sha256=item.get('sha256'))
    return result


def classify_document(name, report):
    basename = Path(name).name
    if (basename.endswith('-coverage.json') or
            basename == 'coverage.json'):
        return 'coverage'
    if (basename.endswith('-divergence.json') or
            basename == 'divergence.json'):
        return 'divergence'
    if (basename.endswith('-validation.json') or
            basename == 'validation.json'):
        return 'validation'
    if isinstance(report, dict):
        if 'first_divergence' in report or 'diverged' in report:
            return 'divergence'
        if 'valid' in report or 'valid_timelines' in report:
            return 'validation'
        if 'coverage' in report and 'matrix' in report:
            return 'coverage'
        if 'uncovered' in report and 'summary' in report:
            return 'coverage'
    return None


def coverage_summary(report):
    summary = report.get('summary', {})
    return dict(
        full_coverage=summary.get('full_coverage'),
        covered_checks=summary.get('covered_checks'),
        required_checks=summary.get('required_checks'),
        uncovered_checks=summary.get('uncovered_checks'),
        uncovered=report.get('uncovered', []),
        cells=len(report.get('matrix', [])))


def divergence_summary(report):
    ci = report.get('ci', {})
    return dict(
        status=report.get('status'),
        diverged=report.get('diverged'),
        ci_status=ci.get('status'),
        ci_summary=ci.get('summary'),
        failed_checks=ci.get('failed_checks'),
        first_divergence=report.get('first_divergence'),
        events=report.get('events'),
        matched_events=report.get('matched_events'))


def validation_summary(report):
    if 'valid_timelines' in report or 'invalid_cases' in report:
        timelines = report.get('valid_timelines', [])
        invalid_cases = report.get('invalid_cases', [])
        summary = report.get('summary', {})
        return dict(
            valid=all(item.get('valid') for item in timelines),
            valid_timelines=len(timelines),
            invalid_cases=len(invalid_cases),
            all_invalid_rejected=summary.get('all_invalid_rejected'),
            rejected=summary.get('rejected'))
    errors = report.get('errors', [])
    return dict(
        valid=report.get('valid'),
        version=report.get('version'),
        lines=report.get('lines'),
        commands=report.get('commands'),
        error_count=report.get('error_count', len(errors)),
        errors=errors)


def summary_for(kind, report):
    if kind == 'coverage':
        return coverage_summary(report)
    if kind == 'divergence':
        return divergence_summary(report)
    return validation_summary(report)


def compare_category(documents_a, documents_b, kind):
    paths = sorted(set(documents_a) | set(documents_b))
    result = {}
    for path in paths:
        report_a = documents_a.get(path)
        report_b = documents_b.get(path)
        kind_a = classify_document(path, report_a) if report_a else None
        kind_b = classify_document(path, report_b) if report_b else None
        if kind_a != kind and kind_b != kind:
            continue
        if report_a is not None and kind_a != kind:
            continue
        if report_b is not None and kind_b != kind:
            continue
        first = summary_for(kind, report_a) if report_a is not None else None
        second = summary_for(kind, report_b) if report_b is not None else None
        entry = dict(first=first, second=second, differences={})
        if first is None:
            entry['differences']['presence'] = dict(first='absent',
                                                    second='present')
        elif second is None:
            entry['differences']['presence'] = dict(first='present',
                                                    second='absent')
        else:
            for field in sorted(set(first) | set(second)):
                if first.get(field) != second.get(field):
                    entry['differences'][field] = dict(
                        first=first.get(field), second=second.get(field))
        result[path] = entry
    return result


def compare_files(files_a, files_b):
    added = []
    removed = []
    changed = []
    unchanged = 0
    for path in sorted(set(files_b) - set(files_a)):
        value = files_b[path]
        added.append(dict(path=path, size=value.get('size'),
                          sha256=value.get('sha256')))
    for path in sorted(set(files_a) - set(files_b)):
        value = files_a[path]
        removed.append(dict(path=path, size=value.get('size'),
                            sha256=value.get('sha256')))
    for path in sorted(set(files_a) & set(files_b)):
        first = files_a[path]
        second = files_b[path]
        fields = []
        if first.get('size') != second.get('size'):
            fields.append('size')
        if first.get('sha256') != second.get('sha256'):
            fields.append('sha256')
        if fields:
            changed.append(dict(
                path=path, fields=fields,
                first=dict(size=first.get('size'),
                           sha256=first.get('sha256')),
                second=dict(size=second.get('size'),
                            sha256=second.get('sha256'))))
        else:
            unchanged += 1
    return added, removed, changed, unchanged


def number(value):
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        return float(value)
    return None


def timing_document(documents):
    if TIMINGS_NAME in documents:
        return documents[TIMINGS_NAME]
    for path in sorted(documents):
        if Path(path).name == TIMINGS_NAME:
            return documents[path]
    return None


def timing_stages(document):
    if not isinstance(document, dict):
        return None
    stages = document.get('stages')
    if not isinstance(stages, list):
        return None
    result = {}
    for item in stages:
        if not isinstance(item, dict):
            continue
        name = item.get('name')
        if not isinstance(name, str) or not name:
            continue
        seconds = number(item.get('duration_seconds'))
        budget = number(item.get('budget_seconds'))
        exceeded = item.get('budget_exceeded')
        if not isinstance(exceeded, bool):
            exceeded = (seconds > budget
                        if seconds is not None and budget is not None
                        else None)
        status = item.get('budget_status')
        if status not in ('ok', 'warning'):
            status = ('warning' if exceeded else 'ok'
                      if exceeded is not None else None)
        source = item.get('budget_source')
        if source not in ('file', 'default'):
            source = None
        result[name] = dict(
            seconds=seconds, budget_seconds=budget, exceeded=exceeded,
            budget_status=status, budget_source=source)
    return result


def compare_timings(documents_first, documents_second):
    first_doc = timing_document(documents_first)
    second_doc = timing_document(documents_second)
    first_stages = timing_stages(first_doc)
    second_stages = timing_stages(second_doc)
    result = dict(
        document=TIMINGS_NAME,
        available=bool(first_stages is not None and
                       second_stages is not None),
        first_available=first_stages is not None,
        second_available=second_stages is not None,
        slowdown_percent=SLOWDOWN_PERCENT,
        slowdown_seconds=SLOWDOWN_SECONDS,
        stages=[], slowdowns=[], budget_losses=[], budget_exceeded=[])
    if first_stages is None and second_stages is None:
        return result
    first_map = first_stages or {}
    second_map = second_stages or {}
    for name in sorted(set(first_map) | set(second_map)):
        first = first_map.get(name)
        second = second_map.get(name)
        previous = first.get('seconds') if first else None
        current = second.get('seconds') if second else None
        delta = None
        percent = None
        if previous is not None and current is not None:
            delta = round(current - previous, 3)
            if previous > 0:
                percent = round((current - previous) / previous * 100.0, 1)
            elif current == 0:
                percent = 0.0
        first_budget = first.get('budget_seconds') if first else None
        second_budget = second.get('budget_seconds') if second else None
        first_exceeded = first.get('exceeded') if first else None
        second_exceeded = second.get('exceeded') if second else None
        first_status = first.get('budget_status') if first else None
        second_status = second.get('budget_status') if second else None
        budget_source = (second.get('budget_source') if second
                         else (first.get('budget_source') if first else None))
        presence = ('both' if first is not None and second is not None
                    else 'removed' if first is not None else 'added')
        slowdown = bool(
            presence == 'both' and delta is not None and delta > 0 and
            percent is not None and percent >= SLOWDOWN_PERCENT and
            delta >= SLOWDOWN_SECONDS)
        budget_lost = bool(first_exceeded is False and
                           second_exceeded is True)
        budget_exceeded = bool(second_exceeded is True)
        if budget_lost:
            status = 'budget-lost'
        elif budget_exceeded:
            status = 'budget-exceeded'
        elif slowdown:
            status = 'slowdown'
        elif presence == 'removed':
            status = 'removed'
        elif presence == 'added':
            status = 'added'
        else:
            status = 'ok'
        entry = dict(
            stage=name,
            presence=presence,
            first_seconds=previous, second_seconds=current,
            delta_seconds=delta, percent_change=percent,
            first_budget_seconds=first_budget,
            second_budget_seconds=second_budget,
            first_budget_status=first_status,
            second_budget_status=second_status,
            first_budget_exceeded=first_exceeded,
            second_budget_exceeded=second_exceeded,
            budget_source=budget_source,
            significant_slowdown=slowdown,
            budget_lost=budget_lost,
            budget_exceeded=budget_exceeded,
            status=status)
        result['stages'].append(entry)
        if budget_lost:
            result['budget_losses'].append(entry)
        if budget_exceeded:
            result['budget_exceeded'].append(entry)
        if slowdown:
            result['slowdowns'].append(entry)
    return result


def main(argv):
    key_path = None
    trust_path = None
    positionals = []
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--key', '--key-file', '--sign-key'):
            if index + 1 >= len(argv):
                print('missing key path', file=sys.stderr)
                return 2
            key_path = argv[index + 1]
            index += 2
        elif arg in ('--trust-store', '--trusted-keys', '--trust'):
            if index + 1 >= len(argv):
                print('missing trust store path', file=sys.stderr)
                return 2
            trust_path = argv[index + 1]
            index += 2
        else:
            positionals.append(argv[index])
            index += 1
    if len(positionals) not in (2, 3):
        print('usage: package_compare.py <first.zip> <second.zip> '
              '[--key keyfile] [--trust-store store.json] [output.json]',
              file=sys.stderr)
        return 2
    first_path = Path(positionals[0])
    second_path = Path(positionals[1])
    output_path = (Path(positionals[2]) if len(positionals) == 3
                   else Path('chain-package-diff.json'))
    validation_first = chain_package.verify_package(
        first_path, key_path=key_path, trust_path=trust_path)
    validation_second = chain_package.verify_package(
        second_path, key_path=key_path, trust_path=trust_path)
    both_valid = bool(validation_first.get('valid') and
                      validation_second.get('valid'))
    files_first = manifest_entries(first_path)
    files_second = manifest_entries(second_path)
    added, removed, changed, unchanged = compare_files(
        files_first, files_second)
    documents_first = read_documents(first_path)
    documents_second = read_documents(second_path)
    summary_differences = dict(
        coverage=compare_category(documents_first, documents_second,
                                  'coverage'),
        divergence=compare_category(documents_first, documents_second,
                                    'divergence'),
        validation=compare_category(documents_first, documents_second,
                                    'validation'))
    timing_comparison = compare_timings(
        documents_first, documents_second)
    summary_changed = any(
        bool(entry['differences'])
        for category in summary_differences.values()
        for entry in category.values())
    warnings = []
    for side, validation in (('first', validation_first),
                             ('second', validation_second)):
        for warning in validation.get('warnings', []):
            item = dict(warning)
            item['package'] = side
            warnings.append(item)
    compatible = bool(validation_first.get('compatible') and
                      validation_second.get('compatible'))
    has_file_changes = bool(added or removed or changed)
    report = dict(
        first=dict(package=str(first_path),
                   validation=validation_first,
                   files=len(files_first)),
        second=dict(package=str(second_path),
                    validation=validation_second,
                    files=len(files_second)),
        valid=both_valid,
        compatible=compatible,
        signatures=dict(
            first=validation_first.get('signature'),
            second=validation_second.get('signature')),
        signature_status=dict(
            first=validation_first.get('signature_status'),
            second=validation_second.get('signature_status')),
        trusts=dict(
            first=validation_first.get('trust'),
            second=validation_second.get('trust')),
        key_names=dict(
            first=validation_first.get('key_name'),
            second=validation_second.get('key_name')),
        warnings=warnings,
        added=added,
        removed=removed,
        changed=changed,
        unchanged_files=unchanged,
        summary_differences=summary_differences,
        timing_comparison=timing_comparison,
        has_differences=bool(has_file_changes or summary_changed),
        physical=False)
    output_path.write_text(json.dumps(report, indent=2))
    html_path = output_path.with_suffix('.html')
    html_path.write_text(package_diff_html.build_html(report, output_path))
    markdown_path = output_path.with_suffix('.md')
    markdown_path.write_text(
        package_diff_markdown.build_markdown(report, output_path))
    for warning in warnings:
        print('WARNING package: %s' %
              json.dumps(warning, sort_keys=True), file=sys.stderr)
    print('%s package comparison: added=%d removed=%d changed=%d '
          'summary_changed=%s compatible=%s output=%s' %
          ('PASS' if both_valid else 'FAIL', len(added), len(removed),
           len(changed), summary_changed, compatible, output_path))
    return 0 if both_valid else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

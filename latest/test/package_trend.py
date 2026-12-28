"""Compare chain package comparison reports across a chain of three or more
packages, recording file and summary trends and writing an HTML page."""
import json
import sys
from pathlib import Path
import package_trend_html

TREND_FORMAT = 'chain-package-trend-v1'
CATEGORIES = ('coverage', 'divergence', 'validation')


def load_report(path):
    data = json.loads(Path(path).read_text())
    if not isinstance(data, dict):
        raise ValueError('%s: comparison report is not an object' % path)
    for key in ('first', 'second', 'added', 'removed', 'changed',
                'summary_differences'):
        if key not in data:
            raise ValueError('%s: comparison report missing %s' %
                             (path, key))
    for side in ('first', 'second'):
        entry = data.get(side)
        if (not isinstance(entry, dict) or
                not isinstance(entry.get('package'), str) or
                not entry.get('package')):
            raise ValueError('%s: comparison report has no %s package' %
                             (path, side))
    for key in ('added', 'removed', 'changed'):
        if not isinstance(data.get(key), list):
            raise ValueError('%s: %s is not a list' % (path, key))
    if not isinstance(data.get('summary_differences'), dict):
        raise ValueError('%s: summary_differences is not an object' % path)
    return data


def report_side(report, side, path):
    entry = report.get(side) or {}
    validation = entry.get('validation') or {}
    return dict(
        package=entry.get('package'),
        comparison=str(path),
        files=entry.get('files'),
        valid=bool(validation.get('valid')),
        compatible=validation.get('compatible'),
        package_size=validation.get('package_size'),
        package_sha256=validation.get('package_sha256'))


def file_ref(value):
    if not isinstance(value, dict):
        return dict(size=None, sha256=None)
    return dict(size=value.get('size'), sha256=value.get('sha256'))


def changed_fields(before, after):
    fields = []
    if before.get('size') != after.get('size'):
        fields.append('size')
    if before.get('sha256') != after.get('sha256'):
        fields.append('sha256')
    return fields


def build_step(index, path, report):
    summary_changes = {}
    summary_block = report.get('summary_differences') or {}
    for category in CATEGORIES:
        block = summary_block.get(category)
        if not isinstance(block, dict):
            block = {}
        documents = {}
        for doc_path in sorted(block):
            entry = block[doc_path]
            if not isinstance(entry, dict):
                continue
            differences = entry.get('differences') or {}
            if not isinstance(differences, dict) or not differences:
                continue
            documents[doc_path] = dict(
                fields=sorted(differences),
                first=entry.get('first'),
                second=entry.get('second'),
                differences=differences)
        summary_changes[category] = dict(count=len(documents),
                                         documents=documents)
    return dict(
        index=index,
        comparison=str(path),
        from_package=report['first']['package'],
        to_package=report['second']['package'],
        valid=bool(report.get('valid')),
        compatible=report.get('compatible'),
        added=list(report.get('added') or []),
        removed=list(report.get('removed') or []),
        changed=list(report.get('changed') or []),
        unchanged_files=report.get('unchanged_files', 0),
        has_differences=report.get('has_differences'),
        summary_changes=summary_changes)


def chain_order(steps):
    best = []

    def extend(chain, used):
        nonlocal best
        if len(chain) > len(best):
            best = list(chain)
        current = chain[-1]
        for item in steps:
            if item['index'] in used:
                continue
            if item['from_package'] == current['to_package']:
                used.add(item['index'])
                chain.append(item)
                extend(chain, used)
                chain.pop()
                used.remove(item['index'])

    for candidate in steps:
        extend([candidate], {candidate['index']})
    return best


def apply_step(state, step):
    for item in step['added']:
        path = item.get('path')
        if not isinstance(path, str) or not path:
            continue
        after = file_ref(item)
        previous = state.get(path)
        if previous and previous.get('state') == 'removed':
            before = previous.get('before') or file_ref({})
            if (before.get('size') == after.get('size') and
                    before.get('sha256') == after.get('sha256')):
                state.pop(path, None)
            else:
                state[path] = dict(state='changed', before=before,
                                   after=after)
        else:
            state[path] = dict(state='added', before=None, after=after)
    for item in step['removed']:
        path = item.get('path')
        if not isinstance(path, str) or not path:
            continue
        previous = state.get(path)
        if previous and previous.get('state') == 'added':
            state.pop(path, None)
        elif previous and previous.get('state') == 'changed':
            state[path] = dict(state='removed',
                               before=previous.get('before'), after=None)
        elif previous and previous.get('state') == 'removed':
            state.pop(path, None)
        else:
            state[path] = dict(state='removed', before=file_ref(item),
                               after=None)
    for item in step['changed']:
        path = item.get('path')
        if not isinstance(path, str) or not path:
            continue
        first = file_ref(item.get('first'))
        second = file_ref(item.get('second'))
        previous = state.get(path)
        if previous and previous.get('state') == 'added':
            state[path] = dict(state='added', before=None, after=second)
        elif previous and previous.get('state') == 'changed':
            state[path] = dict(state='changed',
                               before=previous.get('before'), after=second)
        elif previous and previous.get('state') == 'removed':
            state[path] = dict(state='changed',
                               before=previous.get('before'), after=second)
        else:
            state[path] = dict(state='changed', before=first, after=second)
    return state


def cumulative_diff(chain):
    if len(chain) < 2:
        return None
    for previous, current in zip(chain, chain[1:]):
        if previous['to_package'] != current['from_package']:
            return None
    state = {}
    for step in chain:
        apply_step(state, step)
    added = []
    removed = []
    changed = []
    for path in sorted(state):
        entry = state[path]
        if entry['state'] == 'added':
            after = entry.get('after') or {}
            added.append(dict(path=path, size=after.get('size'),
                              sha256=after.get('sha256')))
        elif entry['state'] == 'removed':
            before = entry.get('before') or {}
            removed.append(dict(path=path, size=before.get('size'),
                                sha256=before.get('sha256')))
        else:
            before = entry.get('before') or {}
            after = entry.get('after') or {}
            changed.append(dict(
                path=path, fields=changed_fields(before, after),
                first=before, second=after))
    return dict(
        from_package=chain[0]['from_package'],
        to_package=chain[-1]['to_package'],
        linked=True,
        added=added,
        removed=removed,
        changed=changed)


def cumulative_refs(report):
    refs = dict(added={}, removed={}, changed={})
    for item in report.get('added', []):
        path = item.get('path')
        if isinstance(path, str) and path:
            refs['added'][path] = dict(size=item.get('size'),
                                       sha256=item.get('sha256'))
    for item in report.get('removed', []):
        path = item.get('path')
        if isinstance(path, str) and path:
            refs['removed'][path] = dict(size=item.get('size'),
                                         sha256=item.get('sha256'))
    for item in report.get('changed', []):
        path = item.get('path')
        if isinstance(path, str) and path:
            refs['changed'][path] = file_ref(item.get('second'))
    return refs


def compare_cumulative(cumulative, direct):
    expected = cumulative_refs(cumulative)
    actual = cumulative_refs(direct)
    differences = []
    for category in ('added', 'removed', 'changed'):
        left = expected[category]
        right = actual[category]
        if sorted(left) != sorted(right):
            differences.append(dict(
                category=category,
                expected_paths=sorted(left),
                actual_paths=sorted(right),
                missing=sorted(set(left) - set(right)),
                unexpected=sorted(set(right) - set(left))))
            continue
        for path in sorted(left):
            if left[path] != right[path]:
                differences.append(dict(
                    category=category, path=path,
                    expected=left[path], actual=right[path]))
    return dict(
        comparison=direct['comparison'],
        from_package=direct['from_package'],
        to_package=direct['to_package'],
        matches=not differences,
        differences=differences)


def canonical(value):
    return json.dumps(value, sort_keys=True, separators=(',', ':'))


def collect_observations(step, path, sides, observations, conflicts):
    for category in CATEGORIES:
        documents = step['summary_changes'][category]['documents']
        for doc_path in sorted(documents):
            document = documents[doc_path]
            for side in ('first', 'second'):
                summary = document.get(side)
                if summary is None:
                    continue
                package = sides[side]['package']
                by_package = observations[category].setdefault(doc_path, {})
                if (package in by_package and
                        canonical(by_package[package]) != canonical(summary)):
                    conflicts.append(dict(
                        kind='summary-conflict',
                        comparison=str(path),
                        category=category,
                        document=doc_path,
                        package=package))
                    continue
                by_package[package] = summary


def trend_direction(values):
    if len(values) >= 2 and all(
            isinstance(value, (int, float)) and
            not isinstance(value, bool) for value in values):
        if values[-1] > values[0]:
            return 'increase'
        if values[-1] < values[0]:
            return 'decrease'
        return 'changed'
    return 'changed'


def summary_trend(observations, package_order):
    documents = {}
    for doc_path in sorted(observations):
        by_package = observations[doc_path]
        sequence = []
        for package in package_order:
            summary = by_package.get(package)
            sequence.append(dict(
                package=package,
                present=summary is not None,
                summary=summary))
        keys = set()
        for summary in by_package.values():
            if isinstance(summary, dict):
                keys.update(summary)
        changes = []
        fields = []
        for field in sorted(keys):
            values = []
            present_values = []
            for package in package_order:
                summary = by_package.get(package)
                if isinstance(summary, dict) and field in summary:
                    value = summary.get(field)
                    values.append(dict(package=package, present=True,
                                       value=value))
                    present_values.append(value)
                else:
                    values.append(dict(package=package, present=False,
                                       value=None))
            if len(present_values) >= 2 and any(
                    value != present_values[0]
                    for value in present_values[1:]):
                fields.append(field)
                changes.append(dict(
                    field=field, values=values,
                    direction=trend_direction(present_values)))
        documents[doc_path] = dict(
            packages=sequence,
            changed_fields=fields,
            changes=changes)
    changed_documents = sorted(
        path for path, entry in documents.items()
        if entry['changed_fields'])
    changed_fields = sorted({
        field for entry in documents.values()
        for field in entry['changed_fields']})
    return dict(
        documents=documents,
        changed_documents=changed_documents,
        changed_fields=changed_fields)


def build_trend(report_items):
    reports_out = []
    steps = []
    packages = {}
    observations = dict((category, {}) for category in CATEGORIES)
    input_warnings = []
    conflict_warnings = []
    for index, (path, report) in enumerate(report_items):
        sides = dict(
            first=report_side(report, 'first', path),
            second=report_side(report, 'second', path))
        report_warnings = report.get('warnings') or []
        reports_out.append(dict(
            path=str(path),
            from_package=sides['first']['package'],
            to_package=sides['second']['package'],
            from_side=sides['first'],
            to_side=sides['second'],
            valid=bool(report.get('valid')),
            compatible=report.get('compatible'),
            has_differences=bool(report.get('has_differences')),
            added=len(report.get('added') or []),
            removed=len(report.get('removed') or []),
            changed=len(report.get('changed') or []),
            unchanged_files=report.get('unchanged_files', 0),
            warnings=len(report_warnings)))
        for warning in report_warnings:
            if not isinstance(warning, dict):
                continue
            item = dict(warning)
            item['comparison'] = str(path)
            input_warnings.append(item)
        for side in ('first', 'second'):
            package = sides[side]['package']
            if package not in packages:
                packages[package] = sides[side]
        step = build_step(index, path, report)
        steps.append(step)
        collect_observations(step, path, sides, observations,
                             conflict_warnings)

    chain = chain_order(steps)
    chain_indices = {step['index'] for step in chain}
    ordered_steps = list(chain) + [
        step for step in steps if step['index'] not in chain_indices]
    package_order = []
    if chain:
        package_order.append(chain[0]['from_package'])
        for step in chain:
            if step['to_package'] not in package_order:
                package_order.append(step['to_package'])
    for step in ordered_steps:
        for package in (step['from_package'], step['to_package']):
            if package not in package_order:
                package_order.append(package)

    package_entries = []
    for position, package in enumerate(package_order):
        entry = dict(packages.get(package) or dict(package=package))
        entry['position'] = position
        package_entries.append(entry)

    warnings = []
    if len(package_order) < 3:
        warnings.append(dict(
            kind='package-count',
            reason='expected at least three packages',
            minimum=3, actual=len(package_order),
            packages=package_order))
    if len(chain) < 2:
        warnings.append(dict(
            kind='unlinked-reports',
            reason='comparison reports do not chain into consecutive steps',
            steps=[dict(comparison=step['comparison'],
                        from_package=step['from_package'],
                        to_package=step['to_package'])
                   for step in steps]))
    else:
        chain_packages = {chain[0]['from_package']}
        for step in chain:
            chain_packages.add(step['to_package'])
        missing = [package for package in package_order
                   if package not in chain_packages]
        if missing:
            warnings.append(dict(
                kind='unlinked-packages',
                reason='some packages are not part of the comparison chain',
                packages=missing))
    cumulative = cumulative_diff(chain)
    direct_check = None
    if cumulative is not None:
        chain_start = chain[0]['from_package']
        chain_end = chain[-1]['to_package']
        for step in steps:
            if (step['index'] in chain_indices or
                    step['from_package'] != chain_start or
                    step['to_package'] != chain_end):
                continue
            direct_check = compare_cumulative(cumulative, step)
            if not direct_check['matches']:
                warnings.append(dict(
                    kind='cumulative-mismatch',
                    reason='direct comparison differs from chained '
                           'cumulative changes',
                    comparison=step['comparison'],
                    differences=direct_check['differences']))
            break
    warnings.extend(conflict_warnings)

    trend_steps = chain if len(chain) >= 2 else ordered_steps
    totals = dict(
        added=sum(len(step['added']) for step in trend_steps),
        removed=sum(len(step['removed']) for step in trend_steps),
        changed=sum(len(step['changed']) for step in trend_steps))
    per_step = [
        dict(
            comparison=step['comparison'],
            from_package=step['from_package'],
            to_package=step['to_package'],
            added=len(step['added']),
            removed=len(step['removed']),
            changed=len(step['changed']),
            unchanged_files=step['unchanged_files'])
        for step in trend_steps]
    summary_changed = any(
        step['summary_changes'][category]['count'] > 0
        for step in ordered_steps
        for category in CATEGORIES)
    trend = dict(
        files=dict(
            per_step=per_step,
            totals=totals,
            cumulative=cumulative,
            direct_check=direct_check),
        summary_changed=summary_changed)
    for category in CATEGORIES:
        trend[category] = summary_trend(observations.get(category, {}),
                                        package_order)

    valid = all(report['valid'] for report in reports_out)
    compatible = all(bool(report.get('compatible'))
                     for report in reports_out)
    has_differences = bool(
        any(report['has_differences'] for report in reports_out) or
        summary_changed or
        (cumulative is not None and bool(
            cumulative['added'] or cumulative['removed'] or
            cumulative['changed'])))
    report = dict(
        format=TREND_FORMAT,
        reports=reports_out,
        packages=package_entries,
        steps=ordered_steps,
        trend=trend,
        input_warnings=input_warnings,
        warnings=warnings,
        valid=valid,
        compatible=compatible,
        has_differences=has_differences,
        physical=False)
    return report


def main(argv):
    output_path = Path('chain-package-trend.json')
    positionals = []
    index = 1
    while index < len(argv):
        arg = argv[index]
        if arg in ('--output', '--report', '--trend') and \
                index + 1 < len(argv):
            output_path = Path(argv[index + 1])
            index += 2
        else:
            positionals.append(argv[index])
            index += 1
    if len(positionals) < 3:
        print('usage: package_trend.py <comparison.json> '
              '<comparison.json> <comparison.json> [...] '
              '[--output trend.json]', file=sys.stderr)
        return 2
    report_items = []
    try:
        for value in positionals:
            path = Path(value)
            report_items.append((path, load_report(path)))
    except (OSError, ValueError) as error:
        print('cannot read comparison report: %s' % error, file=sys.stderr)
        return 1
    report = build_trend(report_items)
    output_path.write_text(json.dumps(report, indent=2))
    html_path = output_path.with_suffix('.html')
    html_path.write_text(package_trend_html.build_html(report, output_path))
    for warning in report['warnings']:
        print('WARNING trend: %s' % json.dumps(warning, sort_keys=True),
              file=sys.stderr)
    totals = report['trend']['files']['totals']
    print('%s package trend: reports=%d packages=%d steps=%d added=%d '
          'removed=%d changed=%d summary_changed=%s compatible=%s '
          'output=%s html=%s' %
          ('PASS' if report['valid'] else 'FAIL',
           len(report['reports']), len(report['packages']),
           len(report['trend']['files']['per_step']),
           totals['added'], totals['removed'], totals['changed'],
           report['trend']['summary_changed'], report['compatible'],
           output_path, html_path))
    return 0 if report['valid'] else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

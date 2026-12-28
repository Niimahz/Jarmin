"""Build a short replay timeline up to the first divergence recorded in an
ARM/host divergence report."""
import json
import sys
from pathlib import Path

EVENT_COMMANDS = {
    'button', 'key', 'service', 'auth', 'return',
    'pnd-begin', 'pnd-confirm', 'pnd-forward', 'pnd-done', 'pnd-ack',
    'pnd-take-write', 'pnd-stop', 'fault',
}


def _is_event(line):
    token = line.split()
    if not token or token[0].startswith('#') or token[0] != 'at':
        return False
    return len(token) >= 3 and token[2] in EVENT_COMMANDS


def prefix_timeline(source_lines, target_event=None):
    """Return (lines, included_events, complete) through target_event."""
    selected = []
    included = 0
    complete = target_event is None
    if target_event is None:
        for line in source_lines:
            if line.strip() and not line.lstrip().startswith('#'):
                selected.append(line.rstrip('\r\n'))
                if _is_event(line):
                    included += 1
        complete = True
    else:
        for line in source_lines:
            if not line.strip() or line.lstrip().startswith('#'):
                continue
            selected.append(line.rstrip('\r\n'))
            if _is_event(line):
                included += 1
                if included >= target_event:
                    complete = True
                    break
    label = str(target_event) if target_event is not None else 'end'
    header = ('# Divergence reproducer timeline (timeline v1) '
              'for event %s.' % label)
    return [header] + selected, included, complete


def resolve_timeline(report, report_path=None):
    value = report.get('timeline')
    if not value:
        raise ValueError('divergence report has no timeline path')
    path = Path(value)
    if not path.is_absolute() and not path.exists() and report_path is not None:
        candidate = Path(report_path).parent / path
        if candidate.exists():
            path = candidate
    return path


def output_path_for(report_path):
    stem = Path(report_path).stem
    if stem.endswith('-divergence'):
        stem = stem[:-len('-divergence')]
    return Path(report_path).with_name(stem + '-repro.timeline')


def from_report(report, report_path=None, output_path=None):
    """Generate the shortened timeline described by a divergence report."""
    first = report.get('first_divergence')
    if not report.get('diverged') or not first:
        return dict(
            generated=False,
            reason='no divergence in report',
            report=str(report_path) if report_path is not None else None,
            physical=False)
    source = resolve_timeline(report, report_path)
    if not source.exists():
        raise FileNotFoundError(str(source))
    target_event = first.get('event')
    if target_event is not None:
        target_event = int(target_event)
    if output_path is None:
        if report_path is None:
            raise ValueError('output_path or report_path is required')
        output_path = output_path_for(report_path)
    output_path = Path(output_path)
    lines, included, complete = prefix_timeline(
        source.read_text().splitlines(), target_event)
    output_path.write_text('\n'.join(lines) + '\n')
    return dict(
        generated=True,
        report=str(report_path) if report_path is not None else None,
        source_timeline=str(source),
        output_timeline=str(output_path),
        target_event=target_event,
        included_events=included,
        complete=complete,
        first_divergence=first,
        physical=False)


def main(argv):
    if len(argv) not in (2, 3):
        print('usage: divergence_reproducer.py <divergence.json> '
              '[output.timeline]', file=sys.stderr)
        return 2
    report_path = Path(argv[1])
    report = json.loads(report_path.read_text())
    output = Path(argv[2]) if len(argv) == 3 else None
    info = from_report(report, report_path, output)
    print(json.dumps(info, indent=2))
    return 0 if info.get('generated') else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

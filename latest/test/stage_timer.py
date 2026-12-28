"""Measure and record chain stage wall-clock durations in JSON.

The check script calls `now` before/after each main stage and records the two
monotonic clock readings with `record`. Durations are stored in the
`chain-timings.json` report consumed by JUnit and HTML reports, together with
the stage time budget and whether the stage ran over it.
"""
import json
import sys
import time
from pathlib import Path
import stage_budgets


def load(path):
    if path.exists():
        try:
            data = json.loads(path.read_text())
        except ValueError:
            data = {}
    else:
        data = {}
    if not isinstance(data, dict):
        data = {}
    stages = data.get('stages')
    if not isinstance(stages, list):
        stages = []
    return data, stages


def main(argv):
    if len(argv) >= 2 and argv[1] == 'now':
        print('%.6f' % time.monotonic())
        return 0
    if len(argv) >= 6 and argv[1] == 'record':
        path = Path(argv[2])
        name = argv[3]
        try:
            start = float(argv[4])
            end = float(argv[5])
            exit_code = int(argv[6]) if len(argv) > 6 else 0
        except ValueError as error:
            print('invalid timing values: %s' % error, file=sys.stderr)
            return 2
        duration = max(0.0, end - start)
        data, stages = load(path)
        previous_warnings = (data.get('budget_file') or {}).get('warnings')
        config = stage_budgets.load_config()
        if previous_warnings != config['warnings']:
            for warning in config['warnings']:
                print('WARNING budget file: %s' %
                      json.dumps(warning, sort_keys=True), file=sys.stderr)
        budget = stage_budgets.evaluate(name, duration)
        stage = dict(
            name=name,
            duration_seconds=round(duration, 3),
            duration_ms=int(round(duration * 1000.0)),
            exit_code=exit_code,
            status='pass' if exit_code == 0 else 'fail',
            budget_seconds=budget['budget_seconds'],
            budget_ms=budget['budget_ms'],
            over_budget_seconds=budget['over_budget_seconds'],
            budget_exceeded=budget['budget_exceeded'],
            budget_status=budget['budget_status'],
            budget_source=budget['budget_source'])
        stages = [item for item in stages if item.get('name') != name]
        stages.append(stage)
        total = sum(float(item.get('duration_seconds', 0) or 0)
                    for item in stages)
        budget_warnings = []
        for item in stages:
            info = stage_budgets.stage_budget(item)
            if not info['exceeded']:
                continue
            budget_warnings.append(dict(
                name=info['name'],
                duration_seconds=info['duration_seconds'],
                budget_seconds=info['budget_seconds'],
                over_budget_seconds=info['over_budget_seconds']))
        data = dict(
            format='chain-stage-timings-v1',
            stages=stages,
            total_seconds=round(total, 3),
            total_ms=int(round(total * 1000.0)),
            budget_file=dict(
                path=config['path'],
                from_env=config['from_env'],
                present=config['present'],
                warnings=config['warnings']),
            budget_exceeded_count=len(budget_warnings),
            budget_warnings=budget_warnings,
            physical=False)
        path.write_text(json.dumps(data, indent=2))
        if budget['budget_exceeded']:
            print('WARNING budget: %s took %.3fs (budget %.3fs, over '
                  '%.3fs)' %
                  (name, duration, budget['budget_seconds'],
                   budget['over_budget_seconds']), file=sys.stderr)
        return 0
    print('usage: stage_timer.py now | record <timings.json> <stage> '
          '<start> <end> [exit_code]', file=sys.stderr)
    return 2


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

"""Exercise the stage budget configuration file: valid entries are applied,
invalid entries and unknown stages warn, missing or malformed files fall back
to defaults, and the budget source and warnings are recorded in timings."""
import json
import os
import sys
import tempfile
from contextlib import contextmanager
from pathlib import Path
import stage_budgets
import stage_timer

REPORT_FORMAT = 'chain-budget-config-test-v1'
ENV = stage_budgets.BUDGET_FILE_ENV


@contextmanager
def budget_env(path):
    previous = os.environ.get(ENV)
    os.environ[ENV] = str(path)
    try:
        yield
    finally:
        if previous is None:
            os.environ.pop(ENV, None)
        else:
            os.environ[ENV] = previous


def check(case, label, ok, details=None):
    entry = dict(name=label, ok=bool(ok))
    if details is not None:
        entry['details'] = details
    case['checks'].append(entry)
    if not ok:
        case['errors'].append(label)


def record_stage(timings, name, start, end, exit_code=0):
    return stage_timer.main([
        'stage_timer.py', 'record', str(timings), name,
        str(start), str(end), str(exit_code)])


def case_valid_file(case, tmp):
    path = tmp / 'valid.json'
    path.write_text(json.dumps({
        'stages': {'build': 5, 'test_host': 20}}))
    with budget_env(path):
        config = stage_budgets.load_config()
        check(case, 'valid file detected',
              config['present'] and config['from_env'] and
              config['warnings'] == [], config)
        check(case, 'valid stages parsed',
              config['overrides'] == {'build': 5.0, 'test_host': 20.0},
              config['overrides'])
        build = stage_budgets.budget_info('build')
        check(case, 'build budget applied from file',
              build['seconds'] == 5.0 and build['source'] == 'file',
              build)
        ring = stage_budgets.budget_info('ring')
        check(case, 'unlisted stage keeps default',
              ring['seconds'] == stage_budgets.budget_default('ring') and
              ring['source'] == 'default', ring)
        evaluation = stage_budgets.evaluate('build', 12.0)
        check(case, 'over-budget file stage marked',
              evaluation['budget_exceeded'] and
              evaluation['budget_seconds'] == 5.0 and
              evaluation['budget_source'] == 'file', evaluation)
        timings = tmp / 'timings-valid.json'
        record_stage(timings, 'build', 0, 12)
        record_stage(timings, 'ring', 0, 1)
        data = json.loads(timings.read_text())
        stages = {item['name']: item for item in data.get('stages', [])}
        build_stage = stages.get('build', {})
        ring_stage = stages.get('ring', {})
        check(case, 'recorded build source file',
              build_stage.get('budget_source') == 'file' and
              build_stage.get('budget_exceeded') is True, build_stage)
        check(case, 'recorded ring source default',
              ring_stage.get('budget_source') == 'default' and
              ring_stage.get('budget_exceeded') is False, ring_stage)
        metadata = data.get('budget_file', {})
        check(case, 'budget_file metadata recorded',
              metadata.get('path') == str(path) and
              metadata.get('present') is True and
              metadata.get('warnings') == [], metadata)
        warnings = data.get('budget_warnings', [])
        check(case, 'budget warnings recorded',
              data.get('budget_exceeded_count') == 1 and
              len(warnings) == 1 and warnings[0].get('name') == 'build',
              warnings)


def case_flat_unknown(case, tmp):
    path = tmp / 'flat.json'
    path.write_text(json.dumps({'build': 2.5, 'future_stage': 7}))
    with budget_env(path):
        config = stage_budgets.load_config()
        check(case, 'flat mapping parsed',
              config['overrides'].get('build') == 2.5 and
              config['overrides'].get('future_stage') == 7.0,
              config['overrides'])
        kinds = [(item.get('kind'), item.get('stage'))
                 for item in config['warnings']]
        check(case, 'unknown stage warned',
              ('unknown-stage', 'future_stage') in kinds,
              config['warnings'])
        check(case, 'known stage not warned',
              not any(item.get('stage') == 'build'
                      for item in config['warnings']),
              config['warnings'])
        info = stage_budgets.budget_info('future_stage')
        check(case, 'unknown stage budget applied from file',
              info['seconds'] == 7.0 and info['source'] == 'file', info)
        timings = tmp / 'timings-unknown.json'
        record_stage(timings, 'future_stage', 0, 3)
        data = json.loads(timings.read_text())
        recorded = data.get('budget_file', {}).get('warnings', [])
        check(case, 'unknown stage warning recorded in timings',
              any(item.get('kind') == 'unknown-stage' and
                  item.get('stage') == 'future_stage'
                  for item in recorded), recorded)
        stage = (data.get('stages') or [{}])[0]
        check(case, 'unknown stage source file recorded',
              stage.get('budget_source') == 'file' and
              stage.get('budget_seconds') == 7.0, stage)


def case_invalid_entries(case, tmp):
    path = tmp / 'invalid.json'
    path.write_text(json.dumps({'stages': {
        'build': 0,
        'ring': -5,
        'heap407': 'fast',
        'uart407': True,
        '': 10,
        'capture_events': 15}}))
    with budget_env(path):
        config = stage_budgets.load_config()
        check(case, 'only valid override kept',
              config['overrides'] == {'capture_events': 15.0},
              config['overrides'])
        invalid = [item for item in config['warnings']
                   if item.get('kind') == 'invalid-entry']
        check(case, 'invalid entries warned', len(invalid) == 5,
              config['warnings'])
        check(case, 'invalid entry reasons present',
              all(item.get('reason') for item in invalid), invalid)
        build = stage_budgets.budget_info('build')
        check(case, 'invalid override falls back to default',
              build['source'] == 'default' and
              build['seconds'] == stage_budgets.budget_default('build'),
              build)
        captured = stage_budgets.budget_info('capture_events')
        check(case, 'valid entry beside invalid entries applied',
              captured['source'] == 'file' and
              captured['seconds'] == 15.0, captured)
        timings = tmp / 'timings-invalid.json'
        record_stage(timings, 'build', 0, 10)
        record_stage(timings, 'capture_events', 0, 20)
        data = json.loads(timings.read_text())
        stages = {item['name']: item for item in data.get('stages', [])}
        check(case, 'default source recorded after invalid entry',
              stages.get('build', {}).get('budget_source') == 'default' and
              stages.get('build', {}).get('budget_exceeded') is False,
              stages.get('build'))
        check(case, 'file source recorded for valid entry',
              stages.get('capture_events', {}).get('budget_source') ==
              'file' and
              stages.get('capture_events', {}).get('budget_exceeded') is
              True, stages.get('capture_events'))
        recorded = data.get('budget_file', {}).get('warnings', [])
        check(case, 'invalid entry warnings recorded in timings',
              sum(1 for item in recorded
                  if item.get('kind') == 'invalid-entry') == 5, recorded)


def case_missing_and_malformed(case, tmp):
    missing = tmp / 'missing.json'
    with budget_env(missing):
        config = stage_budgets.load_config()
        check(case, 'missing explicit file warned',
              config['present'] is False and
              any(item.get('kind') == 'budget-file' and
                  'not found' in item.get('reason', '')
                  for item in config['warnings']), config)
        check(case, 'missing file falls back to default',
              stage_budgets.budget_info('build')['source'] == 'default')
        timings = tmp / 'timings-missing.json'
        record_stage(timings, 'build', 0, 1)
        data = json.loads(timings.read_text())
        recorded = data.get('budget_file', {})
        check(case, 'missing file warning recorded in timings',
              recorded.get('present') is False and
              any(item.get('kind') == 'budget-file'
                  for item in recorded.get('warnings', [])), recorded)
        check(case, 'missing file default source recorded',
              (data.get('stages') or [{}])[0].get('budget_source') ==
              'default', data.get('stages'))
    broken = tmp / 'broken.json'
    broken.write_text('{not json')
    with budget_env(broken):
        config = stage_budgets.load_config()
        check(case, 'malformed JSON warned',
              config['present'] is True and
              any(item.get('kind') == 'budget-file' and
                  'cannot read' in item.get('reason', '')
                  for item in config['warnings']), config)
        check(case, 'malformed file overrides empty',
              config['overrides'] == {}, config['overrides'])
    array = tmp / 'array.json'
    array.write_text('[1, 2, 3]')
    with budget_env(array):
        config = stage_budgets.load_config()
        check(case, 'non-object JSON warned',
              any(item.get('kind') == 'budget-file' and
                  'not a JSON object' in item.get('reason', '')
                  for item in config['warnings']), config)
    empty = tmp / 'empty.json'
    empty.write_text('{}')
    with budget_env(empty):
        config = stage_budgets.load_config()
        check(case, 'empty object file valid',
              config['present'] is True and config['warnings'] == [] and
              config['overrides'] == {}, config)


def run_case(name, function, tmp):
    case = dict(name=name, checks=[], errors=[])
    try:
        function(case, tmp)
    except Exception as error:  # keep the report even on unexpected errors
        case['errors'].append('exception: %s' % error)
    ok = not case['errors'] and all(
        item.get('ok') for item in case['checks'])
    case['ok'] = ok
    return case


def main(argv):
    output = Path(argv[1]) if len(argv) > 1 else \
        Path('budget-config-test.json')
    cases = []
    with tempfile.TemporaryDirectory() as directory:
        tmp = Path(directory)
        for name, function in (
                ('valid-stages-file', case_valid_file),
                ('flat-valid-unknown-stage', case_flat_unknown),
                ('invalid-entries', case_invalid_entries),
                ('missing-and-malformed-file', case_missing_and_malformed)):
            cases.append(run_case(name, function, tmp))
    passed = sum(1 for item in cases if item['ok'])
    report = dict(
        format=REPORT_FORMAT,
        cases=cases,
        summary=dict(
            total=len(cases), passed=passed,
            failed=len(cases) - passed,
            all_passed=passed == len(cases)),
        physical=False)
    output.write_text(json.dumps(report, indent=2))
    for item in cases:
        if not item['ok']:
            print('FAIL budget config case: %s: %s' %
                  (item['name'], item['errors']))
    print('%s budget config test: passed=%d failed=%d output=%s' %
          ('PASS' if passed == len(cases) else 'FAIL',
           passed, len(cases) - passed, output))
    return 0 if passed == len(cases) else 1


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))

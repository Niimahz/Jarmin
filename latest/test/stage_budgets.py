"""Time budgets for chain stages and regression tests.

Every stage recorded in chain-timings.json is checked against a budget in
seconds; stages that run longer than their budget are marked as warnings in
the timing JSON, the JUnit XML report and the chain HTML report.

Default budgets can be overridden by a local JSON file, either
`chain-stage-budgets.json` in the working directory or the path named by the
`JR_STAGE_BUDGETS` environment variable. The file maps stage names to positive
budget seconds, either flat or under a `stages` object:

    {"stages": {"build": 240, "test_host": 600}}

Invalid entries and unknown stage names produce warnings, and the source of
each recorded budget (file or default) is written to chain-timings.json."""
import json
import math
import os
from pathlib import Path

BUDGET_FILE_NAME = 'chain-stage-budgets.json'
BUDGET_FILE_ENV = 'JR_STAGE_BUDGETS'
DEFAULT_BUDGET_SECONDS = 60.0
BUILD_BUDGET_SECONDS = 180.0
TEST_HOST_BUDGET_SECONDS = 300.0
ARM_REPLAY_BUDGET_SECONDS = 120.0

STAGE_BUDGETS = {
    'build_radio': BUILD_BUDGET_SECONDS,
    'build_pnd407': BUILD_BUDGET_SECONDS,
    'build': BUILD_BUDGET_SECONDS,
    'build_arm_replay': BUILD_BUDGET_SECONDS,
    'test_host': TEST_HOST_BUDGET_SECONDS,
    'replay_all_arm': ARM_REPLAY_BUDGET_SECONDS,
    'arm_chain_50_00_07': ARM_REPLAY_BUDGET_SECONDS,
    'arm_chain_50_01_01': ARM_REPLAY_BUDGET_SECONDS,
    'arm_chain_50_00_07_candidate': ARM_REPLAY_BUDGET_SECONDS,
    'arm_chain_50_01_01_candidate': ARM_REPLAY_BUDGET_SECONDS,
    'verify_dispatch': DEFAULT_BUDGET_SECONDS,
    'capture_events': DEFAULT_BUDGET_SECONDS,
    'lost_event': DEFAULT_BUDGET_SECONDS,
    'mail407': DEFAULT_BUDGET_SECONDS,
    'mail_wait': DEFAULT_BUDGET_SECONDS,
    'mail_timer': DEFAULT_BUDGET_SECONDS,
    'late_result': DEFAULT_BUDGET_SECONDS,
    'bulk_timeout': DEFAULT_BUDGET_SECONDS,
    'probe_task': DEFAULT_BUDGET_SECONDS,
    'pipe_events': DEFAULT_BUDGET_SECONDS,
    'oem_irq': DEFAULT_BUDGET_SECONDS,
    'ring': DEFAULT_BUDGET_SECONDS,
    'pnd_scif': DEFAULT_BUDGET_SECONDS,
    'pnd_link407': DEFAULT_BUDGET_SECONDS,
    'hub407': DEFAULT_BUDGET_SECONDS,
    'shared407': DEFAULT_BUDGET_SECONDS,
    'register407': DEFAULT_BUDGET_SECONDS,
    'retire407': DEFAULT_BUDGET_SECONDS,
    'producer407': DEFAULT_BUDGET_SECONDS,
    'heap407': DEFAULT_BUDGET_SECONDS,
    'event_rx407': DEFAULT_BUDGET_SECONDS,
    'ack407': DEFAULT_BUDGET_SECONDS,
    'pnd_queue407': DEFAULT_BUDGET_SECONDS,
    'verify_scheduler407': DEFAULT_BUDGET_SECONDS,
    'garmin_rx': DEFAULT_BUDGET_SECONDS,
    'garmin_tx': DEFAULT_BUDGET_SECONDS,
    'state407': DEFAULT_BUDGET_SECONDS,
    'uart407': DEFAULT_BUDGET_SECONDS,
    'start407_real': DEFAULT_BUDGET_SECONDS,
    'start407_faults': DEFAULT_BUDGET_SECONDS,
    'compare_start407': DEFAULT_BUDGET_SECONDS,
    'compare_chain': DEFAULT_BUDGET_SECONDS,
    'line_rate_50_00_07': DEFAULT_BUDGET_SECONDS,
    'line_rate_50_01_01': DEFAULT_BUDGET_SECONDS,
    'link_budget': DEFAULT_BUDGET_SECONDS,
    'recovery_media': DEFAULT_BUDGET_SECONDS,
    'native_pipes': DEFAULT_BUDGET_SECONDS,
    'compare_dispatch': DEFAULT_BUDGET_SECONDS,
    'stock_return': DEFAULT_BUDGET_SECONDS,
    'capture_enum_fallback': DEFAULT_BUDGET_SECONDS,
}


def budget_default(name):
    try:
        return float(STAGE_BUDGETS.get(str(name), DEFAULT_BUDGET_SECONDS))
    except (TypeError, ValueError):
        return DEFAULT_BUDGET_SECONDS


def config_path():
    value = os.environ.get(BUDGET_FILE_ENV)
    if value:
        return Path(value), True
    return Path(BUDGET_FILE_NAME), False


def load_config():
    path, explicit = config_path()
    result = dict(
        path=str(path),
        from_env=explicit,
        present=False,
        overrides={},
        warnings=[])
    if not path.exists():
        if explicit:
            result['warnings'].append(dict(
                kind='budget-file', path=str(path),
                reason='budget file not found'))
        return result
    result['present'] = True
    try:
        data = json.loads(path.read_text())
    except (OSError, ValueError) as error:
        result['warnings'].append(dict(
            kind='budget-file', path=str(path),
            reason='cannot read budget file: %s' % error))
        return result
    if not isinstance(data, dict):
        result['warnings'].append(dict(
            kind='budget-file', path=str(path),
            reason='budget file is not a JSON object'))
        return result
    entries = data
    if isinstance(data.get('stages'), dict):
        entries = data['stages']
    for raw_name in sorted(entries):
        value = entries.get(raw_name)
        name = raw_name.strip() if isinstance(raw_name, str) else ''
        if not name:
            result['warnings'].append(dict(
                kind='invalid-entry', path=str(path), stage=raw_name,
                reason='stage name is empty', value=value))
            continue
        if (isinstance(value, bool) or
                not isinstance(value, (int, float)) or
                not math.isfinite(float(value)) or float(value) <= 0.0):
            result['warnings'].append(dict(
                kind='invalid-entry', path=str(path), stage=name,
                reason='budget must be a positive number of seconds',
                value=value))
            continue
        seconds = float(value)
        result['overrides'][name] = seconds
        if name not in STAGE_BUDGETS:
            result['warnings'].append(dict(
                kind='unknown-stage', path=str(path), stage=name,
                reason='stage is not in the known stage list',
                value=seconds))
    return result


def budget_info(name):
    config = load_config()
    name = str(name)
    if name in config['overrides']:
        return dict(seconds=config['overrides'][name], source='file')
    return dict(seconds=budget_default(name), source='default')


def budget_seconds(name):
    return budget_info(name)['seconds']


def evaluate(name, duration):
    info = budget_info(name)
    budget = info['seconds']
    try:
        seconds = max(0.0, float(duration))
    except (TypeError, ValueError):
        seconds = 0.0
    exceeded = seconds > budget
    over = max(0.0, seconds - budget) if exceeded else 0.0
    return dict(
        budget_seconds=round(budget, 3),
        budget_ms=int(round(budget * 1000.0)),
        over_budget_seconds=round(over, 3),
        budget_exceeded=bool(exceeded),
        budget_status='warning' if exceeded else 'ok',
        budget_source=info['source'])


def stage_budget(item):
    name = str(item.get('name', 'stage'))
    try:
        seconds = max(0.0, float(item.get('duration_seconds', 0) or 0))
    except (TypeError, ValueError):
        seconds = 0.0
    try:
        budget = float(item.get('budget_seconds', budget_seconds(name)))
    except (TypeError, ValueError):
        budget = budget_seconds(name)
    exceeded = item.get('budget_exceeded')
    if not isinstance(exceeded, bool):
        exceeded = seconds > budget
    over = max(0.0, seconds - budget) if exceeded else 0.0
    source = item.get('budget_source')
    if source not in ('file', 'default'):
        source = budget_info(name)['source']
    return dict(
        name=name,
        duration_seconds=round(seconds, 3),
        budget_seconds=round(budget, 3),
        over_budget_seconds=round(over, 3),
        exceeded=bool(exceeded),
        source=source,
        message=('time budget exceeded: %.3fs > %.3fs (over %.3fs)' %
                 (seconds, budget, over) if exceeded else ''))

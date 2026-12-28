"""Run the fixture, recorded and coverage-scenario ARM replay timelines for
both CPU0 releases (or one release selected with --release) and record
results, divergences and cell coverage in one aggregate JSON report."""
import hashlib
import json
import os
import subprocess
import sys
if len(sys.argv) < 3:
    raise SystemExit('usage: replay_all_arm.py <iso> <firmware.zip> '
                     '[output.json] [--release 50.00.07|50.01.01]')
release_filter = None
rest = []
index = 3
while index < len(sys.argv):
    if sys.argv[index] == '--release' and index + 1 < len(sys.argv):
        release_filter = sys.argv[index + 1]
        index += 2
    else:
        rest.append(sys.argv[index])
        index += 1
if len(rest) > 1:
    raise SystemExit('usage: replay_all_arm.py <iso> <firmware.zip> '
                     '[output.json] [--release 50.00.07|50.01.01]')
ALL_RELEASES = ('50.00.07', '50.01.01')
if release_filter is not None and release_filter not in ALL_RELEASES:
    raise SystemExit('unknown CPU0 release: %s' % release_filter)
RELEASES = (release_filter,) if release_filter else ALL_RELEASES
import ring
from pathlib import Path

iso_path = sys.argv[1]
firmware_path = sys.argv[2]
output_path = (Path(rest[0]) if rest
               else Path('chain-arm-aggregate.json'))
CPU0_HASHES = {
    '50.00.07': hashlib.sha256(ring.old).hexdigest(),
    '50.01.01': hashlib.sha256(ring.new).hexdigest(),
}
assert CPU0_HASHES['50.00.07'] != CPU0_HASHES['50.01.01']

SCENARIOS = (
    dict(name='fixture', stem='chain-replay',
         timeline=Path('test/chain-session.timeline'),
         host_report=Path('chain-replay.json')),
    dict(name='recorded', stem='chain-recorded',
         timeline=Path('chain-recorded.timeline'),
         host_report=Path('chain-recorded-replay.json')),
    dict(name='coverage-scenario', stem='coverage-scenario',
         timeline=Path('coverage-scenario.timeline'),
         host_report=Path('coverage-scenario-replay.json')),
)


def comparison_path_for(stem, release):
    if release == '50.01.01':
        return Path('%s-comparison.json' % stem)
    return Path('%s-%s-comparison.json' % (stem, release))


def divergence_path_for(comparison_path):
    stem = comparison_path.stem
    if stem.endswith('-comparison'):
        stem = stem[:-len('-comparison')]
    return comparison_path.with_name(stem + '-divergence.json')


def cell_label(state, capacity):
    return '%s/%d' % (state, capacity)


def cell_observation(rows, state, capacity):
    for row in rows:
        if (row.get('pnd_state') == state and
                int(row.get('capacity', 0) or 0) == capacity):
            return dict(event=row.get('event'),time_ms=row.get('time_ms'),
                        action=row.get('action'))
    return None


def observed_cells(rows):
    cells = set()
    for row in rows:
        if row.get('pnd_state') is not None:
            cells.add((row.get('pnd_state'),
                       int(row.get('capacity', 0) or 0)))
    return sorted(cell_label(state, capacity)
                  for state, capacity in cells)


target_cells = [('PHONE_OUT', 5), ('CLOSED', 0)]
scenario_meta_path = Path('coverage-scenario.json')
if scenario_meta_path.exists():
    try:
        scenario_meta = json.loads(scenario_meta_path.read_text())
    except ValueError:
        scenario_meta = {}
    for item in scenario_meta.get('selected_cells', []):
        cell = (item.get('state'), int(item.get('capacity', 0) or 0))
        if cell not in target_cells:
            target_cells.append(cell)

runs = []
for scenario in SCENARIOS:
    timeline = scenario['timeline']
    host_report = scenario['host_report']
    host_rows = []
    if host_report.exists():
        try:
            host_rows = json.loads(host_report.read_text()).get('timeline', [])
        except ValueError:
            host_rows = []
    for release in RELEASES:
        comparison_path = comparison_path_for(scenario['stem'], release)
        divergence_path = divergence_path_for(comparison_path)
        for stale in (comparison_path, divergence_path):
            if stale.exists():
                stale.unlink()
        env = dict(os.environ)
        env['JR_CPU0'] = release
        cmd = [sys.executable, '-B', 'test/replay_chain_arm.py', iso_path,
               firmware_path, str(timeline), str(host_report),
               str(comparison_path)]
        proc = subprocess.run(cmd, env=env, stdout=subprocess.PIPE,
                              stderr=subprocess.PIPE,
                              universal_newlines=True)
        comparison = None
        if comparison_path.exists():
            try:
                comparison = json.loads(comparison_path.read_text())
            except ValueError:
                comparison = None
        divergence = None
        if divergence_path.exists():
            try:
                divergence = json.loads(divergence_path.read_text())
            except ValueError:
                divergence = None
        arm_rows = ((comparison or {}).get('arm', {}).get('timeline') or [])
        all_match = bool(proc.returncode == 0 and comparison and
                         comparison.get('comparison', {}).get('all_match'))
        first_divergence = (divergence or {}).get('first_divergence')
        if first_divergence is None and comparison is not None:
            first_divergence = comparison.get('comparison', {}).get(
                'first_difference')
        required = target_cells if scenario['name'] == 'coverage-scenario' else []
        cell_results = {}
        for state, capacity in required:
            label = cell_label(state, capacity)
            host_obs = cell_observation(host_rows, state, capacity)
            arm_obs = cell_observation(arm_rows, state, capacity)
            cell_results[label] = dict(
                covered_in_host=host_obs is not None,
                covered_in_arm=arm_obs is not None,
                matched=bool(
                    host_obs is not None and arm_obs is not None and
                    host_obs.get('event') == arm_obs.get('event') and
                    host_obs.get('action') == arm_obs.get('action')),
                host_event=host_obs.get('event') if host_obs else None,
                arm_event=arm_obs.get('event') if arm_obs else None,
                host_action=host_obs.get('action') if host_obs else None,
                arm_action=arm_obs.get('action') if arm_obs else None)
        cells_verified = (all(item['matched']
                              for item in cell_results.values())
                          if required else True)
        run_status = 'pass' if all_match and cells_verified else 'fail'
        runs.append(dict(
            scenario=scenario['name'],
            release=release,
            cpu0_sha256=CPU0_HASHES[release],
            timeline=str(timeline),
            host_report=str(host_report),
            comparison_report=str(comparison_path),
            divergence_report=str(divergence_path),
            result=dict(
                status=run_status,
                returncode=proc.returncode,
                all_match=all_match,
                events=dict(arm=len(arm_rows),host=len(host_rows)),
                checks=dict(
                    arm=(comparison or {}).get('arm', {}).get('checks'),
                    host=(comparison or {}).get('host', {}).get('checks'))),
            divergence=first_divergence,
            cell_coverage=dict(
                required=[cell_label(state, capacity)
                          for state, capacity in required],
                cells=cell_results,
                observed_pnd_cells=dict(
                    arm=observed_cells(arm_rows),
                    host=observed_cells(host_rows))),
            cells_verified=cells_verified,
            stdout=proc.stdout.strip() if proc.returncode == 0 else '',
            stderr=proc.stderr.strip()[-4000:] if proc.returncode else ''))

coverage_runs = [item for item in runs
                 if item['scenario'] == 'coverage-scenario']
coverage_verified = bool(coverage_runs) and all(
    item['cells_verified'] for item in coverage_runs)
all_passed = all(item['result']['status'] == 'pass' for item in runs)
diverged = sum(1 for item in runs if item['divergence'] is not None)
scenario_results = {}
for item in runs:
    scenario_results.setdefault(item['scenario'], {})[item['release']] = \
        item['result']['status']
report = dict(
    releases=list(RELEASES),
    cpu0_sha256=CPU0_HASHES,
    scenarios=[scenario['name'] for scenario in SCENARIOS],
    runs=runs,
    summary=dict(
        total_runs=len(runs),
        passed_runs=sum(1 for item in runs
                        if item['result']['status'] == 'pass'),
        failed_runs=sum(1 for item in runs
                        if item['result']['status'] != 'pass'),
        diverged_runs=diverged,
        all_passed=all_passed,
        coverage_cells_verified=coverage_verified,
        required_coverage_cells=[cell_label(state, capacity)
                                 for state, capacity in target_cells],
        scenario_results=scenario_results),
    physical=False)
output_path.write_text(json.dumps(report, indent=2))
assert all_passed and coverage_verified, (all_passed, coverage_verified)
print('PASS all ARM replay scenarios for CPU0 %s:' %
      ' and '.join(RELEASES),
      'runs=%d output=%s' % (len(runs), output_path))

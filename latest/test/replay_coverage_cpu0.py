"""Run coverage-scenario.timeline on ARM for both CPU0 releases (50.00.07 and
50.01.01), compare each run with the host replay, and record the results and
covered PND cells for both releases in one JSON report."""
import hashlib
import json
import os
import subprocess
import sys
if len(sys.argv) not in (3, 6):
    raise SystemExit('usage: replay_coverage_cpu0.py <iso> <firmware.zip> '
                     '[timeline host-report output.json]')
import ring
from pathlib import Path

iso_path = sys.argv[1]
firmware_path = sys.argv[2]
timeline_path = (Path(sys.argv[3]) if len(sys.argv) == 6
                 else Path('coverage-scenario.timeline'))
host_report_path = (Path(sys.argv[4]) if len(sys.argv) == 6
                    else Path('coverage-scenario-replay.json'))
output_path = (Path(sys.argv[5]) if len(sys.argv) == 6
               else Path('coverage-scenario-cpu0-comparison.json'))

RELEASES = ('50.00.07', '50.01.01')
CPU0_HASHES = {
    '50.00.07': hashlib.sha256(ring.old).hexdigest(),
    '50.01.01': hashlib.sha256(ring.new).hexdigest(),
}
assert CPU0_HASHES['50.00.07'] != CPU0_HASHES['50.01.01']

host = json.loads(host_report_path.read_text())
host_rows = host.get('timeline', [])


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


def comparison_path_for(release):
    if release == '50.01.01':
        return Path('coverage-scenario-comparison.json')
    return Path('coverage-scenario-%s-comparison.json' % release)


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

releases = {}
for release in RELEASES:
    comparison_path = comparison_path_for(release)
    divergence_path = comparison_path.with_name(
        comparison_path.stem[:-len('-comparison')] + '-divergence.json')
    env = dict(os.environ)
    env['JR_CPU0'] = release
    cmd = [sys.executable, '-B', 'test/replay_chain_arm.py', iso_path,
           firmware_path, str(timeline_path), str(host_report_path),
           str(comparison_path)]
    result = subprocess.run(cmd, env=env, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, universal_newlines=True)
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
    all_match = bool(result.returncode == 0 and comparison and
                     comparison.get('comparison', {}).get('all_match'))
    first_divergence = (divergence or {}).get('first_divergence')
    if first_divergence is None and comparison is not None:
        first_divergence = comparison.get('comparison', {}).get(
            'first_difference')
    cell_results = {}
    for state, capacity in target_cells:
        label = cell_label(state, capacity)
        host_obs = cell_observation(host_rows, state, capacity)
        arm_obs = cell_observation(arm_rows, state, capacity)
        cell_results[label] = dict(
            covered_in_host=host_obs is not None,
            covered_in_arm=arm_obs is not None,
            matched=bool(host_obs is not None and arm_obs is not None and
                         host_obs.get('event') == arm_obs.get('event') and
                         host_obs.get('action') == arm_obs.get('action')),
            host_event=host_obs.get('event') if host_obs else None,
            arm_event=arm_obs.get('event') if arm_obs else None,
            host_action=host_obs.get('action') if host_obs else None,
            arm_action=arm_obs.get('action') if arm_obs else None)
    cells_verified = all(item['matched'] for item in cell_results.values())
    releases[release] = dict(
        release=release,
        cpu0_sha256=CPU0_HASHES[release],
        comparison_report=str(comparison_path),
        divergence_report=str(divergence_path),
        status='pass' if all_match and cells_verified else 'fail',
        returncode=result.returncode,
        all_match=all_match,
        first_divergence=first_divergence,
        events=dict(
            arm=len(arm_rows),
            host=len(host_rows)),
        checks=dict(
            arm=(comparison or {}).get('arm', {}).get('checks'),
            host=(comparison or {}).get('host', {}).get('checks')),
        coverage_cells=cell_results,
        cells_verified=cells_verified,
        observed_pnd_cells=dict(
            arm=observed_cells(arm_rows),
            host=observed_cells(host_rows)),
        stdout=result.stdout.strip() if result.returncode == 0 else '',
        stderr=result.stderr.strip()[-4000:] if result.returncode else '',
    )

all_passed = all(item['status'] == 'pass' for item in releases.values())
cells_verified = all(item['cells_verified'] for item in releases.values())
report = dict(
    timeline=str(timeline_path),
    host_report=str(host_report_path),
    releases=releases,
    summary=dict(
        releases=list(RELEASES),
        cpu0_releases_distinct=True,
        all_passed=all_passed,
        cells_verified_for_all_releases=cells_verified,
        required_cells=[cell_label(state, capacity)
                        for state, capacity in target_cells]),
    physical=False)
output_path.write_text(json.dumps(report, indent=2))
assert all_passed and cells_verified, (all_passed, cells_verified)
print('PASS coverage scenario on ARM for CPU0 50.00.07 and 50.01.01:',
      'cells verified:', report['summary']['required_cells'])

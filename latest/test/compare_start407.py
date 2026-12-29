"""Compare ARM startup harness results for CPU0 releases 50.00.07 and 50.01.01."""
import hashlib, json, os
from pathlib import Path
import ring
from start407_real import run_startup

if not __debug__:
    raise RuntimeError('assertions required')

releases = ('50.00.07', '50.01.01')
cpu0 = {'50.00.07': hashlib.sha256(ring.old).hexdigest(),
        '50.01.01': hashlib.sha256(ring.new).hexdigest()}
assert cpu0['50.00.07'] != cpu0['50.01.01']

runs = {}
for release in releases:
    os.environ['JR_CPU0'] = release
    r = run_startup(release)
    assert r['result'] == 0, (release, r['result'])
    assert r['jr_front_open'] == 0, (release, r['jr_front_open'])
    runs[release] = r

sides = {}
for release in releases:
    r = runs[release]
    sides[release] = dict(
        cpu0_sha256=cpu0[release],
        addresses=r['addresses'],
        heap=dict(address=r['heap'], size=r['heap_size']),
        startup_stages=r['trace'],
        jr_front_open=r['jr_front_open'],
        jr_start407=r['result'],
        garmin_sha256=r['stock_sha256'])

fields = ('addresses', 'heap', 'startup_stages', 'jr_front_open', 'jr_start407')
differences = {}
for field in fields:
    a = sides['50.00.07'][field]
    b = sides['50.01.01'][field]
    if a != b:
        differences[field] = {'50.00.07': a, '50.01.01': b}

report = dict(
    releases=sides,
    cpu0_releases_distinct=True,
    same_garmin_firmware=(sides['50.00.07']['garmin_sha256'] ==
                          sides['50.01.01']['garmin_sha256']),
    comparison=dict(
        addresses_equal=('addresses' not in differences),
        heap_equal=('heap' not in differences),
        startup_stages_equal=('startup_stages' not in differences),
        jr_front_open_equal=('jr_front_open' not in differences),
        differences=differences),
    physical=False)
Path('start407-comparison.json').write_text(json.dumps(report, indent=2))
import cpu0_compare_html
Path('start407-comparison.html').write_text(
    cpu0_compare_html.build_html(report, Path('start407-comparison.json')))
print('PASS jr_start407 startup compared for CPU0 50.00.07 and 50.01.01,',
      'differences:', sorted(differences))
print('PASS CPU0 comparison HTML: start407-comparison.html')

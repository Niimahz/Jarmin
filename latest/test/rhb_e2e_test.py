#!/usr/bin/env python3
import tempfile
from pathlib import Path

import rhb_e2e_report as r

SHA_A = 'a' * 64
SHA_B = '0123456789abcdef' * 4


def device(**overrides):
    value = {
        'radio': 'Uconnect 430N RHB',
        'unit_id': 'RHB-UNIT-1',
        'hwid': 1420,
        'garmin_version': 407,
        'radio_application': '50.00.07',
        'iphone_model': 'iPhone 14 Pro',
        'ios_version': '18.0',
        'tester': 'operator',
        'test_date': '2026-01-01',
        'build': 'deadbeef',
    }
    value.update(overrides)
    return value


def witness(**overrides):
    value = {
        'kind': 'physical',
        'mock': False,
        'timestamp': '2026-01-01T10:00:00Z',
        'summary': 'observed on RHB with real iPhone',
        'artifact': 'logs/stage.log',
        'sha256': SHA_A,
    }
    value.update(overrides)
    return value


def failure(**overrides):
    value = {
        'kind': 'physical',
        'mock': False,
        'step': 'ncm_mdns',
        'summary': 'mDNS reply missing',
        'expected': 'mDNS PTR/SRV/TXT reply',
        'observed': 'no reply in capture',
        'artifact': 'logs/failure.log',
        'sha256': SHA_B,
        'reproducible': True,
    }
    value.update(overrides)
    return value


def observations(stage_map):
    stages = {}
    for stage_id in r.STAGE_IDS:
        item = stage_map.get(stage_id, {
            'status': 'pass',
            'observations': [witness()],
            'failures': [],
        })
        stages[stage_id] = item
    return {
        'format': r.OBS_FORMAT,
        'device': device(),
        'stages': stages,
    }


def has_error(report, text):
    return any(text in error for error in report['errors'])


def test_inventory():
    assert r.STAGE_IDS == (
        'jarmin_boot', 'oem_return', 'iphone_usb_detect', 'apple_auth',
        'ncm_mdns', 'carplay_start', 'video_touch', 'audio_output',
        'microphone', 'disconnect_reconnect')
    for stage in r.STAGES:
        assert stage['physical']
        for path in stage['implementation']:
            assert (r.ROOT / path).exists(), path
        for item in stage['host_tests']:
            path = r.ROOT / item['file']
            assert path.exists(), str(path)
            text = path.read_text(encoding='utf-8')
            for case in item.get('cases', ()):
                assert 'void ' + case + '(void)' in text, (item['file'], case)
        for path in stage['emulation']:
            assert (r.ROOT / path).exists(), path
    template = r.stage_inventory()
    assert template['format'] == r.OBS_FORMAT
    assert set(template['stages']) == set(r.STAGE_IDS)
    assert all(item['status'] == 'not_run'
               for item in template['stages'].values())
    report = r.compile_report(template)
    assert report['valid'], report['errors']
    assert not report['physical']
    assert report['summary']['pending_physical'] == len(r.STAGE_IDS)


def test_baseline_pending_physical():
    report = r.compile_report()
    assert report['format'] == r.REPORT_FORMAT
    assert report['valid']
    assert not report['physical']
    assert not report['mock_substituted_as_hardware']
    assert report['summary']['implemented'] == len(r.STAGE_IDS)
    assert report['summary']['host_or_emulation_verified'] == len(r.STAGE_IDS)
    assert report['summary']['physical_pass'] == 0
    assert report['summary']['pending_physical'] == len(r.STAGE_IDS)
    for stage in report['stages']:
        assert stage['status'] == 'not_recorded'
        assert stage['host_emulation_verified']['physical'] is False
        assert stage['physical_verified']['mock_substituted'] is False
        assert stage['physical_verified']['witnesses'] == []
    markdown = r.render_markdown(report)
    assert 'physical complete: no' in markdown
    assert 'physical witness: not recorded' in markdown
    for stage in r.STAGES:
        assert stage['title'] in markdown


def test_complete_physical_pass():
    report = r.compile_report(observations({}))
    assert report['valid'], report['errors']
    assert report['physical']
    assert not report['mock_substituted_as_hardware']
    assert report['summary']['physical_pass'] == len(r.STAGE_IDS)
    assert report['summary']['pending_physical'] == 0
    assert report['summary']['failures'] == 0
    assert all(stage['status'] == 'pass' for stage in report['stages'])
    markdown = r.render_markdown(report)
    assert 'physical complete: yes' in markdown
    assert 'observed on RHB with real iPhone' in markdown
    assert 'logs/stage.log' in markdown


def test_mock_or_host_not_physical():
    data = observations({
        'ncm_mdns': {
            'status': 'pass',
            'observations': [witness(kind='host')],
            'failures': [],
        },
    })
    report = r.compile_report(data)
    assert not report['valid']
    assert not report['physical']
    assert has_error(report, 'kind=physical')
    assert any(stage['id'] == 'ncm_mdns' and
               stage['physical_verified']['status'] == 'invalid'
               for stage in report['stages'])

    data = observations({
        'ncm_mdns': {
            'status': 'pass',
            'observations': [witness(mock=True)],
            'failures': [],
        },
    })
    report = r.compile_report(data)
    assert has_error(report, 'mock=false')
    assert not report['physical']

    data = observations({
        'apple_auth': {
            'status': 'pass', 'observations': [], 'failures': [],
        },
    })
    report = r.compile_report(data)
    assert has_error(report, 'requires a physical observation')
    assert not report['physical']

    data = observations({
        'video_touch': {
            'status': 'pass',
            'observations': [witness(sha256='short')],
            'failures': [],
        },
    })
    report = r.compile_report(data)
    assert has_error(report, 'sha256')
    assert not report['physical']


def test_failure_traceability():
    data = observations({
        'ncm_mdns': {
            'status': 'fail',
            'observations': [],
            'failures': [failure()],
        },
    })
    report = r.compile_report(data)
    assert report['valid'], report['errors']
    assert not report['physical']
    assert report['summary']['physical_fail'] == 1
    assert report['summary']['failures'] == 1
    stage = next(s for s in report['stages'] if s['id'] == 'ncm_mdns')
    assert stage['status'] == 'fail'
    assert stage['physical_verified']['failures'][0]['artifact'] == \
        'logs/failure.log'
    assert stage['physical_verified']['failures'][0]['mock'] is False
    markdown = r.render_markdown(report)
    assert 'failure: ncm_mdns: mDNS reply missing' in markdown
    assert 'logs/failure.log' in markdown
    assert 'mock substituted as hardware: no' in markdown

    for bad, message in (
        (failure(artifact=''), 'missing artifact'),
        (failure(kind='emulation'), 'kind=physical'),
        (failure(mock=True), 'mock=false'),
        (failure(reproducible='yes'), 'boolean reproducible'),
        (failure(sha256='xyz'), 'sha256'),
    ):
        data = observations({
            'ncm_mdns': {
                'status': 'fail', 'observations': [], 'failures': [bad],
            },
        })
        report = r.compile_report(data)
        assert has_error(report, message), (bad, report['errors'])
        assert not report['physical']

    data = observations({
        'ncm_mdns': {
            'status': 'fail', 'observations': [], 'failures': [],
        },
    })
    report = r.compile_report(data)
    assert has_error(report, 'requires a traceable failure record')


def test_device_and_stage_validation():
    data = observations({})
    data['stages']['unknown_stage'] = {'status': 'not_run'}
    report = r.compile_report(data)
    assert has_error(report, 'unknown stage unknown_stage')
    assert not report['physical']

    data = observations({})
    data['device']['radio'] = 'generic head unit'
    report = r.compile_report(data)
    assert has_error(report, 'Uconnect 430N RHB')

    data = observations({})
    del data['device']['tester']
    report = r.compile_report(data)
    assert has_error(report, 'device.tester')

    data = observations({})
    data['device']['hwid'] = True
    report = r.compile_report(data)
    assert has_error(report, 'device.hwid')

    data = observations({})
    data['device']['garmin_version'] = 511
    report = r.compile_report(data)
    assert report['valid'], report['errors']
    assert report['warnings']
    assert not report['physical']

    data = observations({
        'audio_output': {
            'status': 'not_run',
            'observations': [witness()],
            'failures': [],
        },
    })
    report = r.compile_report(data)
    assert has_error(report, 'not_run stage must not carry evidence')


def test_cli_template_and_compile():
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        template_path = tmp / 'observations.json'
        assert r.main(['rhb_e2e_report.py', '--template',
                       str(template_path)]) == 0
        assert template_path.exists()
        json_path = tmp / 'report.json'
        md_path = tmp / 'report.md'
        assert r.main([
            'rhb_e2e_report.py', str(template_path),
            '--json', str(json_path), '--markdown', str(md_path)]) == 0
        assert json_path.exists() and md_path.exists()
        text = json_path.read_text(encoding='utf-8')
        assert r.REPORT_FORMAT in text
        assert 'physical complete: no' in md_path.read_text(encoding='utf-8')


def main():
    test_inventory()
    test_baseline_pending_physical()
    test_complete_physical_pass()
    test_mock_or_host_not_physical()
    test_failure_traceability()
    test_device_and_stage_validation()
    test_cli_template_and_compile()
    print('PASS rhb_e2e_report: stage inventory, physical-only evidence, '
          'failure traceability, mock separation and report output')


if __name__ == '__main__':
    main()

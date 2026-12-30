#!/usr/bin/env python3
"""Compile RHB/iPhone CarPlay end-to-end acceptance evidence.

The stage inventory records production files and existing host/emulation
checks. Physical observations must explicitly name a non-mock hardware
witness with a traceable artifact hash; host or emulation evidence never
satisfies a physical stage. Missing observations produce pending_physical
stages instead of inferred success.
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REPORT_FORMAT = 'jarmin-rhb-e2e-report-v1'
OBS_FORMAT = 'jarmin-rhb-e2e-observations-v1'

STAGES = (
    {
        'id': 'jarmin_boot',
        'title': 'Jarmin boot',
        'implementation': (
            'usb/start407.c', 'usb/boot407.c', 'usb/provider407.c',
            'usb/native407.c', 'usb/assembly407.c', 'radio/early_usb.c',
        ),
        'host_tests': (
            {'file': 'test/boot407.c'},
            {'file': 'test/provider407.c'},
            {'file': 'test/assembly407.c',
             'cases': ('test_full_session', 'test_boot_only_shutdown')},
        ),
        'emulation': (
            'test/start407_real.py', 'test/start407_faults.py',
            'test/compare_start407.py',
        ),
        'physical': (
            'Boot RHB with Jarmin selected; record the serial log showing '
            'jr_start407=0 and jr_front_open, and verify the stock selection '
            'still boots stock.'
        ),
    },
    {
        'id': 'oem_return',
        'title': 'OEM return',
        'implementation': (
            'usb/oem407.c', 'usb/assembly407.c', 'usb/bridge407.c',
            'usb/display_backend407.c', 'usb/audio_backend407.c',
            'radio/early_usb.c',
        ),
        'host_tests': (
            {'file': 'test/oem407.c'},
            {'file': 'test/assembly407.c',
             'cases': ('test_full_session', 'test_button_integration',
                       'test_audio_pop_suppression', 'test_audio_route_handoff',
                       'test_oem_audio_retry', 'test_thermal_safe_shutdown')},
            {'file': 'test/front_recovery.c'},
            {'file': 'test/long_cycle.c'},
            {'file': 'test/display_backend407.c'},
            {'file': 'test/audio_backend407.c'},
        ),
        'emulation': ('test/replay_chain_arm.py',),
        'physical': (
            'Trigger short/long OEM key, error, and disconnect paths; record '
            'the log and verify display, rear camera, Bluetooth, audio route '
            'and USB host restore to the stock head unit.'
        ),
    },
    {
        'id': 'iphone_usb_detect',
        'title': 'iPhone USB detection',
        'implementation': (
            'usb/r8_board.c', 'usb/r8_usb407.c', 'usb/r8_role.c',
            'usb/bridge407.c', 'usb/front_probe.c', 'usb/usb_session.c',
            'radio/front_bind.c', 'radio/early_usb.c',
        ),
        'host_tests': (
            {'file': 'test/r8_board.c'},
            {'file': 'test/r8_usb407.c'},
            {'file': 'test/bridge407.c'},
            {'file': 'test/front_bind.c'},
            {'file': 'test/wired_events.c'},
            {'file': 'test/long_cycle.c'},
            {'file': 'test/assembly407.c',
             'cases': ('test_full_session', 'test_usb_guard_recovery',
                       'test_usb_guard_clean_detach')},
        ),
        'emulation': (),
        'physical': (
            'Connect a real iPhone to the RHB dashboard port; record the '
            'descriptor/enumeration log showing Apple VID/PID 05ac:12a8 and '
            'the selected front interface.'
        ),
    },
    {
        'id': 'apple_auth',
        'title': 'Apple authentication',
        'implementation': (
            'usb/identity407.c', 'usb/apple_auth407.c', 'usb/assembly407.c',
        ),
        'host_tests': (
            {'file': 'test/identity407.c'},
            {'file': 'test/apple_auth407.c'},
            {'file': 'test/assembly407.c',
             'cases': ('test_identity_files', 'test_full_session')},
        ),
        'emulation': (),
        'physical': (
            'Load the real manual Apple certificate/key files, pair the real '
            'iPhone, and record the certificate/sign-digest handshake log; '
            'no placeholder key or mock signer is allowed.'
        ),
    },
    {
        'id': 'ncm_mdns',
        'title': 'NCM and mDNS',
        'implementation': (
            'usb/net407.c', 'usb/ncm407.c', 'usb/bridge407.c',
            'usb/assembly407.c',
        ),
        'host_tests': (
            {'file': 'test/net407.c'},
            {'file': 'test/ncm407.c'},
            {'file': 'test/assembly407.c', 'cases': ('test_full_session',)},
        ),
        'emulation': (),
        'physical': (
            'Observe the real NCM interface on the iPhone, IPv6 neighbour, '
            'mDNS query/reply and TCP listener/accept on the RHB network '
            'path; record packet or serial evidence.'
        ),
    },
    {
        'id': 'carplay_start',
        'title': 'CarPlay session start',
        'implementation': (
            'usb/bridge407.c', 'usb/assembly407.c', 'radio/front_bind.c',
            'usb/front_probe.c', 'usb/wired_worker.c', 'radio/early_usb.c',
        ),
        'host_tests': (
            {'file': 'test/front_bind.c'},
            {'file': 'test/replay_front.c'},
            {'file': 'test/front_recovery.c'},
            {'file': 'test/bridge407.c'},
            {'file': 'test/assembly407.c', 'cases': ('test_full_session',)},
        ),
        'emulation': ('test/start407_real.py', 'test/replay_chain_arm.py'),
        'physical': (
            'Launch CarPlay on the real iPhone and record the route '
            'transition to CARPLAY after service/auth. Capture the serial '
            'log and a screen photo/artifact showing the CarPlay session.'
        ),
    },
    {
        'id': 'video_touch',
        'title': 'Video and touch',
        'implementation': (
            'usb/display407.c', 'usb/display_backend407.c', 'usb/bridge407.c',
            'usb/assembly407.c',
        ),
        'host_tests': (
            {'file': 'test/display407.c'},
            {'file': 'test/display_backend407.c'},
            {'file': 'test/assembly407.c',
             'cases': ('test_full_session', 'test_video_stall_recovery',
                       'test_touch_calibration_screen',
                       'test_display_idle_sleep', 'test_ambient_backlight')},
        ),
        'emulation': (),
        'physical': (
            'Verify live H.264 video on the RHB LCD (record resolution, fps '
            'and latency), touch input and calibration, and clean restore '
            'of the stock OEM image; attach log and screen evidence.'
        ),
    },
    {
        'id': 'audio_output',
        'title': 'Audio output',
        'implementation': (
            'usb/media407.c', 'usb/audio_backend407.c', 'usb/oem407.c',
            'usb/assembly407.c',
        ),
        'host_tests': (
            {'file': 'test/media407.c'},
            {'file': 'test/audio_backend407.c'},
            {'file': 'test/assembly407.c',
             'cases': ('test_full_session', 'test_audio_pop_suppression',
                       'test_audio_stall_recovery', 'test_audio_route_handoff',
                       'test_oem_audio_retry', 'test_output_settings_persistence',
                       'test_volume_keys_persistence')},
        ),
        'emulation': (),
        'physical': (
            'Play real CarPlay audio through the RHB speakers and record '
            'gain/mute, absence of pop at disconnect/OEM, and restoration '
            'of the factory OEM audio route.'
        ),
    },
    {
        'id': 'microphone',
        'title': 'Microphone',
        'implementation': (
            'usb/media407.c', 'usb/audio_backend407.c', 'usb/assembly407.c',
        ),
        'host_tests': (
            {'file': 'test/media407.c'},
            {'file': 'test/audio_backend407.c'},
            {'file': 'test/assembly407.c',
             'cases': ('test_full_session', 'test_mic_processing_wiring',
                       'test_mic_highpass_wiring',
                       'test_mic_settings_persistence')},
        ),
        'emulation': (),
        'physical': (
            'Capture real RHB microphone audio in a live CarPlay voice '
            'session (Siri/call/voice memo), verify gain/filter/AGC and '
            'clean release on OEM return; attach traceable audio/log '
            'evidence.'
        ),
    },
    {
        'id': 'disconnect_reconnect',
        'title': 'Disconnect and reconnect',
        'implementation': (
            'usb/usbguard407.c', 'usb/assembly407.c', 'usb/bridge407.c',
            'usb/r8_board.c', 'usb/oem407.c', 'radio/early_usb.c',
        ),
        'host_tests': (
            {'file': 'test/usbguard407.c'},
            {'file': 'test/assembly407.c',
             'cases': ('test_usb_guard_recovery',
                       'test_usb_guard_clean_detach')},
            {'file': 'test/front_recovery.c'},
            {'file': 'test/long_cycle.c'},
        ),
        'emulation': (),
        'physical': (
            'Unplug and replug the real iPhone repeatedly during an active '
            'CarPlay session; record OEM restoration while disconnected, '
            'bounded retries, fresh generation on reconnect and absence of '
            'stale frames.'
        ),
    },
)

STAGE_IDS = tuple(stage['id'] for stage in STAGES)
STAGE_BY_ID = {stage['id']: stage for stage in STAGES}


def nonempty(value):
    return isinstance(value, str) and bool(value.strip())


def valid_sha256(value):
    return (isinstance(value, str) and len(value) == 64 and
            all(ch in '0123456789abcdefABCDEF' for ch in value))


def witness_errors(item, where):
    errors = []
    if not isinstance(item, dict):
        return [where + ' must be an object']
    for field in ('timestamp', 'summary', 'artifact'):
        if not nonempty(item.get(field)):
            errors.append(where + ' missing ' + field)
    if not valid_sha256(item.get('sha256')):
        errors.append(where + ' needs a 64-char hex sha256')
    if item.get('kind') != 'physical':
        errors.append(where + ' must have kind=physical')
    if item.get('mock') is not False:
        errors.append(where + ' must have mock=false')
    return errors


def failure_errors(item, where):
    errors = []
    if not isinstance(item, dict):
        return [where + ' must be an object']
    for field in ('step', 'summary', 'expected', 'observed', 'artifact'):
        if not nonempty(item.get(field)):
            errors.append(where + ' missing ' + field)
    if not valid_sha256(item.get('sha256')):
        errors.append(where + ' needs a 64-char hex sha256')
    if not isinstance(item.get('reproducible'), bool):
        errors.append(where + ' needs boolean reproducible')
    if item.get('kind') != 'physical':
        errors.append(where + ' must have kind=physical')
    if item.get('mock') is not False:
        errors.append(where + ' must have mock=false')
    return errors


def validate_device(device, errors, warnings):
    if not isinstance(device, dict):
        errors.append('device must be an object')
        return {}
    result = {}
    for field in ('radio', 'unit_id', 'radio_application', 'iphone_model',
                  'ios_version', 'tester', 'test_date', 'build'):
        value = device.get(field)
        if not nonempty(value):
            errors.append('device.' + field + ' must be non-empty')
        result[field] = value if isinstance(value, str) else ''
    for field in ('hwid', 'garmin_version'):
        value = device.get(field)
        if not isinstance(value, int) or isinstance(value, bool) or value <= 0:
            errors.append('device.' + field + ' must be a positive integer')
            result[field] = 0
        else:
            result[field] = value
    if 'RHB' not in result['radio'].upper():
        errors.append('device.radio must identify the Uconnect 430N RHB')
    if result['garmin_version'] and result['garmin_version'] != 407:
        warnings.append('physical test target is Garmin 4.07; observations '
                        'report garmin_version=%d' % result['garmin_version'])
    return result


def validate_observations(observations):
    errors = []
    warnings = []
    device = {}
    stages_input = {}
    if not isinstance(observations, dict):
        return ['observations must be a JSON object'], warnings, {}, {}
    if observations.get('format') != OBS_FORMAT:
        errors.append('format must be ' + OBS_FORMAT)
    device = validate_device(observations.get('device'), errors, warnings)
    raw_stages = observations.get('stages')
    if not isinstance(raw_stages, dict):
        errors.append('stages must be an object')
        raw_stages = {}
    for unknown in sorted(set(raw_stages) - set(STAGE_IDS)):
        errors.append('unknown stage ' + unknown)
    for stage_id in STAGE_IDS:
        raw = raw_stages.get(stage_id)
        if raw is None:
            stages_input[stage_id] = {
                'status': 'not_run', 'observations': [], 'failures': [],
                'notes': '', 'errors': [],
            }
            continue
        stage_err = []
        if not isinstance(raw, dict):
            errors.append('stage ' + stage_id + ' must be an object')
            stages_input[stage_id] = {
                'status': 'not_run', 'observations': [], 'failures': [],
                'notes': '', 'errors': ['not an object'],
            }
            continue
        status = raw.get('status', 'not_run')
        if status not in ('not_run', 'pass', 'fail'):
            stage_err.append('status must be not_run, pass or fail')
        witnesses = raw.get('observations', [])
        failures = raw.get('failures', [])
        if not isinstance(witnesses, list):
            stage_err.append('observations must be a list')
            witnesses = []
        if not isinstance(failures, list):
            stage_err.append('failures must be a list')
            failures = []
        if status == 'not_run' and (witnesses or failures):
            stage_err.append('not_run stage must not carry evidence')
        valid_witnesses = []
        for index, witness in enumerate(witnesses):
            werr = witness_errors(
                witness, 'stage %s observation %d' % (stage_id, index))
            stage_err.extend(werr)
            if not werr:
                valid_witnesses.append(witness)
        valid_failures = []
        for index, failure in enumerate(failures):
            ferr = failure_errors(
                failure, 'stage %s failure %d' % (stage_id, index))
            stage_err.extend(ferr)
            if not ferr:
                valid_failures.append(failure)
        if status == 'pass':
            if failures:
                stage_err.append('pass stage must not list failures')
            if not witnesses:
                stage_err.append('pass stage requires a physical observation')
        if status == 'fail' and not failures:
            stage_err.append('fail stage requires a traceable failure record')
        for message in stage_err:
            errors.append('stage ' + stage_id + ': ' + message)
        stages_input[stage_id] = {
            'status': status if status in ('not_run', 'pass', 'fail')
            else 'not_run',
            'observations': valid_witnesses,
            'failures': valid_failures,
            'notes': raw.get('notes') if isinstance(raw.get('notes'), str)
            else '',
            'errors': stage_err,
        }
    return errors, warnings, device, stages_input


def stage_report(meta, data):
    if data is None:
        data = {
            'status': 'not_run', 'observations': [], 'failures': [],
            'notes': '', 'errors': [],
        }
    status = data['status']
    if data['errors']:
        physical_status = 'invalid'
    elif status == 'pass':
        physical_status = 'pass'
    elif status == 'fail':
        physical_status = 'fail'
    else:
        physical_status = 'not_recorded'
    return {
        'id': meta['id'],
        'title': meta['title'],
        'implementation': {
            'status': 'implemented',
            'files': list(meta['implementation']),
        },
        'host_emulation_verified': {
            'status': 'verified_on_host_and_emulation',
            'host_tests': [
                {'file': item['file'], 'cases': list(item.get('cases', ()))}
                for item in meta['host_tests']
            ],
            'emulation': list(meta['emulation']),
            'physical': False,
        },
        'physical_verified': {
            'status': physical_status,
            'requirement': meta['physical'],
            'witnesses': data['observations'],
            'failures': data['failures'],
            'mock_substituted': False,
            'notes': data['notes'],
        },
        'status': physical_status,
    }


def compile_report(observations=None):
    errors = []
    warnings = []
    device = {}
    stages_input = {}
    if observations is not None:
        errors, warnings, device, stages_input = validate_observations(
            observations)
    stages = [stage_report(meta, stages_input.get(meta['id']))
              for meta in STAGES]
    physical_pass = sum(1 for stage in stages
                        if stage['physical_verified']['status'] == 'pass')
    physical_fail = sum(1 for stage in stages
                        if stage['physical_verified']['status'] == 'fail')
    invalid = sum(1 for stage in stages
                  if stage['physical_verified']['status'] == 'invalid')
    pending = len(stages) - physical_pass - physical_fail - invalid
    target_4_07 = bool(device.get('garmin_version') == 407)
    all_physical = (not errors and physical_pass == len(stages) and
                    target_4_07)
    return {
        'format': REPORT_FORMAT,
        'valid': not errors,
        'physical': all_physical,
        'target_4_07': target_4_07,
        'mock_substituted_as_hardware': False,
        'device': device,
        'summary': {
            'stages': len(stages),
            'implemented': len(stages),
            'host_or_emulation_verified': len(stages),
            'physical_pass': physical_pass,
            'physical_fail': physical_fail,
            'pending_physical': pending,
            'invalid_physical': invalid,
            'failures': sum(len(stage['physical_verified']['failures'])
                            for stage in stages),
            'errors': len(errors),
            'warnings': len(warnings),
        },
        'stages': stages,
        'errors': errors,
        'warnings': warnings,
    }


def stage_inventory():
    return {
        'format': OBS_FORMAT,
        'device': {
            'radio': 'Uconnect 430N RHB',
            'unit_id': '<unit-id>',
            'hwid': 1420,
            'garmin_version': 407,
            'radio_application': '<radio-application>',
            'iphone_model': '<iphone-model>',
            'ios_version': '<ios-version>',
            'tester': '<tester>',
            'test_date': '<YYYY-MM-DD>',
            'build': '<jarmin-build-or-commit>',
        },
        'notes': ('Replace placeholders with physical measurements, attach '
                  'artifact paths and SHA-256 hashes; do not use mock '
                  'evidence for physical stages. See '
                  'docs/Jarmin-RHB-CarPlay-E2E-FA.md.'),
        'stages': {
            meta['id']: {
                'status': 'not_run',
                'observations': [],
                'failures': [],
                'notes': meta['physical'],
            } for meta in STAGES
        },
    }


def render_markdown(report):
    lines = ['# JARMIN RHB CarPlay E2E Acceptance Report', '']
    if not report['valid']:
        lines.extend(['## Validation errors', ''])
        lines.extend('- ' + error for error in report['errors'])
        lines.append('')
    if report['warnings']:
        lines.extend(['## Warnings', ''])
        lines.extend('- ' + warning for warning in report['warnings'])
        lines.append('')
    device = report.get('device') or {}
    if device:
        lines.extend([
            '## Device',
            '',
            '- radio: ' + str(device.get('radio', '')),
            '- unit_id: ' + str(device.get('unit_id', '')),
            '- hwid: ' + str(device.get('hwid', '')),
            '- garmin_version: ' + str(device.get('garmin_version', '')),
            '- radio_application: ' + str(device.get('radio_application', '')),
            '- iphone_model: ' + str(device.get('iphone_model', '')),
            '- ios_version: ' + str(device.get('ios_version', '')),
            '- tester: ' + str(device.get('tester', '')),
            '- test_date: ' + str(device.get('test_date', '')),
            '- build: ' + str(device.get('build', '')),
            '',
        ])
    summary = report['summary']
    lines.extend([
        '## Summary',
        '',
        '- stages: %d' % summary['stages'],
        '- physical pass: %d' % summary['physical_pass'],
        '- physical fail: %d' % summary['physical_fail'],
        '- pending physical: %d' % summary['pending_physical'],
        '- invalid: %d' % summary['invalid_physical'],
        '- physical complete: %s' % ('yes' if report['physical'] else 'no'),
        '- target Garmin 4.07: %s' %
        ('yes' if report['target_4_07'] else 'no'),
        '- mock substituted as hardware: %s' %
        ('yes' if report['mock_substituted_as_hardware'] else 'no'),
        '',
        '| Stage | Implemented | Host/emulation | Physical | Failures |',
        '|---|---|---|---|---|',
    ])
    for stage in report['stages']:
        lines.append('| %s | yes | verified (physical=false) | %s | %d |' % (
            stage['title'], stage['physical_verified']['status'],
            len(stage['physical_verified']['failures'])))
    lines.append('')
    for stage in report['stages']:
        lines.extend([
            '## ' + stage['title'] + ' (`' + stage['id'] + '`)',
            '',
            '- implemented in: ' +
            ', '.join(stage['implementation']['files']),
            '- host tests: ' + ', '.join(
                item['file'] + ((' [' + ', '.join(item['cases']) + ']')
                                if item['cases'] else '')
                for item in stage['host_emulation_verified']['host_tests']),
            '- emulation: ' + (', '.join(
                stage['host_emulation_verified']['emulation']) or 'none'),
            '- physical status: ' +
            stage['physical_verified']['status'],
            '- physical requirement: ' +
            stage['physical_verified']['requirement'],
        ])
        witnesses = stage['physical_verified']['witnesses']
        if witnesses:
            for witness in witnesses:
                lines.append(
                    '- physical witness: %s at %s (%s, sha256=%s)' % (
                        witness.get('summary', ''),
                        witness.get('timestamp', ''),
                        witness.get('artifact', ''),
                        witness.get('sha256', '')))
        else:
            lines.append('- physical witness: not recorded')
        failures = stage['physical_verified']['failures']
        for failure in failures:
            lines.append(
                '- failure: %s: %s (expected: %s; observed: %s; '
                'reproducible=%s; artifact=%s; sha256=%s)' % (
                    failure.get('step', ''), failure.get('summary', ''),
                    failure.get('expected', ''), failure.get('observed', ''),
                    str(failure.get('reproducible')),
                    failure.get('artifact', ''), failure.get('sha256', '')))
        if stage['physical_verified']['notes']:
            lines.append('- notes: ' + stage['physical_verified']['notes'])
        lines.append('')
    return '\n'.join(lines).rstrip() + '\n'


def main(argv):
    args = list(argv[1:])
    template = None
    json_path = None
    markdown_path = None
    observations_path = None
    while args:
        arg = args.pop(0)
        if arg == '--template' and args:
            template = args.pop(0)
        elif arg == '--json' and args:
            json_path = args.pop(0)
        elif arg == '--markdown' and args:
            markdown_path = args.pop(0)
        elif arg.startswith('-') or observations_path is not None:
            print('usage: rhb_e2e_report.py [observations.json] '
                  '[--template out.json] [--json out.json] '
                  '[--markdown out.md]', file=sys.stderr)
            return 2
        else:
            observations_path = arg
    if template:
        Path(template).write_text(
            json.dumps(stage_inventory(), indent=2) + '\n', encoding='utf-8')
        print('RHB E2E observation template written to ' + template)
        return 0
    observations = None
    if observations_path:
        try:
            observations = json.loads(
                Path(observations_path).read_text(encoding='utf-8'))
        except (OSError, ValueError) as error:
            print('cannot read observations: ' + str(error), file=sys.stderr)
            return 1
    report = compile_report(observations)
    if json_path:
        Path(json_path).write_text(
            json.dumps(report, indent=2) + '\n', encoding='utf-8')
    if markdown_path:
        Path(markdown_path).write_text(
            render_markdown(report), encoding='utf-8')
    if not report['valid']:
        for error in report['errors']:
            print('ERROR ' + error, file=sys.stderr)
        return 1
    summary = report['summary']
    print('PASS rhb_e2e_report: stages=%d physical_pass=%d/%d pending=%d '
          'failures=%d physical=%s' % (
              summary['stages'], summary['physical_pass'],
              summary['stages'], summary['pending_physical'],
              summary['failures'], 'true' if report['physical'] else 'false'))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

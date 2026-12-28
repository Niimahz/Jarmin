"""Exercise timeline validation: the fixture passes and malformed timelines
are rejected with line numbers and reasons in a JSON report."""
import json
from pathlib import Path
from timeline_validate import validate_file, validate_text

fixture = validate_file('test/chain-session.timeline')
assert fixture['valid'],fixture
assert fixture['version']==1 and fixture['header_line']==1
assert fixture['error_count']==0 and fixture['errors']==[]

invalid_cases = {
    'missing-version': 'at 100 button\n',
    'unsupported-version': '# timeline v2\nat 100 button\n',
    'time-decreases': '# timeline v1\nat 100 button\nat 90 button\n',
    'unknown-command': '# timeline v1\nat 100 teleport\n',
    'missing-argument': '# timeline v1\nat 100 key\n',
    'bad-argument': '# timeline v1\nat 100 service maybe\n',
    'bad-packet': '# timeline v1\nat 100 packet desc 0011\n',
    'extra-argument': '# timeline v1\nat 100 button now\n',
    'bad-fault': '# timeline v1\nat 100 fault ack-late 7\n',
}
expected = {
    'missing-version': (1, 'missing timeline version header'),
    'unsupported-version': (1, 'unsupported timeline version v2'),
    'time-decreases': (3, 'time decreases from 100 to 90'),
    'unknown-command': (2, 'unknown command: teleport'),
    'missing-argument': (2, 'key expects 1 argument(s), got 0'),
    'bad-argument': (2, 'invalid service result: maybe'),
    'bad-packet': (2, 'desc packet must be 18 bytes'),
    'extra-argument': (2, 'button expects 0 argument(s), got 1'),
    'bad-fault': (2, 'fault ack-late expects 2 argument(s), got 1'),
}
results=[]
for name,text in invalid_cases.items():
    report=validate_text(text,name)
    assert not report['valid'],name
    assert report['errors'],name
    line,reason=expected[name]
    assert report['errors'][0]['line']==line,(name,report['errors'])
    assert report['errors'][0]['reason']==reason,(name,report['errors'])
    results.append(dict(name=name,line=line,reason=reason,
                        errors=report['errors']))

report=dict(
    valid_timelines=[dict(file=fixture['file'],valid=True,
                          version=fixture['version'],
                          lines=fixture['lines'],
                          commands=fixture['commands'])],
    invalid_cases=results,
    summary=dict(valid=1,rejected=len(results),
                 all_invalid_rejected=True),
    physical=False)
Path('timeline-validation.json').write_text(json.dumps(report,indent=2))
print('PASS timeline validation: valid fixture + %d malformed cases rejected'
      % len(results))

"""Budget the 512-byte radio-to-Garmin response from each recorded run."""
import json, hashlib
from pathlib import Path
def load(path):return json.loads(Path(path).read_text())
rows=[]
for name,release in [('legacy','50.00.07'),('results','50.01.01')]:
 line=load('line-'+release+'.json')
 assert line['cpu0']['release']==release and not line['physical']
 baud=line['cpu0']['requested']
 divisor={x['profile']:x['divisor'] for x in line['garmin']}
 for profile,prefix in [('stock',''),('candidate','candidate-')]:
  run=load(prefix+'chain-'+name+'.json')
  assert run['open_profile']==profile and run['divisor']==divisor[profile]
  assert run['sh_object']==hashlib.sha256(Path('radio-407-LAB.o').read_bytes()).hexdigest()
  assert run['release']==release and not run['physical_io']
  assert len(run['cases'])==15 and run['cases'][0]['bulk'][1][2]==512
  frames=run['scif_to_garmin_vm'][3:6]
  assert [x[0] for x in frames]==[255,255,58]
  wire=sum(x[1] for x in frames)
  assert wire==588
  rows.append(dict(release=release,profile=profile,wire_digest=run['wire_digest'],
                   radio_to_garmin_bytes=wire,reply_data=512,frames=frames))
assert len({x['wire_digest'] for x in rows})==1
# Upper bound for repeated copies of this packet, ignoring return traffic and gaps.
line_ms=wire*10*1000/baud
payload=512*8*1000/line_ms
summary=dict(physical_io=False,assumed_bits_per_char=10,requested_baud=baud,
             raw_bytes_per_second=baud/10,one_reply_ms=line_ms,
             useful_bits_per_second=payload,bytes_per_frame_at_30fps=payload/8/30,
             example_1Mbps_required_baud=1e6*10*wire/(512*8),
             notes='The example is not a CarPlay requirement. No clock or pin measurements. VM copies bypass serial timing.',
             runs=rows)
Path('link-budget.json').write_text(json.dumps(summary,indent=2))
print('PASS four runs agree on byte streams. VM transport ignores rate mismatch.')
print(f'At {baud} baud assuming 8N1, {wire} line bytes need {line_ms:.3f} ms and yield at most {payload:.1f} payload bit/s for repeated identical packets.')


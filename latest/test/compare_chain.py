"""Compare two independently executed CPU0 releases with the same Garmin build."""
import json
from pathlib import Path
if not __debug__:raise RuntimeError("assertions required")
a,b=[json.loads(Path(path).read_text()) for path in ('chain-legacy.json','chain-results.json')]
assert (a['release'],b['release'])==('50.00.07','50.01.01')
assert a['cpu0_digest']!=b['cpu0_digest']
for key in ('garmin_digest','sh_object','uart','messages','route','cases','garmin_to_cpu0',
            'scif_to_garmin_vm','ack_frames','uart_reads','wire_digest'):
 assert a[key]==b[key],key
assert a['uart']==2 and len(a['cases'])==15
assert not a['physical_io'] and not b['physical_io']
counts={k:len(a[k]) for k in ('cases','garmin_to_cpu0','scif_to_garmin_vm','ack_frames')}
assert list(counts.values())==[15,44,39,39]
report=dict(counts_per_release=counts,wire_sha256=a['wire_digest'],
            cpu0={v['release']:v['cpu0_digest'] for v in (a,b)},
            garmin407=a['garmin_digest'],physical_io=False)
Path('cpu0-comparison.json').write_text(json.dumps(report,indent=2))
print('PASS both CPU0 releases, matching serialized frame streams',counts)
profiles=set()
for case in b['cases']:
 cfg=bytes.fromhex(case['configuration'])
 tx,rx,irq,size=[cfg[i] for i in (20,27,34,36)]
 assert case['pipes']==[[0,0x4010|tx,int.from_bytes(cfg[22:24],"little")],[0,0x8000|irq,size],[0,0x4000|rx,int.from_bytes(cfg[29:31],"little")]]
 profiles.add((tx,irq,rx,size))
assert profiles=={(tx,irq,rx,n) for tx,irq,rx in [(2,131,129),(4,133,134)] for n in (4,8)}
print("PASS four integrated USB channel profiles on both CPU0 releases")

for case,size in zip(b['cases'][:2],(512,65)):
 events=case['bulk']
 assert sum(x[2] for x in events if x[0]&128)==size
 assert sum(x[2] for x in events if not x[0]&128)==size
 assert events[-1][2]==0
 assert len(events)==3 and [e[2] for e in events]==[size,size,0]
print("PASS 577 bytes per direction per CPU0 release")
assert [p[2] for p in b['cases'][0]['pipes']]==[512,8,512]
assert [p[0] for p in b['garmin_to_cpu0'][2:5]]==[255,255,58]
assert [p[0] for p in b['scif_to_garmin_vm'][3:6]]==[255,255,58]
print("PASS single 512-byte bulk packet each way across three serial frames")


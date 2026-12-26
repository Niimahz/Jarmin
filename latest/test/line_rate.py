"""Pair the CPU0 table load with actual Garmin 4.07 UART register writes.
Timing assumptions are scenario inputs, never board measurements."""
import json
from pathlib import Path
from pnd_scif import check, Pnd, BUF, release, resolve
from uart407 import Registered
from uart_candidate import Candidate

def radio():
 config=check(b'Z',0)['config']
 v=Pnd()
 # Isolate the table lookup in the stock open helper. R11 points to
 # the exact seven-word configuration captured at the PND boundary.
 v.pc=resolve(0x199815f2)
 v.r[11]=BUF
 for i,x in enumerate(config):v.w(BUF+4*i,4,x)
 for _ in range(8):v.step()
 assert v.pc==resolve(0x199815f2)+16
 table=v.r[10]
 assert [v.rd(table+4*i,4) for i in range(7)]==[4800,9600,19200,31250,38400,57600,115200]
 v.step()
 assert config[0]==6 and v.r[0]==115200
 return dict(release=release,config=config,table=hex(table),requested=v.r[0])

def garmin(cls,setting,target):
 v=cls(setting=setting)
 writes={int(pc,16):(int(offset,16),width,value) for pc,offset,width,value in v.writes}
 assert writes[0x805f7a1c]==(0,2,v.divisor&255)
 assert writes[0x805f7a26]==(4,2,v.divisor>>8)
 assert writes[0x805f79dc]==(32,2,0) and writes[0x805f7b0a]==(12,2,3)
 # Independent ROM helper maps 115200 to 13. Do not extrapolate its
 # fallback to unsupported inputs.
 selector=v.invoke(0x80517d05,target)
 assert selector==13
 profile='stock' if cls is Registered else 'candidate'
 assert (v.selector,v.divisor)==((6,312) if cls is Registered else (13,26))
 return dict(setting=setting,profile=profile,selector=v.selector,divisor=v.divisor,
             helper_selector=selector,selector_matches=v.selector==selector,
             irq=v.irq[2],register_writes=[row for row in v.writes if int(row[1],16)<100])

r=radio()
matrix=[garmin(cls,k,r['requested']) for cls in (Registered,Candidate) for k in (0,1)]
Path('line-'+release+'.json').write_text(json.dumps(dict(cpu0=r,garmin=matrix,physical=False),indent=2))
print('PASS',release,r['requested'],[(x['profile'],x['setting'],x['divisor']) for x in matrix])


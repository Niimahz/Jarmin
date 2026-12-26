"""Check the original CPU0 event producer against simulated register inputs."""
from pipe_events import Task,init,ring,MMIO,EMPTY,RETRY,READY
import json
from pathlib import Path
def test(rom,d):
 report=[]
 for enabled in range(8):
  for pending in range(8):
   v=Task(rom);init(v,d,2,64,64)
   v.w(MMIO+48,2,enabled<<8);v.w(MMIO+64,2,pending<<8)
   for i in range(3):
    v.w(MMIO+54+i*2,2,1<<i);v.w(MMIO+70+i*2,2,8<<i)
   expected=[i for i in (2,1,0) if enabled&pending&(1<<i)]
   selected=[]
   for i in expected or [None]:
    code=v.capture()
    assert v.pool==4099
    selected.append(code)
    if i is None:
     assert code==0 and not v.clears
     assert len(v.worker(True))==1
    else:
     assert code==[3,5,4][i]
     assert v.clears==[(64,65535^(256<<i)),(70+2*i,65535^(8<<i))]
     assert v.worker(True)[1:]==[([READY,RETRY,EMPTY][i],8<<i,1<<i)]
    assert not v.callbacks
   assert v.rd(MMIO+64,2)==(pending&~enabled)<<8
   report.append(dict(enabled=enabled,pending=pending,selectors=selected))
 for alloc,result in ((False,0),(True,-50),(True,-1)):
  v=Task(rom);init(v,d,2,64,64)
  for reg,x in [(48,256),(64,256),(70,4)]:v.w(MMIO+reg,2,x)
  assert v.capture(alloc,result) is None
  assert v.rd(MMIO+64,2)==(0 if alloc else 256)
  assert not v.callbacks
  report.append(dict(allocated=alloc,queue_result=result,released=v.returned,cleared=v.clears))
 return report
if __name__=='__main__':
 results={name:test(rom,d) for name,rom,d in [('50.01.01',ring.new,0),('50.00.07',ring.old,12)]}
 assert results['50.00.07']==results['50.01.01']
 Path('capture-events.json').write_text(json.dumps(results,indent=2))
 print('PASS 64 mask/status pairs and 3 failure cases per release')


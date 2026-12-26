"""Run the stock hub branch up to the open call. No peripheral access."""
from shared407 import Host,BUF,ring
import json
from pathlib import Path

def trace(rom,d,h,dev,busy):
 v=Host(rom,d,h)
 v.pc=0x198dd498+d
 v.r[13]=BUF
 v.r[12]=v.log
 v.w(BUF,2,dev)
 v.r[15]=0x20001fc0
 v.w(0x3809954c+2*dev,2,9 if busy else 0)
 for _ in range(48):
  if v.pc in (0x198dd4e8+d,0x198dd5ac+d):break
  v.step()
 else:raise AssertionError(hex(v.pc))
 out=dict(address=dev,occupied=busy,open_call=False)
 if busy or dev>2:
  assert v.pc==0x198dd5ac+d
  return out
 assert v.pc==0x198dd4e8+d and v.r[4]==dev and v.r[5]==0x380996a4
 ptr=v.rd(v.r[15],4)
 assert ptr-v.records==0x348+24*(dev-1)
 assert v.rd(ptr,2)==6+dev and v.rd(ptr+4,2)==5
 out.update(open_call=True,pc=hex(v.pc),entry=hex(v.r[14]),template=hex(ptr),pipe=v.rd(ptr,2),buffer=v.rd(ptr+4,2))
 # Simulate only the return value of the external hub-open call.
 for rc in (1,0):
  v.pc=0x198dd4ea+d;v.r[0]=rc;v.r[15]=0x20001fbc
  v.w(0x3809954c+2*dev,2,0)
  for _ in range(32):
   if v.pc==0x198dd5ac+d:break
   v.step()
  else:raise AssertionError(hex(v.pc))
  key='class_after_error' if rc else 'class_after_success'
  out[key]=v.rd(0x3809954c+2*dev,2)
  assert out[key]==(0 if rc else 9)
 return out
reports={name:[trace(rom,d,h,a,b) for a in range(1,4) for b in (False,True)]
 for name,rom,d,h in [('50.01.01',ring.new,0,0),('50.00.07',ring.old,12,-1204)]}
Path('hub-routing.json').write_text(json.dumps(reports,indent=2))
print('PASS 12 stock hub route checks')


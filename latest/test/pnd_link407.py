"""Original SH host and ARM device endpoints connected by byte copies only."""
from pnd407 import Device
from pipe_events import ring,run
from pipe_vm import Pipes,derive
from run_bulk import BUF
from pathlib import Path
from hashlib import sha256
import json

def identity(rom,d,dev,cfg):
 v=Pipes(rom);v.pipe_delta=d;v.visited=[]
 v.regions.append((0x38099300,0x38099b00))
 for i,x in enumerate(cfg):v.w(BUF+i,1,x)
 v.invoke(0x198dd698+d,BUF+2048,BUF+2050,BUF)
 if v.r[0]!=2:return False
 for i,x in enumerate(dev):v.w(BUF+i,1,x)
 v.r[14]=BUF+10;v.r[15]=0x20001fc0;v.w(v.r[15]+16,4,BUF+8)
 v.pc=0x198dd2ea+d
 for _ in range(30):
  if v.pc==0x198dd30c+d:return True
  if v.pc==0x198dd5ac+d:return False
  v.step()
 raise AssertionError(hex(v.pc))

def test(rom,d,h):
 dev=Device()
 dd=dev.descriptor(1,18);cfg=dev.descriptor(2,64)
 assert dd[8:12]==bytes.fromhex('1e090300') and len(cfg)==39
 assert dev.descriptor(2,9)==cfg[:9]
 assert identity(rom,d,dd,cfg)
 disk=Device(1)
 assert not identity(rom,d,disk.descriptor(1,18),disk.descriptor(2,64))
 assert not identity(rom,d,dd[:8]+bytes.fromhex('ac05a812')+dd[12:],cfg)
 rows=derive(Pipes(rom),1,cfg,d,h)
 assert rows==[(0,0x4011,512),(0,0x8082,64),(0,0x4083,512)],rows
 dev.configure(512)
 out=[]
 for n in (1,63,64,511,512,513,1024,4095,4096,4097):
  # 0x4a is intentionally outside OEM accepted application types (0,20).
  data=bytes([0x4a])+bytes((i*13+25)%256 for i in range(n-1))
  dev.completed.clear()
  for i in range(0,n,512):
   block=data[i:i+512]
   actual,_=run(rom,d,1,rows[0][1],512,len(block),block)
   dev.receive(actual)
  if n%512==0:dev.receive(b'') # fixture generates OUT terminator
  assert dev.word(dev.recv)==0
  if n>4096:
   assert not dev.completed
   out.append(dict(size=n,overflow_discarded=True))
   continue
  assert dev.completed==[data]
  reply=bytes(x^0xa5 for x in data)
  dev.stage(reply);received=bytearray()
  for _ in range(9):
   part=dev.transmit()
   actual,_=run(rom,d,2,rows[2][1],512,512,part)
   received.extend(actual)
   if len(part)<512:break
  assert len(part)<512 and received==reply
  out.append(dict(size=n,to_arm=sha256(data).hexdigest(),to_radio=sha256(received).hexdigest()))
  print('PASS USB endpoint model',n)
 return dict(device=dd.hex(),configuration=cfg.hex(),pipes=rows,tests=out,physical=False,application_delivery=False)

if __name__=='__main__':
 results={k:test(rom,d,h) for k,rom,d,h in [('50.01.01',ring.new,0,0),('50.00.07',ring.old,12,-1204)]}
 assert results['50.01.01']==results['50.00.07']
 Path('pnd407-results.json').write_text(json.dumps(results,indent=2))
 print('PASS matching results on both CPU0 releases')


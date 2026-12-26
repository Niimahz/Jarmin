"""Read-only CPU0 class dispatch from descriptor input to first route boundary."""
import sys, hashlib, zipfile, json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent/'stock_model'))
from run_bulk import Bulk,BUF
from run_host import EXPECTED,REQ,STACK,BASE,sx
if not __debug__: raise RuntimeError("Enable assertions")
rom=zipfile.ZipFile(sys.argv[1]).read("MAIN_APL_CPU0.mbi")
assert hashlib.sha256(rom).hexdigest()==EXPECTED
cfg=0x380996a4
class Trace(Bulk):
 def step(self):
  if self.pc==0x198dec3c:
   n=self.r[7]
   assert self.r[6]==cfg and n in (9,len(self.data))
   self.reads.append(n)
   if n!=self.error:
    for i,b in enumerate(self.data[:n]):self.w(cfg+i,1,b)
   self.r[0]=int(n==self.error);self.pc=self.pr;return
  if self.pc==0x198dd28e:self.result=sx(self.r[0],32)
  if self.pc in (0x19926c18,):
   self.pc=self.pr;return
  if self.pc==0x198dd5aa:
   assert self.rom[self.pc-BASE:self.pc-BASE+2].hex()=='424b'
   self.pr=self.pc+2;self.pc=self.r[2];return
  # Simulate the three channel setup results, not real host transfers.
  if self.pc in (0x198dcfc4,0x198dd14e,0x198dd08e,0x199ee750,0x199eefc0,0x199eeb7c):
   self.r[0]=0;self.pc=self.pr;return
  if self.pc in (0x199ee75e,0x199eefce,0x199eeb8a):
   assert self.r[4]==1 and self.r[5]==cfg
   self.calls.append([hex(self.pc), self.r[6]])
   self.r[0]=int(self.fail==len(self.calls));self.pc=self.pr;return
  super().step()
routes={0x198dd30c:'PND',0x198dd5ac:'exit',0x198dd520:'storage',0x198dd498:'hub',0x198deda0:'configuration builder'}
def run(vid,pid,fail):
 v=Trace(rom);v.regions.append((0x38099500,cfg+1024));v.fifo_active=False
 v.pc=0x198dd276;v.r[12:16]=[0x19926c18,REQ,BUF,STACK-128]
 v.w(REQ,2,1);v.w(v.r[15]+8,4,BUF);v.w(BUF+17,1,1)
 for i,b in enumerate(vid.to_bytes(2,'little')+pid.to_bytes(2,'little')):v.w(BUF+8+i,1,b)
 v.reads=[];v.error=0;v.fail=fail;v.calls=[]
 v.data=bytes([9,2,39,0,1,1,0,128,50,9,4,0,0,3,255,0,0,0,7,5,2,2,64,0,0,7,5,129,2,64,0,0,7,5,131,3,8,0,10])
 pnd=False
 for i in range(3000):
  if v.pc==0x198dd30c:pnd=True
  if v.pc in (0x198dd5ac,0x198dd3ec):break
  v.step()
 else:raise RuntimeError(hex(v.pc))
 assert pnd==(vid==0x91e and pid==3)
 assert v.calls==[['0x199ee75e',1],['0x199eefce',0],['0x199eeb8a',0]][:(fail or 3) if pnd else 0]
 assert (v.pc==0x198dd3ec)==(pnd and not fail)
 return dict(id=f'{vid:04x}:{pid:04x}',pnd=pnd,modeled_failure=fail,calls=v.calls,stop=hex(v.pc),configuration=v.data.hex())
rows=[run(0x91e,3,f) for f in range(4)]+[run(0x5ac,0x12a8,0),run(0x91e,4,0)]
Path('comparison.json').write_text(json.dumps(dict(cpu0=EXPECTED,synthetic=True,stock=rows),indent=2))
print('PASS',len(rows),'stock dispatch tests with modeled channels')


"""Stock unselected-class fallback: run control setup builder, stop at modeled IO.
Neither hardware nor USB transactions are performed."""
import sys,zipfile,hashlib,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent/'stock_model'))
from run_bulk import Bulk
from run_host import EXPECTED,sx
class Fallback(Bulk):
 def __init__(self,rom,status):
  super().__init__(rom); self.status=status;self.requests=[];self.notifications=[];self.fifo_active=False
 def step(self):
  if self.pc==0x198df1dc:
   self.requests.append([self.r[4],*[self.rd(self.r[5]+2*i,2) for i in range(4)]])
   self.r[0]=self.status&0xffffffff;self.pc=self.pr;return
  if self.pc==0x198dbddc:
   self.notifications.append(self.r[4:8]);self.pc=self.pr;return
  return super().step()
rom=zipfile.ZipFile(sys.argv[1]).read('MAIN_APL_CPU0.mbi');assert hashlib.sha256(rom).hexdigest()==EXPECTED
cases=[]
for dev in (1,5,10):
 for config in (0,1,2,255):
  for status in (0,1,-1):
   v=Fallback(rom,status);o=v.invoke(0x198deda0,dev,config)
   assert v.requests==[[dev,0x0900,config,0,0]] and len(v.notifications)==1 and v.notifications[0][0]==(0 if status==0 else 65535) and sx(v.r[0],32)==status,(dev,config,status,o,v.requests,v.notifications)
   cases.append(dict(device=dev,configuration=config,modeled_status=status,request=v.requests[0],notification=v.notifications[0],returned=sx(v.r[0],32),steps=o['steps']))
Path('enum_fallback.json').write_text(json.dumps(dict(reference=EXPECTED,scope='actual SET_CONFIGURATION setup builder; transfer and notification modeled; no USB IO',cases=cases),indent=2)+'\n');print('PASS',len(cases),'fallback setup cases;',sum(c['steps'] for c in cases),'steps')


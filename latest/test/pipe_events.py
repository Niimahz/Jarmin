import ring
from task_events import Task
from run_bulk import Bulk,BUF,PTR
from run_consumer import MMIO,ACTIVE,STATE,REQ
from run_completion import CALLBACK
READY,RETRY,EMPTY=0x198e2db8,0x198e2eaa,0x198e2f6e
def init(v,d,p,mps,n):
 v.allow_lower=True;v.diag_delta=d
 v.w(MMIO+108,2,0x1000|mps)
 v.w(MMIO+104,2,0x4081 if p==2 else 0x4012)
 v.w(0x38099d34+12*p,2,p)
 v.w(0x38099d34+12*p+10,2,0)
 v.w(ACTIVE+4*p,4,0)
 v.w(STATE+2*p,2,0)
 v.w(REQ+16,4,n);v.w(REQ+24,2,p)
 v.w(REQ+8,4,BUF+1)
 v.w(0x38099d30,4,BUF+2048)
 v.w(BUF+2054,2,3)
 v.w(MMIO+110+2*p,2,1)

ENABLE={READY:54,RETRY:56,EMPTY:58}
NAME={READY:'BRDY',RETRY:'NRDY',EMPTY:'BEMP'}
def event(v,d,p,entry,mask=None):
 idx=(ENABLE[entry]-54)//2
 source=1<<(8+idx)
 previous=v.rd(MMIO+ENABLE[entry],2)
 if mask is None:mask=previous
 v.w(MMIO+ENABLE[entry],2,mask)
 v.w(MMIO+48,2,0x700)
 v.w(MMIO+64,2,source)
 v.w(MMIO+70+2*idx,2,1<<p)
 code=v.capture()
 assert code=={READY:3,EMPTY:4,RETRY:5}[entry]
 assert v.clears==[(64,65535^source),(70+2*idx,65535^(1<<p))]
 assert v.rd(MMIO+64,2)==v.rd(MMIO+70+2*idx,2)==0
 v.w(MMIO+ENABLE[entry],2,previous)
 trace=v.worker(True)
 assert len(trace)==2 and trace[0][0]==0x198e0eb8 and trace[1]==(entry,1<<p,mask),trace
def run(rom,d,p,cfg,mps,n,data,retries=0,stall=False):
 assert p in (1,2) and 0<=len(data)<=n<=512 and mps in (64,512)
 assert p==2 or len(data)==n
 v=Task(rom);init(v,d,p,mps,n)
 v.w(MMIO+104,2,cfg)
 v.w(MMIO+34,2,0x2000)
 ptr=BUF+1
 for i,x in enumerate(data if p==1 else bytes([0xcc])*n):v.w(ptr+i,1,x)
 v.w(ptr+n,1,0xad)
 v.submit(p)
 assert not v.callbacks
 events=[]
 def fire(e):
  assert v.rd(MMIO+ENABLE[e],2)&(1<<p),(p,e,events)
  event(v,d,p,e)
  events.append(NAME[e])
 # Disabled event must neither complete nor advance the data pointer.
 pos=v.rd(PTR+4*p,4)
 for e in ENABLE:event(v,d,p,e,0)
 assert not v.callbacks and pos==v.rd(PTR+4*p,4)
 if stall:v.w(MMIO+110+2*p,2,2)
 for i in range(retries):
  fire(RETRY)
  if v.callbacks:break
  assert v.rd(0x38099bc8+2*p,2)==i+1 and v.rd(STATE+2*p,2)==1
 if not v.callbacks:
  if p==1:
   for _ in range(8):
    if len(v.fifo_out)==n:break
    fire(READY)
   assert v.fifo_out==data
   fire(EMPTY)
  else:
   for i in range(0,len(data)+1,mps):
    if i==n:break
    part=data[i:i+mps]
    v.fifo_in=bytearray(part)
    v.w(MMIO+34,2,0x2000|len(part))
    fire(READY)
    assert not v.fifo_in
    if v.callbacks:break
 assert len(v.callbacks)==1 and v.callbacks[0]['request']==REQ
 status=v.callbacks[0]['status']
 assert status==(4 if stall else 3 if retries>=3 else 2 if p==2 else 0),status
 assert v.rd(STATE+2*p,2)==0 and v.rd(ptr+n,1)==0xad
 for e in ENABLE:
  assert not v.rd(MMIO+ENABLE[e],2)&(1<<p)
  event(v,d,p,e)
 assert len(v.callbacks)==1
 actual=v.rd(REQ+16,4)
 if status in (3,4):result=None
 else:
  assert actual==len(data)
  result=bytes(v.fifo_out) if p==1 else bytes(v.rd(ptr+i,1) for i in range(actual))
  assert result==data
 return result,dict(pool=v.pool,queue=4100,submit=7,notification=8,pipe=p,packet=mps,requested=n,actual=actual,status=status,events=events)
if __name__=='__main__':
 from pathlib import Path
 import json
 report={}
 for label,rom,d in [('50.01.01',ring.new,0),('50.00.07',ring.old,12)]:
  rows=[]
  for m in (64,512):
   for p in (1,2):
    for size in (0,1,63,64,65,511,512):
     if not size and p==1:continue
     data=bytes(i%256 for i in range(size))
     rows.append(run(rom,d,p,0x4012 if p==1 else 0x4081,m,512 if p==2 else size,data)[1])
   for retries,stall in [(1,False),(2,False),(3,False),(1,True)]:
    rows.append(run(rom,d,2,0x4081,m,512,b'abc',retries,stall)[1])
  report[label]=rows
  print(label,len(rows),'pipe completion scenarios')
 assert report['50.01.01']==report['50.00.07']
 Path('pipe-events.json').write_text(json.dumps(report,indent=2))


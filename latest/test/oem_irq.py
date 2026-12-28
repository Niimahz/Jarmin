"""C proxy to stock SH receive wrapper and HCD submit, via an offline VM."""
import ctypes as C,json,subprocess,sys,tempfile,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'test/stock_model'))
from run_bulk import Bulk,BUF
from fifo_receive import transfer
from cancel_worker import consume
from run_host import MASK,STATE,sx,EXPECTED,BASE,DIS
from stock_media import member,manifest,sha
if not __debug__:raise RuntimeError("Assertions required")
older=member('MAIN_APL_CPU0.mbi')
with zipfile.ZipFile(sys.argv[2]) as z:newer=z.read("MAIN_APL_CPU0.mbi")
assert sha(older)==manifest['MAIN_APL_CPU0.mbi']['50.00.07'] and sha(newer)==EXPECTED
REQ=0x1c0973a8
CANCEL=BUF+256
class Reader(Bulk):
 def step(self):
  pc=self.pc-low;r=self.r
  if pc==0x198e09c6:
   assert r[4]==self.channel
   self.cancel=True
   self.queue_result=-1 if case=='timeout_queue' else 0
  if pc==0x198e06e0:
   assert self.cancel
   self.pool=r[4]
   if case=='timeout_pool':r[0]=MASK
   else:self.w(r[5],4,CANCEL);r[0]=0
   self.pc+=2;return
  if pc==0x198e0730:
   assert self.cancel and r[4]==self.pool and r[5]==CANCEL
   self.released=True;r[0]=0;self.pc+=2;return
  if pc==0x198e1d54 or self.pc==logger:
   r[0]=0;self.pc=self.pr;return
  if pc==0x198e06ba:
   assert r[6]==20 and self.calls and self.calls[0][2]==REQ
   self.queue=r[4]
   if case.startswith('timeout'):r[0]=(-50)&MASK
   else:
    # Run stock completion notifier against a separate simulated worker stack.
    post=Reader(self.rom)
    post.diag_delta=low
    post.regions.append((0x1c097148,0x1c097400))
    post.mem.update(self.mem)
    post.queue_result=0
    post.mail_item=self.calls[0][2]
    if payload is not None:transfer(post,low,REQ,payload,self.pipe_cfg)
    else:post.invoke(self.rd(REQ+12,4),REQ)
    assert post.calls==[(264,self.queue,REQ,0,7)],post.calls
    self.notified=True
    self.w(r[5],4,post.calls[0][2])
    if payload is not None:
     for off in (16,20):self.w(REQ+off,4,post.rd(REQ+off,4))
     for i in range(self.capacity):self.w(BUF+i,1,post.rd(BUF+i,1))
    else:
     self.w(REQ+20,4,{'status4':4,'detach':100}.get(case,0))
     self.w(REQ+16,4,9 if case=='oversize' else 3)
    r[0]=0
   self.pc+=2;return
  return super().step()
def invoke(dev,buf,length,configured=None,pipe=6):
 assert pipe in (6,7)
 v=Reader(rom);v.regions.append((0x1c097148,0x1c097400));v.fifo_active=False
 v.released=False;v.pool=None;v.notified=False;v.queue=None;v.cancel=False;v.queue_result=-1 if case=='submit' else 0
 if configured is not None and hasattr(configured,'admit_post'):
  v.admit_post=configured.admit_post
 v.channel=pipe;v.w(STATE+2*pipe,2,int(case=='busy'))
 row=0x1c097148+52*dev
 if configured is None:
  v.w(row+12,2,pipe)
  v.w(row+16,4,BUF+100);v.w(BUF+100,4,BUF+120)
  v.pipe_cfg=0x8083
 else:
  assert configured.rom is rom
  for base,n in ((row,52),(BUF+1152,80)):
   for i in range(n):v.w(base+i,1,configured.rd(base+i,1))
  table=v.rd(row+16,4)
  channel=v.rd(table,4)
  assert v.rd(row+12,2)==v.rd(channel,2)==pipe
  assert v.rd(row+14,2)==length[0]
  v.pipe_cfg=v.rd(channel+2,2)
 if configured is not None and pipe==7:
  assert v.rd(row,2)==1 and v.rd(v.rd(row+16,4)+4,4)==20
  if case=='closed':v.w(row,2,0)
 else:
  v.w(row,2,int(case!='closed'))
  v.w(v.rd(row+16,4)+4,4,20)
 assert dev==1 and length[0] in (4,8)
 v.capacity=length[0]
 v.w(BUF+64,4,length[0])
 o=v.invoke(0x199ef034+high,dev,BUF,BUF+64)
 assert not o['mmio']
 if v.calls:
  assert v.calls[:1]==[(264,4100,REQ,0,7)],v.calls
  assert v.rd(REQ+6,2)==dev and v.rd(REQ+8,4)==BUF and v.rd(REQ+24,2)==pipe
  assert v.rd(REQ+12,4)==0x199ef39c+high
 assert bool(v.calls)==(case not in ('closed','busy'))
 assert v.notified==(not case.startswith('timeout') and case not in ('closed','busy','submit'))
 assert v.cancel==(case.startswith('timeout') or case=='detach')
 assert v.released==(case=='timeout_queue')
 if v.cancel and case!='timeout_pool':
  assert v.calls[1:]==[(264,4100,CANCEL,0,9)] and v.rd(CANCEL+16,2)==pipe
 else:assert len(v.calls)<=1
 worker=[consume(v,low,REQ,CANCEL,b) for b in (False,True)] if case=="timeout" else []
 length[0]=v.rd(BUF+64,4)
 for i in range(v.capacity):buf[i]=v.rd(BUF+i,1)
 status=sx(v.r[0],32)
 records.append(dict(pipe=pipe,cancel_worker=worker,fifo_bytes=None if payload is None else len(payload),version=label,case=case,status=status,word=length[0],submit=v.calls,wait_queue=v.queue,stock_notify=v.notified,cancel_requested=v.cancel,pool=v.pool,released_message=v.released,steps=v.steps))
 return status
cb=C.CFUNCTYPE(C.c_int32,C.c_uint32,C.POINTER(C.c_uint8),C.POINTER(C.c_uint32))
records=[]
if __name__=='__main__':
 with tempfile.TemporaryDirectory() as tmp:
  lib=Path(tmp)/'irq.so'
  subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC','-Iusb','test/oem_irq.c','radio/front_bind.c','radio/early_usb.c','radio/snapshot.c','radio/pnd_profile.c','usb/usb_probe.c','radio/oem_irq.c','radio/radio_io_dispatch.c','usb/radio_io.c','usb/r8_role.c','usb/ep0_descriptor.c','-o',str(lib)],cwd=root,check=True)
  run=C.CDLL(str(lib)).exercise
  run.argtypes=[cb,C.c_int,C.POINTER(C.c_uint8)]
  for label,rom,low,high,logger in [('50.00.07',older,12,-1204,0x19926ab0),('50.01.01',newer,0,0,0x19926c18)]:
   for case in [str(i) for i in range(9)]+['status4','timeout','timeout_pool','timeout_queue','detach','oversize','submit','busy','closed']:
    payload=bytes(range(1,int(case)+1)) if case.isdigit() else None
    errors=[]
    @cb
    def bridge(*args):
     try:return invoke(*args)
     except Exception as exc:errors.append(exc);return -1
    out=(C.c_uint8*8)()
    before=len(records)
    n=run(bridge,1,out)
    if errors:raise errors[0]
    assert len(records)==before+1
    assert n==(len(payload) if payload is not None else -1),records[-1]
    assert bytes(out)==(payload or b'').ljust(8,b'\0')
    records[-1]['delivered']=max(n,0)
 Path('irq-results.json').write_text(json.dumps(records,indent=2))
 print('PASS',len(records),'C to stock receive VM cases, modeled OS and data')


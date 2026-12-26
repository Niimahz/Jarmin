"""Exercise original CPU0 bulk wrappers with a modeled kernel wait and independent worker stack."""
from pipe_events import Task,init,ring,MMIO,STATE,BUF,ACTIVE,event,EMPTY,READY
import json
from pathlib import Path
CANCEL=BUF+3200
def sync(dst,src):
 # Keep the two simulated thread stacks private.
 dst.mem.update({a:x for a,x in src.mem.items() if not 0x20001000<=a<0x20002004})

from mail_wait import Wait as Mail,DEST,READY as RUNQ,TASK,FRAME,TIMEOUT
class Queued(Task):
 def step(self):
  pc=self.pc-self.diag_delta
  q,msg=self.r[4:6]
  if pc in (0x198e062a,0x198e064a) and not self.queue_result:
   assert self.rd(msg,4)==0
   if q in (4105,4106):assert self.mail.rd(DEST,4)==0
   self.mail.service(264,q,msg)
  if pc==0x198e0670:
   actual=self.mail.service(268,q)
   assert actual==self.mail_item
   self.mail_item=actual
  super().step()

class Client(Queued):
 def step(self):
  pc=self.pc-self.diag_delta
  if pc==0x198e1d54 or self.pc==self.logger:
   self.r[0]=0;self.pc=self.pr;return
  if pc==0x198e06ba:
   assert self.r[6]==20 and self.calls==[(264,4100,self.req,0,7)],self.calls
   v=Queued(self.rom);v.mail=self.mail;self.worker_vm=v
   v.diag_delta=self.diag_delta;v.allow_lower=True;v.regions=self.regions[:]
   sync(v,self)
   v.mail_item=self.req
   assert v.worker(False)==[(0x198df304 if self.p==1 else 0x198df6d8,self.p,64)]
   assert v.rd(ACTIVE+4*self.p,4)==self.req
   if self.mode=='fresh':
    assert self.r[4]==(4106 if self.p==1 else 4105)
    h=self.mail.register(self.r[4],self.r[6])
    self.mail.advance(19)
    if self.p==2:
     v.fifo_in=bytearray(self.data);v.w(MMIO+34,2,0x2040)
    event(v,self.diag_delta,self.p,EMPTY if self.p==1 else READY)
    assert v.calls[1:]==[(264,self.r[4],self.req,0,7)],v.calls
    assert not v.rd(STATE+2*self.p,2) and v.rd(self.req+16,4)==64
    sync(self,v)
    self.mail.idle_timer();self.mail.ready()
    self.mail.advance(2)
    assert self.mail.rd(FRAME+40,4)==0
    result=self.mail.rd(DEST,4)
    assert self.mail.rd(RUNQ,4)==TASK and self.mail.rd(h,4)==h
    assert result==self.req
    self.w(self.r[5],4,result)
    self.r[0]=0;self.pc+=2;return
   v.w(MMIO+48,2,0x700);v.w(MMIO+64,2,1024 if self.p==1 else 256)
   off=74 if self.p==1 else 70
   v.w(MMIO+off,2,1<<self.p)
   assert v.capture(True,-50) is None and v.returned and not v.callbacks
   assert not v.rd(MMIO+off,2) and not v.rd(MMIO+64,2)
   assert v.rd(STATE+2*self.p,2)==1
   sync(self,v)
   h=self.mail.register(self.r[4],self.r[6])
   self.mail.advance(19)
   assert self.mail.rd(TASK+40,4)==1 and self.mail.rd(FRAME+40,4)==0
   self.mail.advance(1)
   self.mail.ready();self.mail.idle_timer()
   assert self.mail.rd(h,4)==self.mail.rd(h+4,4)==h
   self.expiry=self.mail.rd(FRAME+40,4)
   assert self.expiry==TIMEOUT
   self.queue_result=-1 if self.mode=='queue' else 0
   self.r[0]=self.expiry;self.pc+=2;return
  if pc==0x198e09c6:
   assert self.r[4]==self.p and not self.cancel
   self.cancel=True
  if pc==0x198e06e0:
   assert self.cancel
   self.cancel_pool=self.r[4]
   if self.mode!='pool':self.w(self.r[5],4,CANCEL)
   self.r[0]=0xffffffff if self.mode=='pool' else 0
   self.pc+=2;return
  if pc==0x198e0730:
   assert self.mode=='queue' and self.r[4:6]==[self.cancel_pool,CANCEL] and not self.freed
   self.freed=True;self.r[0]=0;self.pc+=2;return
  super().step()

def trial(rom,d,p,mode):
 c=Client(rom);c.mail=Mail(rom);c.mail.regions.append((0x1c096c40,0x1c097148));init(c,d,p,64,64)
 c.regions.append((0x1c096c40,0x1c097148))
 c.logger=0x19926ab0 if d else 0x19926c18
 c.mode=mode;c.p=p;c.cancel=c.freed=False
 c.req=0x1c096ea0 if p==1 else 0x1c097124
 row=(0x1c096c40 if p==1 else 0x1c096ec4)+52
 c.w(row+16,4,BUF+128);c.w(BUF+128,4,BUF+160);c.w(BUF+132,4,20)
 c.w(BUF+160,2,p)
 for off,x in [(34,0x2000),(0xd2,0xc0),(8,1),(94,0x1000)]:c.w(MMIO+off,2,x)
 c.regions.append((0x20002000,0x20002004))
 c.w(0x20002000,4,BUF+256)
 c.invoke((0x199eea3e if p==1 else 0x199eee72)-(1204 if d else 0),1,p,64,BUF+1)
 assert c.cancel and c.r[0]==0xfffffffd,(hex(c.r[0]),c.calls)
 assert c.freed==(mode=='queue')
 v=c.worker_vm
 staged=bytes(v.fifo_out)
 assert staged==bytes(64 if p==1 else 0)
 if mode=='pool':assert len(c.calls)==1
 else:
  assert c.calls[1:]==[(264,4100,CANCEL,0,9)]
  assert c.rd(CANCEL+16,2)==p
 if mode=='ok':
  for i in range(32):v.w(CANCEL+i,1,c.rd(CANCEL+i,1))
  v.mail_item=CANCEL;v.queue_result=0
  assert not v.worker(True)
 assert not v.callbacks and bytes(v.fifo_out)==staged
 busy=v.rd(STATE+2*p,2)
 assert busy==int(mode!='ok')
 if not busy:
  data=bytes(range(1,65))
  sync(c,v)
  c.calls=[];c.queue_result=0;c.mode='fresh';c.data=data
  c.w(MMIO+34,2,0x2000)
  if p==1:
   for i,x in enumerate(data):c.w(BUF+1+i,1,x)
  c.invoke((0x199eea3e if p==1 else 0x199eee72)-(1204 if d else 0),1,p,64,BUF+1)
  assert c.r[0]==0 and len(c.calls)==1
  v=c.worker_vm
  assert (bytes(v.fifo_out) if p==1 else bytes(c.rd(BUF+1+i,1) for i in range(64)))==data
 assert [x[0] for x in c.mail.ops]==[264,268,276]+([264,268,264,268,276,264,268,264] if mode=='ok' else []),c.mail.ops
 return dict(frame_result=c.expiry-2**32,mail_ops=c.mail.ops,pipe=p,cancel=mode,wrapper_rc=-3,busy_after_cancel_attempt=bool(busy),fresh_bytes=0 if busy else 64)
out={label:[trial(rom,d,p,m) for p in (1,2) for m in ('ok','queue','pool')] for label,rom,d in [('50.01.01',ring.new,0),('50.00.07',ring.old,12)]}
assert out['50.01.01']==out['50.00.07']
Path('bulk-timeout.json').write_text(json.dumps(out,indent=2))
print('PASS 12 bulk timeout cases')


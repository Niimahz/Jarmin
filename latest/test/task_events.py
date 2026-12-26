from run_bulk import Bulk,BUF
from run_consumer import BEGIN,SLOT,ACTIVE,STATE,MMIO,REQ
from run_host import ENTRY
class Task(Bulk):
 def w(self,a,n,x):
  if getattr(self,'capturing',False) and n==2 and a-MMIO in (64,70,72,74):
   self.clears.append((a-MMIO,x&65535))
   x=self.rd(a,2)&x
  super().w(a,n,x)
 def capture(self,allocation=True,queue_result=0):
  self.clears=[];self.capturing=True;self.alloc=allocation
  self.allocated=False;self.returned=False
  self.queue_result=queue_result
  before=len(self.calls)
  self.mail_item=BUF+3000
  for j in range(32):self.w(self.mail_item+j,1,0xa5)
  # Start past the SH context save. Follow the ROM slot, then stop
  # immediately before the restore sequence.
  base=0x1992f160 if self.diag_delta==0 else 0x1992eff8
  self.restore=base+36
  self.nesting=self.rd(base+28,4)
  slot=self.rd(base+32,4)
  assert self.rd(slot,4)==0x198dc30e+self.diag_delta
  span=(self.nesting,self.nesting+4)
  if span not in self.regions:self.regions.append(span)
  assert self.rd(self.nesting,4)==0
  self.entered=False
  try:self.invoke(base)
  finally:self.capturing=False
  assert self.entered and self.rd(self.nesting,4)==0
  assert self.allocated==allocation
  if not allocation:
   assert len(self.calls)==before and not self.returned and not self.clears
   return None
  assert self.calls[before:]==[(264,4100,self.mail_item,0,8)],self.calls[before:]
  assert self.returned==bool(queue_result)
  if queue_result:return None
  assert self.rd(self.mail_item+16,2)==255
  return self.rd(self.mail_item+18,2)
 def step(self):
  if getattr(self,'capturing',False):
   pc=self.pc-self.diag_delta
   if self.pc==self.restore:
    self.boundary={'reason':'restore'};return
   if pc==0x198de9dc:
    assert self.rd(self.nesting,4)==1 and not self.entered
    self.entered=True
   if pc==0x198e0706:
    assert not self.allocated
    self.pool=self.r[4]
    if self.alloc:self.w(self.r[5],4,self.mail_item);self.allocated=True
    self.r[0]=0 if self.alloc else 0xffffffce
    self.pc+=2;return
   if pc==0x198e0766:
    assert self.allocated and not self.returned and self.r[4:6]==[self.pool,self.mail_item]
    self.returned=True;self.r[0]=0;self.pc+=2;return
  if getattr(self,'watch',False):
   pc=self.pc-self.diag_delta
   if pc==0x198e0730:
    assert self.r[5]==self.mail_item and not self.released,self.r[4:6]
    self.released=True;self.r[0]=0;self.pc+=2;return
   if pc==BEGIN and self.arrival:
    self.boundary={'reason':'wait'};return
   if pc in (0x198df304,0x198df6d8,0x198e0eb8,0x198e2db8,0x198e2eaa,0x198e2f6e):
    self.trace.append((pc,*self.r[4:6]))
  super().step()
 def deliver(self,code,masks,flags):
  msg=BUF+3000
  self.mail_item=msg
  self.w(msg+4,2,8)
  for i,x in enumerate([code,*masks,*flags]):self.w(msg+18+2*i,2,x)
  return self.worker(True)
 def submit(self,p):
  self.w(REQ+4,2,0xffff)
  self.w(REQ+6,2,1)
  self.w(MMIO+0xd2,2,0xc0)
  self.w(MMIO+8,2,1)
  self.w(MMIO+94,2,0x1000)
  self.invoke(ENTRY+self.diag_delta,REQ)
  assert self.calls==[(264,4100,REQ,0,7)],self.calls
  self.mail_item=self.calls[0][2]
  trace=self.worker(False)
  assert len(trace)==1 and trace[0]==(0x198df304 if p==1 else 0x198df6d8,p,self.rd(REQ+16,4)),trace
  assert self.rd(ACTIVE+4*p,4)==REQ and self.rd(STATE+2*p,2)==1
 def worker(self,release):
  self.pc=BEGIN+self.diag_delta
  self.r[11:14]=[2,SLOT,0x198e065e+self.diag_delta]
  self.r[9]=17;self.r[15]=0x20001ff4
  self.trace=[];self.arrival=[];self.boundary=None;self.steps=0
  self.released=False;self.watch=True
  try:self.run_direct()
  finally:self.watch=False
  assert self.boundary=={'reason':'wait'} and len(self.arrival)==1 and self.released==release,(self.boundary,self.arrival,self.released,hex(self.pc))
  assert self.r[15]==0x20001ff4
  return self.trace


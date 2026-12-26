"""Run stock ring operations and the RX task body in the Garmin 4.07 VM."""
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3,UC_ARM_REG_SP,UC_ARM_REG_PC
from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_R7,UC_ARM_REG_R11
from pnd407 import Device
RX,TX=0x81b9307c,0x81b93098
TMP=0x20001c00
class Native(Device):
 def args(self,*args):
  for reg,x in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),args):self.u.reg_write(reg,x)
 def resume_to(self,start,end):
  stop=self.u.hook_add(UC_HOOK_CODE,lambda u,*args:u.emu_stop(),begin=end,end=end)
  try:self.u.emu_start(start|1,end,count=12000)
  except Exception:
   print("stop",hex(self.u.reg_read(UC_ARM_REG_PC)));raise
  finally:self.u.hook_del(stop)
  assert self.u.reg_read(UC_ARM_REG_PC)==end
 def process_event(self,event):
  assert event in (0x100,0x400)
  handle=self.word(0x81120804)
  assert self.word(0x81135f18)==handle and self.word(handle+4)==event
  u=self.u
  saved=u.context_save()
  self.forwarding=event==0x100
  try:
   u.context_restore(self.usb_wait)
   sp=u.reg_read(UC_ARM_REG_SP)
   assert u.reg_read(UC_ARM_REG_PC)==0x80569a62
   self.resume_to(0x80569a62,0x80569acc)
   assert u.reg_read(UC_ARM_REG_PC)==0x80569acc
   assert u.reg_read(UC_ARM_REG_R7)==event and not self.word(handle+4)
   self.resume_to(0x80569acc,0x80569a62)
   assert u.reg_read(UC_ARM_REG_PC)==0x80569a62 and u.reg_read(UC_ARM_REG_SP)==sp
   if self.forwarding:assert self.word(sp+8)&65535==self.port
   self.usb_wait=u.context_save()
   key='native_rx' if self.forwarding else 'native_close'
   self.boot[key]=self.boot.get(key,0)+1
  finally:
   self.forwarding=False
   u.context_restore(saved)
 def ring(self,entry,q,ptr):
  self.args(q,ptr)
  self.call(entry)
  return self.u.reg_read(UC_ARM_REG_R0)
 def init_rings(self):
  assert self.boot["event"]==16
  for q,ptr in ((RX,0x81b930b4),(TX,0x81b931b4)):
   assert [self.word(q+i) for i in (4,16,20,24)]==[ptr,32,8,0]
  self.forwarding=False;self.wakeups=0
 def route_consumer(self,sym):
  from unicorn.arm_const import UC_ARM_REG_LR
  self.take_entry=sym('jr_take407')
  self.drained=0
  def redirect(pc,name,reg):
   entry=sym(name)
   def hook(u,address,*args):
    if name=='jr_notify407':
     assert self.forwarding and self.word(self.app+24)==1
     assert self.word(0x81b95928)==self.word(0x81135f18)
     self.wakeups+=1
    u.reg_write(reg,self.ctx)
    u.reg_write(UC_ARM_REG_LR,pc+5)
    u.reg_write(UC_ARM_REG_PC,entry|1)
   self.u.hook_add(UC_HOOK_CODE,hook,begin=pc,end=pc)
  for pc in (0x80569b24,0x80569b36):redirect(pc,'jr_forward407',UC_ARM_REG_R3)
  redirect(0x8056999c,'jr_notify407',UC_ARM_REG_R2)
  def observe(u,pc,*args):
   if not self.forwarding:return
   assert self.word(self.ctx+592)==self.word(self.ctx+596)==1
   assert not self.word(0x81b95928) and self.word(self.app+24)==1
   assert self.live and self.word(self.ctx+24)==self.length and self.word(self.ctx+48)==self.current
   self.records.append(bytes(u.mem_read(self.word(self.ctx+20),self.length)))
   self.drained+=1
  pc=self.reader&~1
  self.u.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)
 def receive(self,data):
  depth=self.word(self.ctx+600)
  before=self.signal
  super().receive(data)
  if self.signal==before:
   assert not self.word(RX+24)
   return
  assert self.signal==before+1 and self.word(RX+24)==1
  # The original USB task reads its port from configuration, not the test stack.
  assert self.word(0x81b8f020)>>16==self.port
  free=self.frees
  self.process_event(0x100)
  assert not self.word(RX+24) and not self.word(self.app+24)
  assert self.frees==free+1 and not self.live
  assert self.word(self.ctx+600)==depth+1 and self.word(self.ctx+608)==self.length-12
 def send_record(self,ptr,n):
  assert not self.word(TX+24)
  self.put(TMP,ptr);self.put(TMP+4,n)
  assert self.ring(0x8029578a,TX,TMP)==1 and self.word(TX+24)==1
 def route_producer(self,entry):
  from unicorn.arm_const import UC_ARM_REG_LR
  self.routed=0
  def route(u,pc,*args):
   u.reg_write(UC_ARM_REG_LR,0x8061fb67)
   assert u.reg_read(UC_ARM_REG_R0)==RX
   assert self.word(0x81b932b4+8)==self.word(0x81135f18)
   self.routed+=1
   u.reg_write(UC_ARM_REG_R2,self.ctx)
   u.reg_write(UC_ARM_REG_PC,entry|1)
  self.u.hook_add(UC_HOOK_CODE,route,begin=0x8061fb62,end=0x8061fb62)
 def bind_receiver(self,entry,handle,binder):
  self.binder=binder;self.u.mem_map(0x22001000,4096)
  self.data_handle=handle
  self.reader=entry;self.ctx=0x22001000
  for i,x in enumerate([0x80538541,0x8029572b,self.word(0x81b8f020)>>16,7,0,0,0,0,0,0,0,0,0,0x8028a265,0x8056696d]):
   self.put(self.ctx+4*i,x)
  self.consumed=0
 def read_arm(self,out,cap=532):
  self.args(self.ctx,out,cap)
  self.call(self.reader)
  n=self.u.reg_read(UC_ARM_REG_R0)
  return n if n<2**31 else n-2**32
 def bind_live(self,n):
  self.args(self.ctx,self.data_handle,0x20000800,n)
  self.call(self.binder)
  return self.u.reg_read(UC_ARM_REG_R0)
 def retired(self):
  assert all(not self.word(self.ctx+k) for k in range(20,52,4))
  assert not self.live or self.word(TX+24)==1
 def probe(self,out):
  before=bytes(self.u.mem_read(out,532))
  assert self.read_arm(out)==-1
  for n in (0,31,545):assert self.bind_live(n)==0xffffffff
  assert not self.bind_live(544) and self.bind_live(544)==0xffffffff
  assert self.read_arm(out)==0
  self.put(self.ctx+8,17);assert self.read_arm(out)==-1
  self.put(self.ctx+8,self.port)
  for i in [94,95]:
   self.put(self.slot+i,0,1);assert self.read_arm(out)==-2
   self.put(self.slot+i,1,1)
  self.put(self.app+20,20);assert self.read_arm(out)==-3
  self.put(self.app+20,16)
  for offset in (48,52,56):
   x=self.word(self.ctx+offset);self.put(self.ctx+offset,0)
   assert self.read_arm(out)==-1
   self.put(self.ctx+offset,x)
  # Each destructive fault has an isolated VM fixture. No production reset.
  fixture=bytes(self.u.mem_read(self.ctx,3848))
  h=self.data_handle
  for ptr,n,moved,stuck,rc in [(h,32,True,False,-4),(1,32,False,False,-4),
      (0x20000800,32,False,False,-4),(h,545,False,False,-4),
      (h,31,False,False,-1),(h,32,False,False,-1),(h,32,False,True,-5)]:
   self.u.mem_write(self.ctx,fixture)
   self.live=True;self.stuck=stuck
   self.put(h,0x20000a83 if moved else 0x20000803)
   self.put(TMP,ptr);self.put(TMP+4,n)
   assert self.ring(0x8029578a,self.app,TMP)==1
   free=self.frees
   assert self.read_arm(out,531)==-1 and self.word(self.app+24)==1
   assert self.read_arm(out)==rc and self.word(self.app+24)==0
   assert self.read_arm(out)==-1
   blocked=stuck or moved or ptr!=h
   if blocked:
    assert self.word(self.ctx+44)==(2 if stuck else 1)
    assert self.bind_live(544)==0xffffffff
   else:self.retired()
   assert self.frees==free+int(not blocked)
   assert self.word(self.ctx+16)==0 and bytes(self.u.mem_read(out,532))==before
  self.stuck=False;self.live=False
  self.u.mem_write(self.ctx,fixture[:20]+bytes(32)+fixture[52:])
  self.probe_frees=self.frees
  for queue,width,capacity in ((RX,8,32),(TX,8,32),(self.app,16,20)):
   for _ in range(2):
    for i in range(capacity):
     self.put(TMP,i+1)
     assert self.ring(0x8029578a,queue,TMP)==1
    assert self.ring(0x8029578a,queue,TMP)==0
    for i in range(capacity):
     assert self.ring(0x8029572a,queue,TMP)==1 and self.word(TMP)==i+1
    assert self.ring(0x8029572a,queue,TMP)==0
 def enable_sender(self,sym):
  self.events=[];self.send_entry=sym('jr_send407')
  for page in (0x81138000,0x81101000):self.u.mem_map(page,4096)
  assert self.word(0x807418d8)==0x80201481 and not self.word(0x811110a8)
  self.args(0x807418d8);self.call(0x801af710)
  assert self.u.reg_read(UC_ARM_REG_R0)==0x81179ad8
  self.put(0x811110a8,0x81179ad8)
  def observe(u,pc,*args):
   if pc==0x802013f4:
    assert self.word(TX+24)==1 and not self.word(0x81b932d4)
    self.dst.clear()
   if pc==0x8055d1f8:assert self.word(0x81135f18)==0x81179ad8
   self.events.append(pc)
  for pc in (0x802013f4,0x801af998,0x80201480,0x8055d1f8,0x8055d15c):
   self.u.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)
  self.sent_acks=[];self.flush_entry=sym('jr_flush407')
  self.args(self.ctx,7);self.call(sym('jr_enable_tx407'))
  assert not self.u.reg_read(UC_ARM_REG_R0)
 def flush(self,gen=7,retry=1):
  self.flushing=True
  try:
   self.args(self.ctx,gen,retry);self.call(self.flush_entry)
   return self.u.reg_read(UC_ARM_REG_R0)
  finally:self.flushing=False
 def take(self,out,cap,gen):
  before=self.word(self.ctx+3840)
  self.flushing=True
  try:
   self.args(self.ctx,out,cap,gen);self.call(self.take_entry)
  finally:self.flushing=False
  if self.word(self.ctx+3840)>before:
   self.sent_acks.append(self.word(self.ctx+3840))
  return self.u.reg_read(UC_ARM_REG_R0)
 def deliver(self,out,expected):
  assert self.word(self.ctx+600)==1 and self.word(self.ctx+608)==len(expected)
  before=bytes(self.u.mem_read(out,532))
  assert self.take(out,532,8)==0xffffffff
  assert self.take(out,len(expected)-1,7)==0xffffffff
  assert bytes(self.u.mem_read(out,532))==before
  assert self.word(self.ctx+600)==1
  n=self.take(out,532,7)
  assert n==len(expected) and bytes(self.u.mem_read(out,n))==expected
  assert not self.take(out,532,7)
  self.consumed+=1
  assert self.word(self.ctx+16)==self.consumed==self.drained
  self.retired()


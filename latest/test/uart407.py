"""Execute the 4.07 registration and UART receive callback in a lab VM."""
from garmin_rx import Dispatch,R,REG,STOP,UC_HOOK_CODE,UC_ARM_REG_PC,UC_ARM_REG_SP,UC_ARM_REG_LR
from garmin_tx import UART as BASE_UART,pack
PORT=2
UART=BASE_UART+276*PORT
from stock407 import b
from unicorn import UC_HOOK_MEM_READ
CONFIG=0x81123b00+84*PORT
import struct
FIFO=R+0x8000
DESC=0x81b89280+332*PORT
RING=0x81b89200+20*PORT
class Registered(Dispatch):
 def invoke(self,entry,*args):
  u=self.u
  for r,x in zip(REG,args):u.reg_write(r,x)
  sp=R+0xf000
  if len(args)>4:u.mem_write(sp,pack(*args[4:]))
  u.reg_write(UC_ARM_REG_SP,sp);u.reg_write(UC_ARM_REG_LR,STOP|1)
  u.emu_start(entry,STOP,count=500000)
  assert u.reg_read(UC_ARM_REG_PC)==STOP and u.reg_read(UC_ARM_REG_SP)==sp
  return u.reg_read(REG[0])
 def word(self,p):return int.from_bytes(self.u.mem_read(p,4),'little')
 def __init__(self,occupied=0,setting=0):
  super().__init__()
  u=self.u
  u.mem_map(0x81b8a000,4096)
  # Clear inherited test values. Start with a present but unopened UART.
  u.mem_write(DESC,bytes(332));u.mem_write(DESC,b'\1')
  u.mem_write(0x811207e4,bytes(8))
  u.mem_map(0x81123000,4096)
  u.mem_write(0x81123b00,bytes(b[0xb88fd8:0xb88fd8+252]))
  self.irq=[]
  u.hook_add(UC_HOOK_CODE,self.register_irq,begin=0x805595e8,end=0x805595e8)
  self.invoke(0x8055be45)
  self.invoke(0x8055be05)
  self.ports=[]
  for idx in range(3):
   p=self.word(BASE_UART+276*idx)
   assert p==0x81123b00+84*idx
   name=bytes(u.mem_read(self.word(p+64),10)).decode()
   assert name=='OMAP_UART'+str(idx+1)
   self.ports.append(dict(index=idx,name=name,base=hex(self.word(p+60)),irq=self.irq[idx]))
  self.base=self.word(CONFIG+60)
  u.mem_map(self.base,4096)
  ops=self.word(CONFIG+4)
  assert self.word(ops)==0x805f7739 and self.word(ops+32)==0x805f7689
  self.opened=False
  u.hook_add(UC_HOOK_CODE,self.open_hw,begin=0x805f7688,end=0x805f7688)
  u.hook_add(UC_HOOK_CODE,self.alloc,begin=0x8028a0f4,end=0x8028a0f4)
  u.hook_add(UC_HOOK_CODE,self.tx.write,begin=0x804bd520,end=0x804bd520)
  # Stop at the return from the indirect open call, before unrelated queues.
  u.mem_map(0x81b95000,4096)
  table,lock=0x81b951a8,0x81b95920
  u.mem_write(table,pack(occupied))
  for index in range(occupied):
   u.mem_write(table+116*index+0x5e,bytes([1]))
   u.mem_write(table+116*index+0x5c,bytes([255]))
  self.invoke(0x801b0131,lock)
  self.port=self.tx.port=PORT
  u.mem_map(0x81138000,4096)
  event=struct.unpack_from("<I",b,0x468ab4)[0]+16
  u.mem_map(event&~4095,4096)
  u.mem_write(event,pack(R+0x7100))
  self.route=[]
  def observe(cpu,pc,size,user):
   self.route.append(hex(pc))
   if pc==0x801b115c:
    assert cpu.reg_read(REG[1])==16
    cpu.reg_write(REG[0],0)
    cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
  route=(0x804eb020,0x801b115c,0x802075c8,0x8056787c,0x805678a4,0x804e0578,0x8067a498)
  for pc in route:u.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)
  u.mem_map(0x81b94000,4096)
  u.mem_write(0x811207ce,b'\xff\xff')
  self.trace=[]
  def context(cpu,pc,size,user):
   if self.opened:return
   a,h,n,k=[cpu.reg_read(r) for r in REG]
   if pc==0x804e0578:
    self.trace.append([*cpu.mem_read(a,2),h,n,k]);return
   if pc==0x80646a50:
    self.trace.append([a,h,n,k]);return
   if pc==0x80566804:
    assert a==512
    cpu.mem_write(n,pack(R+0x7000))
   elif pc==0x8056876c:
    assert h==R+0x7000
    cpu.mem_write(a,pack(h))
   else:assert h==R+0x7000 and n==0 and k==128
   cpu.reg_write(REG[0],1);cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
  for pc in (0x804e0578,0x80646a50,0x80566804,0x8056876c,0x80295712):
   u.hook_add(UC_HOOK_CODE,context,begin=pc,end=pc)
  self.queue_id=None
  def capture(cpu,pc,size,user):
   self.queue_id=cpu.reg_read(REG[3])
   assert cpu.reg_read(REG[0])==PORT
  u.hook_add(UC_HOOK_CODE,capture,begin=0x8067a498,end=0x8067a498)
  from task407 import prepare
  done=prepare(self,setting)
  u.reg_write(UC_ARM_REG_SP,R+0xf000);u.reg_write(UC_ARM_REG_LR,STOP|1)
  try:u.emu_start(0x8027d13f,0x804e079e,count=500000)
  except Exception:print(hex(u.reg_read(UC_ARM_REG_PC)));raise
  done()
  assert self.route==list(map(hex,route))
  assert self.trace==[[0,PORT,768,1,0],[PORT,0,1,0]]
  assert u.reg_read(UC_ARM_REG_PC)==0x804e079e and u.reg_read(REG[0])==0
  assert self.queue_id==occupied and self.word(table)==occupied+1
  self.selected=occupied
  assert self.opened and self.word(UART+4)==1
  self.callback=self.word(CONFIG+12+32)
  assert self.callback==0x8061faed and self.word(CONFIG+12+36)==PORT
  assert self.word(DESC+4)==(PORT<<16)|self.queue_id
  assert self.word(RING+4)==0x81b89b10+1024*PORT and self.word(UART+0x68)==FIFO
  assert self.word(UART+0x58)==4096
 def alloc(self,u,pc,size,user):
  n,kind,p=[u.reg_read(r) for r in REG[:3]]
  assert n==4096 and kind==1 and p in (UART+0xd0,UART+0x64)
  u.mem_write(p,pack(FIFO if p==UART+0x64 else FIFO+4096))
  u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 def memory(self,u,pc,size,user):
  if pc==0x8028a264 and u.reg_read(REG[0]) in (FIFO,FIFO+4096):
   u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR));return
  super().memory(u,pc,size,user)
 def register_irq(self,u,pc,size,user):
  self.irq.append(u.reg_read(REG[0]))
  u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 def open_hw(self,u,pc,size,user):
  # Execute stock reset, selector lookup, divisor programming and line setup.
  # Synthetic reset-done and IRQ-controller boundary. Flat register backing
  # records writes, not UART bank switching, clock edges or pin states.
  from unicorn import UC_HOOK_MEM_WRITE
  assert u.reg_read(REG[0])==CONFIG
  arg=u.reg_read(REG[1])
  self.selector=int(u.mem_read(arg,1)[0])
  self.writes=[]
  self.divisor=None
  u.mem_write(self.base+0x58,b'\1\0')
  def irq(cpu,*args):
   assert cpu.reg_read(REG[0])==self.irq[PORT]==74
   assert cpu.mem_read(CONFIG+83,1)==b'\1'
   self.opened=True
   cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
  def program(cpu,*args):
   table=cpu.reg_read(REG[2])
   assert self.word(table)==self.selector
   self.divisor=self.word(table+4)
  def trace(cpu,access,addr,width,value,user):
   if not self.opened:self.writes.append([hex(cpu.reg_read(UC_ARM_REG_PC)),hex(addr-self.base),width,value])
  u.hook_add(UC_HOOK_CODE,irq,begin=0x805595cc,end=0x805595cc)
  u.hook_add(UC_HOOK_CODE,program,begin=0x805f79e4,end=0x805f79e4)
  # Include config RAM in the trace to check the enable flag.
  u.hook_add(UC_HOOK_MEM_WRITE,trace,begin=self.base,end=self.base+100)
  u.hook_add(UC_HOOK_MEM_WRITE,trace,begin=CONFIG,end=CONFIG+83)
 def connect(self):
  u=self.u
  self.incoming=bytearray();self.work=[];self.reads=[]
  u.hook_add(UC_HOOK_MEM_READ,self.mmio,begin=self.base,end=self.base+0x15)
  u.hook_add(UC_HOOK_CODE,self.begin_read,begin=0x805f7738,end=0x805f7738)
  u.hook_add(UC_HOOK_CODE,self.schedule,begin=0x8028ac18,end=0x8028ac18)
 def begin_read(self,u,pc,size,user):
  self.reads.append(0)
 def mmio(self,u,kind,address,size,value,user):
  assert size==2
  if address==self.base+20:data=int(bool(self.incoming))
  else:
   assert address==self.base and self.incoming
   data=self.incoming.pop(0);self.reads[-1]+=1
  u.mem_write(address,struct.pack('<H',data))
 def schedule(self,u,pc,size,user):
  queue,item,unused,fn=[u.reg_read(r) for r in REG]
  arg=self.word(u.reg_read(UC_ARM_REG_SP))
  assert queue==0x81b8bb70 and item==UART+0x74 and fn==self.callback and arg==PORT
  self.work.append((fn,arg))
  u.reg_write(REG[0],0);u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 def feed(self,raw):
  assert raw and len(raw)<1024 and not self.incoming
  self.incoming.extend(raw)
  assert self.invoke(0x8055bf8d,CONFIG)==1 and not self.incoming
 def drain(self):
  self.size=0;self.exhausted=False;self.signals=[];self.records=[];self.queued=[];self.released=False
  assert len(self.work)==1
  fn,arg=self.work.pop()
  self.invoke(fn,UART+0x74,arg)
  assert self.word(UART+0x5c)==self.word(UART+0x60)
  return self.queued

if __name__=='__main__':
 from pnd_scif import check
 import json
 from itertools import accumulate
 from pathlib import Path
 v=Registered();v.connect()
 d=bytes(range(255))
 raw=check(bytes([66,len(d)])+d,0,True)
 for i in range(17):
  v.feed(raw[:8]);v.feed(raw[8:17])
  assert not v.drain()
  v.feed(raw[17:])
  assert v.drain()==[(66,d)] and v.signals==[6]
  assert v.word(UART+0xb8)==(i+1)*len(raw)
 total=sum(v.reads)
 assert total==17*len(raw)>4096
 assert v.word(UART+0x60)==v.word(UART+0x5c)==total%4096
 assert v.word(RING)==(total%1024)*65537
 assert 4096 in accumulate(v.reads)
 report=dict(messages=v.events,route=v.route,trace=v.trace,selected_port=PORT,ports=v.ports,bytes_received=total,uart_offset=total%4096,read_sizes=v.reads.copy(),
             callback=hex(v.callback),queue_pointer=hex(v.word(CONFIG+40)),physical=False)
 # Deliberately land within one byte of the next boundary.
 for n in [255]*14+[62]:
  data=d[:n]
  packet=check(bytes([66,n])+data,0,True)
  v.feed(packet)
  assert v.drain()==[(66,data)]
 assert v.word(UART+0x60)==4095
 v.feed(raw)
 assert v.reads[-2:]==[1,len(raw)-1]
 assert v.drain()==[(66,d)] and v.signals==[6]
 assert v.word(UART+0x60)==len(raw)-1
 report.update(final_split=v.reads[-2:],total_bytes=sum(v.reads),frames=33)
 report['allocated_slots']=[v.queue_id]
 for occupied in (1,7,15):
  extra=Registered(occupied,1);extra.connect();extra.feed(raw)
  assert extra.drain()==[(66,d)] and extra.signals==[6]
  report['allocated_slots'].append(extra.queue_id)
  report["alternate_setting"]=extra.events
 print('PASS stock slot selection',report['allocated_slots'])
 # Verify the return path against the 50.01.01 receiver as well.
 import ring
 ring.rom,ring.shift,ring.copy=ring.new,0,0x1997263c
 reply=bytes([66,0])
 probe=Registered(3);probe.connect()
 probe.tx.limit=2
 events=[]
 frame=check(bytes([66,1,97]),0,True)
 for packet,status in ((frame,6),(frame[:3]+b'b'+frame[4:],21),(frame,6)):
  probe.feed(packet)
  assert probe.drain()==([] if status==21 else [(66,b'a')])
  assert probe.signals==[status]
  wire=probe.tx.finish()
  assert ring.decode(reply,wire,status)==reply
  events.append(dict(status=status,wire=wire.hex(),chunks=probe.tx.parts.copy()))
 report['cpu0_50_01_01_rx']=events
 print('PASS UART3 to 50.01.01 receiver ACK, NAK, ACK')
 Path('uart-results.json').write_text(json.dumps(report,indent=2))
 print('PASS 33 frames via registered callback, including one-byte boundary split')


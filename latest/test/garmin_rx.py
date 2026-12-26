"""Garmin 4.07 parser in an isolated ARM VM. Synthetic ring and allocator."""
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_HOOK_CODE
from unicorn.arm_const import *
from stock407 import b,digest
import struct
if not __debug__:raise RuntimeError('assertions required')
BASE=0x80100000
ENTRY=0x80567a75
R=0x25000000
DATA=R+0x1000
BLOCK=R+0x2000
STOP=R+0x3000
SIZE=1024
REG=[UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3]
class Receiver:
 def __init__(self):
  u=self.u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
  u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A8)
  span=(len(b)+4095)&~4095
  u.mem_map(BASE,span);u.mem_write(BASE,bytes(b));u.mem_protect(BASE,span,5)
  u.mem_map(R,65536)
  for pc in [0x8028a0fc,0x8028a264]:
   u.hook_add(UC_HOOK_CODE,self.memory,begin=pc,end=pc)
  self.reset()
 def memory(self,u,pc,size,user):
  a,kind,ptr,_=[u.reg_read(r) for r in REG]
  if pc==0x8028a0fc:
   assert 9<=a<=264 and kind==3 and (ptr==R+16 or ptr==R+0xefe0) and self.size==0
   self.size=a
   u.mem_write(ptr,struct.pack('<I',0 if self.exhausted else BLOCK))
  else:
   assert a==BLOCK and self.size
   u.reg_write(REG[0],BLOCK)
  u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 def reset(self,start=0):
  assert 0<=start<SIZE
  self.u.mem_write(R,struct.pack('<HHIH',start,start,DATA,SIZE))
 def indices(self):return struct.unpack('<HH',self.u.mem_read(R,4))
 def feed(self,raw):
  head,tail=self.indices()
  if len(raw)>=(SIZE-(tail-head)%SIZE):raise BufferError
  first=min(len(raw),SIZE-tail)
  self.u.mem_write(DATA+tail,raw[:first])
  if first<len(raw):self.u.mem_write(DATA,raw[first:])
  self.u.mem_write(R+2,struct.pack('<H',(tail+len(raw))%SIZE))
 def read(self,exhausted=False):
  u=self.u;self.size=0;self.exhausted=exhausted
  u.mem_write(BLOCK-8,b'\xcc'*288)
  u.mem_write(R+16,bytes(12))
  for r,val in zip(REG,[R,R+16,R+20,R+24]):u.reg_write(r,val)
  u.reg_write(UC_ARM_REG_SP,R+0xf000);u.reg_write(UC_ARM_REG_LR,STOP|1)
  u.emu_start(ENTRY,STOP,count=300000)
  assert u.reg_read(UC_ARM_REG_PC)==STOP and u.reg_read(UC_ARM_REG_SP)==R+0xf000
  handle,p,checksum=struct.unpack('<IIB',u.mem_read(R+16,9))
  assert bytes(u.mem_read(BLOCK-8,8))==b'\xcc'*8 and bytes(u.mem_read(BLOCK+self.size,8))==b'\xcc'*8
  self.status=u.reg_read(REG[0]);self.checksum=checksum
  if not self.status or checksum:return None
  assert self.status==1 and handle==p==BLOCK
  cmd,n=struct.unpack('<H2xI',u.mem_read(p,8))
  assert n+9==self.size and n<=255
  return cmd,bytes(u.mem_read(p+8,n))

class Dispatch(Receiver):
 """Execute the stock caller through the message queue submission boundary."""
 def __init__(self):
  super().__init__()
  self.u.mem_map(0x81b89000,4096)
  self.u.mem_write(0x81b89284,struct.pack('<H',37)) # synthetic queue id
  from garmin_tx import Tx
  self.tx=Tx(self.u)
  for pc in [0x8067edf0,0x80569a20,0x805698fc,0x8056696c]:
   self.u.hook_add(UC_HOOK_CODE,self.service,begin=pc,end=pc)
 def service(self,u,pc,size,user):
  a,h,n,channel=[u.reg_read(r) for r in REG]
  if pc==0x8067edf0:
   if a==0x42 and h==R+0x6000:return
   assert a in (6,21) and n==2 and channel==getattr(self,'port',0)
   self.signals.append(a)
   self.tx.begin()
   return
  elif pc==0x80569a20:
   assert h==BLOCK and int.from_bytes(u.mem_read(a,4),'little')==BLOCK
   self.released=True
  elif pc==0x805698fc:
   assert self.released and h==BLOCK and int.from_bytes(u.mem_read(a,2),'little')==getattr(self,'queue_id',37)
   cmd,length=struct.unpack('<H2xI',u.mem_read(h,8))
   assert length+8==n and self.size==n+1
   self.records.append(bytes(u.mem_read(h,n)))
   self.queued.append((cmd,bytes(u.mem_read(h+8,length))))
   self.size=0;self.released=False
  else:
   assert self.signals[-1]==21
   self.size=0
  u.reg_write(REG[0],1);u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 def drain(self):
  u=self.u
  self.size=0;self.exhausted=False;self.signals=[];self.records=[];self.queued=[];self.released=False
  u.mem_write(0x81b89200,bytes(u.mem_read(R,10)))
  u.reg_write(REG[0],0)
  u.reg_write(UC_ARM_REG_SP,R+0xf000);u.reg_write(UC_ARM_REG_LR,STOP|1)
  u.emu_start(0x8061fcb1,STOP,count=500000)
  assert u.reg_read(UC_ARM_REG_PC)==STOP and u.reg_read(UC_ARM_REG_SP)==R+0xf000
  u.mem_write(R,bytes(u.mem_read(0x81b89200,10)))
  return self.queued

if __name__=='__main__':
 from pnd_scif import check
 from pathlib import Path
 import json
 v=Dispatch();results=[]
 def encode(d):return check(bytes([0x42,len(d)])+d,0,True)
 for d in [b'x',bytes([16])*16,bytes(range(32)),bytes(range(255)),b'\xad']:
  raw=encode(d)
  v.reset(1022);v.feed(raw[:-1])
  assert not v.drain() and v.indices()[0]==1022
  v.feed(raw[-1:])
  assert v.drain()==[(66,d)] and v.signals==[6]
  assert v.indices()[0]==v.indices()[1]
  results.append(dict(length=len(d),wire=len(raw),split_at=len(raw)-1))
 raw=encode(b'abc')
 bad=raw[:3]+bytes([raw[3]^1])+raw[4:]
 v.reset();v.feed(bad+raw+raw)
 assert v.drain()==[(66,b'abc')]*2 and v.signals==[21,6,6]
 assert v.indices()[0]==v.indices()[1]
 v.reset();v.feed(raw)
 assert v.read(exhausted=True) is None
 stalled=v.indices()
 v.reset();v.feed(raw)
 assert v.read()==(66,b'abc')
 Path('garmin-rx-results.json').write_text(json.dumps(dict(stock=digest,split=results,corrupt_then_valid=v.signals,allocation_failure_indices=stalled,hardware=False),indent=2))
 print('PASS 5 SCIF to ARM split frames, checksum rejection and resync, allocation failure at',stalled)


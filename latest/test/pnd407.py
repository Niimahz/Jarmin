"""4.07 USB device VM. Modeled endpoint registers and application payloads."""
from stock407 import b
from unicorn import *
from unicorn.arm_const import *
import struct
USB=0x480ab000
CFG=0x8111106c
STOP=0x20000100
class Device:
 def __init__(self,mode=0):
  u=self.u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
  u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A8)
  u.mem_map(0x80100000,(len(b)+4095)&~4095,UC_PROT_READ|UC_PROT_EXEC)
  u.mem_write(0x80100000,bytes(b))
  for addr,size in [(USB,4096),(0x81111000,4096),(0x81178000,8192),(0x20000000,16384)]:u.mem_map(addr,size)
  self.put(0x811110a5,mode,1)
  self.put(0x81111080,64)
  self.call(0x8055d808)
  u.hook_add(UC_HOOK_MEM_READ,self.read,begin=USB,end=USB+4095)
  u.hook_add(UC_HOOK_MEM_WRITE,self.write,begin=USB,end=USB+4095)
  self.src=bytearray();self.dst=bytearray()
 def put(self,a,n,w=4):self.u.mem_write(a,n.to_bytes(w,'little'))
 def call(self,pc):
  u=self.u
  u.reg_write(UC_ARM_REG_SP,0x20003000);u.reg_write(UC_ARM_REG_LR,STOP|1)
  u.emu_start(pc|1,STOP,count=50000)
  assert u.reg_read(UC_ARM_REG_PC)==STOP and u.reg_read(UC_ARM_REG_SP)==0x20003000
 def read(self,u,kind,a,w,v,user):
  if a in (USB+32,USB+36):
   assert a==self.rx and len(self.src)>=w
   u.mem_write(a,bytes(self.src[:w]));del self.src[:w]
 def write(self,u,kind,a,w,v,user):
  if a in (USB+32,USB+40,USB+44):
   assert a==self.tx
   self.dst.extend(v.to_bytes(w,'little'))
 def descriptor(self,kind,n):
  self.src=bytearray(struct.pack('<4H',0x680,kind<<8,0,n));self.dst.clear()
  self.rx=self.tx=USB+32
  self.put(USB+0x108,8,2)
  self.call(0x8055d348)
  assert not self.src and len(self.dst)<=n
  return bytes(self.dst)
 def word(self,p):return int.from_bytes(self.u.mem_read(p,4),'little')
 def configure(self,mps,port=0,registration=None):
  assert mps==512
  self.rx=USB+36;self.tx=USB+44
  u=self.u;u.mem_map(0x81b8f000,0x5000)
  if registration is None:self.put(0x81b8f020,1,1)
  self.put(0x20003000,0x20000400)
  if registration is not None:
   if not registration(self):raise RuntimeError("registration failed: quarantine USB state")
  else:
   for reg,x in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),(1,0,0,port)):u.reg_write(reg,x)
   self.call(0x80688d98)
   assert u.reg_read(UC_ARM_REG_R0)==0
  assert [self.word(CFG+i) for i in (4,8,12,16)]==[0x804d13b1,0x81b93040,0x804d140d,0x81b93054]
  self.recv=self.word(CFG+8);self.send=self.word(CFG+16)
  assert self.word(self.recv+4)==self.word(self.send+4)==4096
  self.put(CFG+24,mps);self.put(CFG+32,mps)
  self.completed=[];self.pending=None
  u.hook_add(UC_HOOK_CODE,self.observe,begin=0x804d13ca,end=0x804d13ca)
 def observe(self,u,pc,size,user):
  # Record the assembled bytes before stock application filtering.
  self.completed.append(bytes(u.mem_read(self.word(self.recv+8),self.word(self.recv))))
 def stage(self,data):
  # Supply a ready TX record in place of the application producer.
  assert not self.word(self.send) and 0<len(data)<=4096
  p=self.word(self.send+8)
  self.u.mem_write(p,data);self.put(self.send,len(data))
  self.put(self.send+12,p);self.put(self.send+16,0,1)
 def receive(self,data):
  assert len(data)<=512 and not self.src
  self.src.extend(data);self.put(USB+24,len(data),2)
  self.call(0x8055d210)
  assert not self.src
 def transmit(self):
  self.dst.clear();self.call(0x8055d15c)
  return bytes(self.dst)


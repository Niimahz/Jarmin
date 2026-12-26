"""Strict test-only callbacks. Never linked into the receiver."""
import os,struct,threading,time
from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_LR,UC_ARM_REG_PC
def pack(*words):return struct.pack('<'+'I'*len(words),*words)
class Services:
 def __init__(self,u,ram):
  self.calls=[];self.locks={}
  self.u=u;self.owner=threading.get_ident();self.deny=None
  self.profile=ram+0xa000;self.boot=ram+0xb000;self.heap=ram+0x10000
  self.tables=[ram+0xc000,ram+0xd000,ram+0xe000]
  self.base=ram+0x9000
  self.names=['admit','scheduler','entropy_test','thread_id','entropy','unused','create','destroy','lock','unlock','try','clock']
  for idx,name in enumerate(self.names):
   addr=self.base+idx*4
   u.mem_write(addr,b'\x70\x47')
   u.hook_add(UC_HOOK_CODE,self.handle,begin=addr,end=addr)
 def handle(self,u,pc,size,user):
  name=self.names[(pc-self.base)//4];self.calls.append(name)
  arg=u.reg_read(UC_ARM_REG_R0)
  if name=='unused':raise AssertionError(hex(u.reg_read(UC_ARM_REG_LR)))
  if name=='admit':value=int(arg==self.profile)
  if name in ('scheduler','thread_id'):value=int(threading.get_ident()==self.owner)
  if name=='entropy_test':value=int(len(os.urandom(16))==16)
  if name=='entropy':
   n=u.reg_read(UC_ARM_REG_R2);assert 0<n<=256
   u.mem_write(u.reg_read(UC_ARM_REG_R1),os.urandom(n));value=1
  if name=='create':
   value=max(self.locks,default=0)+1;self.locks[value]=threading.Lock()
  if name in ('lock','try'):value=int(not self.locks[arg].acquire(False))
  if name=='unlock':self.locks[arg].release();value=0
  if name=='destroy':assert not self.locks.pop(arg).locked();value=0
  if name=='clock':
   now=time.monotonic_ns()//1000000;value=now&0xffffffff;u.reg_write(UC_ARM_REG_R1,now>>32)
  u.reg_write(UC_ARM_REG_R0,0 if name==self.deny else value)
  u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 def install(self):
  gate,sched,test,tid,entropy,unused,create,destroy,lock,unlock,attempt,clock=[self.base+4*i+1 for i in range(len(self.names))]
  self.u.mem_write(self.profile,pack(gate,self.profile,1,56,self.profile,tid,unused,entropy,*([unused]*8),1000,sched,test))
  for i,(ptr,size) in enumerate(zip(self.tables,(40,60,44))):
   functions=[unused]*(size//4-2)
   if not i:functions[0]=tid
   if i==1:functions[:5]=[create,destroy,lock,unlock,attempt];functions[9]=clock
   self.u.mem_write(ptr,pack(1,size,*functions))
  self.u.mem_write(self.boot,pack(1,20,self.boot+64,self.boot+128,self.boot+160))
  self.u.mem_write(self.boot+128,pack(0,unused,unused,unused,tid))
  self.u.mem_write(self.boot+160,pack(0,unused,unused))
  self.u.mem_write(self.boot+64,pack(1,32,*self.tables,self.heap,0x8000,0))


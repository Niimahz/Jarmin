"""Execute state message producer and GARMIN task dequeue with modeled scheduler."""
from garmin_rx import REG,R,UC_ARM_REG_SP,UC_ARM_REG_PC,UC_ARM_REG_LR,UC_HOOK_CODE
from garmin_tx import TASK,pack
from stock407 import b
from unicorn.arm_const import UC_ARM_REG_R4
import struct
Q=R+0x7200
def prepare(v,setting):
 u=v.u
 assert b[0x7beb5c:0x7beb62]==b'GARMIN'
 assert struct.unpack_from('<I',b,0x7beb64)[0]==0x8027d109
 assert b[0x7beb70:0x7beb72]==bytes([24,10])
 assert v.word(0x81135f18)==TASK
 u.mem_map(0x81111000,4096)
 u.mem_write(0x811381d0,pack(TASK))
 u.mem_write(TASK+8,pack(Q))
 u.mem_write(TASK+18,bytes([9,10,24,9]))
 assert u.mem_read(0x811381b6,1)==bytes(1)
 # Execute the initial state stores up to the first subsystem call.
 u.reg_write(UC_ARM_REG_SP,R+0xf000)
 u.emu_start(0x80559f27,0x8027d802,count=64)
 assert u.reg_read(UC_ARM_REG_PC)==0x8027d802
 assert u.mem_read(0x811381b6,1)==bytes([9])
 v.events=[['init',9]]
 def services(cpu,pc,size,user):
  a,h=[cpu.reg_read(r) for r in REG[:2]]
  if pc==0x8028a648:
   assert a==TASK and v.word(h)==0
   v.events.append(['submit',cpu.mem_read(h+4,1)[0]])
   return
  if pc==0x804eb004:
   v.events.append(['dispatch',cpu.mem_read(0x811381b6,1)[0],a])
   return
  if pc==0x80249f58:
   assert a==0x102b and cpu.reg_read(REG[2])==1
   cpu.mem_write(h,bytes([setting]))
   v.events.append(['read',a,setting])
  if pc in (0x80249fc8,0x8024a258):assert a==0x102b
  if pc==0x801afda8:
   assert a==TASK and h==2
   cpu.mem_write(TASK+4,pack(v.word(TASK+4)|h))
  cpu.reg_write(REG[0],0)
  cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
 hooks=[u.hook_add(UC_HOOK_CODE,services,begin=p,end=p) for p in
        (0x80249f58,0x80249fc8,0x8024a258,0x8028a648,0x804eb004,0x801ae808,0x801ae818,0x801afda8)]
 # Resume at the initialization tail with the modeled mode byte.
 u.reg_write(UC_ARM_REG_SP,R+0xf000)
 from unicorn.arm_const import UC_ARM_REG_R7
 u.reg_write(UC_ARM_REG_R7,0x81111050)
 u.emu_start(0x804eb517,0x804eb536,count=5000)
 assert u.reg_read(UC_ARM_REG_PC)==0x804eb536
 state=int(setting!=0)
 expected=[['init',9],['read',0x102b,setting],['submit',state]]
 assert v.events==expected,v.events
 assert u.mem_read(TASK+21,1)==bytes(1) and v.word(TASK+4)==2
 assert u.mem_read(Q+216,5)==pack(0)+bytes([state])
 def done():
  assert v.events==expected+[['dispatch',9,state]]
  assert u.mem_read(TASK+18,1)==bytes(1) and v.word(TASK+4)==0
  assert u.mem_read(0x811381b6,1)==bytes([state])
  for h in hooks:u.hook_del(h)
 u.reg_write(UC_ARM_REG_R4,v.word(TASK+4))
 return done


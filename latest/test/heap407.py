"""Garmin handle lifecycle on a modeled backing arena. No hand-built handles."""
from pnd_queue407 import Queue,DATA,register,ELFFile,UC_HOOK_CODE,UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_PC,UC_ARM_REG_LR
import struct
class Heap(Queue):
 def arena(self):
  self.base=self.word(0x8028a1a4)
  assert self.base+88==self.word(0x805048a0)
  self.u.mem_map(self.base&~4095,4096)
  self.args(self.base+24);self.call(0x801b0130)
  self.blocks=[];self.freed=[];self.exhaust=False
  for x in (0x8067c3a8,0x80289f34):
   self.u.hook_add(UC_HOOK_CODE,self.service,begin=x,end=x)
 def service(self,u,pc,*args):
  if hasattr(self,"blocks") and pc in (0x8028a0fc,0x8028a1bc):return
  if pc not in (0x8067c3a8,0x80289f34):
   return super().service(u,pc,*args)
  a=u.reg_read(UC_ARM_REG_R0)
  assert self.word(self.base+32)==self.word(0x81135f18)
  result=0
  if pc==0x8067c3a8:
   assert u.reg_read(UC_ARM_REG_R1)==3 and 40<=a<=552
   assert not self.live
   if not self.exhaust:
    self.length=a-8
    result=0x22002008+640*len(self.blocks)
    assert result+a<=0x22003000
    self.put(result-8,2)
    self.current=result;self.live=True;self.blocks.append(result)
  else:
   assert self.live and self.current==a and self.word(a)==a+8 and not self.word(a+4)
   assert not self.word(self.base+88)
   self.live=False;self.frees+=1;self.freed.append(a)
   self.put(a-8,0)
  u.reg_write(UC_ARM_REG_R0,result);u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
v=Heap();v.descriptor(2,64);v.configure(512,registration=register);v.install()
with open('pnd407-arm.LAB.elf','rb') as f:
 table=ELFFile(f).get_section_by_name('.symtab')
 def entry(name):return table.get_symbol_by_name(name)[0]['st_value']
 v.bind_receiver(entry('jr_receive407'),DATA,entry('jr_bind407'))
 v.route_consumer(entry)
 v.route_producer(entry('jr_enqueue407'))
# Begin the deeper heap test after the modeled control handshake.
v.start_session(bytes,struct.pack('<III',0,5,0))
v.arena()
for seq,n in enumerate((0,1,475,476,477,512),1):
 msg=b'JIO1'+bytes([3,1,129,0])+struct.pack('>III',7,0,n)+bytes([seq])*n
 packet=struct.pack('<III',20,0x4a52,4+len(msg))+struct.pack('>I',seq)+msg
 for i in range(0,len(packet),512):v.receive(packet[i:i+512])
 if len(packet)==512:v.receive(b'')
 assert not v.word(v.base+88) and not v.word(v.ctx+20)
 v.deliver(0x20001e00,msg)
 assert not v.word(v.base+88) and not v.word(v.base+32)
 assert not v.word(v.word(0x81135f18)+36)
v.exhaust=True
v.receive(packet[:512]);v.receive(packet[512:])
assert not v.live and v.blocks==v.freed and len(v.blocks)==v.routed==6
assert v.word(v.base+92)==1 and v.signal==6 and not v.word(v.base+88)
print('PASS six native handle lifecycles, heap count returned to zero, exhaustion rejected')


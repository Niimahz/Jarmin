"""VM faults at the task/port boundary. No manual receive or retirement."""
from pnd_queue407 import Queue,DATA,register,ELFFile,Device,UC_HOOK_CODE,UC_ARM_REG_LR,UC_ARM_REG_PC,UC_ARM_REG_R0,UC_ARM_REG_R1
import struct
message=b'JIO1'+bytes([3,1,129,0])+struct.pack('>III',7,0,0)
def packet(seq):
 return struct.pack('<III',20,0x4a52,24)+struct.pack('>I',seq)+message
v=Queue();v.descriptor(2,64);v.configure(512,registration=register);v.install()
with open('pnd407-arm.LAB.elf','rb') as f:
 table=ELFFile(f).get_section_by_name('.symtab')
 def entry(name):return table.get_symbol_by_name(name)[0]['st_value']
 v.bind_receiver(entry('jr_receive407'),DATA,entry('jr_bind407'))
 v.route_producer(entry('jr_enqueue407'))
 v.route_consumer(entry)
 notify=entry('jr_notify407')&~1
 space_entry=entry('jr_space407')
 receipt=entry('jr_credit407')
v.start_session(bytes,struct.pack('<III',0,5,0))
attempts=[];delays=[]
def inject(u,pc,*args):
 if pc==notify:
  attempts.append(v.word(v.ctx+48))
  if len(attempts)==1:u.reg_write(UC_ARM_REG_R1,1)
  return
 if pc==0x801b083c:
  assert u.reg_read(UC_ARM_REG_R0)==2 and not v.word(v.app+24)
  assert v.live and v.word(v.ctx+48)==attempts[0] and not v.drained
  delays.append(2)
 u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
for pc in (notify,0x80289d90,0x801b083c):
 v.u.hook_add(UC_HOOK_CODE,inject,begin=pc,end=pc)
out=0x20001e00
v.receive(packet(1))
assert attempts==[v.current]*2 and delays==[2] and v.drained==1
def space(gen=7):
 v.args(v.ctx,gen);v.call(space_entry)
 return v.u.reg_read(UC_ARM_REG_R0)
def take(expected):
 before=bytes(v.u.mem_read(out,532))
 assert v.take(out,len(expected)-1,7)==v.take(out,532,8)==0xffffffff
 assert before==bytes(v.u.mem_read(out,532))
 assert v.take(out,532,7)==len(expected)
 assert bytes(v.u.mem_read(out,len(expected)))==expected
def credit(done):
 buf=0x20001400
 v.args(v.ctx,buf,32);v.call(receipt)
 assert v.u.reg_read(UC_ARM_REG_R0)==(32 if done else 0)
 if done:
  raw=bytes(v.u.mem_read(buf,32))
  assert int.from_bytes(raw[8:12],'big')==done
  assert raw[16:20]==bytes([126,1,0,0]) and int.from_bytes(raw[20:24],'big')==7
assert space()==5 and space(8)==0xffffffff
credit(0)
v.receive(packet(2))
assert space()==4 and v.word(v.ctx+600)==2
# A replay must leave the previous two messages untouched.
Device.receive(v,packet(1))
v.process_event(0x100)
assert not v.live and not v.word(v.app+24) and space()==4
assert v.word(v.ctx+608)==0xffffffff and v.word(v.ctx+16)==2
assert len(attempts)==4
take(message);credit(1);take(message);credit(2)
assert not v.take(out,532,7) and delays==[2] and v.drained==3
print('PASS OEM retry, two unread results preserved across replay')
def payload(seq):
 n=(512,0,475,476,1,477,127,511)[seq%8]
 return b'JIO1'+bytes([3,1,129,0])+struct.pack('>III',7,0,n)+bytes((seq+13*i)%256 for i in range(n))
def send(seq):
 msg=payload(seq)
 raw=struct.pack('<III',20,0x4a52,len(msg)+4)+struct.pack('>I',seq)+msg
 for j in range(0,len(raw),512):v.receive(raw[j:j+512])
 if len(raw)==512:v.receive(b'')
 assert not v.live
 return msg
expected=[]
for seq in range(3,9):
 expected.append(send(seq))
 assert space()==6-len(expected)
assert space()==0 and v.word(v.ctx+16)==8
free=v.frees
send(9)
assert v.frees==free+1 and v.word(v.ctx+616)==1 and v.word(v.ctx+16)==8
assert v.bind_live(32)==0xffffffff
# Reject stale generation even if a caller mistakenly edits the active epoch.
v.put(v.ctx+12,8)
assert space(8)==0xffffffff and v.take(out,532,8)==0xffffffff
v.put(v.ctx+12,7)
# Release one slot then retransmit the skipped sequence. Subsequent sends
# obey the local space check. This test does not model a radio ACK link.
for seq in range(9,75):
 take(expected.pop(0))
 assert space()==1
 credit(seq-6)
 expected.append(send(seq))
 assert space()==0 and v.word(v.ctx+16)==seq
for msg in expected:take(msg)
credit(74)
assert space()==6 and not v.take(out,532,7) and v.word(v.ctx+616)==1
assert not v.live and v.frees==77 and v.drained==75
assert v.word(v.ctx+612)==2
for offset,bad in ((612,6),(600,7)):
 old=v.word(v.ctx+offset);v.put(v.ctx+offset,bad)
 assert space()==0xffffffff and v.take(out,532,7)==0xffffffff
 v.put(v.ctx+offset,old)
print('PASS 72 variable payloads, six slots, 12 wraps, full rejection, manual retry, stale epoch, corrupt indices')


"""Exercise stock producer error cleanup with the VM-only enqueue adapter."""
from pnd_queue407 import Queue,DATA,register,ELFFile,Device
from native_queue407 import RX,TMP
import struct
message=b'JIO1'+bytes([3,1,129,0])+struct.pack('>III',7,0,0)
def frame(channel):
 return struct.pack('<III',20,channel,24)+struct.pack('>I',1)+message
v=Queue();v.descriptor(2,64);v.configure(512,registration=register);v.install()
with open('pnd407-arm.LAB.elf','rb') as f:
 table=ELFFile(f).get_section_by_name('.symtab')
 def entry(name):return table.get_symbol_by_name(name)[0]['st_value']
 v.bind_receiver(entry('jr_receive407'),DATA,entry('jr_bind407'))
 v.route_producer(entry('jr_enqueue407'))
v.start_session(bytes,struct.pack('<III',0,5,0))
def push(i):
 v.put(TMP,i);v.put(TMP+4,32)
 assert v.ring(0x8029578a,RX,TMP)==1
def pop():
 assert v.ring(0x8029572a,RX,TMP)==1
 return v.word(TMP),v.word(TMP+4)
def binding():return tuple(v.word(v.ctx+n) for n in (20,24,48))
for i in range(32):push(i+1)
base=v.frees
Device.receive(v,frame(0x4a52))
assert v.frees==base+1 and not v.live and not v.signal and binding()==(0,0,0)
assert [pop() for i in range(32)]==[(i+1,32) for i in range(32)]
# A separate, already held lease must survive rejection of another record.
assert not v.bind_live(32)
held=binding()
Device.receive(v,frame(0x4a52))
assert binding()==held and not v.live and not v.signal and v.frees==base+2
assert not v.word(RX+24)
# Use a fresh context to isolate the foreign-channel check.
v.u.mem_map(0x22003000,4096)
v.ctx+=8192
v.u.mem_write(v.ctx,bytes(v.u.mem_read(v.ctx-8192,3848)))
for x in (20,24,48):v.put(v.ctx+x,0)
Device.receive(v,frame(0x1234))
assert binding()==(0,0,0) and v.live and v.signal==1
assert pop()==(v.current,32) and v.frees==base+2 and v.routed==3
print('PASS full queue rollback, busy binding preservation, foreign channel passthrough')


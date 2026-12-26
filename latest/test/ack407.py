"""ARM control receipts with full TX ring and allocation failures."""
from pnd_queue407 import Queue,DATA,register,ELFFile
from native_queue407 import TX,TMP
import struct
msg=b'JIO1'+bytes([3,1,129,0])+struct.pack('>III',7,0,0)
out=0x20001e00
v=Queue();v.descriptor(2,64);v.configure(512,registration=register);v.install()
with open('pnd407-arm.LAB.elf','rb') as f:
 table=ELFFile(f).get_section_by_name('.symtab')
 def entry(name):return table.get_symbol_by_name(name)[0]['st_value']
 v.bind_receiver(entry('jr_receive407'),DATA,entry('jr_bind407'))
 v.route_producer(entry('jr_enqueue407'));v.route_consumer(entry)
 v.enable_sender(entry)
v.start_session(bytes,struct.pack('<III',0,5,0))
def feed(seq):
 v.receive(struct.pack('<III',20,0x4a52,24)+struct.pack('>I',seq)+msg)
def consume():
 assert v.take(out,532,7)==20 and bytes(v.u.mem_read(out,20))==msg
def receipt(seq):
 assert not v.word(TX+24) and v.word(v.ctx+3840)==seq
 assert not v.word(0x81b932cc+8)
 wire=bytes(v.dst)
 assert v.events[-3:]==[0x8055d1f8,0x8055d15c,0x801af998],v.events
 assert len(wire)==36 and wire[20]==0x7e and int.from_bytes(wire[12:16],'big')==seq
 assert not v.live and not v.word(TX+24)
 assert not v.take(out,532,7) and not v.word(TX+24)
for seq in (1,2):
 feed(seq);consume()
 assert not v.word(TX+24)
feed(3)
for i in range(32):
 v.put(TMP,i+1);v.put(TMP+4,40)
 assert v.ring(0x8029578a,TX,TMP)==1
free=v.frees
consume()
assert v.word(v.ctx+3844)==0xfffffffd and v.frees==free+1 and not v.live
assert not v.word(v.ctx+3840) and not v.word(0x81b932cc+8)
for i in range(32):
 assert v.ring(0x8029572a,TX,TMP)==1 and v.word(TMP)==i+1
assert v.take(out,532,8)==0xffffffff and not v.word(TX+24)
assert not v.take(out,532,7)
receipt(3)
for seq in (4,5):
 feed(seq);consume()
feed(6)
v.fail=True;consume()
assert v.word(v.ctx+3844)==0xfffffffe and not v.live and not v.word(TX+24)
v.fail=False
assert not v.take(out,532,7)
receipt(6)
assert v.flush(8)==0xffffffff and not v.flush(7,0)
assert v.flush()==1
receipt(6)
assert not v.word(v.word(0x81135f18)+36)
print('PASS full TX ring preserved, failed allocation retried, stale generation rejected, replay on request')
assert v.events.count(0x802013f4)==3
assert v.events.count(0x801af998)==6
assert v.word(0x81135f18)==0x81b94b40 and not v.word(0x81179adc)
baseline=(list(v.events),v.frees,list(v.tx_alloc))
for addr,width,bad in [(0x811110a8,4,0),(0x811110a8,4,0x81b94b40),
                       (0x811110a5,1,1),(0x8111106d,1,1),(0x81120802,1,0),
                       (TX+4,4,0),(TX+16,4,1),(TX+20,4,16)]:
 old=bytes(v.u.mem_read(addr,width))
 v.put(addr,bad,width)
 assert v.flush()==0xffffffff
 assert not v.word(TX+24) and baseline==(v.events,v.frees,v.tx_alloc)
 v.u.mem_write(addr,old)
print('PASS eight invalid endpoint and queue states rejected before allocation')


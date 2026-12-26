"""Selected stock SH FIFO primitives, virtual USB peer and packet boundaries."""
from run_bulk import BUF
from pipe_events import run
import ctypes as C
import hashlib
class Receipt(C.Structure):
 _fields_=[(name,C.c_uint32) for name in ('generation','serial','endpoint','drained')]
callback=C.CFUNCTYPE(C.c_int,C.c_uint32,C.c_uint8,C.c_void_p,C.c_size_t,C.c_int,C.POINTER(C.c_size_t),C.c_uint32,C.POINTER(Receipt))
class Peer:
 def __init__(self,native,delta,gen,complete):
  self.complete=complete
  self.native,self.delta,self.gen=native,delta,gen
  self.received=bytearray()
  self.pending=bytearray()
  self.events=[];self.completions=[]
 def io(self,gen,ep,buf,n,t,used,serial,receipt):
  assert gen==self.gen and 0<n<=512
  assert serial==len(self.events)+1
  submitted=(gen,serial,ep)
  incoming=bool(ep&128)
  table=BUF+1024+(256 if incoming else 0)+64
  pipe=self.native.rd(table,2)
  cfg=self.native.rd(table+2,2)
  packet=self.native.rd(table+6,2)&2047
  assert pipe==(2 if incoming else 1) and cfg&143==ep and packet in (64,512)
  assert t==(20 if incoming else 0)
  payload=bytes(self.pending[:n]) if incoming else C.string_at(buf,n)
  actual,record=run(self.native.rom,self.delta,pipe,cfg,packet,n,payload)
  self.completions.append(record)
  if self.complete(ep,pipe,record["status"],record["actual"],n,used):return -1
  assert actual is not None and used[0]==len(actual)
  if incoming:
   C.memmove(buf,bytes(actual),len(actual))
   del self.pending[:len(actual)]
  else:self.received.extend(actual)
  receipt[0]=Receipt(*submitted,1)
  self.events.append([ep,n,len(actual),hashlib.sha256(actual).hexdigest()])
  return 0

def exercise(call,u,client,out,device,size):
 data=bytes((i*37+16)%256 for i in range(size))
 reply=bytes((i*17+97)%256 for i in range(size))
 device.pending.extend(reply)
 u.mem_write(out,data)
 assert call('jr_front_send',client,out,size)==size
 assert device.received==data
 got=bytearray()
 while len(got)<size:
  u.mem_write(out,b'\xcc'*512)
  k=call('jr_front_read',client,out,512,20)
  assert 0<k<=512
  got.extend(u.mem_read(out,k))
  assert bytes(u.mem_read(out+k,512-k))==b'\xcc'*(512-k)
 assert got==reply and not device.pending
 assert call('jr_front_read',client,out,512,20)==0


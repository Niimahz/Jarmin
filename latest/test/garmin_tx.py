"""Stock 4.07 transmitter with a modeled UART write boundary."""
import struct
from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_PC
from garmin_rx import REG,STOP,R,Receiver
UART=0x81ba1694
BUF=0x81b888d0
TASK=R+0x4000
WORKER=TASK+256
CONFIG=R+0x5000
SEND=0x8067edf1
def pack(*args):return struct.pack('<'+'I'*len(args),*args)
class Tx:
 def __init__(self,u,shared=False,port=0):
  self.u=u
  self.port=port
  for page in [0x81b88000,0x81b8b000,0x81120000,0x81ba1000]+([] if shared else [0x81135000]):
   u.mem_map(page,4096)
  if shared:
   u.mem_map(0x81b89000,4096);u.mem_map(CONFIG,4096)
  else:u.mem_write(0x81135f18,pack(TASK,0,0,0,WORKER))
  u.mem_write(0x811207e4+port,b'\1\0\0\0\1')
  u.mem_write(UART+276*port,pack(CONFIG,1,0,0,0,0,0,0,0,0xd4475b83))
  u.mem_write(CONFIG+36,pack(2))
  self.limit=16
  self.data=bytearray();self.parts=[]
  u.hook_add(UC_HOOK_CODE,self.write,begin=0x804bd618,end=0x804bd618)
 def write(self,u,pc,size,user):
  port,src,n=[u.reg_read(r) for r in REG[:3]]
  assert port==self.port and src==BUF+524*port+4+len(self.data) and 0<n<=517
  k=min(self.limit,n)
  self.data.extend(u.mem_read(src,k));self.parts.append(k)
  u.reg_write(REG[0],k);u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 def begin(self):
  self.data.clear();self.parts.clear()
 def finish(self):
  count=int.from_bytes(self.u.mem_read(BUF+524*self.port,4),'little')
  assert count==len(self.data) and bytes(self.data)==bytes(self.u.mem_read(BUF+524*self.port+4,count))
  assert self.u.mem_read(UART+276*self.port+8,4)==bytes(4)
  return bytes(self.data)
 def send(self,cmd,payload):
  assert 0<len(payload)<=255
  self.begin()
  u=self.u
  u.mem_write(R+0x6000,payload)
  for reg,val in zip(REG,(cmd,R+0x6000,len(payload),self.port)):u.reg_write(reg,val)
  u.reg_write(UC_ARM_REG_SP,R+0xf000);u.reg_write(UC_ARM_REG_LR,STOP|1)
  u.emu_start(SEND,STOP,count=500000)
  assert u.reg_read(UC_ARM_REG_PC)==STOP and u.reg_read(UC_ARM_REG_SP)==R+0xf000
  return self.finish()
if __name__=='__main__':
 import ring,json
 from pathlib import Path
 from garmin_rx import Dispatch
 v=Dispatch();tx=v.tx
 ring.rom,ring.shift,ring.copy=ring.old,-0x494,0x19972260
 rows=[]
 for n in (1,15,16,17,32,127,128,254,255):
  for d in (bytes(range(n)),b'\x10'*n):
   raw=tx.send(66,d)
   assert ring.decode(d,raw)==d
   rows.append(dict(n=n,wire=len(raw),chunks=tx.parts.copy()))
 raw=tx.send(66,b'\xad')
 assert raw[-4:]==b'\x10\x10\x10\x03'
 assert ring.decode(b'\xad',raw)==b'\xad'
 from pnd_scif import check
 frame=check(bytes([66,1,0x61]),0,True)
 damaged=frame[:3]+b'b'+frame[4:]
 v.feed(damaged)
 assert v.drain()==[] and v.signals==[21]
 assert ring.decode(bytes([66,0]),tx.finish(),21)==bytes([66,0])
 print('PASS stock NAK decoded by CPU0 after damaged frame')
 Path('garmin-tx-results.json').write_text(json.dumps(rows,indent=2))
 print('PASS 19 stock Garmin TX to CPU0 RX cases, modeled UART')


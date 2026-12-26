import sys,ctypes as C,tempfile,subprocess,zipfile,json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'test/stock_model'))
from stock_media import member,manifest,sha
from run_bulk import Bulk,BUF
from run_host import EXPECTED
if not __debug__:raise RuntimeError
old=member('MAIN_APL_CPU0.mbi')
with zipfile.ZipFile(sys.argv[2]) as z:new=z.read('MAIN_APL_CPU0.mbi')
assert sha(old)==manifest['MAIN_APL_CPU0.mbi']['50.00.07'] and sha(new)==EXPECTED
R=0x1c06c7c8
class Ring(Bulk):
 step_limit=60000 # DLE expansion for 255 bytes
 def step(self):
  if self.pc==copy:
   dst,src,n=self.r[4:7]
   for i in range(n):self.w(dst+i,1,self.rd(src+i,1))
   self.pc=self.pr;return
  if self.pc==0x19980e64+shift:
   assert self.r[5]==1
   self.signals+=1;self.r[0]=0;self.pc+=2;return
  super().step()
cb=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_size_t,C.c_void_p)
def decode(data,transmitted=None,command=0x42):
 body=bytes([command,len(data)])+data
 body+=bytes([(-sum(body))&255])
 wire=b'\x10'+body.replace(b'\x10',b'\x10\x10')+b'\x10\x03'
 if transmitted is not None:
  assert transmitted==wire
  wire=transmitted
 v=Ring(rom);v.regions.extend([(R,R+1032),(0x1c0564e8,0x1c056510)])
 v.signals=0;v.w(R,4,1018);v.w(R+4,4,1018);v.w(0x1c0564f8,4,3)
 for i in range(0,len(wire),127):
  block=wire[i:i+127]
  for k,b in enumerate(block):v.w(BUF+600+k,1,b)
  v.invoke(0x19980e2c+shift,0,5,BUF+600,len(block))
 assert v.signals==(len(wire)+126)//127
 v.invoke(0x19980f24+shift,BUF)
 assert v.r[0]==len(data)+2 and v.rd(R,4)==v.rd(R+4,4)
 decoded=bytes(v.rd(BUF+i,1) for i in range(len(data)+2))
 assert decoded==body[:-1]
 return decoded[2:]
# Synthetic RTOS handles. No device queue IDs inferred from the fixtures.
Q,D,L,N,P=[BUF+x for x in (1024,1280,1536,1792,1856)]
class Send(Bulk):
 def step(self):
  p=self.pc;r=self.r
  if p in (0x1998aa08+shift,0x1998ab36+shift):
   self.locks.append(p-shift);r[0]=0;self.pc+=2;return
  if p==self.rpc:
   assert r[4:7]==[BUF+4,0,self.frame] and self.rd(r[15]+4,4)==4
   self.reply=self.rd(r[15],4);self.events.append('rpc')
  if p in (self.rpc-0x15e,self.rpc+0x8e,self.os+0x41308,self.os+0x4131a):
   self.events.append({self.rpc-0x15e:'lock',self.rpc+0x8e:'unlock',self.os+0x41308:'wait',self.os+0x4131a:'ack'}[p])
   assert r[4]==(12 if p in (self.rpc-0x15e,self.rpc+0x8e) else 11)
   if p==self.os+0x41308:
    assert self.message is not None
    if self.fault=='wait':
     r[0]=0xffffffff;self.pc+=2;return
    self.w(self.reply,4,self.result)
   r[0]=0;self.pc+=2;return
  if p in (self.os+0x3c806,self.os+0x3c75a,self.os+0x3c7b0):
   assert r[4]==Q and r[5]==10
   r[0]=int(self.fault=='full' and p==self.os+0x3c806);self.pc=self.pr;return
  if p==self.free:
   assert r[4] in self.owned
   self.owned.remove(r[4]);self.pc=self.pr;return
  if p==self.log:
   self.pc=self.pr;return
  if p==self.alloc:
   assert r[4] in (12,32)
   ptr=N if r[4]==12 else P
   r[0]=0 if self.fault=='alloc'+str(r[4]) else ptr
   if r[0]:self.owned.add(ptr)
   self.pc=self.pr;return
  if p==copy:
   dst,src,n=r[4:7];assert n==32
   for i in range(n):self.w(dst+i,1,self.rd(src+i,1))
   self.pc=self.pr;return
  if p in (self.os+0x3ca0c,self.os+0x3ca3e):
   assert r[4:6]==[10,N] and self.rd(N+4,2)==255 and self.rd(N+8,4)==P
   a=[self.rd(P+i,4) for i in range(0,32,4)]
   assert a==[0,1,0,self.frame,self.length,self.reply,4,0],a
   self.message=bytes(self.rd(a[3]+i,1) for i in range(a[4]))
   self.events.append('enqueue')
   rejected=self.fault=='reject' or (self.fault=='retry' and p==self.os+0x3ca0c)
   r[0]=0xffffffff if rejected else 0
   if not rejected:
    assert self.owned=={N,P}
    self.owned.clear() # ownership passes to the modeled RTOS
   self.pc+=2;return
  return super().step()
def run_send(data,result,fault=None,native=None):
 if len(data)>255:raise ValueError('payload length')
 v=Send(rom) if native is None else native();v.frame=BUF+512;v.regions.append((0x1c082794,0x1c082794+32))
 v.w(0x1c082794+16,4,1);v.w(BUF,4,BUF+4);v.result=result;v.locks=[]
 v.rpc=0x199f09fe if shift else 0x199f0eb2
 v.os=0x19900000+(0 if shift else 0x168)
 v.alloc=v.rd(v.os+0x3cb20,4)
 v.free=v.rd(v.os+0x3cb50,4);v.log=v.rd(v.os+0x3cb5c,4)
 v.owned=set();v.fault=fault
 v.events=[];v.message=None
 for i,h in enumerate((Q,D,L)):v.w(BUF+4+i*4,4,h)
 v.w(Q+128,2,10);v.w(D+128,2,11);v.w(L,2,12);v.w(L+16,4,1)
 message=bytes([0x42,len(data)])+data;v.length=len(message)
 if native is None:
  for i,b in enumerate(message):v.w(BUF+512+i,1,b)
  v.invoke(0x19943982-(0x168 if shift else 0),BUF,BUF+512,len(message))
  delivered=v.r[0]==1
 else:
  delivered=v.execute(data)
 expected=['rpc','lock']
 if fault not in ('full','alloc12','alloc32'):
  expected+=['enqueue']*(2 if fault in ('reject','retry') else 1)
  assert v.message==message
  if fault!='reject':
   expected.append('wait')
   if fault!='wait':expected.append('ack')
 expected.append('unlock')
 assert v.events==expected and not v.owned,(v.events,v.owned)
 assert v.locks==[0x1998aa08,0x1998ab36]
 return ((v.message if native is not None else v.message[2:]) if delivered else None),v.events

def outbound(data,result):
 payload,_=run_send(data,result)
 if result:
  assert payload is None
  return None
 assert payload==data
 return payload
records=[];diagnostics=[]
if __name__=='__main__':
 with tempfile.TemporaryDirectory() as tmp:
  target=Path(tmp)/'link.so'
  subprocess.run(['cc','-DJR_RADIO_SERVER','-std=c11','-Wall','-Wextra','-Werror','-Iusb','-shared','-fPIC','test/packet.c','usb/packet_link.c','usb/radio_io.c','usb/r8_role.c','usb/ep0_descriptor.c','radio/radio_io_dispatch.c','-o',str(target)],cwd=root,check=True)
  exercise=C.CDLL(str(target)).exercise_link
  exercise.argtypes=[cb,cb,C.c_int,C.c_size_t]
  for rom,shift,copy in [(old,-0x494,0x19972260),(new,0,0x1997263c)]:
   for fault in ['full','alloc12','alloc32','retry','reject','wait']:
    data=bytes(range(255))
    payload,events=run_send(data,0,fault)
    assert payload==(data if fault=='retry' else None)
    diagnostics.append(dict(version='50.00.07' if shift else '50.01.01',fault=fault,events=events,success=payload is not None))
   for n in [1,223,224,466,467,512]:
    sizes=[];replies=[]
    @cb
    def cross(p,count,out):
     msg=decode(C.string_at(p,count))
     sizes.append(count);C.memmove(out,msg,count);return 0
    @cb
    def reply(p,count,out):
     msg=outbound(C.string_at(p,count),0)
     replies.append(count);C.memmove(out,msg,count);return 0
    assert exercise(cross,reply,0,n)==0
    assert replies==[32]+sizes[:-1]
    outbound(bytes(n%255),1)
    assert sum(sizes[:-1])==n+20+12*(len(sizes)-1) and sizes[-1]==32
    records.append(dict(version='50.00.07' if shift else '50.01.01',bulk=n,request_payload_sizes=sizes,reply_payload_sizes=replies))
  for err in range(1,5):assert exercise(cb(),cb(),err,512)==0
 Path('ring-results.json').write_text(json.dumps(records,indent=2))
 Path('rpc-results.json').write_text(json.dumps(diagnostics,indent=2))
 print('PASS 12 exchanges, 12 RPC fault cases, 4 malformed fragment cases, modeled RTOS')


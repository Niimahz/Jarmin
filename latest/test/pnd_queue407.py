"""Model OS boundaries around the stock Garmin 4.07 type 20 message handler."""
import ctypes as C,struct,subprocess,tempfile,json
from pathlib import Path
from elftools.elf.elffile import ELFFile
from unicorn.arm_const import UC_ARM_REG_R3
from pnd407 import STOP
from pnd407 import Device,UC_HOOK_CODE,UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_LR,UC_ARM_REG_PC
from pipe_events import run,ring
from shared407 import Host
import oem_irq as stock
import claim407,admit407
Session=C.c_uint32*8
Peek=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_uint,C.POINTER(C.c_uint32))
class Owner(C.Structure):
 _fields_=[('values',C.c_uint32*6),('read',Peek),('context',C.c_void_p)]
 def __getitem__(self,i):return self.values[i]
 def __setitem__(self,i,x):self.values[i]=x
Rx=C.CFUNCTYPE(C.c_int32,C.c_uint32,C.c_void_p,C.POINTER(C.c_uint32))
BLOCK=0x20000800
DATA,NOTICE=0x22000c08,0x22000c18
from native_queue407 import Native,TX
from register407 import register
class Queue(Native):
 def install(self):
  if not getattr(self,"recovery_mapped",False):self.u.mem_map(0x81120000,4096)
  self.init_rings()
  self.put(DATA-8,2);self.put(DATA,BLOCK|3)
  self.current=DATA;self.buffers=[];self.u.mem_map(0x22002000,4096)
  self.stuck=False;self.live=False;self.rx_drops=0;self.tx_alloc=[]
  self.frees=0;self.maps=0;self.requests=[]
  self.notices=[];self.records=[];self.signal=0;self.fail=False
  for pc in [0x805669b0,0x8028a0fc,0x8028a470,0x805698fc,0x801afda8,0x8028a1bc,0x8056696c]:
   self.u.hook_add(UC_HOOK_CODE,self.service,begin=pc,end=pc)
 def start_session(self,transfer,request):
  from unicorn import UC_HOOK_MEM_WRITE
  self.transitions=[];self.pending_irq=False
  def ready(u,access,addr,size,value,user):
   assert size==1
   self.transitions.append([hex(u.reg_read(UC_ARM_REG_PC)),value])
  self.u.hook_add(UC_HOOK_MEM_WRITE,ready,begin=0x81120802,end=0x81120802)
  for pc in (0x801ae808,0x801ae7ec,0x80249e34,0x801b115c,0x8028a264):
   self.u.hook_add(UC_HOOK_CODE,self.service,begin=pc,end=pc)
  assert self.u.mem_read(0x81120802,1)==bytes(1)
  self.receive(transfer(request))
  assert self.transitions==[['0x80208132',0],['0x80671dc4',1]],self.transitions
  assert self.pending_irq
  from pnd407 import USB,CFG
  self.put(CFG+28,64)
  self.tx=USB+40
  self.dst.clear();self.call(0x8055d9d0)
  response=bytes(self.dst);self.tx=USB+44
  assert response==struct.pack('<IIII',0,6,4,0),response.hex()
  return response
 def service(self,u,pc,*args):
  a,b,c=[u.reg_read(r) for r in (UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2)]
  result=1
  if pc==0x8028a0fc:
   assert b==3 and (a in (10,16) or 32<=a<=544)
   if a==16:assert c==0x81120808
   tx=a>=32 and getattr(self,"flushing",False)
   if a>=32 and not tx:self.length=a
   h,p=(NOTICE,BLOCK+640) if a==10 else (DATA,BLOCK)
   if tx:self.tx_alloc.append(a)
   else:self.requests.append(a)
   if h==DATA:
    assert not self.live
    if a>=32 and not tx and not self.fail:
     i=len(self.buffers)%3
     h,p=0x22000d08+16*i,0x22002000+640*i
     self.buffers.append(h)
    self.current=h
   if self.fail and a>=32:
    self.put(c,0);result=0
   else:
    if h!=NOTICE:self.live=True
    self.put(h-8,2);self.put(h,p|3);self.put(c,h)
  elif pc in (0x801ae808,0x801ae7ec,0x80249e34):result=0
  elif pc==0x801b115c:
   if b==1024 and a==0x81179ad8:return
   assert b==512
   self.pending_irq=True
  elif pc==0x8028a264:
   assert a in (self.current,NOTICE), (hex(pc),hex(a),hex(b))
   self.maps+=1
   return
  elif pc==0x805669b0:
   assert self.forwarding and a==self.port
   result=0
  elif pc==0x805698fc and self.forwarding:return
  elif pc==0x805698fc:
   assert b==NOTICE and c==10,(hex(b),c)
   b=self.word(b)&~3
   assert b==BLOCK+640
   assert self.word(b+4)==2 and self.word(b)&65535==6
   self.notices.append(int.from_bytes(u.mem_read(b+8,2),'little'))
  elif pc==0x8056696c and b==self.ctx+48:
   assert self.live and a==self.ctx+20 and self.word(a)==(self.word(self.current)&~3) and self.word(b)==self.current
   assert self.word(self.ctx+44)==2
   if self.stuck:self.put(a,0)
   else:return
  elif pc==0x8056696c and b!=0x81120808:
   assert self.word(a)==BLOCK+8 and self.word(b)==DATA,(hex(self.word(a)),hex(self.word(b)))
   return
  elif pc==0x8056696c:
   assert self.word(a)==BLOCK and b==0x81120808 and self.word(b)==DATA,(hex(self.word(a)),hex(self.word(b)))
   return
  elif pc==0x8028a1bc:
   assert self.live and self.word(a)==self.current
   if a==self.ctx+48:self.rx_drops+=1
   self.live=False;self.frees+=1
   self.put(self.current,0)
  elif pc==0x8028a470:
   assert a in (self.current,NOTICE), (hex(pc),hex(a),hex(b))
   return
  elif pc==0x801afda8:
   if b==1024 and a==0x81179ad8:return
   assert b==256 and a==self.word(0x81120804) and not self.word(a+4)
   self.signal+=1
   return # Execute the stock ARM event sender.
  else:raise AssertionError(hex(pc))
  u.reg_write(UC_ARM_REG_R0,result);u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
def exercise(lib,rom,d,h,m,recover=True):
 v=Queue();cfg=v.descriptor(2,64)
 host=Host(rom,d,h)
 stock.rom=rom;stock.low=d;stock.high=h;stock.logger=host.log;stock.label='50.00.07' if d else '50.01.01'
 errors=[]
 @Peek
 def peek(ctx,a,w,dst):
  try:dst[0]=host.rd(a,w);return 0
  except Exception as e:errors.append(str(e));return -1
 def lease(*values):return Owner((C.c_uint32*6)(*values),peek,None)
 active,other_client,stats=claim407.setup(lib,Owner,rom,peek,m)
 def invalid_owners():
  yield None
  for index,value in [(0,8),(1,8),(2,2),(3,0),(4,2),(4,4),(4,0xffffffff),(5,0)]:
   other=lease(*owner);other[index]=value
   yield other
 rows=host.open_pnd(2,v.descriptor(1,18),cfg)
 assert rows==[[4,0x4311,0x1c28,0x2200],[6,0x8382,4,0x2040],[3,0x4383,0x1c28,0x2200]]
 cfg_phone=bytearray.fromhex('0902270001010080320904000003ff00000007050202000200070581020002000705830308000a')
 cfg_phone[36]=m
 if m==4:stats['baseline']=claim407.reproduce(rom,d,h)
 assert active.start(123)==0 and other_client.start(124)==1
 owner=active.c.owner
 gate=admit407.Gate(lib,active.c.window)
 host.admit_post=gate
 def inspect(stage):
  return lib.jr_pnd_manager(C.byref(owner),m,stage)
 assert inspect(0)==0 and inspect(1)<0,errors
 phone=host.phone_in(cfg_phone);phone_out=host.phone_out(cfg_phone)
 irq=host.phone_irq(cfg_phone)
 assert inspect(1)==0 and inspect(0)<0,errors
 assert phone==[2,0x4781,0x3c08,0x1200]
 assert host.snapshot(2)==rows
 stats['contention']=admit407.contention(lib,host,active)
 v.configure(rows[0][3]&2047,registration=lambda vm:register(vm,() if m==4 else (0,1,3),clients=() if m==4 else (0,2),fail=(2 if m==4 else 3) if recover else 0,recover=recover));v.install()
 def protected_packet(row,data,incoming):
  ticket=active.issue(row[3]>>12,row[0])
  gate.arm(123,ticket)
  result=host.packet(row,data,incoming)
  active.done(ticket,True)
  return result
 def send(x):return protected_packet(rows[0],x,False)
 frame=C.create_string_buffer(548);out=C.create_string_buffer(532)
 last=C.c_uint32()
 with open('pnd407-arm.LAB.elf','rb') as f:
  elf=ELFFile(f);code=elf.get_section_by_name('.text')
  assert code['sh_addr']==0x26000000 and len(code.data())<=8192
  assert bytes(v.u.mem_read(0x26000000,len(code.data())))==code.data()
  entry=elf.header.e_entry
  v.bind_receiver(elf.get_section_by_name('.symtab').get_symbol_by_name('jr_receive407')[0]['st_value'],DATA,elf.get_section_by_name('.symtab').get_symbol_by_name('jr_bind407')[0]['st_value'])
  v.route_consumer(lambda name:elf.get_section_by_name('.symtab').get_symbol_by_name(name)[0]['st_value'])
  v.probe(0x20001e00)
  v.route_producer(elf.get_section_by_name('.symtab').get_symbol_by_name('jr_enqueue407')[0]['st_value'])
  v.enable_sender(lambda name:elf.get_section_by_name('.symtab').get_symbol_by_name(name)[0]['st_value'])
 src,dst,counter=0x20001000,0x20001400,0x20001800
 v.put(counter,0)
 def consume(q,gen=7):
  before=bytes(v.u.mem_read(dst,532))
  v.u.mem_write(src,q)
  for reg,x in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),(dst,532,src,len(q))):v.u.reg_write(reg,x)
  v.put(0x20003000,gen);v.put(0x20003004,counter)
  v.call(entry)
  rc=C.c_int32(v.u.reg_read(UC_ARM_REG_R0)).value
  assert rc==lib.jr_pnd_accept(out,len(out),q,len(q),gen,C.byref(last))
  assert v.word(counter)==last.value
  if rc<0:assert bytes(v.u.mem_read(dst,532))==before
  else:assert bytes(v.u.mem_read(dst,rc))==out.raw[:rc]
  return rc
 receipts=[]
 def acknowledge(seq):
  assert not v.word(TX+24) and v.word(v.ctx+3840)==seq and v.word(v.ctx+3844)==1
  wire=protected_packet(rows[2],bytes(v.dst),True)
  assert len(wire)==36 and int.from_bytes(wire[12:16],'big')==seq
  if seq==3:
   # Drop one receipt in transit to exercise the cumulative retry window.
   return
  def accept(w):return lib.jr_pnd_credit(session,bytes(w),len(w))
  prev=list(session)
  for offset in (0,4,8,12,16,20,21,22,24,28,32):
   bad=bytearray(wire);bad[offset]^=1
   assert accept(bad)<0 and list(session)==prev
  assert accept(wire[:-1])<0 and list(session)==prev
  if receipts:assert accept(receipts[0])==0
  unmodified=out.raw
  assert lib.jr_pnd_take_write(session,7,out,len(out),bytes(wire),len(wire))==0
  assert out.raw==unmodified and list(session)[:7]==prev[:7]
  assert accept(wire)==0 and session[7]==seq
  if receipts:assert accept(receipts[0])<0
  receipts.append(bytes(wire))
 report=[]
 for seq,n in enumerate((0,1,475,476,477,512),1):
  payload=bytes((x*37+seq)&255 for x in range(n))
  if n:payload=protected_packet(phone,payload,True)
  msg=b'JIO1'+bytes([3,1,129,0])+struct.pack('>III',7,0,n)+payload
  if seq==1:
   size=lib.jr_pnd_reply(frame,len(frame),msg,len(msg),7,seq)
   assert size==n+36
   v.receive(frame.raw[:size]);assert not v.records and not v.signal
   layout=sum(rows,[])+phone+phone_out+irq
   session=Session()
   def begin(state,values,lease=owner):
    return lib.jr_pnd_begin(state,7,lease,(C.c_uint16*24)(*values),24,frame,len(frame))
   for i in range(24):
    altered=layout.copy();altered[i]^=1
    assert begin(Session(),altered)<0
   for bad in invalid_owners():assert begin(Session(),layout,bad)<0
   assert begin(session,layout)==12
   reply=v.start_session(send,frame.raw[:12])
   ack=protected_packet(rows[1],reply,True)
   for gen,bad in ((8,ack),(7,ack[:15]),(7,bytes(16))):
    copy=Session(*session)
    assert lib.jr_pnd_confirm(copy,gen,bad,len(bad))<0
    assert lib.jr_pnd_confirm(copy,7,ack,16)<0
   assert not lib.jr_pnd_confirm(session,7,ack,len(ack))
  size=lib.jr_pnd_forward(session,7,frame,len(frame),msg,len(msg))
  assert size==n+36 and session[1]==seq
  assert lib.jr_pnd_forward_done(Session(*session),7,seq,size,0)<0
  assert lib.jr_pnd_forward_done(Session(*session),7,seq,size-1,1)<0
  assert lib.jr_pnd_written(Session(*session),7,seq,size,1)<0
  delivered=0
  for i in range(0,size,512):
   block=frame.raw[i:min(i+512,size)]
   data=send(block)
   v.receive(data);delivered+=len(data)
  if size==512:v.receive(b'')
  assert len(v.records)==v.signal==seq,(seq,len(v.records),v.signal,v.completed[-1][:20],hex(v.word(0x81b8f020)))
  assert not lib.jr_pnd_forward_done(session,7,seq,delivered,1)
  q=v.records[-1]
  assert consume(q,8)<0 and consume(q[:-1])<0 and last.value==seq-1
  v.deliver(0x20001e00,msg)
  if seq==3:acknowledge(seq)
  if seq==6:
   assert lib.jr_pnd_forward(session,7,frame,len(frame),msg,len(msg))==0
   acknowledge(seq)
  assert consume(q)==len(msg) and out.raw[:len(msg)]==msg
  assert consume(q)<0 and last.value==seq
  report.append([n,size,len(q)])
  # Use the compiled ARM producer, then the ROM's own TX queue reader.
  count=max(1,n)
  original=bytes((seq*19+37*j)&255 for j in range(count))
  v.u.mem_write(src,original)
  v.args(v.ctx,src,count,seq)
  v.flushing=True
  try:v.call(v.send_entry)
  finally:v.flushing=False
  assert v.u.reg_read(UC_ARM_REG_R0)==1
  wire=bytearray()
  for index in range(2):
   if index:
    # Modeled completion of the first USB packet, handled by the stock IRQ dispatcher.
    v.dst.clear();v.put(0x20001920,8<<16)
    v.args(0x20001920);v.call(0x8055d65c)
   packet=bytes(v.dst)
   wire.extend(protected_packet(rows[2],packet,True))
   if len(packet)<512:break
  assert len(packet)<512 and not v.word(TX+24) and len(wire)==36+count
  assert v.notices==[0x4a52]*(seq+seq//3)
  w=bytes(wire)
  def take(s,raw):
   return lib.jr_pnd_take_write(s,7,out,len(out),raw,len(raw))
  before=out.raw
  for offset in (0,4,8,12,16,20,21,22,24,32):
   bad=bytearray(w);bad[offset]^=1
   copy=Session(*session)
   assert take(copy,bytes(bad))<0 and take(copy,w)<0 and out.raw==before
  assert take(session,w)==count and out.raw[:count]==original
  for args in [(7,seq,count-1,1),(8,seq,count,1),(7,seq,count,0),(7,seq+1,count,1)]:
   copy=Session(*session)
   assert lib.jr_pnd_written(copy,*args)<0
   assert lib.jr_pnd_written(copy,7,seq,count,1)<0
  assert take(Session(*session),w)<0
  assert lib.jr_pnd_forward(Session(*session),7,frame,len(frame),msg,len(msg))<0
  assert lib.jr_pnd_forward_done(Session(*session),7,seq,count,1)<0
  sent=protected_packet(phone_out,out.raw[:count],False)
  assert sent==original and lib.jr_pnd_written(session,7,seq,len(sent),1)==0
  assert take(Session(*session),w)<0
  report[-1].extend([count,len(w)])
 irq_report=[]
 interrupt=C.create_string_buffer(44)
 def read(s,fn,g=7,width=m,cap=44):
  return lib.test_irq(s,owner,fn,g,width,interrupt,cap)
 calls=[]
 @Rx
 def receive(dev,buf,length):
  calls.append((dev,length[0]))
  if dev!=1 or length[0]!=m:return -1
  try:
   return stock.invoke(dev,C.cast(buf,C.POINTER(C.c_uint8)),length,host,7)
  except Exception:
   return -1
 stalled=Session(*session);stalled[7]=0
 assert read(stalled,receive)==0 and not calls
 for bad in list(invalid_owners())+[lease(7,7,1,1,0,124)]:
  assert lib.test_irq(Session(*session),bad,receive,7,m,interrupt,44)<0
 for args in [(8,m,44),(7,12-m,44),(7,m,35+m)]:
  assert read(Session(*session),receive,*args)<0
 assert not calls
 assert inspect(1)==0,[(i,host.rd(0x38099bdc+2*i,2),hex(host.rd(0x38099d04+4*i,4))) for i in range(1,10)]
 for addr,w,x in [(0x3809954e,2,9),(0x38099550,2,9),(0x38099560,2,9),
                  (0x38099bea,2,1),(0x38099bec,2,1),(0x38099bee,2,1),
                  (0x1c09717c,2,0),(0x1c097188,2,8),(0x1c09718a,2,12-m),
                  (0x1c097148+52*10,2,1)]:
  old=host.rd(addr,w);host.w(addr,w,x)
  assert read(Session(*session),receive)<0 and not calls
  host.w(addr,w,old)
 assert not errors
 for mode in ('error','oversize','detach','revoked','hub'):
  copy=Session(*session)
  @Rx
  def fail(dev,buf,length):
   if mode=='error':return -1
   if mode=='hub':host.w(0x3809954e,2,9)
   if mode=='revoked':owner[5]+=1
   if mode=='detach':lib.jr_pnd_stop(copy)
   if mode=='oversize':length[0]=m+1
   return 0
  assert read(copy,fail)<0 and read(copy,receive)<0 and not calls
  host.w(0x3809954e,2,0)
  owner[5]=123
  assert interrupt.raw==bytes(44)
 for case,status in [('busy',65535),('timeout',-3),('detach',100),('closed',65535)]:
  fault=type(active.c).from_buffer_copy(active.c)
  t=C.c_uint32()
  assert not lib.jr_claim_submit(C.byref(fault),7,123,1,7,11,stock.REQ,C.byref(t))
  fg=admit407.Gate(lib,fault.window);fg.arm(123,t.value)
  host.admit_post=fg
  stock.case=case;stock.payload=None
  copy=Session(*session);before=len(stock.records)
  assert read(copy,receive)<0 and read(copy,receive)<0
  assert len(stock.records)==before+1 and stock.records[-1]['status']==status
  assert fg.used==int(case in ('timeout','detach')) and not fg.denied
  assert lib.jr_claim_complete(C.byref(fault),7,123,t.value,0)<0
  assert not fault.owner[3] and not fault.window[3]
  host.admit_post=gate
  assert interrupt.raw==bytes(44)
 calls.clear()
 for seq,n in enumerate((1,m,m-1),7):
  payload=bytes(range(n))
  stock.payload=payload;stock.case=str(n)
  ticket=active.issue(1,7,stock.REQ)
  gate.arm(123,ticket)
  size=read(session,receive)
  active.done(ticket,size==36+n)
  assert size==36+n and session[1]==seq
  assert read(Session(*session),receive)<0
  assert len(calls)==seq-6
  data=send(interrupt.raw[:size]);v.receive(data)
  assert len(v.records)==v.signal==seq
  assert not lib.jr_pnd_forward_done(session,7,seq,len(data),1)
  q=v.records[-1]
  expected=b'JIO1'+bytes([10,1,0,0])+struct.pack('>III',7,0,n)+payload
  v.deliver(0x20001e00,expected)
  assert consume(q,8)<0 and consume(q)==len(expected)
  assert out.raw[:len(expected)]==expected and consume(q)<0
  irq_report.append([n,size,len(q)])
  assert host.snapshot(1)==[phone_out,irq,phone] and host.snapshot(2)==rows
 acknowledge(9)
 lib.jr_pnd_stop(session)
 assert lib.jr_pnd_forward(session,7,frame,len(frame),msg,len(msg))<0
 v.fail=True;v.receive(frame.raw[:512]);v.receive(frame.raw[512:])
 assert len(v.records)==v.signal==v.wakeups==9
 assert host.snapshot(2)==rows
 def flags():return [host.rd(a+52,2) for a in (0x1c096c40,0x1c096ec4,0x1c097148)]
 opened=flags()
 assert other_client.start(124)==1
 assert gate.used==stats["transfers"]
 stats["admitted"]=gate.used
 stats["irq_posts"]=gate.notices
 assert active.release(0)<0
 close=host.close_phone()
 closed=flags()
 assert closed==[0,0,0] and inspect(0)==0 and inspect(1)<0
 assert host.snapshot(2)==rows
 assert active.release()==0 and active.release()<0 and active.start(123)<0
 assert other_client.start(124)==0 and active.start(125)==1
 owner=other_client.c.owner
 host.admit_post=admit407.Gate(lib,other_client.c.window)
 assert host.phone_in(cfg_phone)==phone and host.phone_out(cfg_phone)==phone_out
 assert host.phone_irq(cfg_phone)==irq and inspect(1)==0 and flags()==opened
 assert host.snapshot(2)==rows and not errors
 ticket=other_client.issue(1,7)
 other_client.done(ticket,False)
 assert not owner[3] and other_client.release(0)<0
 assert active.start(125)==1
 assert host.close_phone()==close
 assert other_client.release()==0 and not errors
 active.verify()
 assert v.maps>=len(v.requests)-1 and v.requests[-1]>=32
 assert not v.word(v.word(0x81135f18)+36)
 assert v.rx_drops-v.probe_frees==9 and not v.live and v.probe_frees==3
 assert v.frees==len(v.notices)+1+v.rx_drops and len(v.tx_alloc)==9
 assert v.routed==len(v.buffers)==9 and len(set(v.buffers))==3
 assert v.events.count(0x802013f4)==v.events.count(0x8055d1f8)==9
 assert v.events.count(0x801af998)==18 and v.events.count(0x80201480)==1
 assert v.events.count(0x8055d15c)==12
 return dict(tx_events=[hex(x) for x in v.events],queued_acks=v.sent_acks,acks=[int.from_bytes(w[12:16],'big') for w in receipts],event_drains=v.drained,auto_bind=v.routed,handles=v.buffers,rx_retired=v.rx_drops-v.probe_frees,probe_frees=v.probe_frees,tx_alloc=v.tx_alloc,release_calls=v.frees,queue_maps=v.maps,requests=v.requests,registration=v.registration,arm_popped=v.consumed,native_dispatch=v.wakeups,claim=stats,manager_checks=dict(rejected=10,hub_during_read=True,stock_open=opened,stock_closed=closed,close_requests=close,reopened=True),irq=irq,interrupts=irq_report,pnd=rows,phone_in=phone,phone_out=phone_out,tx_notices=v.notices,transition=v.transitions,reply=reply.hex(),packets=report,physical=False)
if __name__=="__main__":
 with tempfile.TemporaryDirectory() as tmp:
  name=tmp+'/pnd.so'
  subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-Iusb','-shared','-fPIC','radio/pnd407.c','radio/pnd_session.c','radio/pnd_manager.c','radio/pnd_claim.c','radio/pnd_admit.c','radio/oem_irq.c','test/shared_irq.c','-o',name],check=True)
  lib=C.CDLL(name)
  common=[C.c_void_p,C.c_size_t,C.c_char_p,C.c_size_t,C.c_uint32]
  lib.jr_pnd_manager.argtypes=[C.c_void_p,C.c_uint,C.c_int]
  lib.jr_pnd_begin.argtypes=[C.c_void_p,C.c_uint32,C.POINTER(Owner),C.c_void_p,C.c_size_t,C.c_void_p,C.c_size_t]
  lib.jr_pnd_credit.argtypes=[C.c_void_p,C.c_char_p,C.c_size_t]
  lib.jr_pnd_confirm.argtypes=[C.c_void_p,C.c_uint32,C.c_char_p,C.c_size_t]
  lib.jr_pnd_forward.argtypes=[C.c_void_p,C.c_uint32]+common[:4]
  lib.jr_pnd_take_write.argtypes=lib.jr_pnd_forward.argtypes
  lib.jr_pnd_written.argtypes=[C.c_void_p,C.c_uint32,C.c_uint32,C.c_size_t,C.c_int]
  lib.jr_pnd_forward_done.argtypes=lib.jr_pnd_written.argtypes
  lib.jr_pnd_stop.argtypes=[C.c_void_p];lib.jr_pnd_stop.restype=None
  lib.jr_pnd_reply.argtypes=common+[C.c_uint32]
  lib.jr_pnd_accept.argtypes=common+[C.POINTER(C.c_uint32)]
  lib.test_irq.argtypes=[C.c_void_p,C.POINTER(Owner),Rx,C.c_uint32,C.c_uint32,C.c_void_p,C.c_size_t]
  isolation=admit407.isolation(lib)
  Path('isolation407.json').write_text(json.dumps(isolation,indent=2))
  results={k:[exercise(lib,r,d,h,m) for m in (4,8)] for k,r,d,h in [('50.01.01',ring.new,0,0),('50.00.07',ring.old,12,-1204)]}
  baseline={k:r[0]['claim'].pop('baseline') for k,r in results.items()}
  assert results['50.01.01']==results['50.00.07']
  for k,r in results.items():r[0]['claim']['baseline']=baseline[k]
  assert len(stock.records)==28
  clean={k:[exercise(lib,r,d,h,m,False) for m in (4,8)] for k,r,d,h in [('50.01.01',ring.new,0,0),('50.00.07',ring.old,12,-1204)]}
  for k in results:
   for first,second in zip(clean[k],results[k]):
    assert first['registration']['boot']['first_rc']==0 and not first['registration']['recovery']
    assert second['registration']['recovery']['reopened']
    assert {a:b for a,b in first.items() if a!='registration'}=={a:b for a,b in second.items() if a!='registration'}
  assert len(stock.records)==56
  Path('clean-start407.json').write_text(json.dumps(clean,indent=2))
  Path('irq7-stock.json').write_text(json.dumps(stock.records,indent=2))
  Path('shared-queue.json').write_text(json.dumps(results,indent=2))
  print('PASS two releases, normal and recovered startup, 24 IRQ and 48 paired transactions')


"""Run compiled SH gate at modeled queue service, compare to host C."""
from run_bulk import Bulk,BUF
from run_host import BASE,sx
from elftools.elf.elffile import ELFFile
import ctypes as C
U=C.c_uint32
with open('pnd-admit-sh.LAB.o','rb') as f:
 elf=ELFFile(f)
 assert elf.get_section_by_name('.symtab').get_symbol_by_name('_jr_admit')[0]['st_value']==0
 assert not elf.get_section_by_name('.rela.text')
 code=elf.get_section_by_name('.text').data()
class Gate:
 def __init__(self,lib,window):
  self.lib=lib;self.window=window;self.vm=Bulk(code)
  self.lib.jr_admit.argtypes=[C.c_void_p,C.c_void_p]
  self.used=self.notices=self.denied=0
  self.worker=11;self.epoch=self.ticket=0
 def arm(self,epoch,ticket):
  self.epoch=epoch;self.ticket=ticket
 def __call__(self,v,q,a):
  op=v.rd(a+4,2) if q==4100 else 0
  dev,pipe=(v.rd(a+6,2),v.rd(a+24,2)) if op==7 else (0,0)
  return self.compare((q,op,self.worker,self.epoch,self.ticket,a,dev,pipe))
 def compare(self,post):
  if len(post)==8:post=(*post,0)
  vm=self.vm
  for i,x in enumerate([*self.window,*post]):vm.w(BUF+4*i,4,x)
  vm.invoke(BASE,BUF,BUF+28)
  rc=sx(vm.r[0],32)
  assert self.lib.jr_admit(self.window,(U*9)(*post))==rc
  assert list(self.window)==[vm.rd(BUF+4*i,4) for i in range(7)]
  if rc==1:self.used+=1
  if rc<0:self.denied+=1
  if post[:2]==(4100,8):self.notices+=1
  return rc

def contention(lib,host,client):
 from shared407 import Host,ENTRY,STATE
 from mail407 import Mail
 v=Host(host.rom,host.diag_delta,host.high)
 mail=Mail(host.rom)
 a,b=BUF+64,BUF+128
 for addr in (a,b):
  v.w(addr+24,2,7);v.w(addr+6,2,1)
 clone=type(client.c).from_buffer_copy(client.c)
 ticket=U()
 assert lib.jr_claim_submit(C.byref(clone),7,123,1,7,11,a,C.byref(ticket))==0
 gate=Gate(lib,clone.window);gate.arm(123,ticket.value);v.admit_post=gate
 def submit(ptr,worker,ok):
  gate.worker=worker
  before=len(v.calls)
  v.invoke(ENTRY+v.diag_delta,ptr)
  assert v.r[0]==(0 if ok else 65535) and v.rd(STATE+14,2)==0
  assert len(v.calls)==before+int(ok)
  if ok:mail.service(264,4100,ptr)
 submit(b,22,False)
 submit(a,22,False)
 submit(b,11,False)
 gate.arm(122,ticket.value);submit(a,11,False)
 gate.arm(123,ticket.value+1);submit(a,11,False)
 gate.arm(123,ticket.value)
 submit(a,11,True)
 submit(a,11,False)
 submit(b,22,False)
 assert mail.service(272,4100)==a and mail.service(272,4100)==-50
 assert gate.used==1 and gate.denied==7 and not clone.window[3]
 return dict(accepted=gate.used,denied=gate.denied)

def isolation(lib):
 w=(U*7)(1,11,123,1,BUF,1,7)
 g=Gate(lib,w)
 for pipe in range(1,10):
  for dev in (1,2,3,10,11):
   for approved in (0,1,2):
    rc=g.compare((4100,7,22,123,1,BUF+64,dev,pipe,approved))
    assert rc==(0 if approved==1 and dev in (3,10) and pipe in (5,9) else -1)
    assert w[3]==1
 for op in (8,9):assert g.compare((4100,op,22,123,1,BUF+64,1,7))==0
 assert g.compare((4100,7,11,123,1,BUF,1,7))==1 and w[3]==0
 return dict(matrix=135,permitted=4,rejected=g.denied)


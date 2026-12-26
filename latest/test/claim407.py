"""Private mailbox fixture. 0x1010 is local to a new VM, not a target ID."""
from shared407 import Host,BUF,ENTRY,STATE
from mail407 import Mail
from run_host import REQ
import ctypes as C
U=C.c_uint32
P=C.POINTER(U)
IO=C.CFUNCTYPE(C.c_int,C.c_void_p,U,P)
def reproduce(rom,d,h):
 v=Host(rom,d,h)
 mail=Mail(rom)
 pair=[BUF+64,BUF+128]
 for a in pair:
  v.w(a+24,2,7);v.w(a+6,2,1)
  v.invoke(ENTRY+d,a)
  assert v.r[0]==0 and v.rd(STATE+14,2)==0
  off,q,ptr,rc,op=v.calls[-1]
  assert (off,q,ptr,rc,op)==(264,4100,a,0,7)
  mail.service(off,q,ptr)
 assert [mail.service(272,4100) for _ in range(3)]==pair+[-50]
 return dict(entry=hex(ENTRY+d),accepted_before_worker=len(pair))
def setup(lib,Owner,rom,peek,m):
 class Claim(C.Structure):
  _fields_=[('owner',Owner),('io',IO),('ctx',C.c_void_p),('fields',U*5),('window',U*7)]
 lib.jr_claim_start.argtypes=[C.c_void_p,IO,C.c_void_p,U,C.POINTER(Owner),U]
 lib.jr_claim_submit.argtypes=[C.c_void_p,U,U,U,U,U,U,P]
 lib.jr_claim_complete.argtypes=[C.c_void_p,U,U,U,C.c_int]
 lib.jr_claim_release.argtypes=[C.c_void_p,U,U,C.c_int]
 q=0x1010;token=BUF+64;mail=Mail(rom)
 mail.service(264,q,token)
 report=dict(transfers=0,blocked=0)
 failures=[]
 @IO
 def io(ctx,off,word):
  try:
   if off==272:
    result=mail.service(off,q)
    if result==-50:return -50
    word[0]=result
   else:
    assert off==264 and word[0]==token
    mail.service(off,q,token)
   return 0
  except Exception as e:
   failures.append(str(e));return -1
 class Client:
  def __init__(self):
   self.c=Claim();self.ptr=C.byref(self.c)
  def start(self,epoch):
   self.epoch=epoch
   request=Owner((U*6)(7,7,1,0,0,epoch),peek,None)
   return lib.jr_claim_start(self.ptr,io,None,token,request,m)
  def release(self,drained=1):
   return lib.jr_claim_release(self.ptr,7,self.epoch,drained)
  def issue(self,dev,pipe,address=REQ):
   ticket=U()
   def send(epoch,dev,pipe):
    return lib.jr_claim_submit(self.ptr,7,epoch,dev,pipe,11,address,C.byref(ticket))
   assert send(self.epoch+1,dev,pipe)<0 and send(self.epoch,3-dev,pipe)<0
   assert send(self.epoch,dev,pipe)==0 and ticket.value
   assert send(self.epoch,dev,pipe)<0 and self.release()<0
   assert lib.jr_claim_complete(self.ptr,7,self.epoch,ticket.value+1,1)<0
   report['blocked']+=1
   return ticket.value
  def done(self,ticket,ok):
   def complete():return lib.jr_claim_complete(self.ptr,7,self.epoch,ticket,int(ok))
   assert complete()==(0 if ok else -1) and complete()<0
   if ok:report['transfers']+=1
  def verify(self):
   assert not failures and mail.service(272,q)==token and mail.service(272,q)==-50
   report['returned_once']=True
 return Client(),Client(),report


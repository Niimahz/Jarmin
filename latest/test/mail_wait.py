"""Serialized task with stock timer and ready list, simulated clock and context."""
from mail407 import Mail,ring,K,HEAD,DEST,BUF,sx
TASK=K+900
FRAME=K+1024
READY=K+1200
TIMER=K+1300
TIMEOUT=0xffffffce
class Wait(Mail):
 def advance(self,elapsed,dispatch=True):
  assert elapsed>0 and self.rd(0x198c68fc,4)==0x198c64e8
  self.r[8]=TIMER;self.r[3]=elapsed
  self.pr=0x10000000;self.pc=self.rd(0x198c68fc,4)
  self.until(self.pr)
  if dispatch:self.expire()
 def expire(self):
  self.r[8]=TIMER;self.pc=self.rd(0x198c6910,4)
  assert self.pc==0x198c6754
  self.pr=0x10000000
  self.until(self.pr)
  return self.rd(FRAME+40,4)
 def idle_timer(self):
  assert self.rd(TIMER,4)==self.rd(TIMER+4,4)==TIMER
  assert not self.rd(TASK+12,4)&0x08000000
 def ready(self):
  assert self.rd(READY,4)==self.rd(READY+4,4)==TASK
  assert self.rd(TASK,4)==self.rd(TASK+4,4)==READY
  assert self.rd(READY+16,4)==8 and self.rd(TASK+12,4)&256

 def step(self):
  if self.pc==0x198c64f8:
   assert self.rd(self.pc,2)==8
   self.t=False;self.pc+=2
  elif self.pc==0x198c64fe:
   assert self.rd(self.pc,2)==0x630b
   self.r[3]=(-self.r[0])&0xffffffff;self.pc+=2
  elif self.rd(self.pc,2) in (0x4e0e,0x400e):
   assert self.rd(self.pc,2) in (0x4e0e,0x400e)
   self.pc+=2
  elif self.pc==0x198cc9e4:
   assert self.rd(self.pc,2)==0x4615
   self.t=sx(self.r[6],32)>0;self.pc+=2
  else:super().step()
 def register(self,q,t):
  assert self.service(276,q,t=t)=='wait' and self.pc==0x198cc94a
  self.w(K+156,4,K+1300);self.w(K+1332,4,1)
  self.w(K+720,4,TASK);self.w(TASK+28,4,FRAME)
  self.w(TASK+16,4,READY);self.w(TASK+20,4,READY+16);self.w(TASK+24,4,8)
  self.w(K+448,4,0);self.w(K+452,4,1)
  self.w(FRAME+40,4,0)
  if not self.rd(TIMER,4):
   for j in (0,4):self.w(TIMER+j,4,TIMER)
   self.w(TASK+12,4,256)
   for j in (0,4):self.w(READY+j,4,TASK);self.w(TASK+j,4,READY)
   self.w(READY+16,4,8)
  self.ready();self.idle_timer()
  self.until(0x198cadb0)
  assert self.r[2]==TASK
  self.until(0x198c20cc)
  assert self.rd(READY,4)==self.rd(READY+4,4)==READY
  assert self.rd(READY+16,4)==0
  assert self.r[2:4]==[TASK,t]
  h=HEAD+16*(q&4095)
  assert self.rd(h,4)==self.rd(h+4,4)==TASK
  assert self.rd(TASK,4)==self.rd(TASK+4,4)==self.rd(TASK+44,4)==h
  assert [self.rd(FRAME+j,4) for j in (56,60,64)]==[q&4095,DEST,t]
  self.until(0x198cc9f4)
  assert self.rd(TIMER,4)==self.rd(TIMER+4,4)==TASK+32
  assert self.rd(TASK+40,4)==t and self.rd(TASK+12,4)&0x08000000
  assert self.rd(DEST,4)==0
  return h
if __name__=='__main__':
 for rom in (ring.old,ring.new):
  for q in (0x1004,0x1009,0x100a):
   for t in (1,20,500):
    m=Wait(rom);h=m.register(q,t)
    assert m.service(264,q,BUF+32)==BUF+32
    assert m.rd(DEST,4)==BUF+32
    assert m.rd(h,4)==m.rd(h+4,4)==h
    assert m.rd(READY,4)==m.rd(READY+4,4)==TASK
    assert m.rd(READY+16,4)==8
  print('PASS 9 register, direct delivery and ready-list cases')


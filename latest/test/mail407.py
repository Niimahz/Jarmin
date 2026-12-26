"""ROM mailbox cores with synthetic local FIFO control blocks and serialized CPU."""
import ring
from run_bulk import Bulk,BUF
from run_host import BASE,STACK,sx
K=BUF+512
HEAD=K+256
DEST=K+800
class Mail(Bulk):
 def __init__(self,rom):
  super().__init__(rom)
  assert self.rd(0x198c2204,4)==0xd101414a
  self.tbr=self.rd(0x198c220c,4)
  assert self.tbr==0x198bcd38
  self.w(K+116,4,HEAD);self.w(K+120,4,K+600);self.w(K+124,4,K+650)
  for i in range(1,17):
   h=HEAD+16*i
   self.w(h,4,h);self.w(h+4,4,h)
  self.ops=[]
 def until(self,*ends):
  for _ in range(160):
   if self.pc in ends:return self.pc
   if self.pc in (0x198cc8e4,0x198cc922):
    # No interrupt mask changes in a serialized fixture.
    assert self.rd(self.pc,2) in (0x400e,0x4e0e)
    self.pc+=2
   elif self.rd(self.pc,2)>>12==9:
    word=self.rd(self.pc,2)
    self.r[(word>>8)&15]=sx(self.rd(self.pc+4+2*(word&255),2),16)&0xffffffff;self.pc+=2
   else:self.step()
  raise RuntimeError(hex(self.pc))
 def service(self,off,q,msg=0,t=20):
  assert 0x1001<=q<=0x1010
  i=q&4095
  dest=DEST if off==276 else DEST+8
  self.r=[0]*16;self.r[15]=STACK;self.steps=0
  self.r[4:7]=[q,msg if off==264 else dest,t]
  self.pc=self.rd(self.tbr+off,4)
  gate=self.until(0x198c9198,0x198c1d78)
  assert self.r[4]==i
  self.r[13]=K;self.r[12]=K+720;self.r[14]=0
  if off==264:
   assert gate==0x198c9198
   self.pc=0x198c91ee # after context setup and argument checks
   end=self.until(0x198c933c,0x198c9190)
   assert end==0x198c933c and self.r[0]==0
   result=msg
  else:
   assert gate==0x198c1d78
   self.pc=self.r[3]
   assert self.pc=={268:0x198c89e4,272:0x198c897c,276:0x198c9622}[off]
   self.until(0x198c9622)
   assert self.r[6]=={268:0xffffffff,272:0,276:t}[off]
   self.pc=self.rd(0x198c9658,4)
   self.w(dest,4,0)
   end=self.until(0x198cc908,0x198cc92e,0x198cc94a,0x198cc954)
   if end==0x198cc908:
    result=self.rd(dest,4)
    assert result and self.rd(result,4)==0
   elif end==0x198cc92e:
    result=sx(self.r[0],32);assert result==-50
   else:result='wait'
  self.ops.append((off,q,result))
  return result

if __name__=='__main__':
 for rom in (ring.old,ring.new):
  m=Mail(rom)
  for q in [0x1004,0x1009,0x1008]:
   assert m.service(272,q)==-50
   assert m.service(276,q)=='wait'
   assert m.service(268,q)=='wait'
   for x in (64,96,128):m.service(264,q,BUF+x)
   for off,x in zip((268,272,276),(64,96,128)):
    assert m.service(off,q)==BUF+x
   assert m.service(272,q)==-50
   h=HEAD+16*(q&4095)
   assert m.rd(h,4)==m.rd(h+4,4)==h
  print('PASS',len(m.ops),'ROM mailbox operations')


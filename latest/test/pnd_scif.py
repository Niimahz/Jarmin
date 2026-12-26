"""Independent CPU0 PND path, synthetic OS and SCIF5 peripheral."""
from ring import Bulk,BUF
from profile_cpu import rom,resolve,release
from run_host import BASE,DIS,STOP,MASK,sx
import json
from pathlib import Path
STATE=0x1c0564e8
PC={a:resolve(a) for a in (
 0x19938970,
 0x1993897a,
 0x199389d8,
 0x19938ec8,
 0x1993903c,
 0x19939164,
 0x199391ae,
 0x199391b6,
 0x199391b8,
 0x199391cc,
 0x199391d0,
 0x199391de,
 0x199391e8,
 0x199391f0,
 0x1993f2ea,
 0x1993f3b6,
 0x19980998,
 0x19981464,
 0x1998178c,
 0x19981a54,
 0x19981a80,
 0x19981a98,
 0x19981ae4,
 0x19981b00)}
class Pnd(Bulk):
 def __init__(self):
  super().__init__(rom)
  self.regions.extend([(STATE,STATE+64),(0xffd805c4,0xffd80660),(0xfffea800,0xfffea828)])
  self.output=bytearray();self.blocks=[]
 def w(self,a,n,v):
  if a==0xfffea80c:
   assert n==1
   self.output.append(v&255)
  super().w(a,n,v)
 def step(self):
  p=self.pc;r=self.r
  if p==PC[0x199391b8]:
   r[5]=sx(self.rd(r[1],1),8)&MASK;r[1]+=1;self.pc+=2;return
  if p==PC[0x199391cc]:
   r[2]=(-r[2])&MASK;self.pc+=2;return
  if p in (PC[0x199391ae],PC[0x199391b6],PC[0x199391d0],PC[0x199391de],PC[0x199391e8],PC[0x199391f0]):
   self.w(r[0]+r[6],1,r[(self.rd(p,2)>>4)&15]);self.pc+=2;return
  if p==PC[0x1993897a]:
   r[0]=19;self.pc+=2;return
  if p in (PC[0x199389d8],PC[0x1998178c],PC[0x19981464],PC[0x1993f2ea],PC[0x1993f3b6]):
   if p==PC[0x19981464]:
    assert r[4]==5 and r[6]==PC[0x19980998] and r[7]==0
    self.config=[self.rd(r[5]+4*i,4) for i in range(7)]
    assert self.config==[6,1,0,0,0,2,7]
    r[0]=6 # modeled open result
   elif p==PC[0x1998178c]:
    assert r[4:6]==[6,1] and self.rd(STATE,4)==6
    self.pc=STOP;return
   else:r[0]=1
   self.pc=self.pr;return
  if p==PC[0x19981a54]:
   assert r[4]==6 and r[7]==PC[0x1993903c] and 1<=r[6]<=16
   self.blocks.append(r[6])
   self.w(0xfffea810,2,32);self.w(0xfffea81c,2,self.fill<<8)
  if p in (PC[0x19981a80],PC[0x19981a98],PC[0x19981ae4],PC[0x19981b00]):
   if p==PC[0x19981a80]:r[2]*=r[0]
   elif p==PC[0x19981a98]:r[4]*=r[0]
   elif p==PC[0x19981ae4]:r[5]>>=8
   else:r[2]=sx(self.rd(r[0]+r[12],1),8)&MASK
   self.pc+=2;return
  return super().step()
def check(data,fill,framed=False):
 v=Pnd()
 v.pc=PC[0x19938970];v.r[14]=STATE;v.r[15]=0x20001f00;v.pr=STOP
 for _ in range(100):
  if v.pc==STOP:break
  v.step()
 assert v.pc==STOP and v.rd(STATE,4)==6
 v.fill=fill
 for i,b in enumerate(data):v.w(BUF+i,1,b)
 src=BUF
 if framed:
  v.invoke(PC[0x19939164],BUF,len(data),BUF+1024,BUF+2048)
  assert v.r[0]==0
  data=b'\x10'+(data+bytes([(-sum(data))&255])).replace(b'\x10',b'\x10\x10')+b'\x10\x03'
  assert v.rd(BUF+2048,4)==len(data)
  src=BUF+1024
 v.invoke(PC[0x19938ec8],src,len(data))
 assert v.r[0]==0 and bytes(v.output)==data
 if framed:return bytes(v.output)
 return dict(release=release,size=len(data),occupied=fill,requests=v.blocks,config=v.config)
if __name__=='__main__':
 rows=[check(bytes(i&255 for i in range(n)),f) for n in (1,15,16,17,257) for f in (0,7)]
 Path('scif-results.json').write_text(json.dumps(rows,indent=2))
 print('PASS CPU0 PND registration and 10 SCIF5 sends, virtual FIFO')


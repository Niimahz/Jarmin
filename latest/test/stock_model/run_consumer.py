#!/usr/bin/env python3
"""Bounded stock SH2A HCD task dispatch and endpoint preflight; no wire emulation."""
import argparse,hashlib,json,struct,zipfile,re
from pathlib import Path
from run_host import VM,DIS,BASE,REQ,STACK,STATE,STOP,MASK,EXPECTED,sx
SLOT=0x38099d00; ACTIVE=0x38099d04; MMIO=0xffff0000; BEGIN=0x198e0c54; AGAIN=0x198e0c54
class Consumer(VM):
 def __init__(self,rom,idx,pipe,portstate,device,ready,receive_fail=False,command=7,setup=None,requested=123):
  super().__init__(rom,idx,False,0);self.pc=BEGIN;self.r[11]=2;self.r[12]=SLOT;self.r[13]=0x198e065e;self.r[9]=17;self.r[15]-=12
  self.arrival=[];self.boundary=None;self.receive_fail=receive_fail;self.mmio=[];self.regions=[(0x38099b00,0x3809a000),(MMIO,MMIO+0x100)];self.w(REQ+4,2,command);self.w(REQ+6,2,pipe);self.w(REQ+8,4,REQ+64);self.w(REQ+16,4,requested); self.setup=setup; self.w(REQ+28,4,REQ+128);
  if setup is not None:
   for j,x in enumerate(setup):self.w(REQ+128+2*j,2,x)
  self.w(SLOT,4,0)
  # PIPE configuration encoding inferred from stock 0x198e3a88: port bit at low byte bit0 (verified in capture_port_route.py), status bits 7:6 separate.
  self.w(MMIO+0xd0+2*pipe,2,0xc0);self.w(MMIO+8,2,portstate);self.w(MMIO+10,2,portstate);self.w(MMIO+94,2,device<<12);self.w(MMIO+108,2,pipe<<12);self.w(MMIO+104,2,16 if ready else 0)
 def rd(self,a,n):
  if any(lo<=a<=hi-n for lo,hi in getattr(self,'regions',[])):
   v=int.from_bytes(bytes(self.mem.get(a+i,0) for i in range(n)),'big')
   if MMIO<=a<MMIO+0x100:self.mmio.append(('read',a,n,v))
   return v
  return super().rd(a,n)
 def w(self,a,n,v):
  if any(lo<=a<=hi-n for lo,hi in getattr(self,'regions',[])):
   v&=(1<<(8*n))-1
   for i,x in enumerate(v.to_bytes(n,'big')):self.mem[a+i]=x
   if MMIO<=a<MMIO+0x100:self.mmio.append(('write',a,n,v))
   return
  super().w(a,n,v)
 def step(self):
  p=self.pc;r=self.r
  # Explicit stop before lower transfer functions: no successful transfer fabricated.
  if (not getattr(self,"allow_lower",False) and p in (0x198df304,0x198df6d8,0x198dfbba)) or (p==0x198e2934 and self.setup is None):
   self.boundary={'address':hex(p),'r4':r[4],'r5':r[5],'r6':r[6]};return
  if p==BEGIN and self.arrival and self.steps>1:
   # A failed mailbox receive retries; stop after returning to receive following accepted message.
   if self.arrival[-1]['return']==0:self.boundary={'address':hex(p),'reason':'next receive'};return
  if p==0x198e0dd4+getattr(self,'diag_delta',0):self.boundary={'address':hex(p),'reason':'invalid message loop'};return
  v=self.rd(p,2);n=(v>>8)&15;m=(v>>4)&15;lo=v&15;top=v>>12;target=None;nxt=p+2
  ins=next(DIS.disasm(self.rom[p-BASE:p-BASE+4],p,count=1),None)
  if not ins:raise RuntimeError(f'no decode {p:x}')
  op=ins.op_str;mn=ins.mnemonic
  if mn=='jsr/n' and op=='@@(268,tbr)':
   assert r[4]==0x1004 and r[5]==SLOT,(hex(p),r[4:6]);status=-1 if self.receive_fail and not self.arrival else 0
   if not status:self.w(r[5],4,getattr(self,"mail_item",REQ))
   self.arrival.append({'queue':r[4],'destination':r[5],'return':status});r[0]=status&MASK
  elif mn=='jsr/n' and re.fullmatch(r'@r\d+',op):self.pr=p+2;nxt=r[int(op[2:])]
  elif mn=='jmp' and re.fullmatch(r'@r\d+',op):target=r[int(op[2:])]
  elif mn=='rts/n':nxt=self.pr
  elif mn=='rts':target=self.pr
  elif mn in ('movi20','movi20s'):
   word=int.from_bytes(ins.bytes[2:4],'big');imm=sx(((v>>4)&15)<<16|word,20);r[n]=(imm<<(8 if mn=='movi20s' else 0))&MASK;nxt=p+4
  elif mn=='mova':r[0]=int(op.split(',')[0],16)
  elif mn=='braf':target=(p+4+r[int(op[1:])])&MASK
  elif mn=='movt':r[int(op[1:])]=int(self.t)
  elif mn in ('bld.b','bst.b'):
   bit,offset,reg=map(int,re.fullmatch(r'#(\d+),@\((\d+),r(\d+)\)',op).groups());a=r[reg]+offset;x=self.rd(a,1)
   if mn=='bld.b':self.t=bool(x&(1<<bit))
   else:self.w(a,1,(x&~(1<<bit))|(int(self.t)<<bit))
   nxt=p+4
  elif mn=='subc':
   x=r[n]-r[m]-int(self.t);r[n]=x&MASK;self.t=x<0
  elif mn=='shld':
   s=sx(r[m],32);r[n]=(r[n]<<(s&31) if s>=0 else (r[n]>>((-s-1&31)+1)))&MASK
  elif mn in ('shll2','shll8','shll16'):r[n]=(r[n]<<int(mn[4:]))&MASK
  elif mn in ('and','or','xor'):
   if op.startswith('#'):
    val=int(op.split(',')[0][1:]);i=0
   else:val=r[m];i=n
   r[i]=({'and':lambda:r[i]&val,'or':lambda:r[i]|val,'xor':lambda:r[i]^val}[mn]())&MASK
  elif mn=='tst' and op.startswith('#'):self.t=(r[0]&int(op.split(',')[0][1:]))==0
  elif mn=='cmp/eq' and not op.startswith('#'):self.t=r[n]==r[m]
  elif mn=='cmp/hs':self.t=r[n]>=r[m]
  elif mn in ('bld','bset'):
   bit,reg=map(int,re.fullmatch(r'#(\d+),r(\d+)',op).groups())
   if mn=='bld':self.t=bool(r[reg]&(1<<bit))
   else:r[reg]|=1<<bit
  elif mn=='mov.w' and re.fullmatch(r'@r\d+\+,r\d+',op):
   src,dst=map(int,re.fullmatch(r'@r(\d+)\+,r(\d+)',op).groups());r[dst]=sx(self.rd(r[src],2),16)&MASK
   if src!=dst:r[src]+=2
  elif mn in ('mov.b','mov.w','mov.l','movu.b','movu.w') and ('@' in op) and not (top==0xd or top==9 or v&0xf00f==0x2006):
   # Capstone's printed byte displacement; handle only no pre/post-increment forms.
   sz={'b':1,'w':2,'l':4}[mn[-1]];parts=op.split(',');unsigned=mn.startswith('movu') or sz==4
   def addr(s):
    a=re.fullmatch(r'@r(\d+)',s)
    if a:return r[int(a[1])]
    a=re.fullmatch(r'@\((r0|\d+),r(\d+)\)',s)
    if a:return (r[0] if a[1]=='r0' else int(a[1]))+r[int(a[2])]
    raise RuntimeError(f'unsupported memory form {p:x} {op}')
   if op.startswith('@'):
    s,d=op.rsplit(',',1);val=self.rd(addr(s),sz);r[int(d[1:])]=(val if unsigned else sx(val,sz*8))&MASK
   else:
    s,d=op.split(',',1);self.w(addr(d),sz,r[int(s[1:])])
   nxt=p+ins.size
  else:
   return super().step()
  self.steps+=1
  if self.steps>getattr(self,'step_limit',20000):raise RuntimeError('step limit')
  self.pc=nxt
  if target is not None:
   if self.delay:raise RuntimeError('branch in delay slot')
   self.delay=True;self.step();self.delay=False;self.pc=target
 def run(self):
  self.mmio=[]
  while self.boundary is None:self.step()
  return dict(boundary=self.boundary,steps=self.steps,arrivals=self.arrival,active=self.rd(ACTIVE+4*self.rd(REQ+24,2),4),state=self.rd(STATE+2*self.rd(REQ+24,2),2),mmio=self.mmio,phase=self.rd(0x38099cf8,2),requested=self.rd(REQ+16,4))
def main():
 ap=argparse.ArgumentParser();ap.add_argument('firmware');a=ap.parse_args();b=zipfile.ZipFile(a.firmware).read('MAIN_APL_CPU0.mbi');assert hashlib.sha256(b).hexdigest()==EXPECTED
 cases=[]
 for idx in (0,1,9):
  for pipe in (0,1,9):
   for portstate in (0,1,2,3):
    for ready in (False,True):
     sub=VM(b,idx,False,0).run();assert sub['return_value']==0 and sub['calls'][0][1:]==(0x1004,REQ,0,7);v=Consumer(b,idx,pipe,portstate,idx,ready,receive_fail=True);v.w(REQ,4,sub['request0']);v.w(REQ+4,2,sub['request4']);o=v.run();cases.append(dict(idx=idx,pipe=pipe,portstate=portstate,ready=ready,**o))
     assert o['active']==REQ and o['state']==1 and len(o['arrivals'])==2,o
     expected=0x198dfbba if portstate==0 or (idx!=0 and pipe==0) else 0x198e2934 if idx==0 else 0x198df304 if ready else 0x198df6d8
     assert o['boundary']['address']==hex(expected), (idx,pipe,portstate,ready,o)
 print('cases',len(cases));print('boundaries',__import__('collections').Counter(x['boundary']['address'] for x in cases))
 Path('consumer_results.json').write_text(json.dumps(cases,indent=2))
 controls=[]
 for setup in ((0x0680,0x0100,0,18),(0x0500,5,0,0),(0x0900,1,0,0),(0x0040,0x1234,0xabcd,8)):
  for requested in (0,4,64):
   v=Consumer(b,0,0,1,0,True,setup=setup,requested=requested);o=v.run();assert o['boundary']['reason']=='next receive',o
   expected=min(setup[3],requested);assert [v.rd(MMIO+offset,2) for offset in (84,86,88,90)]==list(setup[:3])+[expected],o
   assert v.rd(MMIO+96,2)&0x4000 and o['requested']==expected and o['phase']==(1 if expected==0 else 3 if setup[0]&0x80 else 2),o
   controls.append(dict(setup=setup,input_requested=requested,**o))
 Path('control_results.json').write_text(json.dumps(controls,indent=2));print('control setup cases',len(controls),'stock steps',sum(x['steps'] for x in controls+cases))
if __name__=='__main__':main()


#!/usr/bin/env python3
"""Restricted SH-2A interpreter for stock USB HCD submission, not a USB host emulator."""
import argparse, hashlib, json, struct, zipfile
from pathlib import Path
from capstone import Cs, CS_ARCH_SH, CS_MODE_SH2A, CS_MODE_BIG_ENDIAN
BASE=0x198bc5d4; ENTRY=0x198e0834; STOP=0x10000000; REQ=0x20000000; STACK=0x20002000; STATE=0x38099bdc
MASK=0xffffffff

def sx(x,b): return (x ^ (1<<(b-1)))-(1<<(b-1))
class VM:
 def __init__(self,rom,idx,busy,queue_result):
  self.rom=rom;self.r=[0]*16;self.r[4]=REQ;self.r[14]=0x12345678;self.r[15]=STACK;self.pr=STOP;self.pc=ENTRY;self.t=False;self.mem={};self.steps=0;self.calls=[];self.logs=[];self.queue_result=queue_result;self.delay=False
  self.w(REQ,4,0xdeadbeef);self.w(REQ+4,2,0xa55a);self.w(REQ+24,2,idx)
  for k in range(10): self.w(STATE+2*k,2,int(busy and k==idx))
 def rd(self,a,n):
  if BASE<=a<=BASE+len(self.rom)-n:return int.from_bytes(self.rom[a-BASE:a-BASE+n],'big')
  if (REQ<=a<=REQ+0x100-n) or (STACK-0x1000<=a<=STACK-n) or (STATE<=a<=STATE+20-n):return int.from_bytes(bytes(self.mem.get(a+i,0) for i in range(n)),'big')
  raise RuntimeError(f'bad read {a:x}/{n}')
 def w(self,a,n,v):
  if not ((REQ<=a<=REQ+0x100-n) or (STACK-0x1000<=a<=STACK-n) or (STATE<=a<=STATE+20-n)):raise RuntimeError(f'bad write {a:x}/{n}')
  for i,x in enumerate((v&((1<<(8*n))-1)).to_bytes(n,'big')):self.mem[a+i]=x
 def push(self,v):self.r[15]-=4;self.w(self.r[15],4,v)
 def pop(self):v=self.rd(self.r[15],4);self.r[15]+=4;return v
 def step(self):
  p=self.pc; self.steps+=1
  if self.steps>getattr(self,'step_limit',20000):raise RuntimeError('step limit')
  # Explicit synthetic boundaries; no host transfer or scheduler emulation.
  if p==0x19926c18:
   self.logs.append([self.rd(self.r[15]+i,4) for i in (0,4,8)]);self.r[0]=0;self.pc=self.pr;return
  v=self.rd(p,2);n=(v>>8)&15;m=(v>>4)&15;lo=v&15;top=v>>12; nxt=p+2; target=None
  r=self.r
  if v==0x0009:pass
  elif v==0x4f22:self.push(self.pr)
  elif v==0x4f26:self.pr=self.pop()
  elif v&0xf0ff==0x40f0:
   self.push(self.pr)
   for k in range(14,n-1,-1):self.push(r[k])
  elif v&0xf0ff==0x40f4:
   for k in range(n,15):r[k]=self.pop()
   self.pr=self.pop()
  elif top==0xe:r[n]=sx(v&255,8)&MASK
  elif top==0x7:r[n]=(r[n]+sx(v&255,8))&MASK
  elif top==0xd:r[n]=self.rd(((p+4)&~3)+4*(v&255),4)
  elif top==0xa:target=p+4+2*sx(v&0xfff,12)
  elif top==0xb:self.pr=p+4;target=p+4+2*sx(v&0xfff,12)
  elif v&0xff00 in (0x8900,0x8b00,0x8d00,0x8f00):
   kind=v>>8;take=self.t==(kind in (0x89,0x8d));dest=p+4+2*sx(v&255,8)
   if kind in (0x8d,0x8f):target=dest if take else p+4
   elif take:nxt=dest
  elif v&0xff00==0x8800:self.t=r[0]==(sx(v&255,8)&MASK)
  elif v&0xf00f==0x3006:self.t=r[n]>r[m]
  elif v&0xf00f==0x3003:self.t=sx(r[n],32)>=sx(r[m],32)
  elif v&0xf00f==0x300c:r[n]=(r[n]+r[m])&MASK
  elif v&0xf00f==0x6003:r[n]=r[m]
  elif v&0xf00f==0x600d:r[n]=r[m]&65535
  elif v&0xf00f==0x600f:r[n]=sx(r[m]&65535,16)&MASK
  elif v&0xf00f==0x2008:self.t=(r[n]&r[m])==0
  elif v&0xf00f==0x2006:r[n]-=4;self.w(r[n],4,r[m])
  elif v&0xf00f==0x2002:self.w(r[n],4,r[m])
  elif v&0xff00==0x8100:self.w(r[m]+2*lo,2,r[0])
  elif v&0xf00f==0x000d:r[n]=sx(self.rd(r[0]+r[m],2),16)&MASK
  elif v&0xf0ff==0x4000:self.t=bool(r[n]>>31);r[n]=(r[n]<<1)&MASK
  elif v&0xf0ff==0x4011:self.t=sx(r[n],32)>=0
  elif v&0xf0ff==0x400b:self.pr=p+4;target=r[n]
  elif v&0xf00f==0x3001:
   w=self.rd(p+2,2)
   if w>>12!=9:raise RuntimeError('unsupported 32-bit load')
   r[n]=self.rd(r[m]+2*(w&0xfff),2);nxt=p+4
  else:
   # SH2A forms decoded independently with Capstone; require known exact forms.
   ins=next(DIS.disasm(self.rom[p-BASE:p-BASE+4],p,count=1),None)
   if not ins:raise RuntimeError(f'unknown {p:x} {v:x}')
   op=ins.op_str
   if ins.mnemonic=='rtv/n':r[0]=r[int(op[1:])];nxt=self.pr
   elif ins.mnemonic=='movmu.l' and op=='@r15+,r14':r[14]=self.pop();self.pr=self.pop()
   elif ins.mnemonic=='mulr':
    src,dst=map(lambda x:int(x[1:]),op.split(','));r[dst]=(r[dst]*r[src])&MASK
   elif ins.mnemonic=='jsr/n' and op=='@@(264,tbr)':
    if hasattr(self,'admit_post') and self.admit_post(self,r[4],r[5])<0:
     r[0]=MASK;self.pc=nxt;return
    self.calls.append((264,r[4],r[5],self.rd(r[5],4),self.rd(r[5]+4,2)));r[0]=self.queue_result&MASK
   else:raise RuntimeError(f'unsupported {p:x} {v:x} {ins.mnemonic} {op}')
  self.pc=nxt
  if target is not None:
   if self.delay:raise RuntimeError('branch in delay slot')
   self.delay=True;self.step();self.delay=False;self.pc=target
 def run(self):
  while self.pc!=STOP:self.step()
  assert self.r[15]==STACK and self.r[14]==0x12345678
  return dict(return_value=self.r[0],calls=self.calls,logs=self.logs,steps=self.steps,request0=self.rd(REQ,4),request4=self.rd(REQ+4,2))
DIS=Cs(CS_ARCH_SH,CS_MODE_SH2A|CS_MODE_BIG_ENDIAN)

def main():
 ap=argparse.ArgumentParser();ap.add_argument('firmware');a=ap.parse_args();b=zipfile.ZipFile(a.firmware).read('MAIN_APL_CPU0.mbi');assert hashlib.sha256(b).hexdigest()==EXPECTED
 cases=[]
 for idx in range(10):
  for busy in [False,True]:
   for result in [0,-2]:
    vm=VM(b,idx,busy,result);o=vm.run();good=not busy and result==0
    assert o['return_value']==(0 if good else 65535),(idx,busy,result,o)
    assert len(o['calls'])==(0 if busy else 1),(idx,busy,result,o)
    if not busy:assert o['calls'][0]==(264,4100,REQ,0,7),o
    else:assert (o['request0'],o['request4'])==(0xdeadbeef,0xa55a)
    assert len(o['logs'])==(0 if good else 1)
    if not good:assert o['logs'][0][1]==(111 if busy else 123),o
    cases.append(dict(idx=idx,busy=busy,queue_return=result,**o))
 for idx in [10,11,255,65535]:
  o=VM(b,idx,False,0).run();assert o['return_value']==65535 and not o['calls'] and o['logs'][0][1]==106 and o['request0']==0xdeadbeef;cases.append(dict(idx=idx,**o))
 table=[]
 for row in range(4):
  for col in list(range(10))+[10,65535]:
   v=VM(b,0,False,0);v.pc=0x198e07f8;v.r[4]=col;v.r[5]=row;o=v.run()
   want=struct.unpack_from('>h',b,0x198e85ac-BASE+20*row+2*col)[0] if col<10 else -1
   assert o['return_value']==want&MASK and not o['calls'] and not o['logs']
   table.append(dict(row=row,col=col,expected=want,steps=o['steps']))
 instructions=sum(c['steps']-len(c['logs']) for c in cases)+sum(c['steps'] for c in table)
 out=dict(cases=cases,table_cases=table,count=len(cases)+len(table),instructions=instructions,synthetic_logger_calls=sum(len(c['logs']) for c in cases),synthetic_queue_calls=sum(len(c['calls']) for c in cases));Path('host_results.json').write_text(json.dumps(out,indent=2));print(f"PASS {len(cases)} HCD cases + {len(table)} table cases, {instructions} stock SH2A instructions; {out['synthetic_logger_calls']} synthetic logger calls, {out['synthetic_queue_calls']} synthetic queue calls")
EXPECTED='561e1a761a45e5e0657ce058002080c0b70b49a6ebce6fae33c3249f2c6f475e'
if __name__=='__main__':main()


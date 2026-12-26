#!/usr/bin/env python3
"""Native SH2A packet-count and FIFO data primitives with explicit virtual peripheral."""
import argparse, json, hashlib, zipfile
from pathlib import Path
from run_completion import Completion
from run_host import DIS,BASE,STOP,MASK,EXPECTED
from run_consumer import MMIO
BUF=0x21000000
PTR=0x38099b3c
class Bulk(Completion):
 def __init__(self,rom):
  super().__init__(rom);self.regions.append((BUF,BUF+4096));self.fifo_in=bytearray();self.fifo_out=bytearray();self.fifo_reads=[];self.fifo_writes=[];self.fifo_active=True
 def rd(self,a,n):
  if getattr(self,'fifo_active',False) and a==MMIO+20:
   if len(self.fifo_in)<n:raise RuntimeError('virtual FIFO underrun')
   x=bytes(self.fifo_in[:n]);del self.fifo_in[:n];self.fifo_reads.append(n);return int.from_bytes(x,'big')
  return super().rd(a,n)
 def w(self,a,n,v):
  if getattr(self,'fifo_active',False) and a==MMIO+20:
   self.fifo_out.extend((v&((1<<(8*n))-1)).to_bytes(n,'big'));self.fifo_writes.append(n);return
  super().w(a,n,v)
 def step(self):
  p=self.pc;r=self.r
  if p==STOP:return super().step()
  ins=next(DIS.disasm(self.rom[p-BASE:p-BASE+4],p,count=1),None)
  if not ins:return super().step()
  mn,op=ins.mnemonic,ins.op_str
  if mn=='divu':
   assert op.startswith('r0,');dst=int(op.split(',')[1][1:]);
   if not r[0]:raise ZeroDivisionError('SH2A DIVU exception (vector not modeled)')
   r[dst]//=r[0]
  elif mn=='sub':
   m,n=map(lambda x:int(x[1:]),op.split(','));r[n]=(r[n]-r[m])&MASK
  elif mn=='shlr':
   n=int(op[1:]);self.t=bool(r[n]&1);r[n]>>=1
  elif mn=='shlr2':r[int(op[1:])]>>=2
  elif mn=='mov.l' and op.startswith('@r15+,'):
   r[int(op.split(',')[1][1:])]=self.pop()
  elif mn=='mov.l' and op.endswith(',@-r15'):
   self.push(r[int(op.split(',')[0][1:])])
  else:return super().step()
  self.steps+=1;self.pc+=ins.size
 def invoke(self,addr,*args):
  self.pc=addr;self.pr=STOP;self.r[15]=0x20002000;self.boundary=None;self.steps=0;self.r[4:4+len(args)]=args
  o=self.run_direct();assert o['stack']==0x20002000,o;return o

def main():
 ap=argparse.ArgumentParser();ap.add_argument('firmware');a=ap.parse_args();b=zipfile.ZipFile(a.firmware).read('MAIN_APL_CPU0.mbi');assert hashlib.sha256(b).hexdigest()==EXPECTED
 counts=[];fifo=[];div=[]
 # Real stock DIVU instruction exercised directly (stop immediately after instruction).
 for numerator in (0,1,63,64,65,0xffffffff):
  for denominator in (1,2,64,512,0xffffffff):
   for t in (False,True):
    v=Bulk(b);v.pc=0x198df84e;v.r[0]=denominator;v.r[6]=numerator;v.t=t;v.step();assert v.r[6]==numerator//denominator and v.t==t and v.pc==0x198df850;div.append([numerator,denominator,t,v.r[6]])
 v=Bulk(b);v.pc=0x198df84e
 try:v.step();raise AssertionError('division by zero accepted')
 except ZeroDivisionError:pass
 for pipe in range(1,6):
  for mps in (8,64,512,1024):
   for length in (0,1,mps,mps+1,2*mps,4096):
    v=Bulk(b);v.w(MMIO+108,2,0x3000|mps);v.w(MMIO+100,2,0x80);off=0x90+4*(pipe-1);v.w(MMIO+off,2,0x40);v.w(MMIO+off+2,2,0xdead)
    o=v.invoke(0x198df838,pipe,length);expected=(length+mps-1)//mps
    assert v.rd(MMIO+off+2,2)==(expected if length else 0xdead),(pipe,mps,length,o)
    assert v.rd(MMIO+off,2)==(0x340 if length else 0x40)
    if length:assert v.rd(MMIO+100,2)==0x80|pipe
    counts.append(dict(pipe=pipe,mps=mps,length=length,steps=o['steps'],count=expected))
 # Byte-aligned FIFO path deliberately use odd buffer pointer to force 8-bit write.
 for pipe in (0,1,5,9):
  for length in (0,1,2,3,7,8,18,64,127,512):
   payload=bytes((i*37+11)%256 for i in range(length));v=Bulk(b);ptr=BUF+1;v.w(PTR+4*pipe,4,ptr)
   for i,x in enumerate(payload):v.w(ptr+i,1,x)
   o=v.invoke(0x198dff98,pipe,length);assert bytes(v.fifo_out)==payload and v.rd(PTR+4*pipe,4)==ptr+length,(pipe,length,o)
   fifo.append(dict(direction='out',pipe=pipe,length=length,steps=o['steps'],widths=v.fifo_writes))
   v=Bulk(b);v.w(PTR+4*pipe,4,ptr);v.w(0x38099bb4+2*pipe,2,0);v.fifo_in=bytearray(payload);o=v.invoke(0x198e0098,pipe,length)
   actual=bytes(v.rd(ptr+i,1) for i in range(length));assert actual==payload and not v.fifo_in and v.rd(PTR+4*pipe,4)==ptr+length,(pipe,length,o,actual)
   fifo.append(dict(direction='in',pipe=pipe,length=length,steps=o['steps'],widths=v.fifo_reads))
 # Aligned FIFO accesses: 16/32-bit receive routines read rounded bus words.
 for align,width in ((2,2),(0,4)):
  for pipe in (1,5,9):
   for length in (0,1,2,3,4,5,7,8,18,64,127,512):
    payload=bytes((i*29+3)%256 for i in range(length));ptr=BUF+align
    v=Bulk(b);v.w(PTR+4*pipe,4,ptr)
    for i,x in enumerate(payload):v.w(ptr+i,1,x)
    o=v.invoke(0x198dff98,pipe,length);assert bytes(v.fifo_out)==payload and v.rd(PTR+4*pipe,4)==ptr+length,(pipe,length,align,o)
    fifo.append(dict(direction='out',pipe=pipe,length=length,align=align,steps=o['steps'],widths=v.fifo_writes))
    v=Bulk(b);v.w(PTR+4*pipe,4,ptr);v.w(0x38099bb4+2*pipe,2,0x400 if width==2 else 0x800)
    pad=(-length)%width;v.fifo_in=bytearray(payload+b'\xa5'*pad);o=v.invoke(0x198e0098,pipe,length)
    actual=bytes(v.rd(ptr+i,1) for i in range(length+pad));assert actual==payload+b'\xa5'*pad and not v.fifo_in and v.rd(PTR+4*pipe,4)==ptr+length+pad,(pipe,length,align,o,actual)
    fifo.append(dict(direction='in',pipe=pipe,length=length,align=align,steps=o['steps'],widths=v.fifo_reads,padded=pad))
 starts=[]
 for pipe in range(1,6):
  for kind in (0,1,3,5):
   for length in (1,64,65,512):
    v=Bulk(b);v.allow_lower=True;v.w(MMIO+108,2,64);v.w(0x38099d34+12*pipe,2,pipe);v.w(0x38099d34+12*pipe+10,2,kind)
    o=v.invoke(0x198df6d8,pipe,length,BUF);assert o['boundary']['reason']=='return' and v.r[0]==(65535 if kind==5 else 0),(pipe,kind,length,o)
    if kind!=5:
     assert v.rd(PTR+4*pipe,4)==BUF and v.rd(MMIO+110+pipe*2,2)&1 and v.rd(MMIO+146+4*(pipe-1),2)==(length+63)//64,(pipe,kind,length,o)
    else:assert not v.rd(MMIO+110+pipe*2,2)&1
    starts.append(dict(pipe=pipe,kind=kind,length=length,return_value=v.r[0],steps=o['steps'],mmio=o['mmio']))
 Path('bulk_results.json').write_text(json.dumps(dict(divu=div,divide_by_zero='exception stopped',packet_counts=counts,fifo=fifo,starts=starts),indent=2));print('PASS DIVU',len(div),'plus zero trap; packet counts',len(counts),'FIFO',len(fifo),'starts',len(starts),'steps',sum(x['steps'] for x in counts+fifo+starts)+len(div))
if __name__=='__main__':main()


#!/usr/bin/env python3
"""Bounded SH2A control completion and pipe IRQ routing; no physical USB."""
import argparse,hashlib,json,zipfile,re
from pathlib import Path
from run_consumer import Consumer,MMIO,REQ,ACTIVE,STATE
from run_host import DIS,BASE,STOP,MASK,EXPECTED,sx
CALLBACK=0x10000100
class Completion(Consumer):
 def __init__(self,rom,phase=7,status=0,active=True):
  super().__init__(rom,0,0,1,0,True,setup=(0x0500,5,0,0),requested=0)
  self.regions=[(0x38099b00,0x3809a000),(MMIO,MMIO+0x200)]
  self.pc=0x198e2cba;self.pr=STOP;self.r[4]=status;self.r[15]=0x20002000;self.r[14]=0x12345678;self.mmio=[];self.callbacks=[];self.diagnostics=[];self.routes=[];self.stop_routes=False
  self.w(STATE,2,int(active));self.w(ACTIVE,4,REQ);self.w(REQ+12,4,CALLBACK);self.w(REQ+20,4,0xdeadbeef);self.w(0x38099cf8,2,phase)
  for off in (54,56,58):self.w(MMIO+off,2,0x3ff)
  self.w(MMIO+60,2,0x1ff);self.w(MMIO+96,2,0xa4)
 def step(self):
  p=self.pc;r=self.r
  if p==STOP:self.boundary={'reason':'return'};return
  if p==CALLBACK:
   self.callbacks.append({'request':r[4],'status':self.rd(r[4]+20,4)});self.pc=self.pr;return
  if p==0x198db7b8+getattr(self,'diag_delta',0):
   self.diagnostics.append(r[4:8]);self.pc=self.pr;return
  if self.stop_routes and p in (0x198e2b5c,0x198df9f2,0x198df348,0x198dfbba,0x198dfa64,0x198e2cba):
   self.boundary={'reason':'lower handler boundary','address':hex(p),'args':r[4:8]};return
  ins=next(DIS.disasm(self.rom[p-BASE:p-BASE+4],p,count=1),None)
  if not ins:raise RuntimeError(f'no decode {p:x}')
  mn,op=ins.mnemonic,ins.op_str
  if mn=='not':
   m,n=map(lambda x:int(x[1:]),op.split(','));r[n]=~r[m]&MASK
  elif mn=='cmp/gt':
   m,n=map(lambda x:int(x[1:]),op.split(','));self.t=sx(r[n],32)>sx(r[m],32)
  elif mn=='extu.b':
   m,n=map(lambda x:int(x[1:]),op.split(','));r[n]=r[m]&255
  elif mn=='movmu.l' and op.startswith('@r15+,'):
   n=int(op.split(',')[1][1:]);
   for k in range(n,15):r[k]=self.pop()
   self.pr=self.pop()
  else:return super().step()
  self.steps+=1;self.pc+=ins.size
 def run_direct(self):
  self.mmio=[]
  while self.boundary is None:self.step()
  return dict(boundary=self.boundary,steps=self.steps,callbacks=self.callbacks,diagnostics=self.diagnostics,state=self.rd(STATE,2),request_status=self.rd(REQ+20,4),phase=self.rd(0x38099cf8,2),mmio=self.mmio,stack=self.r[15])

def main():
 ap=argparse.ArgumentParser();ap.add_argument('firmware');a=ap.parse_args();b=zipfile.ZipFile(a.firmware).read('MAIN_APL_CPU0.mbi');assert hashlib.sha256(b).hexdigest()==EXPECTED
 results=[]
 for status in (0,2,3,4,5,6,10):
  for active in (False,True):
   v=Completion(b,status=status,active=active);o=v.run_direct();print(status,active,o['steps'],o['callbacks'],o['state'],hex(o['request_status']));results.append(dict(status=status,active=active,**o))
   assert o['stack']==0x20002000 and o['state']==0
   expected=active and status!=5
   assert len(o['callbacks'])==int(expected) and o['request_status']==(status if expected else 0xdeadbeef),o
   if active:
    assert v.rd(MMIO+60,2)==0xff and v.rd(MMIO+96,2)==0xa4 and all(v.rd(MMIO+x,2)==0x3fe for x in (54,56,58)),o
 Path('completion_results.json').write_text(json.dumps(results,indent=2));print('PASS completion',len(results))
 irq=[];pipes=[];sequences=[]
 for phase in (1,2,3,4,6,7,8):
  for flags,mask in ((1,1),(1,0),(0,1)):
   v=Completion(b,phase=phase);v.pc=0x198e2db8;v.r[4]=flags;v.r[5]=mask;o=v.run_direct();want=phase==7 and flags&mask==1
   assert len(o['callbacks'])==int(want) and o['phase']==(0 if want else phase) and o['state']==(0 if want else 1),o
   irq.append(dict(initial_phase=phase,flags=flags,mask=mask,**o))
 for pipe in range(1,10):
  for kind in (0,1,2,3,4,65535):
   for ready in (0,16):
    v=Completion(b);v.pc=0x198e2db8;v.r[4]=1<<pipe;v.r[5]=1023;v.stop_routes=True
    v.w(0x38099d34+pipe*12,2,pipe if kind!=65535 else 0);v.w(0x38099d34+pipe*12+10,2,kind);v.w(MMIO+104,2,ready)
    o=v.run_direct();want=None if kind==65535 else 0x198dfbba if kind in (2,4) else 0x198df348 if ready else 0x198df9f2
    assert (o['boundary'].get('address'))==(hex(want) if want else None),(pipe,kind,ready,o)
    if want:assert o['boundary']['args'][0]==pipe
    pipes.append(dict(pipe=pipe,kind=kind,ready=ready,**o))
 for pipe in range(10):
  off=96 if pipe==0 else 110+pipe*2
  v=Completion(b);v.pc=0x198e3194;v.r[4]=pipe;v.w(MMIO+off,2,0xa4);o=v.run_direct();assert v.rd(MMIO+off,2)==0xa5,(pipe,o)
  pipes.append(dict(pipe=pipe,operation='enable pipe',**o))
 for setup in ((0x0500,5,0,0),(0x0900,1,0,0)):
  u=Consumer(b,0,0,1,0,True,setup=setup,requested=0);first=u.run();assert first['phase']==1 and first['boundary']['reason']=='next receive'
  v=Completion(b,phase=1);v.mem.update(u.mem);v.w(0x38099d30,4,REQ+64);v.w(REQ+74,2,1);v.w(REQ+12,4,CALLBACK);v.w(REQ+20,4,0xdeadbeef)
  v.pc=0x198e2b5c;v.r[15]=0x20002000;v.pr=STOP;second=v.run_direct();assert second['phase']==7 and not second['callbacks'],second
  v.pc=0x198e2db8;v.pr=STOP;v.r[4]=1;v.r[5]=1;v.boundary=None;v.steps=0;third=v.run_direct();assert third['phase']==0 and third['callbacks']==[{'request':REQ,'status':0}],third
  sequences.append(dict(setup=setup,setup_result=first,ack_result=second,completion_result=third))
 Path('irq_results.json').write_text(json.dumps(irq,indent=2));Path('pipe_results.json').write_text(json.dumps(pipes,indent=2));Path('sequences.json').write_text(json.dumps(sequences,indent=2));print('PASS irq',len(irq),'pipe',len(pipes),'sequence',len(sequences),'steps',sum(x['steps'] for x in results+irq+pipes)+sum(x[k]['steps'] for x in sequences for k in ('setup_result','ack_result','completion_result')))
if __name__=='__main__':main()


"""Use one SH memory model for both USB addresses. No physical USB."""
from pipe_events import ring,Task,MMIO,STATE,ACTIVE,REQ,BUF,event,READY,EMPTY
from pipe_vm import Pipes,derive
from run_host import BASE,ENTRY
from pnd407 import Device
import json
from pathlib import Path

class Host(Task,Pipes):
 def phone_irq(self,cfg):
  # Candidate only. Pipe 7 is an existing template, not a proven free pipe.
  row=0x1c097148+52
  table=BUF+1152;record=table+64
  for i,x in enumerate(cfg):self.w(BUF+512+i,1,x)
  assert self.rd(row,2)==0
  self.invoke(0x199eefc0+self.high,1,table)
  assert self.rd(row+16,4)==table
  self.w(table+4,4,20)
  self.w(table,4,record)
  template=self.records+0x348
  assert self.rd(template,2)==7
  for i in range(12):self.w(record+i,1,self.rd(template+i,1))
  self.invoke(0x199eefce+self.high,1,BUF+512,0)
  assert self.r[0]==0 and self.rd(row,2)==1
  return [self.rd(record+i,2) for i in (0,2,4,6)]
 def phone_out(self,cfg):
  row=0x1c096c40+52
  table=BUF+1024;record=table+64
  for i,x in enumerate(cfg):self.w(BUF+512+i,1,x)
  assert self.rd(row,2)==0
  self.invoke(0x199ee750+self.high,1,table)
  assert self.rd(row+16,4)==table
  self.w(table+4,4,0)
  self.w(table,4,record)
  for i in range(12):self.w(record+i,1,self.rd(self.records+0x1e0+i,1))
  self.invoke(0x199ee75e+self.high,1,BUF+512,1)
  assert self.r[0]==0 and self.rd(row,2)==1
  return [self.rd(record+i,2) for i in (0,2,4,6)]
 def __init__(self,rom,d,h):
  super().__init__(rom)
  self.diag_delta=self.pipe_delta=d
  self.high=h
  self.allow_lower=True
  self.visited=[]
  self.log=0x19926ab0 if d else 0x19926c18
  self.regions.extend([(0x38099300,0x38099b00),(0x1c096c00,0x1c097400)])
  start=self.rd(0x198dd0a4+d,4)
  self.regions.append((start,start+1200))
  self.records=start
  for i in range(1200):self.mem[start+i]=rom[start+i-BASE]
 def rd(self,a,n):
  if hasattr(self,'records') and self.records<=a<=self.records+1200-n:
   return int.from_bytes(bytes(self.mem[a+i] for i in range(n)),'big')
  return super().rd(a,n)
 def close_phone(self):
  # Isolate OS cancellation and notification. No real drain is implied.
  self.cancel_trace=[]
  try:
   for entry in (0x199eeffc,0x199ee77e,0x199eebaa):
    self.invoke(entry+self.high,1)
   assert self.cancel_trace==[7,1,2],self.cancel_trace
   return self.cancel_trace
  finally:del self.cancel_trace
 def step(self):
  pc=self.pc-self.diag_delta
  if hasattr(self,'cancel_trace') and pc in (0x198e09c6,0x198e0618):
   if pc==0x198e09c6:self.cancel_trace.append(self.r[4])
   else:assert self.r[4]==9
   self.r[0]=0;self.pc=self.pr;return
  if self.pc==self.log or pc==0x198e067e:
   self.r[0]=int(pc==0x198e067e);self.pc=self.pr;return
  if pc==0x198dd3ec:self.pc+=2;return
  if pc==0x198dd5ac:self.boundary={'reason':'opened'};return
  super().step()
 def open_pnd(self,a,dev,cfg):
  assert 1<=a<=10
  for i,x in enumerate(dev):self.w(BUF+i,1,x)
  for i,x in enumerate(cfg):self.w(0x380996a4+i,1,x)
  self.w(BUF+2048,2,a)
  self.r[13]=BUF+2048;self.r[14]=BUF+10;self.r[12]=self.log
  self.r[15]=0x20001fc0;self.w(self.r[15]+16,4,BUF+8)
  self.pc=0x198dd2ea+self.diag_delta
  self.steps=0;self.boundary=None
  self.run_direct()
  assert self.rd(0x3809954c+2*a,2)==255
  return self.snapshot(a)
 def snapshot(self,a):
  rows=[]
  for base in (0x1c096c40,0x1c097148,0x1c096ec4):
   r=base+52*a
   p=self.rd(self.rd(r+16,4),4)
   vals=[self.rd(p+i,2) for i in (0,2,4,6)]
   assert vals[0]==self.rd(r+12,2)
   rows.append(vals)
  return rows

 def phone_in(self,cfg):
  # Fixture: time-share the front buffer field on pipes 1 and 2. Take the
  # buffer field taken from the other stock bulk template. IRQ uses a separate template.
  a=1;row=0x1c096ec4+52*a
  table=BUF+1280;record=table+64
  for i,x in enumerate(cfg):self.w(BUF+512+i,1,x)
  assert self.rd(row,2)==0
  self.invoke(0x199eeb7c+self.high,1,table)
  assert self.rd(row+16,4)==table
  self.w(table+4,4,0)
  self.w(table,4,record)
  for i in range(12):self.w(record+i,1,self.rd(self.records+0x1e0+12+i,1))
  self.w(record+4,2,self.rd(self.records+0x1e0+4,2))
  self.invoke(0x199eeb8a+self.high,a,BUF+512,0)
  assert self.r[0]==0 and self.rd(row,2)==1
  return [self.rd(record+i,2) for i in (0,2,4,6)]
 def packet(self,row,data,incoming):
  p,cfg,buf,maximum=row
  a=maximum>>12;n=len(data)
  assert (n or (incoming and p==3)) and 0<=n<=(maximum&2047) and (maximum&2047) in (4,8,64,512)
  assert not any(self.rd(STATE+2*i,2) for i in range(1,10))
  requested=(maximum&2047) if p in (3,6,7) else n
  self.fifo_active=True;self.fifo_out.clear();self.calls=[];self.callbacks=[]
  self.w(MMIO+108,2,maximum);self.w(MMIO+104,2,cfg)
  self.w(MMIO+106,2,buf);self.w(MMIO+34,2,0x2000)
  for i,x in enumerate(row):self.w(0x38099d34+12*p+i*2,2,x)
  self.w(0x38099d34+12*p+10,2,0)
  self.w(0x38099d30,4,BUF+2048);self.w(BUF+2054,2,3)
  self.w(MMIO+110+2*p,2,1)
  for off,width,x in [(4,2,65535),(6,2,a),(8,4,BUF+1),(16,4,requested),(24,2,p)]:self.w(REQ+off,width,x)
  self.w(MMIO+0xd0+2*a,2,0xc0);self.w(MMIO+8,2,1)
  self.w(MMIO+94,2,a<<12)
  for i,x in enumerate(data):self.w(BUF+1+i,1,0 if incoming else x)
  self.invoke(ENTRY+self.diag_delta,REQ)
  assert self.calls==[(264,4100,REQ,0,7)],self.calls
  self.mail_item=REQ
  trace=self.worker(False)
  assert trace==[(0x198df6d8 if incoming else 0x198df304,p,requested)],trace
  assert self.rd(ACTIVE+4*p,4)==REQ and self.rd(STATE+2*p,2)==1
  if incoming:
   self.fifo_in=bytearray(data)
   self.w(MMIO+34,2,0x2000|n)
  event(self,self.diag_delta,p,READY if incoming else EMPTY)
  assert self.callbacks==[dict(request=REQ,status=2 if incoming else 0)],self.callbacks
  assert not self.rd(STATE+2*p,2) and self.rd(REQ+16,4)==n
  result=bytes(self.rd(BUF+1+i,1) for i in range(n)) if incoming else bytes(self.fifo_out)
  assert result==data
  return result

if __name__=='__main__':
 device=Device()
 dd=device.descriptor(1,18);cfg=device.descriptor(2,64)
 reports={}
 for label,rom,d,h in [('50.01.01',ring.new,0,0),('50.00.07',ring.old,12,-1204)]:
  table=[]
  for a in range(1,11):
   host=Host(rom,d,h)
   rows=host.open_pnd(a,dd,cfg)
   assert [x[0] for x in rows]==[4,6,3]
   assert all(x[3]>>12==a for x in rows)
   table.append(rows)
  reports[label]=table
  print('PASS',label,'10 independent PND opens')
 assert reports['50.01.01']==reports['50.00.07']
 Path('pnd-addresses.json').write_text(json.dumps(reports,indent=2))


from run_bulk import Bulk,BUF
from run_host import BASE,DIS
channels=[('out',0x199ee7dc,0x1c096c40,1),('interrupt',0x199ef092,0x1c097148,6),('in',0x199eec12,0x1c096ec4,2)]
class Pipes(Bulk):
 def step(self):
  pc=self.pc-self.pipe_delta
  if pc in (0x198deda0,0x198e1cba):
   self.r[0]=0;self.pc=self.pr;return
  if pc==0x198e1e40:self.visited.append(self.rd(self.r[6]+2,1))
  if pc==0x198e1f1e:
   assert self.r[12]==12
   self.r[11]=(self.r[11]<<12)&0xffffffff;self.pc+=2;self.steps+=1;return
  if pc in (0x198e1eba,0x198e1ef8):
   ins=next(DIS.disasm(self.rom[self.pc-BASE:self.pc-BASE+4],self.pc))
   assert ins.mnemonic=='bset' and ins.op_str.endswith(',r7')
   self.r[7]|=1<<int(ins.op_str.split(',')[0][1:])
   self.pc+=2;self.steps+=1;return
  super().step()

def derive(cpu,device,data,low,high):
 assert device==1 and len(data)<512
 cpu.pipe_delta=low
 cpu.fifo_active=False
 cpu.visited=[]
 rows=[]
 for index,(name,entry,base,pipe) in enumerate(channels):
  cpu.regions.append((base,base+104))
  row=base+52*device
  table=BUF+1024+index*128
  for i,x in enumerate(data):cpu.w(BUF+512+i,1,x)
  cpu.w(row+16,4,table)
  cpu.w(table,4,table+64)
  cpu.w(table+64,2,pipe)
  start=len(cpu.visited)
  result=cpu.invoke(entry+high,device,BUF+512,int(name=='out'))
  assert not result['mmio']
  cfg=cpu.rd(table+66,2)
  packet=cpu.rd(table+70,2)&2047
  rows.append((cpu.r[0],cfg,packet))
  assert cpu.visited[start:] and cpu.rd(table+64,2)==pipe
 return rows


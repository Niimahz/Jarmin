"""Place the relocation-free adapter in VM-only space after verified CPU0."""
from elftools.elf.elffile import ELFFile
from run_host import BASE,DIS,MASK,sx
from ring import Send,BUF
from profile_cpu import rom,resolve
RPC_SEND=resolve(0x1994381a)
from pathlib import Path
import hashlib
path=Path('radio-407-LAB.o')
digest=hashlib.sha256(path.read_bytes()).hexdigest()
with path.open('rb') as f:
 elf=ELFFile(f)
 assert elf['e_machine']=='EM_SH' and not elf.little_endian and elf['e_flags']==19
 sym,=elf.get_section_by_name('.symtab').get_symbol_by_name('_jr_rpc_send')
 section=elf.get_section(sym['st_shndx'])
 start=sym['st_value'];end=start+sym['st_size']
 assert end>start and section.name=='.text'
 for sec in elf.iter_sections():
  if sec['sh_type'] in ('SHT_RELA','SHT_REL') and sec['sh_info']==sym['st_shndx']:
   assert all(not start<=r['r_offset']<end for r in sec.iter_relocations())
 image=rom+section.data()[start:end]
entry=BASE+len(rom)
ctx=BUF+2048
class Adapter(Send):
 def __init__(self):super().__init__(image)
 def step(self):
  p=self.pc
  if entry<=p<BASE+len(image):
   ins=next(DIS.disasm(image[p-BASE:p-BASE+4],p,count=1))
   r=self.r
   if ins.mnemonic=='swap.b' and ins.op_str=='r1,r1':
    r[1]=(r[1]&0xffff0000)|((r[1]&255)<<8)|((r[1]>>8)&255)
   elif ins.mnemonic=='dt' and ins.op_str=='r1':
    r[1]=(r[1]-1)&MASK;self.t=r[1]==0
   elif ins.mnemonic=='mov.b' and ins.op_str=='@r5+,r0':
    r[0]=sx(self.rd(r[5],1),8)&MASK;r[5]+=1
   elif ins.mnemonic=='mov.b' and ins.op_str=='r0,@r2+':
    self.w(r[2],1,r[0]);r[2]+=1
   else:return super().step()
   self.steps+=1;self.pc+=ins.size;return
  return super().step()
 def execute(self,data):
  self.frame=ctx+21
  self.w(ctx,4,BUF);self.w(ctx+4,4,int.from_bytes(data[:4],'big'))
  self.w(ctx+8,4,RPC_SEND);self.w(ctx+20,1,0x42)
  for i,b in enumerate(data):self.w(BUF+512+i,1,b)
  self.invoke(entry,ctx,BUF+512,len(data))
  ok=self.r[0]==0
  assert self.rd(ctx+16,4)==(0 if ok else 2)
  if not ok:
   previous=self.events.copy()
   self.invoke(entry,ctx,BUF+512,len(data))
   assert self.r[0]==MASK and previous==self.events
  return ok


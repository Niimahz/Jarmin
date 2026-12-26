"""Run a valid message through the ARM receiver, including partial drops."""
from pnd_queue407 import Queue,DATA,BLOCK,register,ELFFile,UC_HOOK_CODE,UC_ARM_REG_PC,UC_ARM_REG_LR
from native_queue407 import TMP
import struct
message=b'JIO1'+bytes([3,1,129,0])+struct.pack('>III',7,0,0)
frame=struct.pack('<HHHH',0x4a52,0,24,0)+struct.pack('>I',1)+message
out=0x20001e00
for mode in ('ok','pointer_only','handle_only','neither'):
 v=Queue();v.descriptor(2,64);v.configure(512,registration=register);v.install()
 with open('pnd407-arm.LAB.elf','rb') as f:
  table=ELFFile(f).get_section_by_name('.symtab')
  def entry(name):return table.get_symbol_by_name(name)[0]['st_value']
  v.bind_receiver(entry('jr_receive407'),DATA,entry('jr_bind407'))
 attempts=[]
 def inject(u,pc,*args):
  attempts.append(pc)
  assert v.word(v.ctx+44)==2 and v.word(v.ctx+16)==0
  assert bytes(u.mem_read(out,532))==b'X'*532
  if mode=='ok':return
  if mode=='pointer_only':v.put(v.ctx+20,0)
  if mode=='handle_only':v.put(v.ctx+48,0)
  u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 # Intercept before the wrapper body, after its entry observer.
 v.u.hook_add(UC_HOOK_CODE,inject,begin=0x8056696c,end=0x8056696c)
 v.u.mem_write(out,b'X'*532);v.u.mem_write(BLOCK,frame)
 v.live=True
 assert not v.bind_live(len(frame))
 v.put(TMP,DATA);v.put(TMP+4,len(frame))
 assert v.ring(0x8029578a,v.app,TMP)==1
 rc=v.read_arm(out)
 assert bytes(v.u.mem_read(v.ctx+60,20))==message
 if mode=='ok':
  assert rc==20 and v.frees==1 and v.word(v.ctx+16)==1
  assert bytes(v.u.mem_read(out,532))==message+b'X'*512
  v.retired()
 else:
  assert rc==-5 and v.frees==0 and not v.word(v.ctx+16)
  assert bytes(v.u.mem_read(out,532))==b'X'*532 and v.word(v.ctx+44)==2
  assert v.bind_live(32)==0xffffffff
 assert v.read_arm(out)==-1 and len(attempts)==1
 print('PASS',mode)


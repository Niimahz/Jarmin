"""Garmin 4.07 port registration in Unicorn. Model heap storage, execute stock mutexes and handle checks."""
from pnd407 import UC_HOOK_CODE,UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3,UC_ARM_REG_LR,UC_ARM_REG_PC
TABLE=0x81b951a8
USBSTATE=0x81b8f020
REGISTER=0x804e0578
CLIENTS=0x81b94be4
CTX=0x20000400
from elftools.elf.elffile import ELFFile
from boot407 import startup,start_checks
def mutex_check(v,task):
 a,b=0x22000b00,0x22000b20
 def call(pc,x):
  v.args(x);v.call(pc)
 assert task and v.word(0x81135f18)==task and not v.word(task+36)
 for x in (a,b):call(0x801b0130,x)
 for x in (a,a,b):call(0x801b0230,x)
 assert v.word(a+8)==v.word(b+8)==task and v.word(a+20)&65535==1
 assert v.word(task+36)==b and v.word(b)==a and v.word(a+4)==b
 call(0x801b0140,a)
 assert v.word(a+8)==task and not v.word(a+20)&65535
 call(0x801b0140,a)
 assert not v.word(a+8) and not v.word(b) and v.word(task+36)==b
 call(0x801b0140,b)
 assert not v.word(b+8) and not v.word(task+36)

def register(v,occupied=(),fail=0,clients=(),recover=False):
 u=v.u
 u.mem_map(0x81b94000,8192)
 u.mem_map(0x22000000,4096)
 handle=startup(v)
 mutex_check(v,handle)
 touched=set();mapped=[];acquisitions=[]
 assert v.word(0x804e08a0)==0x807cdd80
 assert v.word(0x807cdd94)==0x807cdd2c and v.word(0x807cdd3c)==0x80688d99
 assert len(set(occupied))==len(occupied)
 for i in occupied:
  assert 0<=i<16
  v.put(TABLE+116*i+94,1,1)
  v.put(TABLE+116*i+92,255,1)
 v.put(TABLE,len(occupied),2)
 previous={i:bytes(u.mem_read(TABLE+4+i*116,116)) for i in occupied}
 for i in clients:v.put(CLIENTS+92*i+68,1,1)
 v.put(CLIENTS,len(clients),2)
 with open('pnd407-arm.LAB.elf','rb') as f:
  elf=ELFFile(f);code=elf.get_section_by_name('.text')
  assert code['sh_addr']==0x26000000 and len(code.data())<=8192
  u.mem_map(0x26000000,8192);u.mem_write(0x26000000,code.data())
  def symbol(name):return elf.get_section_by_name('.symtab').get_symbol_by_name(name)[0]['st_value']
  boot_entry=symbol('jr_start407')
  cleanup,finish=symbol("jr_recover407"),symbol("jr_recovered407")
  entry=elf.get_section_by_name('.symtab').get_symbol_by_name('jr_register407')[0]['st_value']
 for i,x in enumerate((REGISTER+1,CLIENTS,TABLE,USBSTATE,0,65535,65535,0,0,0x8056696d,0x80563281,0x80688e5d)):v.put(CTX+4*i,x)
 v.args(CTX)
 allocated=[];trace=[];lock=set();events=[];released=[];recovery={}
 def run(pc,arg=1):
  v.args(CTX,arg);v.call(pc)
  x=u.reg_read(UC_ARM_REG_R0)
  return x if x<2**31 else x-2**32
 def service(u,pc,*args):
  a,b,c=[u.reg_read(r) for r in (UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2)]
  result=1
  if pc in (0x80526390,0x80688d98,0x80295712):
   trace.append(hex(pc))
   if pc==0x80688d98:assert not lock
   return
  if pc in (0x801b0230,0x801b0140):
   assert a==0x81b95920 or a in [CLIENTS+72+92*i for i in range(16)]
   if pc==0x801b0230:
    assert a not in lock
    assert not v.word(a+8)
    lock.add(a);touched.add(a);acquisitions.append(a)
   else:
    assert v.word(a+8)==handle
    lock.remove(a)
   return
  elif pc==0x8028a1bc:
   ptr=v.word(a)
   assert ptr in allocated and ptr not in released
   released.append(ptr)
  elif pc==0x801b115c:
   assert b==1024
   events.append(b)
   return
  elif pc==0x80289d90:pass
  elif pc==0x8028a0fc:
   assert a==(320 if allocated else 512) and b==3
   if fail==len(allocated)+1:
    v.put(c,0);result=0
   else:
    p=0x22000000+512*len(allocated)
    h=0x22000808+16*len(allocated)
    v.put(h-8,2);v.put(h,p|3)
    allocated.append(h);v.put(c,h)
  elif pc in (0x8028a264,0x8028a276,0x8028a470):
   assert a in allocated
   if pc==0x8028a264:mapped.append(a)
   return
  else:raise AssertionError(hex(pc))
  u.reg_write(UC_ARM_REG_R0,result);u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
 hooks=[u.hook_add(UC_HOOK_CODE,service,begin=x,end=x) for x in (0x8028a1bc,0x801b115c,0x80289d90,0x80526390,0x80688d98,0x80295712,0x801b0230,0x801b0140,0x8028a0fc,0x8028a264,0x8028a276,0x8028a470)]
 try:
  start_checks(v,boot_entry,CTX,handle)
  if recover:
   assert fail and v.word(CTX+16)==3
   assert run(cleanup,0)<0 and run(entry)<0 and not released
   if fail>1:
    slot=TABLE+4+116*(v.word(USBSTATE)>>16)
    v.put(slot+96,1,2)
    assert run(cleanup)==-2 and not released and not events
    v.put(slot+96,0,2)
    assert run(cleanup)==1 and events==[1024]
    assert run(finish)<0 and run(entry)<0 and run(cleanup)<0
    v.process_event(events.pop())
    assert run(finish,0)<0 and run(finish)==0
   else:assert run(cleanup)==0
   assert len(released)==len(allocated) and not lock
   assert v.word(TABLE)&65535==len(occupied) and v.word(CLIENTS)&65535==len(clients)
   assert v.word(USBSTATE)&255==1
   recovery=dict(failure=fail,freed=len(released),close_event=fail>1)
   allocated.clear();released.clear();trace.clear();fail=0
   v.args(CTX);v.call(entry)
   assert u.reg_read(UC_ARM_REG_R0)==0
   recovery['reopened']=True
 finally:
  for hook in hooks:u.hook_del(hook)
 assert not lock and all(bytes(u.mem_read(TABLE+4+i*116,116))==data for i,data in previous.items())
 rc=u.reg_read(UC_ARM_REG_R0)
 state=v.word(CTX+16);client=v.word(CTX+20);port=v.word(CTX+24)
 if state:
  v.args(CTX);v.call(entry)
  assert u.reg_read(UC_ARM_REG_R0)==0xffffffff
 assert not v.word(handle+36) and all(not v.word(a+8) for a in touched)
 assert set(allocated)<=set(mapped)
 v.registration=dict(native_mutex_calls=len(acquisitions),native_maps=len(mapped),boot=v.boot,recovery=recovery,state=state,rc=rc if rc<2**31 else rc-2**32,client=client,clients=v.word(CLIENTS)&65535,occupied=list(occupied),result=port,trace=trace,allocations=len(allocated),table_count=v.word(TABLE)&65535,usb_state=v.word(USBSTATE)&255)
 if rc:
  assert state!=2 and port==client==65535
  return False
 assert state==2 and client==next(i for i in range(16) if i not in clients)
 assert port==next(i for i in range(16) if i not in occupied)
 assert trace==['0x80295712','0x80526390','0x80688d98','0x80295712','0x80295712']
 assert v.word(USBSTATE)>>16==port and v.registration['table_count']==len(occupied)+1
 v.port=port;v.slot=TABLE+116*port;v.app=v.slot+52
 for q,p in zip((v.slot+16,v.app),allocated[1:]):
  assert [v.word(q+k) for k in (4,16,20,24)]==[v.word(p)&~3,20,16,0]
 return True

def scenarios():
 from native_queue407 import Native
 import json
 from pathlib import Path
 reports={}
 for name,ports,clients,fail in [
   ('empty',(),(),0),('gaps',(0,1,3),(0,2),0),('last',range(15),range(15),0),
   ('ports_full',range(16),(),0),('clients_full',(),range(16),0),
   ('client_memory',(),(),1),('first_ring',(),(),2),('second_ring',(),(),3)]:
  v=Native();v.u.mem_map(0x81b8f000,0x5000)
  ok=register(v,ports,fail,clients)
  r=v.registration
  if fail:
   assert not ok and r['state']==3 and r['allocations']==fail-1
   if fail>1:assert r['table_count']==1 and r['usb_state']==0
  elif name.endswith('full'):
   assert not ok and r['state']==0 and r['allocations']==0 and r['usb_state']==1
  else:assert ok
  reports[name]=r
 for fail in (1,2,3):
  for mode,ports,clients in [('empty',(),()),('gaps',(0,1,3),(0,2)),('last',range(15),range(15))]:
   v=Native();v.u.mem_map(0x81b8f000,0x5000)
   assert register(v,ports,fail,clients,True)
   reports[f'reopen_{fail}_{mode}']=v.registration
 Path('registration407.json').write_text(json.dumps(reports,indent=2))
 print('PASS 8 registration + 9 failed allocation cleanup/reopen cases')
if __name__=='__main__':
 import ring
 scenarios()


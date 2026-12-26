"""Stock USB startup in a fresh 4.07 VM. Kernel scheduling is modeled."""
from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_LR,UC_ARM_REG_PC,UC_ARM_REG_SP
TASK=0x81120800
RX=0x81b9307c
TX=0x81b93098
LOCK=0x81b932b4
STATE=0x81b8f020
BOOT=0x20000500
def startup(v):
 u=v.u
 u.mem_map(TASK&~4095,4096)
 v.recovery_mapped=True
 assert not v.word(STATE) and not v.word(RX+16) and not v.word(TX+16)
 table=v.word(0x807cdd94)
 create,signal=(v.word(table+i)&~1 for i in (0,4))
 assert (create,signal)==(0x80688eb0,0x80688e84)
 # One synthetic caller, ready and higher priority than USB. The ROM creates
 # the USB frame and runs its own ready-list insertion and context switch.
 u.mem_map(0x81135000,4096)
 head=0x81135f18;caller=0x81135100
 v.put(head,caller);v.put(caller+17,5,1);v.put(caller+22,1,1)
 descriptor=0x807cdd08
 task=v.word(descriptor)
 log=[]
 def observe(u,pc,size,user):
  log.append(hex(pc))
 hooks=[u.hook_add(UC_HOOK_CODE,observe,begin=p,end=p) for p in
        (0x801af710,0x8067c358,0x801b115c,0x801af998,task&~1,0x80295712,0x801b0130)]
 try:
  v.call(create)
  handle=v.word(TASK+4)
  assert handle==(v.word(descriptor+8)-160)&~7 and handle==v.word(0x81135f00)
  assert v.word(0x81135f04)==1
  frame=v.word(handle+12)
  assert v.word(frame+4)==task==0x80569a51 and v.word(frame+60)==handle
  assert not v.word(handle+4) and not v.word(caller)
  v.call(signal)
  assert v.word(handle+4)==16 and v.word(caller)==handle and not v.word(handle)
  assert v.word(head)==caller
  u.reg_write(UC_ARM_REG_SP,0x20003000);u.reg_write(UC_ARM_REG_LR,0x20000101)
  u.emu_start(0x801afe99,0x80569acc,count=3000)
  assert u.reg_read(UC_ARM_REG_PC)==0x80569acc and not v.word(handle+4)
  assert v.word(head)==handle==v.word(head-4)
  assert u.reg_read(UC_ARM_REG_SP)==handle-112
  u.emu_start(0x80569acd,0x80569a62,count=500)
  assert u.reg_read(UC_ARM_REG_PC)==0x80569a62
  v.usb_wait=u.context_save()
 finally:
  for h in hooks:u.hook_del(h)
 assert log==['0x801af710','0x801b0130','0x801b0130','0x8067c358','0x801b115c',
              '0x801af998','0x80569a50','0x80295712','0x80295712','0x801b0130','0x801b0130'],log
 assert v.word(STATE)==1
 assert [v.word(LOCK+i) for i in (16,40)]==[0x80569cc0,0x80569cd4]
 for i,x in enumerate((TASK,RX,TX,LOCK,LOCK+24,0,0)):v.put(BOOT+4*i,x)
 v.boot=dict(task=hex(task),event=16,sequence=log,task_handle=hex(handle),
             initial_frame=hex(frame),caller='synthetic',physical=False)
 return handle

def start_checks(v,entry,ctx,handle):
 def attempt(event=16,task=handle):
  v.args(ctx,BOOT,event,task);v.call(entry)
  return v.u.reg_read(UC_ARM_REG_R0)
 for ev in (0,0x40,0x100,0x400,0x410,0x110):
  assert attempt(ev)==0xffffffff
 assert attempt(task=0)==attempt(task=handle+4)==0xffffffff
 bad=[(handle+4,256),(handle+24,0),(handle+28,0),(handle+32,0),(STATE,0),(TASK,1),(TASK+8,1),(LOCK+16,0),(LOCK+40,0)]
 for q in (RX,TX):
  bad.extend((q+i,x) for i,x in ((0,1),(4,0),(8,1),(12,1),(16,0),(20,16),(24,1)))
 for a,x in bad:
  old=v.word(a);v.put(a,x)
  assert attempt()==0xfffffffe,(hex(a),x)
  v.put(a,old)
  assert not v.word(BOOT+24) and not v.word(ctx+16)
 v.boot['rejected_before_start']=8+len(bad)
 rc=attempt()
 assert v.word(BOOT+20)==handle and v.word(BOOT+24)==(3 if rc else 2)
 assert attempt()==0xffffffff
 v.boot['duplicate_rejected']=True
 v.boot['first_rc']=rc if rc<2**31 else rc-2**32
 v.u.reg_write(UC_ARM_REG_R0,rc)


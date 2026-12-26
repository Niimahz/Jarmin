"""Consume the OEM cancel message in a separate, synthetic worker context."""
from run_consumer import BEGIN,ACTIVE,STATE,SLOT
def consume(src,delta,req,msg,active):
 v=type(src)(src.rom)
 v.regions.extend(src.regions)
 v.mem.update(src.mem)
 v.diag_delta=delta
 v.mail_item=msg
 pipe=v.rd(msg+16,2)
 assert pipe in (6,7)
 v.w(ACTIVE+4*pipe,4,req)
 v.w(STATE+2*pipe,2,int(active))
 v.pc=BEGIN+delta
 v.r[11:14]=[2,SLOT,0x198e065e+delta]
 v.r[9]=17;v.r[15]-=12
 seen=False
 for _ in range(3000):
  if v.pc==0x198dfbba+delta:
   assert v.r[4:6]==[pipe,5]
   seen=True;v.allow_lower=True
  if v.pc==0x198e071a+delta:
   assert seen and v.r[4:6]==[2,msg] and v.rd(STATE+2*pipe,2)==0 and not v.calls
   return dict(started_active=active,status=5,pipe_state=0,normal_notification=False,stop='message release entry')
  if v.pc==BEGIN+delta and v.arrival:raise AssertionError('unexpected early return')
  v.step()
 raise RuntimeError(hex(v.pc))


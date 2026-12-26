from pipe_events import *
for rom,d in ((ring.new,0),(ring.old,12)):
 for code in (3,4,5,0,12,65535):
  v=Task(rom);init(v,d,2,64,64)
  tr=v.deliver(code,[1,2,4],[8,16,32])
  assert tr[0][0]==0x198e0eb8 and tr[0][1]==BUF+3018
  assert tr[1:]=={3:[(READY,8,1)],4:[(EMPTY,32,4)],5:[(RETRY,16,2)]}.get(code,[])
  assert not v.callbacks
 for p in (1,2):
  v=Task(rom);init(v,d,p,64,64)
  v.w(REQ+4,2,0xffff);v.w(REQ+6,2,1)
  v.invoke(0x198e0834+d,REQ)
  assert v.calls==[(264,4100,REQ,0,7)]
  v.mail_item=REQ
  v.w(MMIO+8,2,0)
  v.w(MMIO+0xd2,2,0xc0)
  v.w(MMIO+94,2,0x1000)
  assert not v.worker(False) and v.callbacks==[dict(request=REQ,status=10)]
  assert v.rd(STATE+2*p,2)==0 and not v.fifo_out and not v.fifo_reads
 print('PASS six event selectors and two disconnected-port cases',d)


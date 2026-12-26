"""Inject loss after IRQ acknowledgement. A virtual deadline supplies cancellation."""
from pipe_events import Task,init,ring,MMIO,STATE,BUF,REQ
import json
from pathlib import Path

def exercise(rom,d,p,queue_error):
 v=Task(rom);init(v,d,p,64,64)
 v.w(MMIO+34,2,0x2000)
 v.submit(p)
 src=0x400 if p==1 else 0x100
 offset=74 if p==1 else 70
 v.w(MMIO+48,2,0x700);v.w(MMIO+64,2,src)
 v.w(MMIO+offset,2,1<<p)
 assert v.capture(True,queue_error) is None
 assert v.returned and not v.callbacks and v.rd(STATE+2*p,2)==1
 assert v.rd(MMIO+64,2)==0 and v.rd(MMIO+offset,2)==0
 sent=len(v.fifo_out)
 v.queue_result=0
 v.mail_item=BUF+3200
 v.w(v.mail_item+4,2,9)
 v.w(v.mail_item+16,2,p)
 assert not v.worker(True)
 assert not v.callbacks and not v.rd(STATE+2*p,2)
 assert len(v.fifo_out)==sent
 return dict(pipe=p,queue_result=queue_error,bytes_staged=sent,manual_cancel=9,active_after=False,callbacks=0)
results={}
for label,rom,d in [('50.01.01',ring.new,0),('50.00.07',ring.old,12)]:
 results[label]=[exercise(rom,d,p,err) for p in (1,2) for err in (-50,-1)]
assert results['50.00.07']==results['50.01.01']
Path('lost-event.json').write_text(json.dumps(results,indent=2))
print('PASS four lost notification and cancellation cases per release')


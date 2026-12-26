"""Deadline order tests on the two CPU0 images. Clock input is simulated."""
from mail_wait import Wait,ring,BUF,TASK,FRAME,DEST,TIMEOUT

def trial(rom,q,t,order):
 m=Wait(rom);h=m.register(q,t)
 if t>1:
  m.advance(t-1)
  assert m.rd(TASK+40,4)==1 and m.rd(FRAME+40,4)==0
  assert m.rd(h,4)==TASK
 if order=='same-tick-send':m.advance(1,False)
 if order in ('early','same-tick-send'):
  m.service(264,q,BUF+32)
  m.idle_timer();m.ready()
  assert m.rd(DEST,4)==BUF+32
  m.advance(t+1)
  assert m.rd(FRAME+40,4)==0 and m.rd(DEST,4)==BUF+32
 else:
  m.advance(1 if order=='timeout' else 3)
  assert m.rd(FRAME+40,4)==TIMEOUT and m.rd(DEST,4)==0
  m.ready();m.idle_timer()
  # Drain a late notification before reuse in this isolated fixture.
  m.service(264,q,BUF+32)
  assert m.rd(DEST,4)==0 and m.rd(FRAME+40,4)==TIMEOUT
  assert m.service(272,q)==BUF+32
 assert m.service(272,q)==-50
 assert m.rd(h,4)==m.rd(h+4,4)==h
 m.ready();m.idle_timer()

for rom in (ring.new,ring.old):
 for q in (4100,4105,4106):
  for t in (1,20,500):
   for mode in ('early','same-tick-send','timeout','overshoot'):trial(rom,q,t,mode)
 print('PASS 36 CPU0 timer cases')


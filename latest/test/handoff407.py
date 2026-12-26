"""Stock 4.07 finite waits under Unicorn. No production admission changes."""
from unicorn.arm_const import UC_ARM_REG_C1_C0_2,UC_ARM_REG_CPSR
from unicorn import UC_HOOK_CODE

def exercise(u,call,symbols,pack):
 G,T,O,W=0x81135f18,0x23012000,0x23012100,0x23012200
 for page in [0x81111000,0x81138000,0x81120000,0x81101000]:u.mem_map(page,4096)
 def wr(p,*args):u.mem_write(p,pack(*args))
 def rd(p):return int.from_bytes(u.mem_read(p,4),'little')
 def fn(n,*args):return call('jr_stock_'+n,*args)
 sample=0x23015000
 def wait(ticks):return fn('lab_wait',m,ticks,sample)
 u.reg_write(UC_ARM_REG_C1_C0_2,0xf00000)
 u.reg_write(UC_ARM_REG_CPSR,0x3f)
 names={0x8028a714:'post',0x801b0938:'tick',0x801afc9c:'signal',0x801afe98:'worker_wait',0x801b0598:'park',0x801af998:'switch',0x801b039c:'release',
        0x801b064c:'resume',0x801b0694:'cancel_timer',0x801b09da:'worker'}
 def record(machine,pc,size,user):
  timer=rd(G+12)
  if pc==0x801b0598:
   assert timer and rd(timer+8)==deadline and rd(timer+4)==T
  if pc==0x801b09da:
   assert rd(G+8)==deadline and rd(W+4)==0
   assert rd(G)==W and rd(m+8)==(W if sem else O)

  trace.append(dict(event=names[pc],task=rd(G),owner=rd(m+8),timer=timer,tick=rd(G+8)))
 hooks=[u.hook_add(UC_HOOK_CODE,record,begin=a,end=a) for a in names]
 results=[]
 for sem,timeout in [(False,False),(False,True),(True,False),(True,True)]:
  for start,delta in [(100,25),(0xffffffff,1),(0xfffffff0,32)]:
   trace=[]
   deadline=(start+delta)&0xffffffff
   u.mem_write(T,bytes(0x300))
   wr(G-4,0,O,0,start,0,W)
   pulses=delta if timeout else delta-1
   if not sem:
    m=fn('create')
    assert m and fn('try',m)==0 and wait(delta)==-1
    assert wait(0xffffffff)==-1
   def task(addr,priority,nxt,entry,frame,sp):
    wr(addr,nxt);wr(addr+12,frame)
    u.mem_write(addr+16,bytes([priority,priority,0,0,0,0,1,int(bool(frame))]))
    if frame:wr(frame,0x3f,entry,m,pulses,0,0,*([0]*9),sp,0)
   if sem:
    m=0
    task(T,1,W,0,0,0)
    task(W,2,O,0x801b09d1,0x23014000,0x2301d000)
    wr(G,T)
    m=fn('lab_sem_new')
    assert m
    track=sample+16
    wr(track,0,0)
    def take(n):return fn('lab_sem_wait',m,n,track)
    assert take(0)==1 and rd(track)==1 and rd(m+28)==0
    assert take(0)==0 and not trace
    assert take(1025)==-1 and not fn("lab_sem_signal",m,track+4)
    u.reg_write(UC_ARM_REG_CPSR,0xbf)
    assert take(delta)==-1 and not trace
    u.reg_write(UC_ARM_REG_CPSR,0x3f)
   task(O,3,0,symbols['jr_stock_lab_owner'],0x23013000,0x2301f000)
   task(W,2,O,0x801b09d1,0x23014000,0x2301d000)
   task(T,1,W,0,0,0)
   if not sem:assert wait(0)==-1 and not trace # owner cannot recursively acquire
   wr(G,T)

   if sem:
    r=take(delta)
    assert rd(track)==(1 if timeout else 2) and rd(m+28)==0
    assert rd(m+8)==W and rd(m+12)==0 and rd(G+12)==0 and rd(G)==T
    assert r==int(not timeout)
   else:
    u.reg_write(UC_ARM_REG_CPSR,0xbf)
    assert wait(delta)==-1 and not trace
    u.reg_write(UC_ARM_REG_CPSR,0x3f)
    assert fn('lab_wait',m,delta,0)==-1 and wait(0xffffffff)==-1
    assert wait(0)==0 and not trace
    # No test writes to the running task, owner, result or queue during wait.
    r=wait(delta)
    assert rd(sample)==start and rd(sample+4)==((start+pulses)&0xffffffff)
    assert r==int(not timeout) and rd(G)==T and rd(m+8)==(O if timeout else T)
    assert rd(m+12)==0 and rd(G+12)==0
   assert rd(G+8)==(start+pulses)&0xffffffff
   assert [e["tick"] for e in trace if e["event"]=="tick"]==[(start+i)&0xffffffff for i in range(pulses)]
   assert [e['event'] for e in trace]==['park','switch','worker_wait','switch']+['tick']*pulses+(['signal','switch','worker'] if timeout else ['post' if sem else 'release'])+['switch','resume','cancel_timer']
   assert [e['task'] for e in trace if e['event']=='switch']==([W,O,W,T] if timeout else [W,O,T])
   if sem:
    assert fn("lab_sem_signal",m,track)==1 and rd(m+28)==1
    assert take(0)==1 and rd(m+28)==0
    assert fn("lab_sem_close",m)==1 and take(0)==-1 and not fn("lab_sem_close",m)
    assert rd(W+36)==0 and rd(m+24)==0
   elif timeout:
    assert fn('unlock',m)==1 and fn('destroy',m)==1
    wr(G,O) # teardown only
   if not sem:assert fn('unlock',m)==0 and fn('destroy',m)==0
   results.append(dict(sem=sem,start=start,delta=delta,deadline=deadline,result=r,end=rd(G+8),trace=trace))
 for h in hooks:u.hook_del(h)
 assert len(results)==12 and sum(e['event']=='switch' for c in results for e in c['trace'])==42
 print('PASS 6 mutex and 6 semaphore cases, 42 stock switches, modeled pulse source')
 return results


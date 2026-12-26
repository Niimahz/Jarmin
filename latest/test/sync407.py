def crypto(u,call):
 def op(n,*a):return call('CRYPTO_THREAD_'+n,*a)
 def rd(p):return int.from_bytes(u.mem_read(p,4),'little')
 cycles=[]
 for _ in range(3):
  lock=op('lock_new')
  assert 0x510000<=lock<0x518000
  raw=rd(lock)
  for kind in ['read','write']:
   assert op(kind+'_lock',lock)==1 and rd(raw+8)==rd(0x81135f18)
   assert op(kind+'_lock',lock)==0
   assert op('unlock',lock)==1 and rd(raw+8)==0
  op('lock_free',lock)
  assert rd(raw+24)==0
  cycles.append(raw)
 print('PASS OpenSSL ARM lock creation, ownership, recursion rejection and release x3')
 return cycles

def conditions(u,call,symbols,pack):
 from unicorn import UC_HOOK_CODE
 G,T,O,W,B=0x81135f18,0x23012000,0x23012100,0x23012200,0x23012300
 cv,m=0x23015040,0x23015044
 def wr(p,*a):u.mem_write(p,pack(*a))
 def rd(p):return int.from_bytes(u.mem_read(p,4),'little')
 def invoke(n,*a):return call('j407_'+n,*a)
 results=[]
 for all_waiters in (0,1):
  u.mem_write(T,bytes(1024))
  wr(G-4,0,T,0,100,0,W)
  wr(cv,0,0)
  def setup(task,priority,nxt,frame=0,entry=0,sp=0):
   wr(task,nxt,0,0,frame)
   u.mem_write(task+16,bytes([priority,priority,0,0,0,0,1,int(bool(frame))]))
   if frame:wr(frame,0x3f,entry,cv,m,all_waiters,m+4,*([0]*9),sp,0)
  setup(T,1,B if all_waiters else O)
  wr(m+4,0)
  if all_waiters:setup(B,2,O,0x23014000,symbols["jr_sync_second"],0x2301d000)
  setup(O,3,0,0x23013000,symbols['jr_sync_notifier'],0x2301f000)
  setup(W,4,0)
  assert invoke('mutex_init',m,0)==0 and invoke('cv_init',cv,0)==0
  assert invoke('cv_wait',cv,m)!=0
  assert invoke('cv_signal',cv)==0
  assert invoke('mutex_lock',m)==0
  switches=[]
  def record(machine,pc,size,user):switches.append(rd(G))
  h=u.hook_add(UC_HOOK_CODE,record,begin=0x801af998,end=0x801af998)
  r=invoke('cv_wait',cv,m)
  if all_waiters:
   assert r==0 and rd(rd(m)+8)==T
   assert invoke("mutex_unlock",m)==0
   symbols["wait_done"]=0x801afe99
   assert call("wait_done")==1 and rd(m+4)==1
   assert invoke("mutex_lock",m)==0
  u.hook_del(h)
  print('PASS condition signal' if not all_waiters else 'PASS two-waiter broadcast',switches)
  assert r==0 and rd(rd(m)+8)==T and switches==([B,O,T,O,B,O,T,B,T] if all_waiters else [O,T,O,T])
  assert invoke('mutex_unlock',m)==0
  assert invoke('cv_destroy',cv)==0 and invoke('mutex_destroy',m)==0
  assert rd(W+36)==0
  results.append(switches)
 return results

def early(u,call,symbols,pack):
 from unicorn import UC_HOOK_CODE
 G,T,O,W=0x81135f18,0x23012000,0x23012100,0x23012200
 cv,m,done,frame=0x23015040,0x23015044,0x23015048,0x23014000
 def wr(p,*a):u.mem_write(p,pack(*a))
 def rd(p):return int.from_bytes(u.mem_read(p,4),'little')
 def invoke(n,*a):return call('j407_'+n,*a)
 u.mem_write(T,bytes(1024))
 wr(G-4,0,T,0,100,0,W)
 wr(cv,0,0,0)
 for task,prio in [(O,1),(T,2),(W,4)]:
  u.mem_write(task+16,bytes([prio,prio,0,0,0,0,1,int(task==T)]))
 assert invoke('mutex_init',m,0)==0 and invoke('cv_init',cv,0)==0
 wr(T+12,frame)
 wr(frame,0x3f,symbols['jr_sync_second'],cv,m,1,done,*([0]*9),0x2301d000,0)
 # T must already hold the lock when O tries to enter.
 assert invoke('mutex_lock',m)==0
 wr(O,T)
 wr(G,O)
 events=[]
 def record(machine,pc,size,name):events.append((name,rd(G)))
 hooks=[u.hook_add(UC_HOOK_CODE,record,n,begin=a,end=a) for n,a in
        [('switch',0x801af998),('post',0x8028a714),('take',0x8028a984)]]
 assert invoke('mutex_lock',m)==0
 assert rd(rd(m)+8)==O and rd(rd(cv)+68)==1
 assert invoke('cv_destroy',cv)!=0
 assert invoke('cv_signal',cv)==0 and invoke('cv_signal',cv)==0
 assert invoke('mutex_unlock',m)==0
 symbols['wait_done']=0x801afe99
 assert call('wait_done')==1 and rd(done)==1
 for h in hooks:u.hook_del(h)
 print('PASS early notification order',events)
 assert events==[('switch',T),('switch',O),('post',O),('switch',T),('take',T),('switch',O)]
 assert invoke('cv_destroy',cv)==0 and invoke('mutex_destroy',m)==0
 return events


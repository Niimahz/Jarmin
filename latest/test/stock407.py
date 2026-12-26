import struct,hashlib
from stock_media import member
a=member('Garmin/gupdate.gcd');i=8;b=bytearray()
while i+4<=len(a):
 k,n=struct.unpack_from('<HH',a,i);i+=4
 if k==701:b.extend(a[i:i+n])
 i+=n
digest=hashlib.sha256(b).hexdigest()
assert digest=='c126d6f145a8ecf04a1784ab4b81429edfc3a41d5ae5bfacbfced1bb1d301c77'
from unicorn import UC_HOOK_CODE
def install(u,svc,symbols,call,pack):
 base=0x80100000
 span=(len(b)+4095)&~4095;u.mem_map(base,span);u.mem_write(base,bytes(b));u.mem_protect(base,span,5)
 u.mem_map(0x23010000,65536);u.mem_map(0x81135000,4096)
 G,T,O=0x81135f18,0x23011000,0x23011100
 hits=dict(init=0,attempt=0,unlock=0)
 from unicorn.arm_const import UC_ARM_REG_R0
 created=[]
 def record(machine,pc,size,name):
  hits[name]+=1
  if name=='init':created.append(machine.reg_read(UC_ARM_REG_R0))
 for name,pc in zip(hits,[0x801b0130,0x801b01c4,0x801b0140]):
  u.hook_add(UC_HOOK_CODE,record,name,begin=pc,end=pc)
 def fn(name,*args):return call('jr_stock_'+name,*args)
 assert not fn('prepare',0)
 u.mem_write(G,pack(T,0))
 svc.deny='admit'
 assert not fn('prepare',svc.profile) and not hits['init']
 svc.deny=None
 assert fn('prepare',svc.profile)==1 and not fn('prepare',svc.profile)
 assert fn('tid')==T
 m=fn('create')
 assert m and not fn('try',m) and fn('try',m) and fn('destroy',m)
 u.mem_write(G,pack(O))
 assert fn('tid')==O and fn('try',m) and fn('unlock',m)
 u.mem_write(G,pack(T))
 assert not fn('unlock',m)
 u.mem_write(G,pack(O))
 assert not fn('try',m) and not fn('unlock',m)
 assert not fn('destroy',m) and fn('try',m) and fn('destroy',m)
 u.mem_write(G,pack(0))
 assert not fn('create') and not fn('tid')
 u.mem_write(G,pack(T))
 assert all(hits.values())
 def bind(p,n):u.mem_write(p,pack(symbols['jr_stock_'+n]))
 for i,n in enumerate(["new","free","lock","unlock","cv_new","cv_free","cv_wait","cv_notify"]):u.mem_write(svc.profile+32+4*i,pack(symbols["jr_sync_"+n]))
 bind(svc.profile+20,'current');bind(svc.tables[0]+8,'tid');bind(svc.boot+144,'current')
 for offset,n in [(8,'create'),(12,'destroy'),(20,'unlock'),(24,'try')]:bind(svc.tables[1]+offset,n)
 return dict(created=created,sha256=digest,task_memory='synthetic',before_start=hits.copy(),total=hits)


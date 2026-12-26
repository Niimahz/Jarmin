"""Use the pointer returned by the OEM mailbox to look up immutable
submission metadata in a test-side table. No live descriptor binding."""
from mail_wait import Wait,ring,BUF,TIMEOUT,FRAME
import ctypes as C,subprocess,tempfile
from bulk407 import callback,Receipt

def test(lib,rom,kind):
 m=Wait(rom)
 q=4105
 stale,new=BUF+32,BUF+64
 m.register(q,20);m.advance(20)
 assert m.rd(FRAME+40,4)==TIMEOUT
 m.ready();m.idle_timer()
 keys={stale:((8,1,129) if kind=='reconnect' else (9,1,129))}
 if kind!='wrap':
  m.service(264,q,stale)
 seen=[]
 @callback
 def transfer(gen,ep,buf,n,t,used,serial,reply):
  keys[new]=(gen,serial,ep)
  m.service(264,q,new)
  ptr=m.service(276,q,t=t)
  C.memset(buf,17 if ptr==stale else 99,n)
  reply[0]=Receipt(*keys[ptr],1)
  used[0]=n
  seen.append(ptr)
  return 0
 if kind=='drained':
  assert m.service(272,q)==stale
 lib.check_result(transfer,9,{'reconnect':0,'wrap':0xffffffff}.get(kind,1),int(kind=='drained'))
 if kind=='wrap':assert not seen
 elif kind=='drained':assert seen==[new]
 else:
  assert seen==[stale]
  assert m.service(272,q)==new # verify no blind drain of the next reply
 assert m.service(272,q)==-50

with tempfile.TemporaryDirectory() as tmp:
 path=tmp+'/late.so'
 subprocess.run(['cc','-shared','-fPIC','-std=c11','-Wall','-Wextra','-Werror','-Iusb','radio/bulk.c','test/late_result.c','-o',path],check=True)
 lib=C.CDLL(path)
 lib.check_result.argtypes=[callback,C.c_uint32,C.c_uint32,C.c_int]
 lib.check_result.restype=None
 for rom in (ring.old,ring.new):
  for k in ('reconnect','duplicate','drained','wrap'):test(lib,rom,k)
 print('PASS 8 queue-to-C tests including old connection, old serial, drained queue and wrap')


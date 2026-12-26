"""Offline radio CPU0 channel descriptor processing. No hardware or ROM writes."""
import sys, hashlib, zipfile, json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent/'stock_model'))
from run_bulk import Bulk,BUF
from run_host import EXPECTED,BASE,DIS
if not __debug__: raise RuntimeError("Enable assertions")
from stock_media import member,manifest,sha
with zipfile.ZipFile(sys.argv[2]) as z: newer=z.read("MAIN_APL_CPU0.mbi")
older=member("MAIN_APL_CPU0.mbi")
assert sha(newer)==EXPECTED and sha(older)==manifest["MAIN_APL_CPU0.mbi"]["50.00.07"]
from pipe_vm import channels,Pipes
def test(data,ch):
 name,entry,base,pipe=ch
 v=Pipes(rom);v.pipe_delta=low;v.visited=[];v.fifo_active=False
 v.regions.append((base,base+104))
 for i,b in enumerate(data):v.w(BUF+i,1,b)
 v.w(base+52+16,4,BUF+1024);v.w(BUF+1024,4,BUF+1100);v.w(BUF+1100,2,pipe)
 o=v.invoke(entry+high,1,BUF,int(name=='out'))
 assert not o['mmio']
 return dict(channel=name,status=v.r[0],visited=v.visited,pipe_config=hex(v.rd(BUF+1102,2)),size=v.rd(BUF+1106,2)&2047,steps=v.steps)
def config(eps,cls=255):
 return bytes([9,2,18+7*len(eps),0,1,1,0,128,50,9,4,0,0,len(eps),cls,0,0,0])+b''.join(bytes([7,5,ep,attr,8 if attr==3 else 64,0,10 if attr==3 else 0]) for ep,attr in eps)
out,inp,irq=(2,2),(129,2),(131,3)
import itertools
reports={}
for label,rom,low,high in [('50.00.07',older,12,-1204),('50.01.01',newer,0,0)]:
 rows=[]
 for n in (1,2,3):
  for eps in itertools.permutations([out,inp,irq],n):
   for cls in (255,8):
    data=config(eps,cls)
    results=[test(data,ch) for ch in channels]
    for result,ep in zip(results,(out,irq,inp)):
     assert (result['status']==0)==(cls==255 and ep in eps),(eps,cls,result)
    rows.append(dict(configuration=data.hex(),channels=results))
 reports[label]=rows
 print(label,len(rows)*3,'channel tests')
assert reports['50.00.07']==reports['50.01.01']
print('PASS identical outputs for tested configurations')
import ctypes, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
 lib=Path(tmp)/'profile.so'
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC','-Iusb','radio/pnd_profile.c','usb/usb_probe.c','-o',str(lib)],cwd=root,check=True)
 check=ctypes.CDLL(str(lib)).jr_channel_profile
 class Channels(ctypes.Structure):
  _fields_=[("tx",ctypes.c_uint8),("irq",ctypes.c_uint8),("rx",ctypes.c_uint8),("packet",ctypes.c_uint16)]
 check.argtypes=[ctypes.c_char_p,ctypes.c_size_t,ctypes.POINTER(Channels)]
 for label,records in reports.items():
  for row in records:
   d=bytes.fromhex(row['configuration'])
   endpoints=Channels()
   rc=check(d,len(d),ctypes.byref(endpoints))
   expected=all(c['status']==0 for c in row['channels'])
   assert (rc==0)==expected
   if expected:
    assert (endpoints.tx,endpoints.irq,endpoints.rx,endpoints.packet)==(2,131,129,8)
    assert [int(c['pipe_config'],16)&15 for c in row['channels']]==[2,3,1]
    assert [c['size'] for c in row['channels']]==[64,8,64]
   row['jarmin_match']=rc==0
 print('PASS 60 C profile comparisons')
Path('pipes.json').write_text(json.dumps(reports,indent=2))


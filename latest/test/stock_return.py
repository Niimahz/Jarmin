"""Offline stock enumeration: distinguish failed reads from unselected classes.
No hardware, writes or injected selector results. Descriptor IO/logger modeled.
"""
import sys,zipfile,hashlib,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent/'stock_model'))
from run_bulk import Bulk,BUF
from run_host import EXPECTED,REQ,STOP,sx
class Enum(Bulk):
 def __init__(self,rom,configs,errors):
  super().__init__(rom); self.configs=configs;self.errors=errors;self.reads=[];self.selects=[];self.fifo_active=False
 def step(self):
  if self.pc==0x198dec3c:
   n=self.r[7];idx=self.r[5]&255;self.reads.append([idx,n]);assert self.r[6]==BUF
   if (idx,n) in self.errors:
    self.r[0]=1
   else:
    d=self.configs[idx];assert n<=len(d)
    for i,b in enumerate(d[:n]):self.w(BUF+i,1,b)
    self.r[0]=0
   self.pc=self.pr;return
  if self.pc==0x198dd698:self.selects.append(self.reads[-1][0])
  if self.pc==0x19926c18:self.pc=self.pr;return
  return super().step()
def desc(c,i):return bytes([9,2,18,0,1,i+1,0,128,50,9,4,0,0,0,c,0,0,0])

import ctypes
import subprocess
import tempfile

root = Path(__file__).resolve().parent.parent
with zipfile.ZipFile(sys.argv[1]) as archive:
    rom = archive.read("MAIN_APL_CPU0.mbi")
if hashlib.sha256(rom).hexdigest() != EXPECTED:
    raise ValueError("Expected original RHB 50.01.01 CPU0")
if not __debug__:
    raise RuntimeError("Assertions required")

callback = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_uint32)
with tempfile.TemporaryDirectory() as tmp:
    so = Path(tmp) / "return.so"
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-shared", "-fPIC",
                    "-Iusb", "test/oem_return.c", "radio/early_usb.c", "radio/snapshot.c",
                    "-o", str(so)], cwd=root, check=True)
    driver = ctypes.CDLL(str(so))
    driver.exercise_return.argtypes = [callback]
    for cls, expected, failure in [(8,0,0),(9,1,0),(255,2,0),(2,-1,0),(8,-1,9),(8,-1,18)]:
        results = []
        selected = []
        @callback
        def resume(ctx, key):
            if key != 17:
                return -1
            vm = Enum(rom,[desc(cls,0)],[(0,failure)] if failure else [])
            vm.pc = 0x198dd5e2
            vm.pr = STOP
            vm.r[15] = 0x20001ff0
            vm.w(vm.r[15],4,BUF)
            vm.r[4:8] = [1,1,REQ,REQ+2]
            vm.boundary = None
            vm.steps = 0
            vm.run_direct()
            result = sx(vm.r[0],32)
            selected.append(vm.selects)
            results.append(result)
            return 0 if result >= 0 else -1
        rc = driver.exercise_return(resume)
        assert results == ([expected] if expected>=0 else [-1,-1])
        assert rc == (0 if expected>=0 else -1)
        assert selected == ([[]] if failure else [[0]]) * len(results)
        print("Class",cls,"failed length",failure,"selected indexes",selected,"stock selector",results,"Jarmin return",rc)


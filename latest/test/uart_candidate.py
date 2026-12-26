"""Lab-only alternate UART3 selector. Never writes a firmware image."""
from uart407 import Registered, REG
class Candidate(Registered):
 def open_hw(self,u,pc,size,user):
  arg=u.reg_read(REG[1])
  assert u.mem_read(arg,1)==bytes([6])
  u.mem_write(arg,bytes([13]))
  super().open_hw(u,pc,size,user)
 def connect(self):
  assert self.selector==13 and self.divisor==26 and self.opened
  super().connect()


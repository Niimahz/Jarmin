"""Cross-check the SH mov.l targets against the interrupt branches in both images."""
import ring
from run_host import BASE
if not __debug__:raise RuntimeError('assertions required')
for rom,delta in [(ring.new,0),(ring.old,12)]:
 for name,load,entry in [('BRDY',0x198e1124,0x198e2db8),('BEMP',0x198e1134,0x198e2f6e),('NRDY',0x198e1144,0x198e2eaa)]:
  pc=load+delta
  word=int.from_bytes(rom[pc-BASE:pc-BASE+2],'big')
  assert word>>8==0xd6
  slot=((pc+4)&~3)+4*(word&255)
  target=int.from_bytes(rom[slot-BASE:slot-BASE+4],'big')
  assert target==entry+delta
  print(name,hex(pc),hex(slot),hex(target))


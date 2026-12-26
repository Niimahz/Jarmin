from garmin_rx import Receiver,REG,R,UC_ARM_REG_SP,UC_ARM_REG_PC
from stock407 import b
import json,struct
from pathlib import Path
ptr=struct.unpack_from('<4I',b,0x3eb144)
print([hex(x) for x in ptr])
u=Receiver().u
for page in set(x&~4095 for x in ptr):u.mem_map(page,4096)
taken=[]
for prev in range(256):
 u.mem_write(ptr[1],bytes([prev]))
 u.reg_write(REG[0],2);u.reg_write(UC_ARM_REG_SP,R+0xf000)
 u.emu_start(0x804eb005,0x804eb020,count=13)
 pc=u.reg_read(UC_ARM_REG_PC)
 assert pc in (0x804eb020,0x804eb032)
 if pc==0x804eb020:taken.append(prev)
assert taken==[9]
print("PASS 256 previous states, next=2, branch taken only for 9")
Path('state407.json').write_text(json.dumps(dict(previous_field=hex(ptr[1]),next_value=2,
 tested=256,taken=taken,branch_entry='0x804eb020',physical=False),indent=2))


"""Select one CPU0 release consistently across the virtual link."""
import os
from ring import old,new
from run_host import BASE
release=os.getenv('JR_CPU0','50.00.07')
if release not in ('50.00.07','50.01.01'):raise ValueError(release)
current=release=='50.01.01'
rom=new if current else old
def resolve(address):
 delta=0x168 if 0x19930000<=address<0x19950000 else 0x494
 i=address-BASE
 window=old[i:i+32]
 assert len(window)==32 and new[i+delta:i+delta+32]==window,hex(address)
 return address+delta if current else address


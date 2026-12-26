"""Cross-check the reports from one completed lab run."""
import json
from pathlib import Path
def read(name):
 return json.loads(Path(name+'.json').read_text())
def check(row):
 b=row['boot']
 assert b['physical'] is False and b['caller']=='synthetic'
 assert b['rejected_before_start']==31 and b['duplicate_rejected']
 assert b['task_handle']=='0x81b94b40' and b['initial_frame']=='0x81b94afc'
 assert b['sequence'].index('0x801af998')<b['sequence'].index('0x80569a50')
 return b
reg=read('registration407')
assert len(reg)==17
for r in reg.values():check(r)
assert sum(bool(r['recovery']) for r in reg.values())==9
assert sum(r['boot'].get('native_close',0) for r in reg.values())==6
for name,expected in [('clean-start407',0),('shared-queue',1)]:
 cases=read(name)
 assert set(cases)=={'50.01.01','50.00.07'}
 for rows in cases.values():
  assert len(rows)==2
  for row in rows:
   b=check(row['registration'])
   assert row['registration']['native_maps']>=6
   # Each receipt adds TX allocation, TX resolve and a 10-byte notice allocation.
   assert row['queue_maps']==47+3*len(row['queued_acks']) and row['release_calls']==22
   assert row['requests'].count(10)==len(row['tx_notices'])==9
   assert row['rx_retired']==9 and row['probe_frees']==3
   assert row['event_drains']==row['auto_bind']==row['rx_retired']==len(row['handles'])
   assert len(set(row['handles']))==3 and row['handles']==row['handles'][:3]*3
   assert row['tx_alloc']==[33,33,32,507,508,509,32,544,32] and row['acks']==[6,9]
   assert row['queued_acks']==[3,6,9]
   path=row['tx_events']
   assert path.count('0x802013f4')==path.count('0x8055d1f8')==9
   assert path.count('0x80201480')==1 and path.count('0x801af998')==18
   assert path.count('0x8055d15c')==12
   expected_path=[]
   for i,size in enumerate(row['tx_alloc']):
    expected_path+=['0x802013f4','0x801af998']
    if i==0:expected_path.append('0x80201480')
    expected_path+=['0x8055d1f8','0x8055d15c','0x801af998']
    if size+4>=512:expected_path.append('0x8055d15c')
   assert path==expected_path,path
   assert row['requests'][:15]==[16,32,10,33,10,507,10,10,508,10,509,10,544,10,10]
   assert len(row['requests'])==20 and row['requests'][-1]==544
   assert b.get('native_close',0)==expected
   assert b['native_rx']==row['arm_popped']==row['native_dispatch']==9
   assert len(row['packets'])==6 and len(row['interrupts'])==3
 print(name,'PASS 4 task starts, 36 native RX events,',expected*4,'USB close events')


"""Execute the linked ARM client, host C radio and selected factory SH instructions."""
import sys,ctypes as C,tempfile,subprocess,json,struct
from pathlib import Path
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3,UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_PC
from elftools.elf.elffile import ELFFile
import ring as wire, oem_irq as irq
import hashlib
wire_bytes=hashlib.sha256()
def observe(tag,data):
 wire_bytes.update(tag+len(data).to_bytes(4,"big")+data)
from profile_cpu import release,current,rom
from sh_adapter import Adapter,digest
from pnd_scif import check as scif
from uart407 import Registered
import os
from uart_candidate import Candidate
profile=os.getenv("JR_UART_PROFILE","stock")
assert profile in ("stock","candidate")
peer=(Candidate if profile=="candidate" else Registered)();peer.connect()
from garmin_tx import Tx,SEND
transfers=[];requests=[];acks=[]
if not __debug__:raise RuntimeError
u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
from unicorn.arm_const import UC_CPU_ARM_CORTEX_A8
u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A8)
with open('receiver-407-usb.LAB.elf','rb') as f:
 elf=ELFFile(f)
 for seg in elf.iter_segments():
  if seg['p_type']=='PT_LOAD':
   a=seg['p_vaddr'];base=a&~4095
   u.mem_map(base,(a-base+seg['p_memsz']+4095)&~4095);u.mem_write(a,seg.data())
 symbols={s.name:s['st_value'] for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name.startswith(('jr_','CRYPTO_THREAD_','j407_cv_','j407_mutex_')) or s.name in ('rhb_prepare_runtime','j407_ready','rhb_io_ready','rhb_platform_ready','j407_entropy_read','j407_scope_current','__getreent')}
boot=elf.header.e_entry
ram=0x500000;u.mem_map(ram,0x20000)
client,link,config,desc,out,used,tx,rx,stop,stack=[ram+i*4096 for i in (0,1,2,3,4,5,6,7,8,30)]
regs=[UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3]
def pack(*words):return struct.pack('<'+'I'*len(words),*words)
def call(name,*args):
 for reg,val in zip(regs,args):u.reg_write(reg,val)
 if len(args)>4:u.mem_write(stack,pack(*args[4:]))
 u.reg_write(UC_ARM_REG_SP,stack);u.reg_write(UC_ARM_REG_LR,stop|1)
 try:u.emu_start(symbols[name],stop,count=300000)
 except Exception: print(hex(u.reg_read(UC_ARM_REG_PC)),svc.calls[-10:]);raise
 assert u.reg_read(UC_ARM_REG_PC)==stop and u.reg_read(UC_ARM_REG_SP)==stack
 return C.c_int32(u.reg_read(regs[0])).value
assert symbols['jr_start407']==boot
assert call('jr_start407',0,0,0,0)==-10
ready=call('j407_ready')
entry_status=call('rhb_prepare_runtime',config)
assert ready==0 and entry_status==-3
print('Bare runtime before platform initialization:', entry_status)
def dispatch(machine,pc,size,user):
 _,addr,n,reported=[u.reg_read(r) for r in regs]
 if pc==tx:
  assert not int.from_bytes(u.mem_read(rx+8,4),"little") and n<=255
  serial=request_tx.finish()
  observe(b"Q",serial)
  req=wire.decode(bytes(u.mem_read(addr,n)),serial)
  requests.append([n,len(serial),request_tx.parts.copy()]);request_tx.begin()
  pending.append(n)
  replies.clear()
  buf=C.create_string_buffer(255)
  count=lib.handle(req,len(req),buf)
  if errors:raise errors[0]
  if count<0:
   assert failed_rpc and len(history)==1
   history.append([len(req),0])
   u.reg_write(regs[0],0xffffffff);u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
   return
  if count:
   assert 1<=len(replies)<=3
   for i,record in enumerate(replies):
    u.mem_write(rx+300+276*i,pack(66,gen,len(record))+record)
   u.mem_write(rx+292,pack(len(replies),0))
   history.append([sum(pending),sum(len(r)-8 for r in replies)])
   pending.clear()
  else:assert not replies
 u.reg_write(regs[0],0);u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
for addr in (tx,):
 u.mem_write(addr,b'\x70\x47');u.hook_add(UC_HOOK_CODE,dispatch,begin=addr,end=addr)
probe_type=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_void_p,C.c_size_t,C.c_void_p,C.c_size_t,C.POINTER(C.c_size_t))
@probe_type
def probe(ctx,p,n,r,cap,length):
 try:
  u.mem_write(desc,C.string_at(p,n))
  assert call('jr_garmin_front_probe',desc,n,out,cap,used)==0
  length[0]=int.from_bytes(u.mem_read(used,4),'little')
  assert length[0]<=cap
  C.memmove(r,bytes(u.mem_read(out,length[0])),length[0])
  return 0
 except Exception as e:errors.append(e);return -1
base_cfg=bytes([9,2,39,0,1,1,0,128,50,9,4,0,0,3,255,0,0,0,7,5,2,2,64,0,0,7,5,129,2,64,0,0,7,5,131,3,8,0,10])
from virtual_services import Services
svc=Services(u,ram)
def test_inbox():
 good=struct.pack('<HHI',66,0,13)+struct.pack('>IIBB',42,1,1,0)+bytes(3)
 for offset in [0,1,2,4,5,8,16,None]:
  record=bytearray(good)
  if offset is not None:record[offset]^=1
  u.mem_write(rx,pack(66,42,len(record))+bytes(record))
  u.mem_write(out,b'\xcc'*16)
  assert call('jr_garmin_receive',rx,out,12 if offset is None else 16,used)==-1
  assert bytes(u.mem_read(used,4))==bytes(4) and bytes(u.mem_read(out,16))==b'\xcc'*16
  assert call('jr_garmin_receive',rx,out,16,used)==-1
 print('PASS 8 ARM mailbox rejection cases, empty on retry')
test_inbox()
cases=[];replies=[]
with tempfile.TemporaryDirectory() as tmp:
 so=Path(tmp)/'chain.so'
 # radio/pnd_receiver.c targets the 32-bit ARM ABI and is built by
 # build_pnd407.sh; the host shared library only needs the portable sources.
 radio_sources=[str(p) for p in sorted(Path('radio').glob('*.c'))
                if p.name!='pnd_receiver.c']
 subprocess.run(['cc','-DJR_RADIO_SERVER','-std=c11','-Wall','-Wextra','-Werror','-Iusb','-shared','-fPIC','test/chain.c','usb/packet_link.c','usb/usb_probe.c','usb/ep0_descriptor.c','usb/r8_role.c','usb/radio_decode.c',*radio_sources,'-o',str(so)],check=True)
 lib=C.CDLL(str(so))
 from pipe_vm import Pipes,derive
 class Result(C.Structure):
  _fields_=[(k,C.c_uint16) for k in ('status','config','packet')]
 class PipeSet(C.Structure):
  _fields_=[('generation',C.c_uint32),('device',C.c_uint32),('channel',Result*3)]
 discover_type=C.CFUNCTYPE(C.c_int,C.c_uint32,C.c_void_p,C.c_size_t,C.POINTER(PipeSet))
 @discover_type
 def discover(gen,ptr,n,out):
  global native,rows
  data=C.string_at(ptr,n)
  assert data==cfg
  native=Pipes(rom)
  rows=derive(native,1,data,irq.low,irq.high)
  out[0]=PipeSet(gen,1,(Result*3)(*[Result(*row) for row in rows]))
  return 0
 import bulk407
 lib.jr_bulk_completion.argtypes=[C.c_uint8,C.c_uint,C.c_uint32,C.c_uint32,C.c_size_t,C.POINTER(C.c_size_t)]
 @bulk407.callback
 def fifo(*args):
  try:return device.io(*args)
  except Exception as e:errors.append(e);return -1
 lib.setup.argtypes=[bulk407.callback,discover_type,irq.cb,probe_type,C.c_char_p,C.c_size_t]
 lib.handle.argtypes=[C.c_char_p,C.c_size_t,C.c_void_p]
 lib.finish.argtypes=[C.c_int,probe_type];lib.finish.restype=None
 irq.label=release;irq.rom=wire.rom=rom
 irq.low,irq.high,irq.logger=(0,0,0x19926c18) if current else (12,-1204,0x19926ab0)
 wire.shift,wire.copy=(0,0x1997263c) if current else (-0x494,0x19972260)
 @irq.cb
 def receive(*args):
  try:return irq.invoke(*args,configured=native)
  except Exception as e:errors.append(e);return -1
 rpc_type=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_size_t,C.c_void_p)
 @rpc_type
 def send_rpc(p,n,dest):
  try:
   frame=C.string_at(p,n)
   assert frame[:2]==bytes([0x42,n-2])
   body=frame[2:]
   msg,events=wire.run_send(body,0,fault if len(history)==1 else None,Adapter)
   rpc_trace.append(events)
   if msg is None:return -1
   assert msg==frame
   # Test bridge between two independent firmware VMs.
   serial=scif(msg,0,True)
   observe(b"R",serial)
   peer.feed(serial)
   assert peer.drain()==[(0x42,body)] and peer.signals==[6]
   ack=peer.tx.finish()
   observe(b"A",ack)
   assert wire.decode(bytes([66,0]),ack,6)==bytes([66,0])
   acks.append(ack.hex())
   replies.append(bytes(peer.records[0]))
   decoded=peer.records[0][8:]
   assert decoded==body
   transfers.append([len(body),len(serial)])
   C.memmove(dest,decoded,len(decoded))
   return 0
  except Exception as e:errors.append(e);return -1
 lib.install_rpc.argtypes=[rpc_type];lib.install_rpc.restype=None
 lib.install_rpc(send_rpc)
 for case in ['0','1','3','8','timeout','timeout_queue','detach','busy','rpc_full','rpc_alloc12','rpc_alloc32','rpc_reject','rpc_wait','rpc_retry','8']:
  fault=case[4:] if case.startswith('rpc_') else None
  failed_rpc=bool(fault and fault!='retry')
  rpc_trace=[]
  history=[];errors=[];pending=[]
  irq.case='8' if fault else case
  irq.payload=bytes(range(1,int(irq.case)+1)) if irq.case.isdigit() else None
  before=len(irq.records)
  u.mem_write(client,bytes(8192))
  cfg=base_cfg if len(cases)%2==0 else base_cfg[:20]+bytes([4])+base_cfg[21:27]+bytes([134])+base_cfg[28:34]+bytes([133])+base_cfg[35:]
  if case in ("1","3"):cfg=cfg[:36]+bytes([4])+cfg[37:]
  if case=="0":
   hi=bytearray(cfg);hi[22:24]=hi[29:31]=bytes([0,2]);cfg=bytes(hi)
  gen=lib.setup(fifo,discover,receive,probe,cfg,len(cfg))
  assert gen>0
  device=bulk407.Peer(native,irq.low,gen,lib.jr_bulk_completion)
  u.mem_write(rx,pack(0x42,gen,0));u.mem_write(rx+276,pack(peer.port,SEND,tx|1,0,0,0));u.mem_write(link,pack(gen,0,0,rx,symbols["jr_garmin_send"],symbols["jr_garmin_next"]));u.mem_write(desc,cfg)
  u.mem_write(config,pack(link,desc,len(cfg),gen,0))
  if not cases:
   def start():return call('jr_start407',svc.profile,svc.boot,client,config)
   assert start()==-12
   svc.install()
   rejected=[]
   for addr,err in [(svc.tables[0]+8,-15),(svc.tables[1]+56,-15),(svc.tables[2]+40,-15),(svc.boot+64+20,-16),(desc+2,-17),(svc.boot+128+16,-18),(svc.boot+160+4,-18)]:
    saved=bytes(u.mem_read(addr,4));u.mem_write(addr,pack(0))
    assert start()==err and not history and call('j407_ready')==0
    u.mem_write(addr,saved);rejected.append(err)
   for name in ['admit','scheduler','entropy_test','thread_id']:
    svc.deny=name
    assert start()==-12 and call('j407_ready')==0 and not history
    rejected.append(name)
   svc.deny=None
   import stock407
   stock=stock407.install(u,svc,symbols,call,pack)
   request_tx=Tx(u,shared=True,port=peer.port)
   u.mem_write(out,gen.to_bytes(4,'big')+bytes(9))
   for pos in (0,4,8,276,280,284,288):
    saved=bytes(u.mem_read(rx+pos,4))
    u.mem_write(rx+pos,pack(1 if pos in (8,276,288) else 0))
    assert call("jr_garmin_send",rx,out,13)==-1 and not request_tx.parts
    u.mem_write(rx+pos,saved)
   for length in (0,12,256):
    assert call("jr_garmin_send",rx,out,length)==-1 and not request_tx.parts
   u.mem_write(out+8,bytes([1]))
   assert call("jr_garmin_send",rx,out,13)==-1 and not request_tx.parts
   print('PASS 11 ARM TX rejection cases')
   split=len(svc.calls)
   startup=start()
   print('ARM cold start',startup,'rejected invalid setups',len(rejected))
   assert startup==0 and len(history)==1
   context=call('j407_scope_current')
   assert context and context==call('__getreent')
   assert call('j407_entropy_read',out,16)==1
   assert stock['total']['init']>stock['before_start']['init']
   stock['after_start']=stock['total'].copy()
   import sync407
   actual=stock['created'][-1]
   assert call('jr_stock_try',actual)==0
   assert call('jr_stock_unlock',actual)==0
   stock["crypto_locks"]=sync407.crypto(u,call)
   for fn in ['j407_ready','rhb_io_ready','rhb_platform_ready']:assert call(fn)==1
  else:
   assert call('jr_start407',svc.profile,svc.boot,client,config)==-11 and not history
   assert call('jr_front_open',client,config)==0
  u.mem_write(out,b'\xcc'*8)
  result=call('jr_front_notice',client,out,8,20)
  if errors:raise errors[0]
  assert len(irq.records)==before+1
  if failed_rpc:
   assert u.mem_read(rx+288,4)==pack(1)
   assert u.mem_read(link+8,1)==b"\x01" and not int.from_bytes(u.mem_read(rx+8,4),"little")
   assert call("jr_front_notice",client,out,8,20)==-1
  assert result==(-1 if failed_rpc or irq.payload is None else len(irq.payload))
  assert bytes(u.mem_read(out,8))==(b'' if failed_rpc else irq.payload or b'').ljust(8,b'\xcc')
  if case in ('0','1'):
   bulk407.exercise(call,u,client,out,device,512 if case=='0' else 65)
  assert call('jr_front_close',client)==(-1 if result<0 else 0)
  assert call('jr_front_notice',client,out,8,20)==-1
  assert len(history)==(2 if result<0 else 3)+len(device.events)
  assert sum(max(1,(n+254)//255) for _,n in history)==len(rpc_trace)
  lib.finish(2 if failed_rpc else int(result<0),probe)
  cases.append(dict(case=case,bulk=device.events,completions=device.completions,pipes=rows,configuration=cfg.hex(),generation=gen,returned=result,frame_sizes=history,rpc=rpc_trace))
assert not set(svc.calls[split:]).intersection(('thread_id','create','destroy','try','lock','unlock'))
stock['usb_end']=stock['total'].copy()
print('Stock mutex counts',stock)
u.mem_unmap(0x81120000,4096)
import handoff407
stock['handoff']=handoff407.exercise(u,call,symbols,pack)
stock['conditions']=sync407.conditions(u,call,symbols,pack)
stock['early_signal']=sync407.early(u,call,symbols,pack)
assert not set(svc.calls[split:]).intersection(('thread_id','create','destroy','try','lock','unlock'))
Path(("candidate-" if profile=="candidate" else "")+("chain-results.json" if current else "chain-legacy.json")).write_text(json.dumps(dict(open_profile=profile,selector=peer.selector,divisor=peer.divisor,wire_digest=wire_bytes.hexdigest(),cpu0_digest=hashlib.sha256(rom).hexdigest(),garmin_digest=stock407.digest,allocated_slot=peer.queue_id,registered_callback=hex(peer.callback),uart_reads=peer.reads,garmin_to_cpu0=requests,ack_frames=acks,sh_object=digest,scif_to_garmin_vm=transfers,stock=stock,callback_split=split,arm_entry_executed=True,ready_before=ready,ready_after=call("j407_ready"),rejections=rejected,context_confirmed=True,bare_runtime_status=entry_status,missing_profile_status=-12,missing_context_status=-10,first_open_from_entry=True,virtual_services=True,startup=startup,callbacks=svc.calls,physical_io=False,release=release,uart=peer.port,route=peer.route,messages=peer.events,cases=cases),indent=2))
print('PASS',len(cases),'ARM ELF client + host radio C + stock SH routines, modeled IO')


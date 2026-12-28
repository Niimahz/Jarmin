"""Run a synchronized front/PND timeline on the ARM simulator and compare its
route/auth/capacity/ACK transitions with the host replay report. Both the
fixture timeline and the live-recorded timeline use the same format."""
import sys
if len(sys.argv) not in (3,6):
    raise SystemExit('usage: replay_chain_arm.py <iso> <firmware.zip> '
                     '[timeline host-report comparison-report]')
import ctypes as C, json, struct
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                               UC_ARM_REG_R3, UC_ARM_REG_SP, UC_ARM_REG_LR,
                               UC_ARM_REG_PC, UC_CPU_ARM_CORTEX_A8)
from elftools.elf.elffile import ELFFile
import stock407
import timeline_validate
import divergence_reproducer

timeline_path=Path(sys.argv[3]) if len(sys.argv)==6 else Path('test/chain-session.timeline')
host_report_path=Path(sys.argv[4]) if len(sys.argv)==6 else Path('chain-replay.json')
comparison_path=Path(sys.argv[5]) if len(sys.argv)==6 else Path('chain-replay-comparison.json')

validation=timeline_validate.validate_file(timeline_path)
if not validation['valid']:
    validation_path=comparison_path.with_name(comparison_path.stem+'-validation.json')
    validation_path.write_text(json.dumps(validation,indent=2))
    raise SystemExit('invalid timeline %s: %s' % (timeline_path,
                     json.dumps(validation['errors'])))

SRAM=0x20000000
SRAM_SIZE=0x20000
STOCK_BASE=0x80100000
SCRATCH=0x2001e000
STOP=0x2001d000
STACK=0x2001f000

u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A8)
u.mem_map(SRAM,SRAM_SIZE)
with open('arm-replay.LAB.elf','rb') as f:
    elf=ELFFile(f)
    for seg in elf.iter_segments():
        if seg['p_type']=='PT_LOAD':
            a=seg['p_vaddr']
            assert SRAM<=a and a+seg['p_memsz']<=SRAM+SRAM_SIZE,a
            u.mem_write(a,seg.data())
    symbols={s.name:s['st_value'] for s in
             elf.get_section_by_name('.symtab').iter_symbols() if s.name}
span=(len(stock407.b)+4095)&~4095
u.mem_map(STOCK_BASE,span)
u.mem_write(STOCK_BASE,bytes(stock407.b))

for name in ('ar_reset','ar_state','ar_queue_probe','ar_queue_desc',
             'ar_button','ar_key','ar_service','ar_auth','ar_return',
             'ar_fault_probe','ar_fault_auth_reject','ar_fault_disconnect',
             'ar_fault_ack_late','ar_fault_ack_none','ar_pnd_begin',
             'ar_pnd_confirm','ar_pnd_forward','ar_pnd_done','ar_pnd_credit',
             'ar_pnd_take_write','ar_pnd_stop'):
    assert name in symbols,name
state_addr=symbols['ar_state']
regs=(UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3)

def call(name,*args):
    for reg,val in zip(regs,args):
        u.reg_write(reg,val)
    u.reg_write(UC_ARM_REG_SP,STACK)
    u.reg_write(UC_ARM_REG_LR,STOP|1)
    u.emu_start(symbols[name],STOP,count=300000)
    assert u.reg_read(UC_ARM_REG_PC)==STOP and u.reg_read(UC_ARM_REG_SP)==STACK
    return C.c_int32(u.reg_read(UC_ARM_REG_R0)).value

ROUTES={-1:'WAIT',0:'STOCK',1:'NEGOTIATE',2:'CARPLAY',3:'AUTH'}
ROUTE_CODES={v:k for k,v in ROUTES.items()}
AUTH={0:'none',1:'pending',2:'verified'}
PND_STATES={0:'IDLE',1:'WAITING',2:'READY',3:'CLOSED',4:'PHONE_OUT',
            5:'PND_OUT',6:'IRQ_IN',7:'PND_ACKED'}
ROW_FIELDS=('time_ms','domain','action','result','route','auth','key',
            'pnd_state','pnd_state_code','pnd_sequence','pnd_consumed',
            'pnd_pending','capacity')

def read_state():
    raw=bytes(u.mem_read(state_addr,64))
    w=struct.unpack('<16I',raw)
    route=w[0] if w[0]<2**31 else w[0]-2**32
    return dict(route_code=route,route=ROUTES.get(route,'UNKNOWN'),
                key=w[1],auth_code=w[4],auth=AUTH.get(w[4],'unknown'),
                pnd_state_code=w[7],
                pnd_state=PND_STATES.get(w[7],'UNKNOWN'),
                pnd_sequence=w[10],pnd_consumed=w[11],
                pnd_pending=w[13],capacity=w[15])

arm_rows=[]
arm_checks=0

def record(time_ms,domain,action,result):
    st=read_state()
    arm_rows.append(dict(time_ms=time_ms,event=len(arm_rows)+1,
                         domain=domain,action=action,result=result,
                         route=st['route'],auth=st['auth'],key=st['key'],
                         pnd_state=st['pnd_state'],
                         pnd_state_code=st['pnd_state_code'],
                         pnd_sequence=st['pnd_sequence'],
                         pnd_consumed=st['pnd_consumed'],
                         pnd_pending=st['pnd_pending'],
                         capacity=st['capacity']))

def queue_packet(kind,hex_data):
    data=bytes.fromhex(hex_data)
    u.mem_write(SCRATCH,data)
    if kind=='probe':
        assert call('ar_queue_probe',SCRATCH,len(data))==0
    elif kind=='desc':
        assert call('ar_queue_desc',SCRATCH,len(data))==0
    else:
        raise AssertionError(kind)

def run_timeline(lines):
    global arm_rows,arm_checks
    arm_rows=[]
    arm_checks=0
    last_route=ROUTE_CODES['STOCK']
    last_time=0
    call('ar_reset')
    for line in lines:
        tok=line.split()
        if not tok or tok[0].startswith('#'):
            continue
        assert tok[0]=='at' and len(tok)>=3,line
        time_ms=int(tok[1],0)
        assert time_ms>=last_time,line
        last_time=time_ms
        cmd=tok[2]
        args=tok[3:]
        if cmd=='packet':
            assert len(args)==2
            queue_packet(args[0],args[1])
        elif cmd=='button':
            r=call('ar_button')
            record(time_ms,'front','button',r)
        elif cmd=='key':
            r=call('ar_key',int(args[0],0))
            last_route=r
            record(time_ms,'front','key',r)
        elif cmd=='service':
            ok=1 if args[0]=='ok' else 0
            assert args[0] in ('ok','fail')
            r=call('ar_service',ok)
            last_route=r
            record(time_ms,'front','service',r)
        elif cmd=='auth':
            ok=1 if args[0]=='ok' else 0
            assert args[0] in ('ok','fail')
            r=call('ar_auth',ok)
            last_route=r
            record(time_ms,'front','auth',r)
        elif cmd=='return':
            r=call('ar_return')
            last_route=r
            record(time_ms,'front','return',r)
        elif cmd=='expect':
            expected=ROUTE_CODES[args[0]]
            st=read_state()
            assert last_route==expected and st['route_code']==expected,line
            arm_checks+=1
        elif cmd=='pnd-begin':
            r=call('ar_pnd_begin',int(args[0],0),int(args[1],0))
            record(time_ms,'pnd','pnd-begin',r)
            assert r==12,line
        elif cmd=='pnd-confirm':
            r=call('ar_pnd_confirm',int(args[0],0))
            record(time_ms,'pnd','pnd-confirm',r)
            assert r==0,line
        elif cmd=='pnd-forward':
            r=call('ar_pnd_forward',int(args[0],0))
            record(time_ms,'pnd','pnd-forward',r)
            assert r==int(args[1],0),line
        elif cmd=='pnd-done':
            r=call('ar_pnd_done',int(args[0],0),int(args[1],0),
                   int(args[2],0),int(args[3],0))
            record(time_ms,'pnd','pnd-done',r)
            assert r==0,line
        elif cmd=='pnd-ack':
            r=call('ar_pnd_credit',int(args[0],0),int(args[1],0))
            record(time_ms,'pnd','pnd-ack',r)
            assert r==int(args[2],0),line
        elif cmd=='pnd-take-write':
            gen,size=int(args[0],0),int(args[1],0)
            r=call('ar_pnd_take_write',gen,size)
            record(time_ms,'pnd','pnd-take-write',r)
            assert r==size,line
        elif cmd=='pnd-stop':
            r=call('ar_pnd_stop')
            record(time_ms,'pnd','pnd-stop',r)
            assert r==0,line
        elif cmd=='pnd-expect':
            want=[int(x,0) for x in args]
            st=read_state()
            assert [st['pnd_state_code'],st['pnd_sequence'],st['pnd_consumed'],
                    st['pnd_pending'],st['capacity']]==want,line
            arm_checks+=1
        elif cmd=='fault':
            kind=args[0]
            if kind=='probe-error':
                r=call('ar_fault_probe')
                record(time_ms,'fault','probe-error',r)
            elif kind=='auth-reject':
                r=call('ar_fault_auth_reject')
                last_route=r
                record(time_ms,'fault','auth-reject',r)
            elif kind=='disconnect':
                r=call('ar_fault_disconnect')
                last_route=r
                record(time_ms,'fault','disconnect',r)
            elif kind in ('ack-late','ack-none'):
                gen,done=int(args[1],0),int(args[2],0)
                assert done<=read_state()['pnd_sequence'],line
                fn='ar_fault_ack_late' if kind=='ack-late' else 'ar_fault_ack_none'
                r=call(fn,gen,done)
                record(time_ms,'fault',kind,r)
            else:
                raise AssertionError(line)
        else:
            raise AssertionError(line)
    return arm_rows,arm_checks

run_timeline(timeline_path.read_text().splitlines())

host=json.loads(host_report_path.read_text())
host_rows=host['timeline']
row_mismatches=[]
for i,(a,h) in enumerate(zip(arm_rows,host_rows)):
    diff={f:[a.get(f),h.get(f)] for f in ROW_FIELDS if a.get(f)!=h.get(f)}
    if diff:
        row_mismatches.append(dict(event=i+1,differences=diff))
mismatches=[]
if len(arm_rows)!=len(host_rows):
    mismatches.append(dict(event=None,length=[len(arm_rows),len(host_rows)]))
mismatches.extend(row_mismatches)
first_difference=(row_mismatches[0] if row_mismatches
                  else mismatches[0] if mismatches else None)

def rows_match(select,fields_subset):
    for a,h in zip(arm_rows,host_rows):
        if not select(h):
            continue
        for f in fields_subset:
            if a.get(f)!=h.get(f):
                return False
    return True

route_auth_match=rows_match(lambda h: True,('route','auth'))
capacity_match=rows_match(lambda h: True,('pnd_state','pnd_state_code',
    'pnd_sequence','pnd_consumed','pnd_pending','capacity'))
ack_match=rows_match(lambda h: h.get('action') in ('pnd-ack','ack-late','ack-none'),
    ('result','pnd_state_code','pnd_sequence','pnd_consumed',
     'pnd_pending','capacity'))
checks_match=arm_checks==host.get('checks')
st=read_state()
arm_final=dict(route=st['route'],auth=st['auth'],key=st['key'],
               pnd_state=st['pnd_state'],pnd_state_code=st['pnd_state_code'],
               sequence=st['pnd_sequence'],consumed=st['pnd_consumed'],
               pending=st['pnd_pending'],capacity=st['capacity'])
host_final=host.get('final',{})
final_match=arm_final==host_final
matched=sum(1 for i in range(min(len(arm_rows),len(host_rows)))
            if not any(m.get('event')==i+1 for m in mismatches))
all_match=not mismatches and checks_match and final_match

PND_FIELDS={'pnd_state','pnd_state_code','pnd_sequence','pnd_consumed',
            'pnd_pending','capacity'}

def classify_cause(fields,action,kind):
    fields=set(fields)
    if kind=='length':return 'event-count-mismatch'
    if kind=='checks':return 'expectation-check-count-mismatch'
    if kind=='final':return 'final-state-mismatch'
    if fields&{'time_ms','domain','action'}:return 'event-sequence-mismatch'
    if action in ('pnd-ack','ack-late','ack-none') and (
            'result' in fields or fields&PND_FIELDS):
        return 'ack-handling-mismatch'
    if fields&{'route','auth'}:
        if fields<={'route','auth'}:return 'route-auth-transition-mismatch'
        return 'front-pnd-chain-mismatch'
    if fields&PND_FIELDS or fields=={'result'}:
        return 'pnd-state-capacity-mismatch'
    if fields=={'key'}:return 'attachment-key-mismatch'
    return 'event-field-mismatch'

def values_from_differences(differences):
    return {field:{'arm':values[0],'host':values[1]}
            for field,values in differences.items()}

first_divergence=None
if row_mismatches:
    row_mismatch=row_mismatches[0]
    host_row=host_rows[row_mismatch['event']-1]
    diff_fields=list(row_mismatch['differences'].keys())
    first_divergence=dict(
        kind='event',event=row_mismatch['event'],fields=diff_fields,
        values=values_from_differences(row_mismatch['differences']),
        candidate_cause=classify_cause(diff_fields,
                                       host_row.get('action'),'event'))
elif len(arm_rows)!=len(host_rows):
    event=min(len(arm_rows),len(host_rows))+1
    first_divergence=dict(
        kind='length',event=event,fields=['timeline_length'],
        values={'timeline_length':{'arm':len(arm_rows),
                                   'host':len(host_rows)}},
        arm_event=arm_rows[event-1] if event<=len(arm_rows) else None,
        host_event=host_rows[event-1] if event<=len(host_rows) else None,
        candidate_cause='event-count-mismatch')
elif not checks_match:
    first_divergence=dict(
        kind='checks',event=None,fields=['checks'],
        values={'checks':{'arm':arm_checks,'host':host.get('checks')}},
        candidate_cause='expectation-check-count-mismatch')
elif not final_match:
    final_diffs={field:{'arm':arm_final.get(field),
                        'host':host_final.get(field)}
                 for field in sorted(set(arm_final)|set(host_final))
                 if arm_final.get(field)!=host_final.get(field)}
    first_divergence=dict(
        kind='final',event=None,fields=sorted(final_diffs),
        values=final_diffs,candidate_cause='final-state-mismatch')

failed_checks=[]
if mismatches:failed_checks.append('timeline')
if not route_auth_match:failed_checks.append('route_auth')
if not capacity_match:failed_checks.append('capacity')
if not ack_match:failed_checks.append('ack')
if not checks_match:failed_checks.append('checks')
if not final_match:failed_checks.append('final')
status='pass' if all_match else 'fail'
if all_match:
    ci_message=('ARM and host replay match at %d events and %d checks' %
                (len(arm_rows),arm_checks))
else:
    if first_divergence and first_divergence.get('event') is not None:
        ci_message=('ARM/host replay diverged at event %d: %s (%s)' %
                    (first_divergence['event'],
                     ','.join(first_divergence['fields']),
                     first_divergence['candidate_cause']))
    else:
        cause=(first_divergence['candidate_cause']
               if first_divergence else 'unknown')
        ci_message='ARM/host replay diverged: %s' % cause
ci_summary=dict(status=status,exit_code=0 if all_match else 1,
                summary=ci_message,failed_checks=failed_checks,
                matched_events=matched,
                events=dict(arm=len(arm_rows),host=len(host_rows)))
comparison_stem=comparison_path.stem
if comparison_stem.endswith('-comparison'):
    comparison_stem=comparison_stem[:-len('-comparison')]
divergence_path=comparison_path.with_name(comparison_stem+'-divergence.json')
divergence=dict(
    timeline=str(timeline_path),
    host_report=str(host_report_path),
    comparison_report=str(comparison_path),
    status=status,diverged=not all_match,
    first_divergence=first_divergence,
    checks=dict(arm=arm_checks,host=host.get('checks'),match=checks_match),
    final=dict(arm=arm_final,host=host_final,match=final_match),
    events=dict(arm=len(arm_rows),host=len(host_rows)),
    matched_events=matched,
    ci=ci_summary,
    physical=False)
if not all_match:
    repro_info=divergence_reproducer.from_report(divergence,divergence_path)
    if repro_info.get('generated'):
        repro_path=Path(repro_info['output_timeline'])
        saved_rows,saved_checks=arm_rows,arm_checks
        prefix_rows,prefix_checks=run_timeline(
            repro_path.read_text().splitlines())
        prefix_st=read_state()
        prefix_final=dict(
            route=prefix_st['route'],auth=prefix_st['auth'],
            key=prefix_st['key'],pnd_state=prefix_st['pnd_state'],
            pnd_state_code=prefix_st['pnd_state_code'],
            sequence=prefix_st['pnd_sequence'],
            consumed=prefix_st['pnd_consumed'],
            pending=prefix_st['pnd_pending'],
            capacity=prefix_st['capacity'])
        arm_rows,arm_checks=saved_rows,saved_checks
        target_event=first_divergence.get('event') \
            if first_divergence else None
        host_prefix=(host_rows[:target_event]
                     if target_event is not None else host_rows)
        prefix_row_mismatches=[]
        for i,(a,h) in enumerate(zip(prefix_rows,host_prefix)):
            diff={f:[a.get(f),h.get(f)] for f in ROW_FIELDS
                  if a.get(f)!=h.get(f)}
            if diff:
                prefix_row_mismatches.append(dict(event=i+1,
                                                  differences=diff))
        prefix_mismatches=[]
        if len(prefix_rows)!=len(host_prefix):
            prefix_mismatches.append(dict(
                event=None,length=[len(prefix_rows),len(host_prefix)]))
        prefix_mismatches.extend(prefix_row_mismatches)
        prefix_first=(prefix_row_mismatches[0] if prefix_row_mismatches
                      else prefix_mismatches[0] if prefix_mismatches
                      else None)
        if target_event is not None:
            reproduced=bool(prefix_mismatches) and (
                (prefix_first.get('event')==target_event) or
                (len(prefix_rows)!=len(host_prefix) and
                 target_event==min(len(prefix_rows),len(host_prefix))+1))
        else:
            reproduced=(bool(prefix_mismatches) or
                        prefix_checks!=host.get('checks') or
                        prefix_final!=host_final)
        replay_result=dict(
            status='reproduced' if reproduced else 'not-reproduced',
            reproduced=reproduced,
            target_event=target_event,
            host=dict(events=len(host_prefix),report=str(host_report_path)),
            arm=dict(events=len(prefix_rows),checks=prefix_checks,
                     final=prefix_final),
            first_difference=prefix_first,
            mismatches=prefix_mismatches)
        repro_stem=divergence_path.stem
        if repro_stem.endswith('-divergence'):
            repro_stem=repro_stem[:-len('-divergence')]
        repro_report_path=divergence_path.with_name(repro_stem+'-repro.json')
        repro_report=dict(
            source_divergence_report=str(divergence_path),
            first_divergence=first_divergence,
            output_timeline=str(repro_path),
            replay_result=replay_result,
            physical=False)
        repro_report_path.write_text(json.dumps(repro_report,indent=2))
        divergence['reproducer']=dict(
            report=str(repro_report_path),
            timeline=str(repro_path),
            source_timeline=repro_info['source_timeline'],
            first_event=target_event,
            included_events=repro_info['included_events'],
            complete=repro_info['complete'],
            replay_result=replay_result,
            physical=False)
    else:
        divergence['reproducer']=repro_info
divergence_path.write_text(json.dumps(divergence,indent=2))
report=dict(
    timeline=str(timeline_path),
    host_report=str(host_report_path),
    divergence_report=str(divergence_path),
    arm=dict(elf='arm-replay.LAB.elf',
             addresses=dict(sram=hex(SRAM),stack=hex(STACK),
                            scratch=hex(SCRATCH),state=hex(state_addr),
                            stock_firmware=hex(STOCK_BASE)),
             garmin_sha256=stock407.digest,
             timeline=arm_rows,checks=arm_checks,final=arm_final),
    host=dict(timeline_events=len(host_rows),checks=host.get('checks'),
              final=host_final),
    comparison=dict(matched_events=matched,mismatches=mismatches,
                    first_difference=first_difference,
                    route_auth_match=route_auth_match,
                    capacity_match=capacity_match,ack_match=ack_match,
                    checks_match=checks_match,final_match=final_match,
                    all_match=all_match),
    physical=False)
comparison_path.write_text(json.dumps(report,indent=2))
assert all_match,dict(first_difference=first_difference,
                      first_divergence=first_divergence,
                      divergence_report=str(divergence_path),
                      ci=ci_summary)
print('PASS ARM synchronized replay matches host:',
      len(arm_rows),'events,',arm_checks,'checks','from',timeline_path)

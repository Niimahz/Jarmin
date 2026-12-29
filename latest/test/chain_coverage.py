"""Build a coverage matrix from the host replay, health and recovery reports."""
import json
import sys
from pathlib import Path

def load(name):
    path=Path(name)
    assert path.exists(),name
    return json.loads(path.read_text())

replay=load('chain-replay.json')
health=load('chain-health.json')
recovery=load('chain-recovery.json')
scenario_path=Path('coverage-scenario-replay.json')
scenario=json.loads(scenario_path.read_text()) if scenario_path.exists() else None
long_cycle_path=Path('long-cycle.json')
long_cycle=json.loads(long_cycle_path.read_text()) if long_cycle_path.exists() else None

cells={}
error_causes=set()

def observe(route,auth,pnd_state,capacity,ack='none',error='none',source='',
            event=None,timeline=None):
    key=(route or 'UNKNOWN',auth or 'UNKNOWN',pnd_state or 'UNKNOWN',
         int(capacity),ack or 'none',error or 'none')
    entry=cells.setdefault(key,dict(count=0,sources=set(),first=None))
    entry['count']+=1
    entry['sources'].add(source)
    if entry['first'] is None:
        entry['first']=dict(report=source,event=event,timeline=timeline)

def capacity_from_pnd(pnd):
    seq=int(pnd.get('sequence',0))
    consumed=int(pnd.get('consumed',0))
    used=max(0,seq-consumed)
    return max(0,min(6,6-used))

# Timeline rows from synchronized host replays.
SOURCE_TIMELINES={
    'chain-replay.json':'test/chain-session.timeline',
    'coverage-scenario-replay.json':'coverage-scenario.timeline',
}

def add_replay(report,source):
    timeline_file=report.get('timeline_file')
    if timeline_file is None:
        timeline_file=SOURCE_TIMELINES.get(source)
    for row in report.get('timeline',[]):
        action=row.get('action','')
        ack='none'
        if action=='pnd-ack':
            if row.get('result')==1 and row.get('pnd_state_code')==7:
                ack='early-accepted'
            elif row.get('result')==1:
                ack='accepted'
            elif row.get('result',0)<0:
                ack='stale-rejected'
            else:
                ack='rejected'
        elif action=='ack-late':
            ack='late-rejected'
        elif action=='ack-none':
            ack='no-response-rejected'
        error=action if row.get('domain')=='fault' else 'none'
        if error!='none':
            error_causes.add(error)
        observe(row.get('route'),row.get('auth'),row.get('pnd_state'),
                row.get('capacity',0),ack,error,source,
                event=row.get('event'),timeline=timeline_file)
    for fault in report.get('faults',[]):
        error_causes.add(fault.get('kind',''))
    for rec in report.get('recovery_actions',[]):
        error_causes.add(rec.get('cause',''))

add_replay(replay,'chain-replay.json')
if scenario is not None:
    add_replay(scenario,'coverage-scenario-replay.json')

# Long-cycle report rows record the cleaned OEM state after each complete
# attach/service/auth/PND/disconnect cycle.
if isinstance(long_cycle,dict):
    for row in long_cycle.get('cases',[]):
        if not isinstance(row,dict):
            continue
        observe(row.get('route','UNKNOWN'),row.get('auth','none'),
                row.get('pnd_state','UNKNOWN'),row.get('capacity',0),
                'none', 'none','long-cycle.json',
                event=row.get('cycle'),timeline=None)
        if row.get('lost_packets'):
            error_causes.add('lost-packets')
            observe(row.get('route','UNKNOWN'),row.get('auth','none'),
                    row.get('pnd_state','UNKNOWN'),row.get('capacity',0),
                    'none','lost-packets','long-cycle.json',
                    event=row.get('cycle'),timeline=None)

# Snapshot rows from the unified health and recovery reports.
for name,report in (('chain-health.json',health),
                    ('chain-recovery.json',recovery)):
    front=report.get('front',{})
    auth=front.get('authentication',{}).get('state','none')
    pnd=report.get('pnd',{})
    route=front.get('route','UNKNOWN')
    state=pnd.get('state','UNKNOWN')
    capacity=capacity_from_pnd(pnd)
    observe(route,auth,state,capacity,'none','none',name)
    for err in report.get('last_errors',[]):
        reason=err.get('reason','')
        if reason:
            error_causes.add(reason)
            observe(route,auth,state,capacity,'none',reason,name)
    for rec in report.get('recovery_actions',[]):
        reason=rec.get('reason') or rec.get('cause') or ''
        if reason:
            error_causes.add(reason)
            observe(route,auth,state,capacity,'none',reason,name)

route_auth_required=[('WAIT','none'),('STOCK','none'),('NEGOTIATE','none'),
                     ('AUTH','pending'),('CARPLAY','verified')]
pnd_required=[('IDLE',6),('WAITING',6),('READY',6),('READY',5),('READY',2),
              ('READY',0),('PND_OUT',5),('PND_OUT',1),('PND_ACKED',1),
              ('PHONE_OUT',5),('CLOSED',0)]
ack_required=['accepted','early-accepted','stale-rejected','late-rejected',
              'no-response-rejected']
error_required=['auth-timeout','short-drain','auth-reject','probe-error',
                'disconnect','ack-late','ack-none','route-unhealthy',
                'auth-unhealthy','pnd-unhealthy']

seen_route_auth={(k[0],k[1]) for k in cells}
seen_pnd={(k[2],k[3]) for k in cells}
seen_ack={k[4] for k in cells if k[4]!='none'}
seen_error={k[5] for k in cells if k[5]!='none'} | (error_causes-{'','none'})

def as_json_cell(value):
    return list(value) if isinstance(value,tuple) else value

def section(required,seen):
    covered=[as_json_cell(x) for x in required if x in seen]
    uncovered=[as_json_cell(x) for x in required if x not in seen]
    return dict(required=[as_json_cell(x) for x in required],
                covered=covered,uncovered=uncovered)

coverage={
    'route_auth':section(route_auth_required,seen_route_auth),
    'pnd_state_capacity':section(pnd_required,seen_pnd),
    'ack':section(ack_required,seen_ack),
    'error_cause':section(error_required,seen_error),
}
uncovered=[]
for dim in ('route_auth','pnd_state_capacity','ack','error_cause'):
    for cell in coverage[dim]['uncovered']:
        uncovered.append(dict(dimension=dim,cell=cell))

matrix=[]
for key in sorted(cells):
    entry=cells[key]
    matrix.append(dict(route=key[0],auth=key[1],pnd_state=key[2],
                       capacity=key[3],ack=key[4],error_cause=key[5],
                       count=entry['count'],sources=sorted(entry['sources']),
                       first_covered_by=entry['first']))
required_total=sum(len(coverage[d]['required']) for d in coverage)
covered_total=sum(len(coverage[d]['covered']) for d in coverage)
summary=dict(cells_observed=len(matrix),
             observations=sum(v['count'] for v in cells.values()),
             required_checks=required_total,covered_checks=covered_total,
             uncovered_checks=len(uncovered),
             full_coverage=not uncovered)
sources=['chain-replay.json','chain-health.json','chain-recovery.json']
if scenario is not None:
    sources.append('coverage-scenario-replay.json')
if isinstance(long_cycle,dict):
    sources.append('long-cycle.json')
report=dict(sources=sources,
            matrix=matrix,coverage=coverage,uncovered=uncovered,
            summary=summary,physical=False)
coverage_path=Path('chain-coverage.json')
previous_path=Path('chain-coverage-previous.json')
diff_path=Path('chain-coverage-diff.json')
previous_text=None
previous_report=None
if coverage_path.exists():
    previous_text=coverage_path.read_text()
    try:
        previous_report=json.loads(previous_text)
    except ValueError:
        previous_report=None
    previous_path.write_text(previous_text)
elif previous_path.exists():
    previous_path.unlink()

def cell_key(entry):
    return (entry.get('route'),entry.get('auth'),entry.get('pnd_state'),
            int(entry.get('capacity',0) or 0),entry.get('ack'),
            entry.get('error_cause'))

def cell_summary(entry):
    return dict(
        route=entry.get('route'),auth=entry.get('auth'),
        pnd_state=entry.get('pnd_state'),
        capacity=int(entry.get('capacity',0) or 0),
        ack=entry.get('ack'),error_cause=entry.get('error_cause'),
        provenance=entry.get('first_covered_by'))

current_by_key={cell_key(entry):entry for entry in matrix}
if isinstance(previous_report,dict):
    previous_matrix=previous_report.get('matrix') or []
else:
    previous_matrix=[]
previous_by_key={cell_key(entry):entry for entry in previous_matrix}
if previous_report is None:
    added_keys=sorted(current_by_key)
    removed_keys=[]
else:
    added_keys=sorted(set(current_by_key)-set(previous_by_key))
    removed_keys=sorted(set(previous_by_key)-set(current_by_key))
added=[cell_summary(current_by_key[key]) for key in added_keys]
removed=[cell_summary(previous_by_key[key]) for key in removed_keys]
warning=bool(removed)
warning_message=None
if warning:
    first=removed[0]
    provenance=first.get('provenance') or {}
    warning_message=(
        'coverage cells removed: %d; first=%s/%s report=%s event=%s '
        'timeline=%s' % (
            len(removed),first.get('pnd_state'),first.get('capacity'),
            provenance.get('report'),provenance.get('event'),
            provenance.get('timeline')))
    print('WARNING '+warning_message,file=sys.stderr)
diff_report=dict(
    previous_report=str(coverage_path) if previous_report is not None else None,
    previous_snapshot=str(previous_path) if previous_text is not None else None,
    current_report=str(coverage_path),
    initial=previous_report is None,
    added=added,removed=removed,
    counts=dict(previous=len(previous_by_key),current=len(current_by_key),
                added=len(added),removed=len(removed),
                unchanged=len(set(current_by_key)&set(previous_by_key))),
    warning=warning,warning_message=warning_message,
    physical=False)
diff_path.write_text(json.dumps(diff_report,indent=2))
coverage_path.write_text(json.dumps(report,indent=2))

assert matrix
assert all(entry.get('first_covered_by') and
           entry['first_covered_by'].get('report') for entry in matrix)
assert not coverage['route_auth']['uncovered']
assert not coverage['ack']['uncovered']
assert not coverage['error_cause']['uncovered']
if scenario is not None:
    assert not coverage['pnd_state_capacity']['uncovered']
    assert summary['uncovered_checks']==0 and summary['full_coverage']
    by_cell={(entry['pnd_state'],entry['capacity']):entry['first_covered_by']
             for entry in matrix}
    for state,capacity in (('PHONE_OUT',5),('CLOSED',0)):
        first=by_cell.get((state,capacity))
        assert first and first['report']=='coverage-scenario-replay.json'
        assert first['timeline']=='coverage-scenario.timeline'
        assert isinstance(first['event'],int) and first['event']>0
else:
    assert {tuple(x) for x in coverage['pnd_state_capacity']['uncovered']}=={
        ('PHONE_OUT',5),('CLOSED',0)}
    assert summary['uncovered_checks']==2 and not summary['full_coverage']
print('PASS chain coverage matrix: cells=%d observations=%d covered=%d/%d uncovered=%d' %
      (summary['cells_observed'],summary['observations'],
       summary['covered_checks'],summary['required_checks'],
       summary['uncovered_checks']))

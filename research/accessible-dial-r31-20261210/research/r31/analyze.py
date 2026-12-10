"""Read-only offline R3.1 replay evaluation; scores/targets are never transmitted."""
import argparse,csv,hashlib,json,math
from collections import Counter
from pathlib import Path
from models import Consensus,Config,PathConsensus,TimedObserver,VirtualPolicy
FIELDS=['scenario','ms','event','eligible','baseline_target','baseline_actual','net_status','net_target','path_status','path_target','path_candidates','path_states','path_work','q_status','q_class','q_score_uncalibrated','q_dephased_class','virtual_target','virtual_decision','hold_ms','q_gated_target','q_gated_decision','dephased_gated_target','dephased_gated_decision']
REQUIRED={'START':1,'NORMAL':12,'READBACK':1,'READBACK_TRACK':4,'STALE_ACK':1,'ACK':1,'ACK_TRACK':4,'INVALID':1,'INVALID_RECOVER':1,'GAP':1,'GAP_RECOVER':1,'DISCONNECT':1,'RECONNECT':1,'RECONNECT_RECOVER':1,'RECOVER_TRACK':12,'MIXED_CADENCE':120}
INJECT_EVENTS={'NORMAL','READBACK_TRACK','ACK_TRACK','RECOVER_TRACK','MIXED_CADENCE'}
OUTSIDE={'INVALID','GAP','DISCONNECT','RECONNECT'}
PHASES=[('START',1),('NORMAL',12),('READBACK',1),('READBACK_TRACK',4),('STALE_ACK',1),('ACK',1),('ACK_TRACK',4),('INVALID',1),('INVALID_RECOVER',1),('RECOVER_TRACK',4),('GAP',1),('GAP_RECOVER',1),('RECOVER_TRACK',4),('DISCONNECT',1),('RECONNECT',1),('RECONNECT_RECOVER',1),('RECOVER_TRACK',4),('MIXED_CADENCE',120)]
EXPECTED_ORDER=[event for event,n in PHASES for _ in range(n)]

def evaluate(path,writer=None,inject=False):
    digest=hashlib.sha256(path.read_bytes()).digest()
    obs=TimedObserver();control=TimedObserver(0);policy=VirtualPolicy(score_gate=False);q_policy=VirtualPolicy();dephased_policy=VirtualPolicy();path_digest=hashlib.sha256()
    net=robust=None;context=None;last=None;counts=Counter();events=Counter();active_events=Counter();seen_inject=set();pending_recovery=False;order=[];classified_by_anchor=Counter()
    with path.open(newline='') as f:
        for row in csv.DictReader(f):
            event=row.pop('event');r={k:int(v) for k,v in row.items()};t=r['ms'];counts['rows']+=1;events[event]+=1;order.append(event)
            assert len(order)<=len(EXPECTED_ORDER) and event==EXPECTED_ORDER[len(order)-1],(path,event,'phase order')
            assert last is None or t>last,(path,event,'timestamp');last=t
            assert r['step'] in (1,10,25) and r['reverse'] in (0,1)
            assert r['valid'] in (0,1) and r['status'] in (0,1,2)
            eligible=bool(r['valid'] and r['editing'] and r['link'] and r['page']==0 and r['status'] in (1,2) and 0<=r['desired']<=100)
            key=(r['session'],r['step'],r['reverse']);rebase=not eligible or r['reset'] or r['status']==1 or key!=context
            if rebase:
                net=robust=None;policy.reset();q_policy.reset();dephased_policy.reset();obs.reset();control.reset();context=key if eligible else None
                assert not pending_recovery,(path,event,'injected observer never recovered')
            if event in OUTSIDE:assert not eligible,(path,event)
            if event in {'START','READBACK','INVALID_RECOVER','GAP_RECOVER','RECONNECT_RECOVER'}:assert eligible and rebase,(path,event)
            if event=='STALE_ACK':assert eligible and r['pending'] and r['status']==2
            if event not in OUTSIDE:assert eligible,(path,event)
            d=p=q=qc=None;target=qt=ct=None;decision=qd=cd='INACTIVE';wait=0
            if eligible:
                active_events[event]+=1;counts['eligible']+=1
                if net is None:
                    cfg=Config(step=r['step'],reverse=bool(r['reverse']))
                    net=Consensus(r['desired'],cfg);robust=PathConsensus(r['desired'],cfg);counts['anchors']+=1
                d=net.sample(r['raw'],t);p=robust.sample(r['raw'],t)
                counts['net_'+d.status]+=1;counts['path_'+p.status]+=1
                counts['max_path_work']=max(counts['max_path_work'],p.work);counts['max_path_states']=max(counts['max_path_states'],p.hypotheses)
                if net.fault:counts['net_fault']+=1
                if robust.fault and p.status!='QUARANTINED':counts['path_quarantines']+=1
                fault=False
                try:
                    if inject and event in INJECT_EVENTS and event not in seen_inject:
                        seen_inject.add(event);counts['injected']+=1;pending_recovery=True
                        raise ArithmeticError('injected observer failure')
                    q=obs.step(t,r['raw'],True,1 if rebase else 2);qc=control.step(t,r['raw'],True,1 if rebase else 2)
                    assert (q is None)==(qc is None)
                    assert obs.reason not in ('INVALID','DISCONTINUITY') and control.reason==obs.reason,(path,event,obs.reason)
                    if q is not None:
                        assert all(math.isfinite(x) and x>=-1e-10 for x in q) and abs(sum(q)-1)<1e-9
                        counts['q_classified']+=1;classified_by_anchor[counts['anchors']]+=1;counts['q_disagreement']+=max(range(4),key=q.__getitem__)!=max(range(4),key=qc.__getitem__)
                        if pending_recovery:counts['observer_recovered']+=1;pending_recovery=False
                except (ValueError,ArithmeticError):
                    obs.reset();control.reset();counts['q_fault']+=1;q=qc=None;fault=True
                # Main virtual policy is deterministic path-only. Uncalibrated
                # quantum scores gate two experimental alternatives, never the main policy.
                hard_fault=bool(net.fault) or p.status in ('PATH_CAPACITY','PATH_BUDGET','INCONSISTENT','INVALID','TIME_GAP')
                target,decision,wait=policy.step(t,r['desired'],p,None,fault=hard_fault)
                qt,qd,qw=q_policy.step(t,r['desired'],p,q,fault=fault or hard_fault)
                ct,cd,cw=dephased_policy.step(t,r['desired'],p,qc,fault=fault or hard_fault)
                for pol,v,choice,w in ((policy,target,decision,wait),(q_policy,qt,qd,qw),(dephased_policy,ct,cd,cw)):
                    if choice=='HOLD':assert w<pol.deadline
                    if choice=='RESEARCH_COMMIT':assert p.status in ('STABLE','COMMIT') and p.candidates==(p.target,) and not robust.fault and v==p.target
                    if pol.reference:assert v==r['desired'] and choice.endswith('REFERENCE')
                    if choice=='DEADLINE_REFERENCE':assert w>=pol.deadline;counts['max_deadline_observed_ms']=max(counts['max_deadline_observed_ms'],w)
                if fault:assert qd==cd=='FAULT_REFERENCE' and qt==ct==r['desired']
                counts['policy_'+decision]+=1;counts['q_policy_'+qd]+=1;counts['dephased_policy_'+cd]+=1
                counts['q_vs_path_target_diff']+=qt!=target;counts['q_vs_dephased_target_diff']+=qt!=ct
                counts['virtual_diff_baseline']+=target!=r['desired']
            path_digest.update(f'{t},{event},{target},{decision},{wait}\n'.encode())
            if writer:writer.writerow([path.stem,t,event,int(eligible),r['desired'],r['actual'],'' if d is None else d.status,'' if d is None else d.target,'' if p is None else p.status,'' if p is None else p.target,'' if p is None else ';'.join(map(str,p.candidates)),0 if p is None else p.hypotheses,0 if p is None else p.work,obs.reason,'' if q is None else max(range(4),key=q.__getitem__),'' if q is None else f'{max(q):.8f}','' if qc is None else max(range(4),key=qc.__getitem__),'' if target is None else target,decision,wait,'' if qt is None else qt,qd,'' if ct is None else ct,cd])
    assert events==Counter(REQUIRED) and order==EXPECTED_ORDER,(path,events)
    assert not pending_recovery
    assert counts['net_fault']==0,(path,'unexpected net fault',counts)
    assert counts['q_fault']==counts['injected']==counts['observer_recovered']==(len(INJECT_EVENTS) if inject else 0),(path,counts)
    assert counts['anchors']==5 and set(classified_by_anchor)==set(range(1,6)),(path,classified_by_anchor)
    for k in ('net_fault','q_fault','injected','observer_recovered'):counts[k]+=0
    assert all(active_events[e]==REQUIRED[e] for e in REQUIRED if e not in OUTSIDE)
    assert all(active_events[e]==0 for e in OUTSIDE)
    assert hashlib.sha256(path.read_bytes()).digest()==digest
    return {'counts':dict(counts),'events':dict(events),'active_events':dict(active_events),'path_policy_digest':path_digest.hexdigest()}

def main():
    p=argparse.ArgumentParser();p.add_argument('traces',type=Path);p.add_argument('results',type=Path);a=p.parse_args();a.results.mkdir(parents=True,exist_ok=True)
    expected={f'l{v}_s{s}_r{r}' for v in (0,50,100) for s in (1,10,25) for r in (0,1)}
    files=sorted(a.traces.glob('*.csv'));assert {f.stem for f in files}==expected
    summaries={};total=Counter();faults=Counter()
    with (a.results/'r31_trace.csv').open('w',newline='') as f:
        w=csv.writer(f);w.writerow(FIELDS)
        for path in files:
            normal=evaluate(path,w);injected=evaluate(path,inject=True);assert normal['path_policy_digest']==injected['path_policy_digest'],(path,'observer fault altered path policy');summaries[path.stem]={'normal':normal,'injected':injected}
            total.update({k:v for k,v in normal['counts'].items() if not k.startswith('max_')});faults.update({k:v for k,v in injected['counts'].items() if not k.startswith('max_')})
            for key in ('max_path_work','max_path_states','max_deadline_observed_ms'):total[key]=max(total[key],normal['counts'].get(key,0))
            print(f'PASS {path.stem}: required phases, exact observer faults/recovery, active editing coverage',flush=True)
    assert total['rows']==18*sum(REQUIRED.values()) and total['eligible']==18*(sum(REQUIRED.values())-4)
    assert faults['injected']==faults['q_fault']==faults['observer_recovered']==18*len(INJECT_EVENTS)
    result={'scope':'offline synthetic brightness replay only; scores uncalibrated; path fault is conservative abstention; no device commands','normal_total':dict(total),'injection_total':dict(faults),'scenarios':summaries}
    (a.results/'r31_summary.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(total),indent=2));print('PASS exact fault injection and same-segment recovery:',faults['injected'])
if __name__=='__main__':main()

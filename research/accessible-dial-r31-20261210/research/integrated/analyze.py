"""Unified offline shadow evaluation. Never sends a command to the original app."""
import argparse, csv, hashlib, json, math, sys
from pathlib import Path
BASE=Path(__file__).resolve().parent.parent
sys.path[:0]=[str(BASE/'rotary_consensus/src'),str(BASE/'qintent/src')]
from consensus import Consensus, Config
from qintent import Observer

FIELDS=['scenario','ms','baseline_target','baseline_actual','eligible','r1_status','r1_target','r1_candidates','r1_hypotheses','r1_work','q_class','q_confidence','q_dephased_class','virtual_target','virtual_decision']

def evaluate(path, writer, coherence=.7, inject=False):
    digest=hashlib.sha256(path.read_bytes()).digest()
    obs=Observer(coherence); control=Observer(0); model=None; context=None; virtual=None
    counts=dict(rows=0,eligible=0,r1_commit=0,r1_ambiguous=0,r1_fault=0,r1_rebases=0,q_classified=0,q_disagreement=0,q_fault=0,virtual_changes=0,virtual_hold=0,virtual_diff_baseline=0)
    with path.open(newline='') as f:
        for i,row in enumerate(csv.DictReader(f)):
            r={k:int(v) for k,v in row.items()}; counts['rows']+=1
            eligible=bool(r['valid'] and r['editing'] and r['link'] and r['page']==0 and r['status'] in (1,2) and 0<=r['desired']<=100)
            key=(r['session'],r['step'],r['reverse']); rebase=not eligible or r['reset'] or r['status']==1 or key!=context
            if rebase:
                model=None;virtual=None;obs.reset();control.reset();context=key if eligible else None
            q=qc=None; status='OUTSIDE'; d=None; decision='INACTIVE'
            if eligible:
                counts['eligible']+=1
                if model is None:
                    model=Consensus(r['desired'],Config(step=r['step'],reverse=bool(r['reverse'])));virtual=r['desired'];counts['r1_rebases']+=1
                d=model.sample(r['raw'],r['ms'],True);status=d.status
                if status=='COMMIT':counts['r1_commit']+=1
                if status=='AMBIGUOUS':counts['r1_ambiguous']+=1
                if model.fault:counts['r1_fault']+=1
                try:
                    if inject and i%29==0:raise ArithmeticError('injected observer failure')
                    q=obs.step(r['ms'],r['raw'],1,r['status']);qc=control.step(r['ms'],r['raw'],1,r['status'])
                except (ValueError,ArithmeticError):
                    obs.reset();control.reset();counts['q_fault']+=1;q=qc=None
                if q is not None:
                    assert all(math.isfinite(x) and x>=-1e-10 for x in q) and abs(sum(q)-1)<1e-9
                    counts['q_classified']+=1
                    if qc is not None: counts['q_disagreement']+=max(range(4),key=q.__getitem__)!=max(range(4),key=qc.__getitem__)
                # Hypothetical policy, NOT sent to hardware or baseline. Only a current singleton
                # from R1 plus confident non-stationary R2 may change a simulated target.
                if status in ('COMMIT','STABLE') and d.candidates==(d.target,) and q is not None and max(q)>=.8 and max(range(4),key=q.__getitem__) in (1,2):
                    assert 0<=d.target<=100
                    counts['virtual_changes']+=int(virtual!=d.target);virtual=d.target;decision='VIRTUAL_CONSENSUS'
                else:counts['virtual_hold']+=1;decision='HOLD'
                counts['virtual_diff_baseline']+=int(virtual!=r['desired'])
            if writer is not None:
                writer.writerow([path.stem,r['ms'],r['desired'],r['actual'],int(eligible),status,'' if d is None else d.target,'' if d is None else ';'.join(map(str,d.candidates)),0 if d is None else d.hypotheses,0 if d is None else d.work,'' if q is None else max(range(4),key=q.__getitem__),'' if q is None else f'{max(q):.6f}','' if qc is None else max(range(4),key=qc.__getitem__),'' if virtual is None else virtual,decision])
    assert hashlib.sha256(path.read_bytes()).digest()==digest
    return counts

def main():
    p=argparse.ArgumentParser();p.add_argument('traces',type=Path);p.add_argument('results',type=Path);a=p.parse_args();a.results.mkdir(parents=True,exist_ok=True)
    summaries={};faults=0
    with (a.results/'joint_trace.csv').open('w',newline='') as f:
        writer=csv.writer(f);writer.writerow(FIELDS)
        for path in sorted(a.traces.glob('*.csv')):
            counts=evaluate(path,writer);summaries[path.stem]=counts
            failures=evaluate(path,None,inject=True);faults+=failures['q_fault']
    assert len(summaries)==18
    total={k:sum(s[k] for s in summaries.values()) for k in next(iter(summaries.values()))}
    assert total['rows']==18*321 and total['eligible']>0 and total['q_classified']>0 and faults>0
    result={'scope':'synthetic host only; hypothetical output has no device or baseline connection','per_scenario':summaries,'total':total,'injected_observer_failures_caught':faults}
    (a.results/'joint_summary.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(total,indent=2));print('PASS caught observer failures:',faults);print('PASS immutable traces; virtual output only')
if __name__=='__main__':main()

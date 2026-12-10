"""R3.1 offline models. No output, device, networking or firmware interface."""
import math
from fractions import Fraction
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT/'rotary_consensus/src'),str(ROOT/'qintent/src')]
from consensus import Config, State, Decision, Consensus, transition
from qintent import initial, update

class PathConsensus(Consensus):
    """Exact bounded unit-count paths for short intervals; conservative certificate otherwise.
    Speed*dt is a bound on TOTAL variation, not merely signed net displacement.
    Unknown paths are quarantined, never silently discarded. Logical brightness only.
    """
    def __init__(self,target=50,cfg=Config(),exact_bound=200):
        super().__init__(target,cfg)
        if type(exact_bound) is not int or not 0<=exact_bound<=256: raise ValueError('exact bound')
        self.exact_bound=exact_bound
    def sample(self,raw,ms,valid=True):
        if self.fault or self.last is None or not valid or type(raw) is not int or not 0<=raw<self.cfg.modulus or type(ms) is not int or ms<0 or not 0<ms-self.last<=self.cfg.gap:
            return super().sample(raw,ms,valid)
        c=self.cfg; bound=c.speed*(ms-self.last)
        possible={(raw+e)%c.modulus for e in range(-c.error,c.error+1)}
        nxt=set(); work=0
        # Fast certificate, then exact search if a possible reversal matters.
        u=(12 if c.step==1 else 30)*c.modulus
        unresolved=False
        for s in sorted(self.states):
            for x in sorted(possible):
                base=x-s.raw
                lo=(-bound-base+c.modulus-1)//c.modulus
                hi=(bound-base)//c.modulus
                for k in range(lo,hi+1):
                    work+=1
                    if work>c.budget:return self.quarantine('PATH_BUDGET',work)
                    d=base+k*c.modulus
                    if bound-abs(d)>=2:
                        low=(d-bound+1)//2; high=(d+bound)//2
                        if c.reverse:low,high=-high,-low
                        if not (0<s.level<100 and -u<s.residual+360*low and s.residual+360*high<u):
                            unresolved=True;break
                    nxt.add(transition(s,x,d,c))
                    if len(nxt)>c.capacity:return self.quarantine('PATH_CAPACITY',work)
                if unresolved:break
            if unresolved:break
        if unresolved:
            if bound>self.exact_bound:return self.quarantine('PATH_UNRESOLVED',work)
            # BFS of all reachable unit-step states, pruning only when the
            # minimum circular distance exceeds remaining travel budget.
            distances={}
            def dist(a):
                if a not in distances:distances[a]=min(min((a-x)%c.modulus,(x-a)%c.modulus) for x in possible)
                return distances[a]
            seen={s for s in self.states if dist(s.raw)<=bound};front=set(seen)
            for length in range(1,bound+1):
                following=set()
                for s in sorted(front):
                    for delta in (-1,1):
                        work+=1
                        if work>c.budget:return self.quarantine('PATH_BUDGET',work)
                        a_raw=(s.raw+delta)%c.modulus
                        if dist(a_raw)>bound-length:continue
                        a=transition(s,a_raw,delta,c)
                        if a not in seen:following.add(a)
                        if len(seen)+len(following)>c.capacity:return self.quarantine('PATH_CAPACITY',work)
                if not following:break
                seen.update(following);front=following
            nxt={s for s in seen if s.raw in possible}
        if not nxt:return self.quarantine('INCONSISTENT',work)
        self.states=nxt;self.last=ms
        levels={s.level for s in nxt}
        if len(levels)!=1:return self.decision('AMBIGUOUS',work)
        level=next(iter(levels));changed=level!=self.target;self.target=level
        return self.decision('COMMIT' if changed else 'STABLE',work)

class TimedObserver:
    """25 ms fixed-window density updates using piecewise constant interval velocity.
    Exact rational displacement accumulation; no extrapolation or hidden-path inference.
    A returned score refers to the last completed window, not a calibrated probability
    of human intention. No fresh window -> None. Reject >100ms or inconsistent velocity.
    """
    def __init__(self,coherence=.7,window=25,speed=8,gap=100):
        if not math.isfinite(coherence) or not 0<=coherence<=1 or type(window) is not int or not 1<=window<=100 or type(speed) is not int or speed<=0 or type(gap) is not int or not 1<=gap<=100 or speed*gap>=2048:raise ValueError('observer config')
        self.c=coherence;self.window=window;self.speed=speed;self.gap=gap;self.reset()
    def reset(self):
        self.rho=initial();self.raw=None;self.t=None;self.prev=0.;self.used=0;self.acc=Fraction(0);self.windows=0;self.reason='RESET'
    def step(self,t,raw,valid=True,status=2):
        if not valid or type(t) is not int or t<0 or type(raw) is not int or not 0<=raw<4096 or status not in (1,2):
            self.reset();self.reason='INVALID';return None
        if self.raw is None or status==1:
            self.reset();self.raw=raw;self.t=t;self.reason='BASELINE';return None
        dt=t-self.t;d=(raw-self.raw+2048)%4096-2048
        if not 0<dt<=self.gap or d==-2048 or abs(d)>self.speed*dt:
            self.reset();self.reason='DISCONTINUITY';return None
        rate=Fraction(d,dt);remain=dt;p=None
        while remain:
            n=min(remain,self.window-self.used);self.acc+=rate*n;self.used+=n;remain-=n
            if self.used==self.window:
                # likelihood parameters in R2 are defined for a 25ms observation.
                x=float(self.acc*25/self.window)
                self.rho=update(self.rho,x,self.prev,self.c);self.prev=x
                p=[self.rho[i][i].real for i in range(4)]
                if not all(math.isfinite(v) and v>=-1e-10 for v in p) or abs(sum(p)-1)>1e-9:raise ArithmeticError('probability invariant')
                self.acc=Fraction(0);self.used=0;self.windows+=1
        self.raw=raw;self.t=t;self.reason='FRESH' if p is not None else 'WAIT_WINDOW'
        return p

class VirtualPolicy:
    """A hypothetical policy only. On fault or deadline switch to BASELINE_REFERENCE
    for the rest of this segment; no automatic trust reset or real output command.
    """
    def __init__(self,deadline=200,threshold=.8,score_gate=True):
        if type(deadline) is not int or deadline<=0 or not 0<=threshold<=1:raise ValueError('policy config')
        self.deadline=deadline;self.threshold=threshold;self.score_gate=bool(score_gate);self.reset()
    def reset(self):self.target=None;self.since=None;self.reference=False;self.last=None
    def step(self,t,baseline,path,q,*,fault=False):
        if type(t) is not int or t<0 or type(baseline) is not int or not 0<=baseline<=100:raise ValueError('policy input')
        if self.last is not None and t<=self.last:raise ValueError('policy time')
        self.last=t
        if self.target is None:self.target=baseline
        if fault:self.reference=True;self.since=None
        if self.reference:self.target=baseline;return self.target,'FAULT_REFERENCE' if fault else 'BASELINE_REFERENCE',0
        # A deadline takes priority over a new estimate. This is checked at input events,
        # not a wall-clock guarantee when the replay stops or has gaps.
        if self.since is not None and t-self.since>=self.deadline:
            waited=t-self.since;self.reference=True;self.since=None;self.target=baseline
            return self.target,'DEADLINE_REFERENCE',waited
        certified=path.status in ('BASELINE','STABLE','COMMIT') and path.candidates==(path.target,)
        if certified and path.target==self.target:
            self.since=None;return self.target,'NO_CHANGE',0
        # The hand-set score is an experimental gate, not a confidence guarantee.
        score_ok=q is not None and len(q)==4 and all(math.isfinite(v) and v>=-1e-10 for v in q) and abs(sum(q)-1)<1e-9 and max(q)>=self.threshold and max(range(4),key=q.__getitem__) in (1,2)
        if certified and path.status!='BASELINE' and (score_ok or not self.score_gate):
            self.target=path.target;self.since=None;return self.target,'RESEARCH_COMMIT',0
        if self.since is None:self.since=t
        return self.target,'HOLD',t-self.since

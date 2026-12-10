"""Offline brightness-state research. No device, motor, network or IO control."""
from dataclasses import dataclass
from typing import NamedTuple, Optional

class State(NamedTuple):
    raw: int
    level: int
    residual: int

@dataclass(frozen=True)
class Config:
    modulus: int = 4096
    error: int = 2                 # synthetic count bound, not measured sensor accuracy
    speed: int = 8                 # synthetic maximum counts per ms
    gap: int = 300
    capacity: int = 4096
    budget: int = 200000
    step: int = 1
    reverse: bool = False
    def __post_init__(self):
        if not (self.modulus >= 4 and 0 <= self.error < self.modulus//2 and self.speed > 0 and self.gap > 0 and self.capacity > 0 and self.budget > 0 and self.step in (1,10,25)):
            raise ValueError('invalid configuration')

@dataclass(frozen=True)
class Decision:
    status: str
    target: int
    candidates: tuple
    hypotheses: int
    work: int

# Integer arithmetic: count*360 / (degrees*modulus) is a detent count.
def transition(state, raw, delta, cfg):
    v,r = state.level,state.residual
    d = delta * (-1 if cfg.reverse else 1)
    if (v == 100 and d > 0) or (v == 0 and d < 0):
        return State(raw,v,0)
    u = (12 if cfg.step == 1 else 30)*cfg.modulus
    r += d*360
    clicks = (abs(r)//u)*(1 if r >= 0 else -1)
    r -= clicks*u
    if clicks > 0:
        v = min(100,(v//cfg.step + clicks)*cfg.step)
    elif clicks < 0:
        v = max(0,((v+cfg.step-1)//cfg.step + clicks)*cfg.step)
    if (v == 100 and r > 0) or (v == 0 and r < 0):
        r = 0
    return State(raw,v,r)

class Consensus:
    def __init__(self, target=50, cfg=Config()):
        if type(target) is not int or not 0 <= target <= 100: raise ValueError('target')
        self.cfg=cfg; self.target=target; self.states=set(); self.last=None; self.fault=None
    def rebase(self,target):
        if type(target) is not int or not 0 <= target <= 100: raise ValueError('target')
        self.target=target; self.states=set(); self.last=None; self.fault=None
    def decision(self,status,work=0):
        return Decision(status,self.target,tuple(sorted({s.level for s in self.states})),len(self.states),work)
    def quarantine(self,reason,work=0):
        self.states.clear(); self.fault=reason
        return self.decision(reason,work)
    def sample(self,raw,ms,valid=True):
        if self.fault: return self.decision('QUARANTINED')
        c=self.cfg
        if not valid or type(raw) is not int or not 0<=raw<c.modulus or type(ms) is not int or ms<0:
            return self.quarantine('INVALID')
        possible={(raw+e)%c.modulus for e in range(-c.error,c.error+1)}
        if self.last is None:
            if len(possible)>c.capacity: return self.quarantine('CAPACITY')
            self.states={State(x,self.target,0) for x in possible}; self.last=ms
            return self.decision('BASELINE')
        dt=ms-self.last
        if not 0<dt<=c.gap: return self.quarantine('TIME_GAP')
        bound=c.speed*dt; nxt=set(); work=0
        # Enumerate all feasible signed net displacements, including wraps. Never prune by likelihood.
        for s in sorted(self.states):
            for x in sorted(possible):
                base=x-s.raw
                lo=(-bound-base+c.modulus-1)//c.modulus
                hi=(bound-base)//c.modulus
                for k in range(lo,hi+1):
                    work+=1
                    if work>c.budget: return self.quarantine('BUDGET',work)
                    nxt.add(transition(s,x,base+k*c.modulus,c))
                    if len(nxt)>c.capacity: return self.quarantine('CAPACITY',work)
        if not nxt: return self.quarantine('INCONSISTENT',work)
        self.states=nxt; self.last=ms
        levels={s.level for s in nxt}
        if len(levels)!=1: return self.decision('AMBIGUOUS',work)
        level=next(iter(levels)); changed=level!=self.target; self.target=level
        return self.decision('COMMIT' if changed else 'STABLE',work)

class Message(NamedTuple):
    epoch: int
    seq: int
    target: int

class VirtualReceiver:
    """In-memory model; epoch transition is an explicitly atomic simulated operation."""
    def __init__(self): self.epoch=0; self.seq=0; self.level=50
    def bind(self,epoch,level):
        if type(epoch) is not int or epoch<=self.epoch or type(level) is not int or not 0<=level<=100: raise ValueError('bind')
        self.epoch=epoch; self.seq=0; self.level=level
    def receive(self,m):
        if m.epoch!=self.epoch or m.seq<=0 or type(m.target) is not int or not 0<=m.target<=100: return None
        if m.seq<self.seq or (m.seq==self.seq and m.target!=self.level): return None
        self.seq=m.seq; self.level=m.target
        return m

class VirtualSession:
    def __init__(self,model,receiver):
        self.model=model; self.receiver=receiver; self.epoch=0; self.seq=0; self.pending=None; self.confirmed=None
        self.rebase(model.target)
    def rebase(self,level):
        if type(level) is not int or not 0<=level<=100: raise ValueError('level')
        epoch=max(self.epoch,self.receiver.epoch)+1
        self.receiver.bind(epoch,level); self.model.rebase(level)
        self.epoch=epoch; self.seq=0; self.pending=None; self.confirmed=level
    def sample(self,raw,ms,valid=True):
        d=self.model.sample(raw,ms,valid)
        if d.status=='COMMIT':
            self.seq+=1; self.pending=Message(self.epoch,self.seq,d.target)
        return d
    def ack(self,m):
        if m is None or self.pending is None or m!=self.pending: return False
        self.confirmed=m.target; self.pending=None; return True

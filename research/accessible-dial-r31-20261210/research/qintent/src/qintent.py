"""Offline quantum-inspired observer: no control output, network or hardware API.
Classes are synthetic motion categories, not verified human intentions.
"""
import math, cmath
N=4

def initial(): return [[complex(i==j)/N for j in range(N)] for i in range(N)]
def mm(a,b): return [[sum(a[i][k]*b[k][j] for k in range(N)) for j in range(N)] for i in range(N)]
def adj(a): return [[a[j][i].conjugate() for j in range(N)] for i in range(N)]
def unitary(direction):
    u=[[complex(i==j) for j in range(N)] for i in range(N)]
    # Givens rotations; sign-dependent relative phase. Fixed experimental hypothesis.
    for i,j,theta,phi in ((0,1,.10,direction*.65),(1,2,.14,direction*.9),(1,3,.13,-direction*.8)):
        g=[[complex(a==b) for b in range(N)] for a in range(N)]
        c,s=math.cos(theta),math.sin(theta); p=cmath.exp(1j*phi)
        g[i][i]=g[j][j]=c; g[i][j]=-s*p; g[j][i]=s*p.conjugate()
        u=mm(g,u)
    return u
U={d:unitary(d) for d in (-1,0,1)}

def likelihood(delta,prev):
    a=abs(delta); rev=delta*prev<0 and a>=6 and abs(prev)>=6
    # Positive hand-set likelihoods; no training or real-user calibration.
    return [0.04+math.exp(-(a/5)**2), .04+math.exp(-((a-18)/18)**2),
            .04+math.exp(-((a-150)/90)**2), .04+(1.0 if rev else .02)*math.exp(-((a-50)/65)**2)]

def update(rho,delta,prev,coherence=.70):
    if not 0<=coherence<=1: raise ValueError('coherence')
    u=U[(delta>0)-(delta<0)]; x=mm(mm(u,rho),adj(u))
    # CPTP dephasing: c*rho+(1-c)*diag(rho); then conditional measurement.
    l=likelihood(delta,prev); x=[[x[i][j]*(1 if i==j else coherence)*math.sqrt(l[i]*l[j]) for j in range(N)] for i in range(N)]
    z=sum(x[i][i].real for i in range(N))
    if not math.isfinite(z) or z<=0: raise ArithmeticError('normalization')
    x=[[v/z for v in row] for row in x]
    if any(not math.isfinite(v.real) or not math.isfinite(v.imag) for row in x for v in row): raise ArithmeticError('nonfinite')
    return x

class Observer:
    def __init__(self,coherence=.70): self.c=coherence;self.reset()
    def reset(self): self.rho=initial();self.raw=None;self.t=None;self.prev=0
    def step(self,t,raw,valid,status):
        if not valid or not 0<=raw<4096 or status==0:
            self.reset();return None
        if self.raw is None or status!=2 or not 0<t-self.t<=100:
            self.reset();self.raw=raw;self.t=t;return None
        d=(raw-self.raw+2048)%4096-2048
        if d==-2048: self.reset();return None
        self.rho=update(self.rho,d,self.prev,self.c); self.raw=raw; self.t=t; self.prev=d
        p=[self.rho[i][i].real for i in range(N)]
        if min(p)<-1e-10 or abs(sum(p)-1)>1e-9: raise ArithmeticError('probability invariant')
        return p

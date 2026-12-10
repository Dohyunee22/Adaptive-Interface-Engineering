import csv, sys, hashlib, math
from pathlib import Path
from qintent import Observer, U, mm, adj, initial, update

def verify():
    for u in U.values():
        a=mm(u,adj(u)); assert max(abs(a[i][j]-(i==j)) for i in range(4) for j in range(4))<1e-12
    import random
    rng=random.Random(128); rho=initial(); prev=0
    # PSD via principal minors (all 15, using small determinant expansion).
    import itertools
    def det(a):
        if not a:return 1
        return sum((-1)**j*a[0][j]*det([r[:j]+r[j+1:] for r in a[1:]]) for j in range(len(a)))
    for k in range(2000):
        d=rng.randrange(-2047,2048);rho=update(rho,d,prev);prev=d
        assert abs(sum(rho[i][i] for i in range(4))-1)<1e-10
        assert max(abs(rho[i][j]-rho[j][i].conjugate()) for i in range(4) for j in range(4))<1e-10
        for n in range(1,5):
            for ids in itertools.combinations(range(4),n):
                v=det([[rho[i][j] for j in ids] for i in ids]);assert abs(v.imag)<1e-10 and v.real>=-1e-10
    print('PASS 3 unitary operators; 2000 density updates / trace, Hermiticity, 15 principal minors each')
    o=Observer(); assert o.step(0,4090,1,1) is None;assert o.step(25,4,1,2) is not None
    assert o.step(50,-1,0,0) is None; assert o.step(75,2,1,1) is None
    assert o.step(250,3,1,2) is None;assert o.step(250,4,1,2) is None
    assert o.step(275,2052,1,2) is None
    print('PASS wrap, invalid, rebaseline, gap, timestamp, half-turn ambiguity')

def run(path,out):
    before=hashlib.sha256(path.read_bytes()).hexdigest(); rows=list(csv.DictReader(path.open())); models=[Observer(.70),Observer(0)]
    correct=[0,0]; brier=[0.,0.]; conf=[0,0]; n=0; diff=0; faults=0
    for i,r in enumerate(rows):
        args=tuple(int(r[k]) for k in ('ms','raw','valid','status'))
        ps=[m.step(*args) for m in models]
        if ps[0] is not None and ps[1] is not None:
            n+=1; y=int(r['label']); pred=[max(range(4),key=p.__getitem__) for p in ps]; diff+=pred[0]!=pred[1]
            for j,p in enumerate(ps):
                correct[j]+=pred[j]==y; brier[j]+=sum((v-(k==y))**2 for k,v in enumerate(p));conf[j]+=max(p)>=.8
        # Separate observer fault test; injected exception cannot write baseline trace.
        if i%100==0:
            bad=Observer(-1); bad.step(0,100,1,1)
            try: bad.step(25,120,1,2)
            except ValueError: faults+=1
            else: raise AssertionError('fault not detected')
    assert hashlib.sha256(path.read_bytes()).hexdigest()==before
    assert n>0 and faults==60
    print(f'PASS immutable replay trace; {faults} simulated observer exceptions (offline)')
    with out.open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['model','classified','correct','accuracy','mean_brier','confidence_ge_0.8']);
        for j,name in enumerate(('coherent','dephased')):w.writerow([name,n,correct[j],correct[j]/n,brier[j]/n,conf[j]])
    print(out.read_text());print('different predictions:',diff,'of',n)
    print('No human intent accuracy, target-device performance or quantum advantage established.')
if __name__=='__main__': verify();run(Path(sys.argv[1]),Path(sys.argv[2]))

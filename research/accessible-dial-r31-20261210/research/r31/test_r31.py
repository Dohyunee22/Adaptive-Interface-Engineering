import itertools,math,random,unittest
from models import *
from qintent import adj,mm

class PathTests(unittest.TestCase):
    def test_hidden_reversal_counterexample(self):
        c=Config(error=0,speed=8);m=PathConsensus(100,c);m.sample(1000,0)
        d=m.sample(1000,40);self.assertEqual(d.status,'PATH_UNRESOLVED');self.assertEqual(d.candidates,())
        self.assertEqual(m.sample(1000,50).status,'QUARANTINED')
        n=Consensus(100,c);n.sample(1000,0);self.assertEqual(n.sample(1000,40).target,100)
        truth=State(1000,100,0)
        for k in [1]*150+[-1]*150:truth=transition(truth,(truth.raw+k)%4096,k,c)
        self.assertEqual(truth.level,99)
        m.rebase(100);self.assertEqual(m.sample(1000,100).status,'BASELINE')
    def test_small_exact_paths(self):
        # Independent unpruned enumeration of all ordered unit paths (incl. stay).
        checks=0
        for reverse in (False,True):
            for v in (0,50,100):
                for step in (1,10,25):
                    c=Config(modulus=12,error=1,speed=2,step=step,reverse=reverse)
                    for raw in range(12):
                        for z in range(12):
                            m=PathConsensus(v,c);m.sample(raw,0)
                            truth=set()
                            for a in m.states:
                                for moves in itertools.product((-1,0,1),repeat=4):
                                    s=a
                                    for x in moves:
                                        s=transition(s,(s.raw+x)%12,x,c) if x else s
                                    if min((s.raw-z)%12,(z-s.raw)%12)<=1:truth.add(s)
                            d=m.sample(z,2);self.assertEqual(m.states,truth)
                            if truth and len({s.level for s in truth})==1:self.assertEqual(d.target,next(iter(truth)).level)
                            checks+=1
        print('Exact path / independent ordered sequence checks:',checks)
    def test_certificate_random(self):
        rng=random.Random(311);checked=0;certified=0
        for _ in range(2000):
            c=Config(modulus=rng.choice((12,24,4096)),error=0,speed=1,step=rng.choice((1,10,25)),reverse=bool(rng.randrange(2)))
            m=PathConsensus(rng.choice((0,17,50,99,100)),c,exact_bound=0);raw=rng.randrange(c.modulus);m.sample(raw,0)
            # Build reachable predecessor with nonzero residual via true path.
            state=next(iter(m.states))
            for _ in range(rng.randrange(6)):
                x=rng.choice((-1,1));state=transition(state,(state.raw+x)%c.modulus,x,c)
            m.states={state};m.target=state.level
            bound=rng.randrange(1,7);end=(state.raw+rng.randint(-bound,bound))%c.modulus
            oracle=set()
            for moves in itertools.product((-1,0,1),repeat=bound):
                s=state
                for x in moves:
                    if x:s=transition(s,(s.raw+x)%c.modulus,x,c)
                if s.raw==end:oracle.add(s)
            d=m.sample(end,bound);checked+=1
            if not m.fault:self.assertEqual(m.states,oracle);certified+=1
            else:self.assertFalse(d.candidates)
        self.assertGreater(certified,0);print('Certificate stress / certified:',checked,certified)
    def test_short_reversal_exact(self):
        # Fine 12-degree unit is 2 counts at N=60; path +2,-2 at top
        # yields 99, whereas staying yields 100. Both must be retained.
        c=Config(modulus=60,error=0,speed=1);m=PathConsensus(100,c);m.sample(0,0)
        d=m.sample(0,4);self.assertEqual(d.status,'AMBIGUOUS');self.assertIn(99,d.candidates);self.assertIn(100,d.candidates)
    def test_budget_capacity_recovery(self):
        for c,reason in [(Config(error=0,budget=1),'PATH_BUDGET'),(Config(error=0,capacity=2),'PATH_CAPACITY')]:
            m=PathConsensus(100,c);m.sample(1000,0);self.assertEqual(m.sample(1000,25).status,reason);self.assertFalse(m.states)
            m.rebase(50);self.assertEqual(m.sample(1000,50).status,'BASELINE')
    def test_invalid_gap(self):
        for raw,t,valid,reason in [(-1,25,True,'INVALID'),(0,0,True,'TIME_GAP'),(0,301,True,'TIME_GAP'),(0,25,False,'INVALID')]:
            m=PathConsensus();m.sample(0,0);self.assertEqual(m.sample(raw,t,valid).status,reason);self.assertFalse(m.states)

class TimeTests(unittest.TestCase):
    def test_cadence_invariance(self):
        # 1/2/5 counts per ms, positive/negative, wrapped coordinates,
        # common end time and same piecewise-constant trajectory.
        for speed in (-5,-2,-1,0,1,2,5):
            for coherence in (0,.7,1):
                results=[]
                for dt in (5,10,20,25,50,100):
                    o=TimedObserver(coherence);o.step(0,4090,True,1)
                    for t in range(dt,1000+dt,dt):p=o.step(t,(4090+speed*t)%4096)
                    self.assertEqual(o.windows,40);results.append((p,o.rho))
                for p,rho in results[1:]:
                    self.assertLess(max(abs(a-b) for a,b in zip(p,results[0][0])),1e-12)
                    self.assertLess(max(abs(rho[i][j]-results[0][1][i][j]) for i in range(4) for j in range(4)),1e-12)
        print('Cadence comparisons: 21 speed/coherence combinations x 6 periods')
    def test_piecewise_aligned_reversal(self):
        def raw(t):return (4070+(2*t if t<=500 else 1000-2*(t-500)))%4096
        rhos=[]
        for dt in (10,25,50,100):
            o=TimedObserver();o.step(0,raw(0),True,1)
            for t in range(dt,1001,dt):o.step(t,raw(t))
            rhos.append(o.rho)
        for x in rhos[1:]:self.assertEqual(x,rhos[0])
    def test_window_and_gaps(self):
        o=TimedObserver();self.assertIsNone(o.step(0,100,True,1));self.assertIsNone(o.step(10,110));self.assertIsNone(o.step(20,120));self.assertIsNotNone(o.step(25,125));self.assertEqual(o.windows,1)
        for t,raw in [(25,125),(200,125),(225,2500),(250,125)]:
            # Each fault starts from an independent valid anchor.
            o.reset();o.step(25,125,True,1);self.assertIsNone(o.step(t,raw));self.assertEqual(o.reason,'DISCONTINUITY')
            self.assertIsNone(o.step(t+25,300,True,1));self.assertIsNotNone(o.step(t+50,350))
    def test_malformed_inputs(self):
        for t,raw,valid,status in [(1,-1,True,2),(1,4096,True,2),(1,2.5,True,2),(-1,2,True,2),(1,2,False,2),(1,2,True,0)]:
            o=TimedObserver();o.step(0,0,True,1);self.assertIsNone(o.step(t,raw,valid,status));self.assertEqual(o.reason,'INVALID')
        for c in (-1,2,float('nan'),float('inf')):
            with self.assertRaises(ValueError):TimedObserver(c)
    def test_density_after_irregular_time(self):
        rng=random.Random(315);o=TimedObserver();t=0;raw=0;o.step(t,raw,True,1)
        # Independent eigenvalue check if numpy is available; all principal minors otherwise.
        def det(a):
            if not a:return 1
            return sum((-1)**j*a[0][j]*det([r[:j]+r[j+1:] for r in a[1:]]) for j in range(len(a)))
        for _ in range(1000):
            dt=rng.randint(5,100);t+=dt;raw=(raw+rng.randint(-dt*8,dt*8))%4096;o.step(t,raw)
            rho=o.rho;self.assertLess(abs(sum(rho[i][i] for i in range(4))-1),1e-10)
            self.assertLess(max(abs(rho[i][j]-rho[j][i].conjugate()) for i in range(4) for j in range(4)),1e-10)
            for n in range(1,5):
                for ix in itertools.combinations(range(4),n):
                    x=det([[rho[i][j] for j in ix] for i in ix]);self.assertGreaterEqual(x.real,-1e-10);self.assertLess(abs(x.imag),1e-10)
        print('Timed observer: 1000 irregular samples / 15000 principal minors')

class PolicyTests(unittest.TestCase):
    @staticmethod
    def d(status,target,candidates):return Decision(status,target,candidates,len(candidates),0)
    def test_commit_requires_certificate(self):
        p=VirtualPolicy();good=[.01,.97,.01,.01];p.step(0,50,self.d('BASELINE',50,(50,)),None)
        self.assertEqual(p.step(25,51,self.d('AMBIGUOUS',50,(50,51)),good)[1],'HOLD')
        self.assertEqual(p.step(50,51,self.d('COMMIT',51,(51,)),good)[:2],(51,'RESEARCH_COMMIT'))
    def test_deadline_priority_and_latch(self):
        p=VirtualPolicy();bad=self.d('PATH_UNRESOLVED',50,());good=self.d('COMMIT',51,(51,))
        self.assertEqual(p.step(0,50,bad,None)[1],'HOLD')
        self.assertEqual(p.step(199,52,bad,None),(50,'HOLD',199))
        self.assertEqual(p.step(200,52,good,[0,1,0,0]),(52,'DEADLINE_REFERENCE',200))
        self.assertEqual(p.step(201,53,good,[0,1,0,0])[:2],(53,'BASELINE_REFERENCE'))
        p.reset();self.assertEqual(p.step(300,50,self.d('BASELINE',50,(50,)),None)[1],'NO_CHANGE')
    def test_fault_and_uncalibrated_score(self):
        p=VirtualPolicy();d=self.d('COMMIT',51,(51,));p.step(0,50,self.d('BASELINE',50,(50,)),None)
        for t,q in [(25,[float('nan'),1,0,0]),(50,[0,.7,.3,0]),(75,[0,1,1,0]),(100,None)]:self.assertEqual(p.step(t,51,d,q)[1],'HOLD')
        self.assertEqual(p.step(110,55,d,[0,1,0,0],fault=True)[:2],(55,'FAULT_REFERENCE'))
        self.assertEqual(p.step(120,56,d,[0,1,0,0])[:2],(56,'BASELINE_REFERENCE'))
    def test_advisory_only_policy(self):
        p=VirtualPolicy(score_gate=False);p.step(0,50,self.d('BASELINE',50,(50,)),None)
        self.assertEqual(p.step(25,51,self.d('COMMIT',51,(51,)),None)[:2],(51,'RESEARCH_COMMIT'))
    def test_timestamp_rejected(self):
        p=VirtualPolicy();d=self.d('BASELINE',50,(50,));p.step(0,50,d,None)
        with self.assertRaises(ValueError):p.step(0,50,d,None)

if __name__=='__main__':unittest.main(verbosity=2)

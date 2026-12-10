import itertools, random, unittest
from src.consensus import *

class Tests(unittest.TestCase):
    def test_wrap(self):
        m=Consensus(50,Config(error=0));m.sample(4090,0); self.assertEqual(m.sample(135,20).target,51)
    def test_boundary_reverse(self):
        for v,d in [(100,1),(0,-1)]:
            for step in (1,10,25):
                for reverse in (False,True):
                    m=Consensus(v,Config(step=step,error=0,reverse=reverse)); s=d*(-1 if reverse else 1)
                    m.sample(1000,0);m.sample(1000+s*120,20)
                    self.assertEqual(m.sample(1000+s*120,40).target,v)
                    n=140 if step==1 else 350
                    self.assertEqual(m.sample(1000+s*120-s*n,90).target,v-d*step)
    def test_ambiguous_resolves(self):
        m=Consensus(50);m.sample(1000,0)
        self.assertEqual(m.sample(1137,20).status,'AMBIGUOUS');self.assertEqual(m.target,50)
        self.assertEqual(m.sample(1142,40).target,51)
    def test_alias(self):
        m=Consensus(50,Config(error=0,speed=10));m.sample(0,0)
        d=m.sample(2048,250);self.assertEqual(d.status,'AMBIGUOUS');self.assertEqual(d.candidates,(35,65));self.assertEqual(d.target,50)
    def test_gap_recovery(self):
        m=Consensus();m.sample(100,0);self.assertEqual(m.sample(200,301).status,'TIME_GAP');self.assertEqual(m.sample(500,320).status,'QUARANTINED');m.rebase(55);self.assertEqual(m.sample(500,340).status,'BASELINE')
    def test_invalid(self):
        for raw,t,ok in [(-1,20,True),(4096,20,True),(0,20,False),(0,-1,True),(0,0,True)]:
            m=Consensus();m.sample(0,0);self.assertIn(m.sample(raw,t,ok).status,('INVALID','TIME_GAP'))
    def test_inconsistent(self):
        m=Consensus();m.sample(0,0);self.assertEqual(m.sample(1000,1).status,'INCONSISTENT')
    def test_budget_capacity(self):
        m=Consensus(cfg=Config(capacity=2));self.assertEqual(m.sample(0,0).status,'CAPACITY')
        m=Consensus(cfg=Config(budget=1));m.sample(0,0);self.assertEqual(m.sample(1,20).status,'BUDGET')
        m=Consensus(cfg=Config(capacity=5));m.sample(0,0);self.assertEqual(m.sample(1,20).status,'CAPACITY')
    def test_ack(self):
        m=Consensus(50,Config(error=0));r=VirtualReceiver();s=VirtualSession(m,r)
        s.sample(0,0);s.sample(150,20);a=s.pending;s.sample(300,40);b=s.pending
        self.assertEqual(b.target,52);self.assertFalse(s.ack(r.receive(a)));self.assertTrue(s.ack(r.receive(b)));self.assertEqual(s.confirmed,52)
        self.assertIsNone(r.receive(a));self.assertFalse(s.ack(b));self.assertEqual(r.level,52)
        s.rebase(70);self.assertIsNone(r.receive(b));self.assertFalse(s.ack(b));self.assertEqual(s.confirmed,70)
    def test_ack_permutations(self):
        for order in itertools.permutations(range(3)):
            m=Consensus(50,Config(error=0));r=VirtualReceiver();s=VirtualSession(m,r);s.sample(0,0);msgs=[]
            for k in range(1,4): s.sample(k*150,k*20);msgs.append(s.pending)
            for k in order: s.ack(r.receive(msgs[k]));s.ack(r.receive(msgs[k]))
            self.assertEqual((r.level,s.confirmed,s.pending),(53,53,None))
    def test_exhaustive_small(self):
        # Independent displacement enumeration rather than modular k formula.
        c=Config(modulus=12,error=1,speed=2,gap=3,capacity=4096)
        checks=0
        for seq in itertools.product(range(12),repeat=3):
            m=Consensus(50,c); paths=set()
            for i,z in enumerate(seq):
                d=m.sample(z,i)
                if i==0: paths={State(x,50,0) for x in range(12) if min((x-z)%12,(z-x)%12)<=1}
                else:
                    paths={transition(s,(s.raw+j)%12,j,c) for s in paths for j in range(-2,3) if min((s.raw+j-z)%12,(z-s.raw-j)%12)<=1}
                self.assertEqual(m.states,paths)
                if paths and len({s.level for s in paths})==1:self.assertEqual(d.target,next(iter(paths)).level)
                checks+=1
        print('Exhaustive small-model sample checks:',checks)
    def test_random_truth_inclusion(self):
        rng=random.Random(20261210);count=0
        for step in (1,10,25):
            for reverse in (False,True):
                c=Config(step=step,reverse=reverse)
                for _ in range(20):
                    v=rng.randrange(101);raw=rng.randrange(4096);truth=State(raw,v,0);m=Consensus(v,c);m.sample((raw+rng.randint(-2,2))%4096,0)
                    for i in range(1,101):
                        delta=rng.randint(-160,160);raw=(raw+delta)%4096;truth=transition(truth,raw,delta,c);d=m.sample((raw+rng.randint(-2,2))%4096,i*20)
                        self.assertIn(truth,m.states)
                        if d.status in ('COMMIT','STABLE'):self.assertEqual(d.target,truth.level)
                        count+=1
        print('Seeded truth-inclusion checks:',count)

if __name__=='__main__': unittest.main(verbosity=2)

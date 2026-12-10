"""Negative checks: deliberately malformed copies must not pass the analyzer."""
import csv,sys,tempfile
from pathlib import Path
from analyze import evaluate

def main():
    with Path(sys.argv[1]).open(newline='') as f:
        rows=list(csv.reader(f));header=rows[0];data=rows[1:];ei=header.index('event');ti=header.index('ms')
    cases={}
    bad=[r.copy() for r in data];bad[1][ei]='GAP';cases['wrong_phase']=bad
    bad=[r.copy() for r in data];bad[1][ti]=bad[0][ti];cases['duplicate_timestamp']=bad
    bad=[r.copy() for r in data];bad[1][header.index('editing')]='0';cases['missing_active_context']=bad
    cases['truncated_phase']=data[:2]
    with tempfile.TemporaryDirectory() as tmp:
        for label,bad in cases.items():
            p=Path(tmp)/(label+'.csv')
            with p.open('w',newline='') as f:csv.writer(f).writerows([header]+bad)
            try:evaluate(p)
            except AssertionError:print('PASS rejects',label)
            else:raise AssertionError('accepted malformed trace: '+label)
if __name__=='__main__':main()

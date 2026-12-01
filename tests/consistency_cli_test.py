from pathlib import Path
import subprocess
import sys
import tempfile
exe,root=sys.argv[1],Path(sys.argv[2])
conf=str(root/'D0000.conf')
r=subprocess.run([exe,'--certify',conf],text=True,capture_output=True,timeout=30)
assert r.returncode==0 and r.stdout.startswith('L4C_CONSISTENCY_V1\n'),r
assert 'closure=complete' in r.stderr
original=r.stdout
limited=subprocess.run([exe,'--certify',conf,'--pairing-budget','0'],text=True,capture_output=True,timeout=30)
assert limited.returncode==3 and 'closure=budget_limit' in limited.stderr and 'pairings=0' in limited.stderr,limited
node_limited=subprocess.run([exe,'--certify',conf,'--node-budget','0','--pairing-budget','1000000'],
                            text=True,capture_output=True,timeout=30)
assert node_limited.returncode==2 and 'unknown=31' in node_limited.stderr and 'nodes=0' in node_limited.stderr,node_limited
for budget in ('-1','1x','18446744073709551616'):
    invalid=subprocess.run([exe,conf,'--pairing-budget',budget],text=True,capture_output=True,timeout=30)
    assert invalid.returncode==1 and 'invalid pairing budget' in invalid.stderr,invalid
for budget, code, rounds in ((169,3,4),(170,0,5)):
    boundary=subprocess.run([exe,conf,'--pairing-budget',str(budget)],text=True,capture_output=True,timeout=30)
    assert boundary.returncode==code and f'rounds={rounds}' in boundary.stdout,boundary
    assert f'pairings={budget}' in boundary.stdout,boundary
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp)/'proof.txt'
    def verify(text):
        p.write_text(text)
        return subprocess.run([exe,'--verify',conf,str(p)],text=True,capture_output=True,timeout=30)
    good=verify(original)
    assert good.returncode==0 and 'coverage=complete states=31 covered=31' in good.stdout,good
    limited_replay=verify(limited.stdout)
    assert limited_replay.returncode==2 and 'coverage=partial states=31 covered=16' in limited_replay.stdout,limited_replay
    no_seeds=verify(node_limited.stdout)
    assert no_seeds.returncode==2 and 'coverage=partial states=31 covered=0' in no_seeds.stdout,no_seeds
    partial=verify('L4C_CONSISTENCY_V1\n6 10 31\n'+'-1\n'*31)
    assert partial.returncode==2 and 'coverage=partial' in partial.stdout and 'covered=0' in partial.stdout
    rows=original.splitlines()
    bad_link=rows.copy()
    for i,line in enumerate(rows[2:]):
        tokens=line.split()
        if int(tokens[0])>0:
            tokens[3]=str(i) # Self-link: syntactically valid, semantically cyclic.
            bad_link[i+2]=' '.join(tokens)
            break
    for text in [original+'extra\n', '\n'.join(rows[:-1])+'\n',
                 original.replace('6 10 31','6 10 999999',1),
                 '\n'.join(bad_link)+'\n',
                 'L4C_CONSISTENCY_V1\n6 10 31\n1 1 999999999\n']:
        bad=verify(text)
        assert bad.returncode==1 and not bad.stdout,(text,bad)
print('Separate-process certificate replay, partial coverage and corruption rejection verified')

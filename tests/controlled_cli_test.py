from pathlib import Path
import subprocess
import sys
exe,root=sys.argv[1],Path(sys.argv[2])
args=[exe,str(root/'D0000.conf'),str(root/'D0000.closure')]
edges=[]
for i in range(5):
    u,v=1+i,6+i
    edges.extend([(0,u),(11,v),(u,1+(i+1)%5),(v,6+(i+1)%5),(u,v),(u,6+(i+4)%5)])
graph='12 30\n'+''.join(f'{u} {v}\n' for u,v in edges)
def run(extra, data=graph):
    return subprocess.run([*args,*extra],input=data,text=True,capture_output=True,timeout=30)
for budget in ('0','1'):
    r=run(['--node-budget',budget,'--max-layers','0'])
    assert r.returncode==2 and not r.stdout and 'status=node_limit verified=false' in r.stderr,r
    assert f'baseline_search_nodes={budget}' in r.stderr
r=run(['--max-layers','0','--node-budget','1000000'])
assert r.returncode==0,r.stderr
pairs=[list(map(int,line.split())) for line in r.stdout.splitlines()]
assert [p[0] for p in pairs]==list(range(12))
colors=[p[1] for p in pairs]
assert all(0<=c<4 for c in colors) and all(colors[u]!=colors[v] for u,v in edges)
assert run(['--node-budget','0'],(root/'three_disks.txt').read_text()).returncode==0
for extra in [ ['--node-budget','-1'],['--node-budget','18446744073709551616'],
               ['--node-budget','0','--node-budget','1'],['--max-layers','0','--max-layers','1'],['--node-budget'] ]:
    r=run(extra);assert r.returncode==1 and not r.stdout,r
print('CLI node limits, success outputs and invalid options verified')

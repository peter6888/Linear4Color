"""Check original graph outputs, explicit stop states and failure without output."""
from pathlib import Path
import subprocess
import sys
import tempfile
exe, root = sys.argv[1], Path(sys.argv[2])
args = [exe, str(root/'D0000.conf'), str(root/'D0000.closure')]
def run(graph, extra=(), command=None):
    return subprocess.run(command or [*args, *extra], input=graph, text=True, capture_output=True, timeout=30)
def check(graph, layers, smallest, stop, extra=()):
    r = run(graph, extra)
    assert r.returncode == 0, r.stderr
    data = list(map(int, graph.split())); n = data[0]
    pairs = [list(map(int, line.split())) for line in r.stdout.splitlines()]
    assert [p[0] for p in pairs] == list(range(n))
    colors = [p[1] for p in pairs]
    assert all(0 <= c < 4 for c in colors)
    assert all(colors[u] != colors[v] for u,v in zip(data[2::2], data[3::2]))
    assert f'verified=true layers={layers} original={n} smallest={smallest} stop={stop} fallback=baseline' in r.stderr
for name, n, layers in [('three_disks.txt',30,3),('connected_disks.txt',20,2)]:
    graph = (root/name).read_text()
    check(graph,layers,n-4*layers,'no_match')
    check(graph,1,n-4,'layer_limit',('--max-layers','1'))
    check(graph,0,n,'layer_limit',('--max-layers','0'))
k4 = (root/'k4.txt').read_text();check(k4,0,4,'no_match')
for extra in [('--max-layers','-1'),('--max-layers','18446744073709551616'),('--bad','1')]:
    r = run(k4,extra);assert r.returncode == 1 and not r.stdout
for graph in ['4 1\n0\n', k4+'extra\n','2 1\n0 2\n','2 2\n0 1\n1 0\n']:
    r = run(graph);assert r.returncode == 1 and not r.stdout
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)/'partial.closure'
    p.write_text('L4C_CLOSURE_V1\n6 10 31\n'+'-1\n'*31)
    r = run(k4,command=[exe,str(root/'D0000.conf'),str(p)])
    assert r.returncode == 1 and not r.stdout
print('Automatic CLI outputs, limits and failures verified')

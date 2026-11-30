"""Check CLI output against original edges and reject stale/deleted plan IDs."""
from pathlib import Path
import subprocess
import sys
import tempfile
exe, root = sys.argv[1], Path(sys.argv[2])
graph = (root / 'three_disks.txt').read_text()
args = [exe, str(root / 'D0000.conf'), str(root / 'D0000.closure')]
def run(plan):
    return subprocess.run([*args, str(plan)], input=graph, text=True, capture_output=True, timeout=30)
r = run(root / 'three_disks.plan')
assert r.returncode == 0, r.stderr
pairs = [list(map(int, line.split())) for line in r.stdout.splitlines()]
assert [p[0] for p in pairs] == list(range(30))
colors = [p[1] for p in pairs]
assert all(0 <= c < 4 for c in colors)
data = list(map(int, graph.split()))
assert all(colors[u] != colors[v] for u, v in zip(data[2::2], data[3::2]))
assert 'verified=true layers=3 original=30 smallest=18' in r.stderr
with tempfile.TemporaryDirectory() as tmp:
    plan = Path(tmp) / 'bad.plan'
    for text in ('-1\n', '1\n0 1\n', '0\ntrailing\n',
                 '2\n' + '0 1 2 3 4 5 6 7 8 9\n' * 2):
        plan.write_text(text)
        r = run(plan)
        assert r.returncode == 1 and not r.stdout, (text, r)
print('CLI recovery and plan rejection verified')
connected_graph = (root / 'connected_disks.txt').read_text()
r = subprocess.run([*args, str(root / 'connected_disks.plan')], input=connected_graph,
                   text=True, capture_output=True, timeout=30)
assert r.returncode == 0, r.stderr
pairs = [list(map(int, line.split())) for line in r.stdout.splitlines()]
assert [p[0] for p in pairs] == list(range(20))
colors = [p[1] for p in pairs]
assert all(0 <= c < 4 for c in colors)
data = list(map(int, connected_graph.split()))
assert all(colors[u] != colors[v] for u, v in zip(data[2::2], data[3::2]))
assert 'verified=true layers=2 original=20 smallest=12' in r.stderr
print('Connected two-layer CLI recovery verified')

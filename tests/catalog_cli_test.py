from pathlib import Path
import subprocess
import sys
import tempfile
exe,root=str(Path(sys.argv[1]).resolve()),Path(sys.argv[2]).resolve()
graph=(root/'mixed_disks.txt').read_text()
def run(path,cwd):
    return subprocess.run([exe,'--catalog',str(path)],input=graph,text=True,capture_output=True,cwd=cwd,timeout=30)
with tempfile.TemporaryDirectory() as tmp:
    r=run(root/'demo.catalog',tmp)
    assert r.returncode==0,r.stderr
    pairs=[list(map(int,line.split())) for line in r.stdout.splitlines()]
    assert [p[0] for p in pairs]==list(range(14))
    colors=[p[1] for p in pairs];assert all(0<=c<4 for c in colors)
    data=list(map(int,graph.split()))
    assert all(colors[u]!=colors[v] for u,v in zip(data[2::2],data[3::2]))
    assert 'candidates=2 selected=0,1,' in r.stderr and 'smallest=9' in r.stderr
    manifest=Path(tmp)/'test.catalog'
    for text in ['BAD 0','L4C_CATALOG_V1 -1','L4C_CATALOG_V1 10001',
                 'L4C_CATALOG_V1 1\n"missing" "missing"',
                 'L4C_CATALOG_V1 1\n"truncated"','L4C_CATALOG_V1 0\nextra']:
        manifest.write_text(text);r=run(manifest,tmp)
        assert r.returncode==1 and not r.stdout,(text,r)
    # Paths with spaces are supported and anchored to the manifest.
    conf=Path(tmp)/'a config.conf';conf.write_text((root/'triangle.conf').read_text())
    proof=Path(tmp)/'a proof.closure';proof.write_text((root/'triangle.closure').read_text())
    manifest.write_text('L4C_CATALOG_V1 1\n"a config.conf" "a proof.closure"\n')
    assert run(manifest,root).returncode==0
    proof.write_text('L4C_CLOSURE_V1\n3 4 1\n-1\n')
    r=run(manifest,tmp);assert r.returncode==1 and not r.stdout
    manifest.write_text('L4C_CATALOG_V1 0\n')
    r=run(manifest,tmp);assert r.returncode==0 and 'layers=0' in r.stderr
print('Catalog CLI paths, scheduling and invalid inputs verified')

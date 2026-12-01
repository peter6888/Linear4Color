"""Compare canonical boundary sets with separately compiled upstream code.

Use a pinned checkout to build the upstream probe; this runner does not download,
modify or claim a mathematical validation of that checker.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def rows(text):
    result={}
    for line in text.splitlines():
        state,base,final=line.split()
        if state in result or base not in ('0','1') or final not in ('0','1'):
            raise ValueError('invalid or duplicate probe row')
        result[state]=(int(base),int(final))
    if not result:
        raise ValueError('empty probe output')
    return result

def compare(conf, local, upstream, timeout=30, pairing_budget=None, node_budget=None):
    with tempfile.TemporaryDirectory() as tmp:
        dual=Path(tmp)/'input.dconf'
        local_command=[str(local),str(conf),str(dual)]
        if pairing_budget is not None:
            local_command.extend(['--pairing-budget',str(pairing_budget)])
        if node_budget is not None:
            local_command.extend(['--node-budget',str(node_budget)])
        first=subprocess.run(local_command,capture_output=True,text=True,check=True,timeout=timeout)
        second=subprocess.run([str(upstream),str(dual)],cwd=tmp,capture_output=True,text=True,check=True,timeout=timeout)
        left,right=rows(first.stdout),rows(second.stdout)
        report={'configuration':conf.name,'configuration_sha256':digest(conf),
                'local_probe_sha256':digest(local),'upstream_probe_sha256':digest(upstream),
                'dual_sha256':digest(dual),'dual_header':dual.read_text().splitlines()[0],
                'local_states':len(left),'upstream_states':len(right),
                'missing_upstream':sorted(left.keys()-right.keys()),'missing_local':sorted(right.keys()-left.keys()),
                'different_rows':{k:[left[k],right[k]] for k in sorted(left.keys()&right.keys()) if left[k]!=right[k]},
                'base_count':sum(v[0] for v in left.values()),'final_count':sum(v[1] for v in left.values()),
                'rows':{k:list(left[k]) for k in sorted(left)}}
        report['equal']=left==right
    return report

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('configuration',type=Path)
    p.add_argument('--local-probe',required=True,type=Path)
    p.add_argument('--upstream-probe',required=True,type=Path)
    p.add_argument('--output',required=True,type=Path)
    a=p.parse_args()
    conf,local,upstream=(x.resolve() for x in (a.configuration,a.local_probe,a.upstream_probe))
    report=compare(conf,local,upstream)
    a.output.parent.mkdir(parents=True,exist_ok=True)
    a.output.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n')
    print(f"states={report['local_states']} base={report['base_count']} final={report['final_count']} equal={report['equal']}")
    return 0 if report['equal'] else 2
if __name__=='__main__':
    raise SystemExit(main())

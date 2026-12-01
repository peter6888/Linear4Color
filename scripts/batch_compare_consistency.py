"""Bounded, opt-in cross-check batch. External checker results are not proofs."""
import argparse
from collections import Counter
import json
from pathlib import Path
import subprocess
import time
from compare_consistency import compare, digest

MAX_PROBE_RING = 14

def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('directory',type=Path)
    p.add_argument('--local-probe',type=Path,required=True)
    p.add_argument('--upstream-probe',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--limit',type=int,default=4)
    p.add_argument('--offset',type=int,default=0)
    p.add_argument('--timeout',type=float,default=30)
    p.add_argument('--min-ring',type=int,default=4)
    p.add_argument('--max-ring',type=int,default=8)
    p.add_argument('--pairing-budget',type=int,help='override the local probe matching evaluation limit')
    p.add_argument('--node-budget',type=int,help='override the local probe extension-node limit')
    a=p.parse_args(argv)
    if a.limit<1 or a.offset<0 or not 0<a.timeout<3600:p.error('invalid limits')
    if not 4<=a.min_ring<=a.max_ring<=MAX_PROBE_RING:
        p.error(f'ring window must be within 4..{MAX_PROBE_RING}')
    if any(budget is not None and not 0<=budget<2**64 for budget in (a.pairing_budget,a.node_budget)):
        p.error('budgets must fit an unsigned 64-bit integer')
    directory,local,upstream=(x.resolve() for x in (a.directory,a.local_probe,a.upstream_probe))
    files=sorted(directory.glob('*.conf'));matched=[];invalid=[];unsupported=outside_ring_window=0
    for f in files:
        try:
            n,r=map(int,f.read_text().split()[:2])
            if not 3<=r<n<=10000:raise ValueError('header')
        except (ValueError,UnicodeError):invalid.append(f.name);continue
        if not 4<=r<=MAX_PROBE_RING or n>64:unsupported+=1
        elif a.min_ring<=r<=a.max_ring:matched.append(f)
        else:outside_ring_window+=1
    selected=matched[a.offset:a.offset+a.limit]
    if not selected:p.error('selection is empty')
    a.output.mkdir(parents=True,exist_ok=True)
    manifest=a.output/'batch.json'
    if manifest.exists():p.error('batch.json exists; use a fresh output directory')
    revision=subprocess.run(['git','-C',str(directory),'rev-parse','HEAD'],capture_output=True,text=True)
    report={'corpus_revision':revision.stdout.strip() if revision.returncode==0 else None,
            'runner_sha256':digest(Path(__file__)),
            'comparison_sha256':digest(Path(__file__).with_name('compare_consistency.py')),
            'scope':f'ring{a.min_ring}_{a.max_ring}_filename_window','discovered':len(files),'eligible':len(matched),
            'unsupported':unsupported,'outside_ring_window':outside_ring_window,'invalid_headers':invalid,'offset':a.offset,
            'selected':len(selected),'selected_files':[f.name for f in selected],
            'timeout_per_subprocess':a.timeout,'local_probe_sha256':digest(local),
            'upstream_probe_sha256':digest(upstream),'rows':[]}
    if a.pairing_budget is not None:
        report['pairing_budget']=a.pairing_budget
    if a.node_budget is not None:
        report['node_budget']=a.node_budget
    started=time.monotonic()
    def checkpoint():
        report['counts']=dict(Counter(r['status'] for r in report['rows']))
        report['elapsed_seconds']=round(time.monotonic()-started,6)
        tmp=manifest.with_suffix('.tmp');tmp.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n');tmp.replace(manifest)
    checkpoint()
    for f in selected:
        row={'file':f.name,'configuration_sha256':digest(f)}
        try:
            detail=compare(f,local,upstream,a.timeout,a.pairing_budget,a.node_budget)
            row.update(status='equal' if detail['equal'] else 'different',states=detail['local_states'],base=detail['base_count'],final=detail['final_count'])
            (a.output/(f.name+'.json')).write_text(json.dumps(detail,indent=2,sort_keys=True)+'\n')
        except subprocess.TimeoutExpired:row['status']='timeout'
        except subprocess.CalledProcessError as e:
            status='probe_error'
            if isinstance(e.cmd,list) and e.cmd[:1]==[str(local)]:
                status={2:'unknown',3:'resource_limit'}.get(e.returncode,status)
            row.update(status=status,returncode=e.returncode,diagnostic=e.stderr[-2000:])
        except (ValueError,OSError) as e:row.update(status='invalid_output',diagnostic=str(e))
        report['rows'].append(row);checkpoint();print(f"{f.name} status={row['status']}",flush=True)
    return 0 if report['counts']=={'equal':len(selected)} else 2
if __name__=='__main__':raise SystemExit(main())

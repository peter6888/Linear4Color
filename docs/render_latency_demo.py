"""Render the measured CLI medians, not a predicted general speedup."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
r=json.loads((root/'docs/results/closure_latency_benchmark.json').read_text())
a,b=r['results']['baseline'],r['results']['current']
maximum=max(a['generation_median_seconds'],a['verification_median_seconds'])
s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 430" role="img" aria-labelledby="title desc">',
'<title id="title">D0017 CLI latency before and after</title>',
'<desc id="desc">Three alternating-order trials per executable. Generated proof bytes are identical. Generation includes self-check and output; verification includes parsing and every proof obligation. Single-machine timings, not a general guarantee.</desc>',
'<rect width="1000" height="430" rx="16" fill="#f6f8fc"/>']
def text(x,y,t,size=16,color='#334155'):
 s.append(f'<text x="{x}" y="{y}" font-family="Arial, sans-serif" font-size="{size}" fill="{color}">{t}</text>')
text(30,38,'D0017: same complete proof, shorter CLI checks',24,'#16243b')
for top,phase,label in [(78,'generation','Generation, including internal self-check'),(218,'verification','Standalone verification, including proof reading')]:
 old,new=a[phase+'_median_seconds'],b[phase+'_median_seconds']
 text(30,top,label,17,'#16243b')
 for y,name,value,color in [(top+17,'c40f07e',old,'#2563eb'),(top+57,'Current',new,'#15803d')]:
  text(30,y+21,name)
  s.append(f'<rect x="170" y="{y}" width="{650*value/maximum:.2f}" height="28" rx="4" fill="{color}"/>')
  text(840,y+21,f'{value:.3f} s',17,'#16243b')
 text(170,top+107,f'Observed median ratio: {old/new:.1f}×',15)
text(30,382,'Three trials; common seconds scale; 7,381 classes verified; all proof bytes identical.',16)
text(30,410,'Machine-specific single-fixture measurement with a concurrent corpus audit; no general speed guarantee.',13)
s.append('</svg>')
(root/'docs/images/closure_latency.svg').write_text('\n'.join(s)+'\n')

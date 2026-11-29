"""Render a measured budget comparison for one experimental configuration."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
r=json.loads((root/'docs/results/ring12_summary.json').read_text())
a,b=r['D0026_default_budget'],r['D0026_trial_budget'];total=b['orbits']
s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 410" role="img" aria-labelledby="title desc">',
'<title id="title">Ring-12 trial: explicit budgets and complete coverage</title>',
'<desc id="desc">D0026 has 22144 boundary classes. A 50-million-move budget yields an unknown result with 15986 classes covered by a valid partial certificate. Allowing 100 million completes using 57440935 moves. Only four of 779 ring-12 files were tested.</desc>',
'<rect width="1000" height="410" rx="16" fill="#f6f8fc"/>']
def text(x,y,t,size=16,color='#334155'):
 s.append(f'<text x="{x}" y="{y}" font-family="Arial, sans-serif" font-size="{size}" fill="{color}">{t}</text>')
text(30,39,'D0026 ring-12 trial: explicit budgets, explicit coverage',24,'#16243b')
for y,record,label in [(88,a,'50M candidates allowed: unknown, valid partial certificate'),(221,b,'100M allowed, 57.44M used: complete certificate')]:
 text(30,y,label,18)
 s.append(f'<rect x="30" y="{y+17}" width="940" height="35" rx="5" fill="#e2e8f0"/>')
 s.append(f'<rect x="30" y="{y+17}" width="{940*record["certified"]/total:.2f}" height="35" rx="5" fill="#15803d"/>')
 text(30,y+81,f'{record["certified"]:,} / {total:,} boundary classes validated',17,'#16243b')
text(30,347,'Only 4 of 779 ring-12 configurations tested; all 4 passed standalone verification.',16)
text(30,381,'Default audit remains ring≤11. Unknown is not a failed reducibility proof. No full-corpus claim.',14)
s.append('</svg>')
(root/'docs/images/ring12_trial.svg').write_text('\n'.join(s)+'\n')

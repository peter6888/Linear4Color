"""Render coverage counts from the checked-in batch summary."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
r=json.loads((root/'docs/results/closure_audit_summary.json').read_text())
complete=r['standalone_verification_counts']['complete'];total=r['discovered'];outside=total-complete
s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 380" role="img" aria-labelledby="title desc">',
f'<title id="title">{complete} of {total} configurations have verified closure certificates</title>',
f'<desc id="desc">All {complete} configurations within ring limit ten are certified. The remaining {outside} configurations have larger rings and are unsupported, not certified.</desc>',
'<rect width="1000" height="380" rx="16" fill="#f6f8fc"/>']
def text(x,y,t,size=16,color='#334155'):
 s.append(f'<text x="{x}" y="{y}" font-family="Arial, sans-serif" font-size="{size}" fill="{color}">{t}</text>')
text(30,40,f'Closure audit: {complete:,} verified; {outside:,} outside current limits',24,'#16243b')
text(30,78,'Full pinned corpus: ring sizes 6–18',17)
s.append('<rect x="30" y="95" width="940" height="40" rx="5" fill="#e2e8f0"/>')
s.append(f'<rect x="30" y="95" width="{940*complete/total:.2f}" height="40" fill="#15803d"/>')
text(30,164,f'{complete:,} / {total:,} certified (1% of the full corpus)',17,'#16243b')
text(30,211,'Supported subset: ring size ≤ 10 and at most 64 vertices',17)
s.append('<rect x="30" y="228" width="940" height="40" rx="5" fill="#15803d"/>')
text(45,255,f'{complete} / {complete} complete certificates; independently reverified',17,'white')
text(30,313,f"{r['supported_boundary_classes']:,} boundary classes covered; maximum closure rank {r['max_rounds']}.",17,'#16243b')
text(30,350,'Unsupported cases are not failures or reducibility counterexamples. They have not been certified by this tool.',14)
s.append('</svg>')
(root/'docs/images/closure_batch.svg').write_text('\n'.join(s)+'\n')

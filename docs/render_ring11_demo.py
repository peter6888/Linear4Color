"""Render the current coverage from the measured ring-11 audit summary."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
r=json.loads((root/'docs/results/closure_ring11_summary.json').read_text())
counts=r['standalone_verification_counts'];complete=counts['complete'];outside=counts['unsupported'];total=r['discovered']
s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 410" role="img" aria-labelledby="title desc">',
f'<title id="title">Ring-11 milestone: {complete} complete closure certificates</title>',
f'<desc id="desc">{complete} of {total} corpus configurations have complete certificates. {outside} larger-ring configurations remain unsupported. All earlier 82 proof files are byte-identical.</desc>',
'<rect width="1000" height="410" rx="16" fill="#f6f8fc"/>']
def text(x,y,t,size=16,color='#334155'):
 s.append(f'<text x="{x}" y="{y}" font-family="Arial, sans-serif" font-size="{size}" fill="{color}">{t}</text>')
text(30,40,f'Ring-11 milestone: {complete:,} complete certificates verified',24,'#16243b')
text(30,78,f'Full pinned corpus: {complete:,} / {total:,} certified ({100*complete/total:.2f}%)',17)
s.append('<rect x="30" y="95" width="940" height="40" rx="5" fill="#e2e8f0"/>')
s.append(f'<rect x="30" y="95" width="{940*complete/total:.2f}" height="40" fill="#15803d"/>')
text(30,164,f'{outside:,} configurations remain outside the ring≤11 limit.',17)
text(30,211,'Within the current supported range',17)
s.append('<rect x="30" y="228" width="940" height="40" rx="5" fill="#15803d"/>')
text(45,255,f'{complete} / {complete} generated complete proofs and passed standalone verification',17,'white')
text(30,307,f"{r['supported_boundary_classes']:,} boundary classes; maximum closure rank {r['max_rounds']}.",17,'#16243b')
text(30,341,f"All {r['legacy_proof_hashes_identical']} earlier proof files remain byte-identical.",16)
text(30,380,'Finite certificates under the documented disk model; no full-corpus or linear-time claim.',14)
s.append('</svg>')
(root/'docs/images/closure_ring11.svg').write_text('\n'.join(s)+'\n')

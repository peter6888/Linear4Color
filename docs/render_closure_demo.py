"""Render rank counts read from the bundled, independently verifiable proof."""
from pathlib import Path
from collections import Counter
root=Path(__file__).resolve().parents[1]
t=(root/'examples/D0000.closure').read_text().split();assert t[0]=='L4C_CLOSURE_V1'
r,n,total=map(int,t[1:4]);i=4;counts=Counter()
for _ in range(total):
 level=int(t[i]);i+=1;counts[level]+=1
 if level==0:i+=n
 elif level>0:
  b,size=map(int,t[i:i+2]);i+=2+3*size
assert i==len(t) and counts[-1]==0
s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 440" role="img" aria-labelledby="title desc">',
'<title id="title">D0000 ranked closure covers all 31 boundary classes</title>',
'<desc id="desc">Sixteen base extensions, then five synchronous rounds add four, three, four, three and one class. Each dependency points to a lower proof rank.</desc>',
'<rect width="1000" height="440" rx="16" fill="#f6f8fc"/>']
def text(x,y,t,size=16,color='#334155',anchor='start'):
 s.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-family="Arial, sans-serif" font-size="{size}" fill="{color}">{t}</text>')
text(30,38,'D0000: all 31 boundary classes covered by ranked closure',24,'#16243b')
text(30,68,'Counts are read from examples/D0000.closure, not fitted or estimated.',15)
cumulative=0
for rank in range(max(counts)+1):
 y=96+rank*45;previous=cumulative;cumulative+=counts[rank]
 text(30,y+22,'Base rank 0' if rank==0 else f'Round {rank}')
 s.append(f'<rect x="155" y="{y}" width="600" height="30" rx="5" fill="#e2e8f0"/>')
 s.append(f'<rect x="155" y="{y}" width="{600*cumulative/total:.2f}" height="30" rx="5" fill="#a7d5fa"/>')
 s.append(f'<rect x="{155+600*previous/total:.2f}" y="{y}" width="{600*counts[rank]/total:.2f}" height="30" rx="4" fill="{("#2563eb" if rank==0 else "#15803d")}"/>')
 text(785,y+22,f'+{counts[rank]} → {cumulative}/{total}',17,'#16243b')
text(30,394,'Every derived witness references strictly lower ranks; cycles and missing states are rejected.',16)
text(30,421,'This certificate covers D0000 in the documented disk model. The 8,200-configuration corpus is not certified.',14)
s.append('</svg>')
(root/'docs/images/kempe_closure.svg').write_text('\n'.join(s)+'\n')

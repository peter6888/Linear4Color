"""Render the exact boundary states of the synthetic two-step example."""
from pathlib import Path
from math import cos,sin,pi
root=Path(__file__).resolve().parents[1]
palette=['#2563eb','#15803d','#d97706','#9333ea']
s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 440" role="img" aria-labelledby="title desc">',
'<title id="title">A shortest two-step Kempe extension</title>',
'<desc id="desc">Ring projections of the synthetic seven-vertex case. Initial colors 3 1 2 3 0 2; swap vertex zero for pair zero and three, then vertex one for pair one and three. Only then can the center receive color one. Exterior chords are omitted.</desc>',
'<rect width="1000" height="440" rx="16" fill="#f6f8fc"/>']
def text(x,y,t,size=16,color='#334155'):
 s.append(f'<text x="{x}" y="{y}" text-anchor="middle" font-family="Arial, sans-serif" font-size="{size}" fill="{color}">{t}</text>')
text(500,35,'Two Kempe steps succeed where every single swap fails',24,'#16243b')
for cx,colors,title,center in [(170,[3,1,2,3,0,2],'Initial: blocked',None),(500,[0,1,2,3,0,2],'After step 1: still blocked',None),(830,[0,3,2,3,0,2],'After step 2: extended',1)]:
 pts=[(cx+85*cos(2*pi*i/6-pi/2),200+85*sin(2*pi*i/6-pi/2)) for i in range(6)]
 for i,(x,y) in enumerate(pts):
  u,v=pts[(i+1)%6]
  s.append(f'<line x1="{x:.2f}" y1="{y:.2f}" x2="{u:.2f}" y2="{v:.2f}" stroke="#94a3b8" stroke-width="2"/>')
  s.append(f'<line x1="{cx}" y1="200" x2="{x:.2f}" y2="{y:.2f}" stroke="#cbd5e1" stroke-width="1.5"/>')
 for i,(x,y) in enumerate(pts):
  s.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="19" fill="{palette[colors[i]]}"/>')
  text(f'{x:.2f}',f'{y+5:.2f}',f'{i}:{colors[i]}',13,'white')
 s.append(f'<circle cx="{cx}" cy="200" r="18" fill="{palette[center] if center is not None else "white"}" stroke="#64748b"/>')
 text(cx,205,'6:1' if center is not None else '6:?',13,'white' if center is not None else '#334155')
 text(cx,320,title,17)
text(335,180,'0 ↔ 3',16);text(335,206,'at {0}',14)
text(665,180,'1 ↔ 3',16);text(665,206,'at {1}',14)
text(500,365,'Labels are vertex:color. Ring projections shown; the host’s three exterior chords are omitted.',15)
text(500,394,'Shortest length = 2, independently checked. Reversing the recorded steps fails replay.',16,'#16243b')
text(500,422,'This example verifies a concrete operation, not D-reducibility for all possible exteriors.',14)
s.append('</svg>')
(root/'docs/images/kempe_sequence.svg').write_text('\n'.join(s)+'\n')

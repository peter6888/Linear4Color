"""Draw complementary noncrossing boundary partitions, not a host graph."""
from pathlib import Path
from math import cos,sin,pi
root=Path(__file__).resolve().parents[1]
s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 420" role="img" aria-labelledby="title desc">',
'<title id="title">Complementary exterior components cannot interleave</title>',
'<desc id="desc">Alternating boundary vertices zero to five. One merged even triple with three separate odd vertices is noncrossing. Merging both triples creates alternating disjoint components and is excluded. The exterior disk is drawn inside the circle.</desc>',
'<rect width="1000" height="420" rx="16" fill="#f6f8fc"/>']
def text(x,y,t,size=16,color='#334155'):
 s.append(f'<text x="{x}" y="{y}" text-anchor="middle" font-family="Arial, sans-serif" font-size="{size}" fill="{color}">{t}</text>')
text(500,35,'Two complementary color pairs share one planar exterior',24,'#16243b')
for cx,both in [(250,False),(750,True)]:
 pts=[(cx+100*cos(2*pi*i/6-pi/2),200+100*sin(2*pi*i/6-pi/2)) for i in range(6)]
 s.append(f'<circle cx="{cx}" cy="200" r="100" fill="white" stroke="#cbd5e1" stroke-width="2"/>')
 for vertices,color in [([0,2,4],'#2563eb')]+([([1,3,5],'#15803d')] if both else []):
  coords=' '.join(f'{pts[i][0]:.2f},{pts[i][1]:.2f}' for i in vertices)
  s.append(f'<polygon points="{coords}" fill="{color}" fill-opacity="0.06" stroke="{color}" stroke-width="3"/>')
 for i,(x,y) in enumerate(pts):
  color='#2563eb' if i%2==0 else '#15803d'
  s.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="15" fill="{color}"/>')
  text(f'{x:.2f}',f'{y+5:.2f}',str(i),14,'white')
 text(cx,345,'Both triples merged: excluded' if both else 'One merged triple: allowed',18,'#b91c1c' if both else '#15803d')
text(500,382,'Boundary labels are vertex IDs. For illustration, the exterior disk is drawn inside the circle.',15)
text(500,407,'These are abstract connectivity states; a noncrossing state need not have a realizable colored exterior.',14)
s.append('</svg>')
(root/'docs/images/abstract_partitions.svg').write_text('\n'.join(s)+'\n')

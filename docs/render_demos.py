"""Render exact D0000 example graphs as SVG; run: python docs/render_demos.py.

Uses only the Python standard library. The graph comes from the attributed
examples/three_disks.txt fixture. Figures illustrate structure, not reducibility.
"""
from pathlib import Path
from math import cos, sin, pi
from html import escape

ROOT = Path(__file__).resolve().parents[1]
values = list(map(int, (ROOT / 'examples/three_disks.txt').read_text().split()))
assert values[:2] == [30, 63]
edges = [(u, v) for u, v in zip(values[2::2], values[3::2]) if u < 10 and v < 10]
assert len(edges) == 21
neighbors = [[v if u == i else u for u, v in edges if i in (u, v)] for i in range(10)]
# Convex boundary and harmonic interior give a straight-line disk drawing.
pos = [(cos(2*pi*i/6-pi/2), sin(2*pi*i/6-pi/2)) for i in range(6)] + [(0., 0.)]*4
for _ in range(400):
    pos = pos[:6] + [tuple(sum(pos[j][a] for j in neighbors[i])/len(neighbors[i]) for a in (0, 1)) for i in range(6, 10)]

class SVG:
    def __init__(self, title, desc, width=1000, height=430):
        self.parts = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" role="img" aria-labelledby="title desc">',
                      f'<title id="title">{escape(title)}</title><desc id="desc">{escape(desc)}</desc>',
                      f'<rect width="{width}" height="{height}" rx="16" fill="#f6f8fc"/>']
        self.text(30, 37, title, 23, '#16243b', 'bold')
    def text(self, x, y, value, size=15, color='#475569', weight='normal', anchor='start'):
        self.parts.append(f'<text x="{x}" y="{y}" font-family="Arial, sans-serif" font-size="{size}" fill="{color}" font-weight="{weight}" text-anchor="{anchor}">{escape(str(value))}</text>')
    def line(self, a, b, color='#94a3b8', width=2):
        self.parts.append(f'<line x1="{a[0]:.2f}" y1="{a[1]:.2f}" x2="{b[0]:.2f}" y2="{b[1]:.2f}" stroke="{color}" stroke-width="{width}"/>')
    def graph(self, cx, cy, radius=105, offset=0, color='#2563eb', mirror=False, pendant=None):
        pts = [(cx+(-x if mirror else x)*radius, cy+y*radius) for x, y in pos]
        boundary = ' '.join(f'{x:.2f},{y:.2f}' for x,y in pts[:6])
        self.parts.append(f'<polygon points="{boundary}" fill="{color}" fill-opacity="0.07"/>')
        for u,v in edges:
            ring = u < 6 and v < 6
            self.line(pts[u], pts[v], color if ring else '#94a3b8', 3 if ring else 2)
        if pendant:
            # Select a point in a boundary triangle, or outside the ring.
            x,y = pts[0]
            if pendant == 'inside':
                a,b=pts[1],pts[8]
                end=(x+0.25*(a[0]+b[0]-2*x), y+0.25*(a[1]+b[1]-2*y))
            else:end=(x,y-42)
            self.line(pts[0],end,'#dc2626',3)
            self.parts.append(f'<circle cx="{end[0]:.2f}" cy="{end[1]:.2f}" r="6" fill="#dc2626"/>')
        for i,(x,y) in enumerate(pts):
            self.parts.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="13" fill="{color if i<6 else "#fff"}" stroke="{color}" stroke-width="2"/>')
            self.text(f'{x:.2f}',f'{y+4:.2f}',i+offset,12,'#fff' if i<6 else '#16243b','bold','middle')
    def save(self, name):
        (ROOT / 'docs/images' / name).write_text('\n'.join(self.parts + ['</svg>'])+'\n')

s=SVG('1. Match cyclic structure in either orientation', 'D0000 has six ring vertices, four interior vertices and 21 edges. The reflected host preserves the configuration with reversed orientation.')
s.graph(230,220)
s.graph(755,220,mirror=True)
s.text(230,365,'D0000 configuration: IDs 0–9',17,anchor='middle')
s.text(755,365,'Reflected host: same vertex mapping',17,anchor='middle')
s.text(500,200,'match',18,'#2563eb','bold','middle')
s.text(500,227,'both orientations',14,anchor='middle')
s.text(30,407,'Filled nodes: ring 0–5. White nodes: interior 6–9. Interior degrees and cyclic orders must agree.')
s.save('configuration_match.svg')

s=SVG('2. Structural matching alone does not certify a disk', 'A pendant edge at ring vertex zero is permitted by structural matching. The disk certificate accepts it outside the ring and rejects it inside the ring.', height=460)
s.graph(250,245,pendant='outside')
s.graph(750,245,pendant='inside')
s.text(250,385,'Outside wedge: disk accepted',18,'#15803d','bold','middle')
s.text(750,385,'Inside wedge: disk rejected',18,'#b91c1c','bold','middle')
s.text(30,427,'Both retain the structural occurrence. The red edge changes which vertices lie in the ring-side wedge.')
s.save('disk_wedges.svg')

s=SVG('3. Pack three separated, disk-certified occurrences', 'Exact 30-vertex, 63-edge example graph three_disks.txt. The CLI selects D0000 at offsets zero, ten and twenty. There are no edges between disks.', height=430)
for cx,offset,color in [(180,0,'#2563eb'),(500,10,'#16845b'),(820,20,'#9333ea')]:
    s.graph(cx,210,95,offset,color)
    s.text(cx,340,f'D0000 → host {offset}–{offset+9}',17,color,'bold','middle')
s.text(30,382,'Actual CLI result: patterns=8200  matched=3  skipped=0',18,'#16243b','bold')
s.text(30,411,'No shared vertices or cross edges. This is candidate selection; no graph reduction or coloring extension occurs.')
s.save('configuration_packing.svg')

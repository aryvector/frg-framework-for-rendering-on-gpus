"""Lesson 116: for each pixel a check reads, its ray's (x, y) and its distance, in pixels, from the nearest edge of any
triangle of the scene, seen straight down as the rays see it (1 pixel = 2/64 world units). A distance well over 0 means
another GPU's rules for a ray exactly on an edge cannot change the pixel. Plain Python, no GPU: python3 edges.py > edges.out"""

import math
def tm(deg,x,y,z=0.0):
    r=math.radians(deg); c,s=math.cos(r),math.sin(r)
    return lambda v:(c*v[0]-s*v[1]+x, s*v[0]+c*v[1]+y)
def tris(verts,idx,f):
    P=[f(verts[i:i+3]) for i in range(0,len(verts),3)]
    return [(P[idx[i]],P[idx[i+1]],P[idx[i+2]]) for i in range(0,len(idx),3)]
def segd(p,a,b):
    ax,ay=a;bx,by=b;px,py=p;dx,dy=bx-ax,by-ay
    t=max(0,min(1,((px-ax)*dx+(py-ay)*dy)/(dx*dx+dy*dy)));return math.hypot(px-ax-t*dx,py-ay-t*dy)
def inside(p,t):
    def cr(a,b,c):return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    a,b,c=t;d1,d2,d3=cr(a,b,p),cr(b,c,p),cr(c,a,p)
    return (d1>0 and d2>0 and d3>0) or (d1<0 and d2<0 and d3<0)
def report(name,T,pix):
    print('==',name)
    for px,py in pix:
        p=((px+.5)/64*2-1,-((py+.5)/64*2-1))
        d=min(segd(p,t[i],t[(i+1)%3]) for _,t in T for i in range(3))
        ins=[k for k,t in T if inside(p,t)]
        print(f'  ({px}, {py}) at ({p[0]:.4f}, {p[1]:.4f}): in {ins}; nearest edge {d/(2/64):.2f} px')
sq=[-0.25,-0.25,0,0.25,-0.25,0,-0.25,0.25,0,0.55,0.45,0];si=[0,1,2,1,3,2]
T=[(f'inst{c} t{k}',t) for c,(x,y) in enumerate([(-0.5,0.3),(0.35,-0.3)]) for k,t in enumerate(tris(sq,si,tm(0,x,y)))]
report('116',T,[(25,15),(52,35),(44,40),(25,41),(17,21)])

# The compacted grid, a third instance since 11 November: 40 x 40 quads, scaled 0.3 and moved to (0.75, 0.75). Every
# triangle of it has material 0 but its primitive 1, so a ray on an edge inside it gives the same colour on either side;
# what matters is the grid's outer border, and the distance from the nearest inner edge is shown too.
G = []
for y in range(40):
    for x in range(40):
        def at(i, j): return (0.75 + 0.3 * (i / 40 - 0.5), 0.75 + 0.3 * (j / 40 - 0.5))
        a, b, c, d = at(x, y), at(x + 1, y), at(x, y + 1), at(x + 1, y + 1)
        G += [(f'grid prim {2 * (y * 40 + x)}', (a, b, c)), (f'grid prim {2 * (y * 40 + x) + 1}', (b, d, c))]
print('== 116, the compacted grid')
for px, py in [(55, 8)]:
    p = ((px + .5) / 64 * 2 - 1, -((py + .5) / 64 * 2 - 1))
    ins = [n for n, t in G if inside(p, t)]
    border = [((0.6, 0.6), (0.9, 0.6)), ((0.9, 0.6), (0.9, 0.9)), ((0.9, 0.9), (0.6, 0.9)), ((0.6, 0.9), (0.6, 0.6))]
    db = min(segd(p, a, b) for a, b in border) / (2 / 64)
    di = min(segd(p, t[i], t[(i + 1) % 3]) for _, t in G for i in range(3)) / (2 / 64)
    print(f'  ({px}, {py}) at ({p[0]:.4f}, {p[1]:.4f}): in {ins}; the grid\'s border {db:.2f} px away, its nearest inner edge {di:.3f} px')

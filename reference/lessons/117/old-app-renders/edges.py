"""Lesson 117: for each pixel a check reads, its ray's (x, y) and its distance, in pixels, from the nearest edge of any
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
si=[0,1,2,1,3,2]
pa=[-0.5,-0.5,0,0.5,-0.5,0,-0.5,0.5,0,0.5,0.5,0]
T=[(f'panel{c} t{k}',t) for c,(x,y) in enumerate([(-0.3,0.15),(0,-0.15),(0.3,0.15)]) for k,t in enumerate(tris(pa,si,tm(0,x,y)))]
report('117',T,[(31,31),(23,29),(23,18),(31,55)])

# The opaque floor, a fourth instance since 11 November: the same panel at (0, 0, -0.5). It is forced opaque, so it is
# never handed to the shader and no edge of it changes a count; its diagonal, x + y = 0, passes through pixel centres
# such as (31, 31)'s, which matters only to an app whose floor is not opaque (then such a ray met both its triangles).
F = [(f'floor t{k}', t) for k, t in enumerate(tris(pa, si, tm(0, 0, 0)))]
print('== 117, the opaque floor (never counted)')
for px, py in [(31, 31), (23, 29), (23, 18), (31, 55)]:
    p = ((px + .5) / 64 * 2 - 1, -((py + .5) / 64 * 2 - 1))
    ins = [n for n, t in F if inside(p, t)]
    d = min(segd(p, t[i], t[(i + 1) % 3]) for _, t in F for i in range(3)) / (2 / 64)
    print(f'  ({px}, {py}): floor triangles {ins}; nearest floor edge {d:.2f} px')

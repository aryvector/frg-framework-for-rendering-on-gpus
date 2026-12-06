"""Lesson 115: for each pixel a check reads, its ray's (x, y) and its distance, in pixels, from the nearest edge of any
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
arrow=[-0.25,-0.18,0,0.30,0,0,-0.25,0.18,0,-0.25,-0.06,0,-0.25,0.06,0,-0.45,-0.06,0,-0.45,0.06,0];ai=[0,1,2,3,4,5,5,4,6]
glass=[0.1,0.05,0.5,0.95,0.05,0.5,0.1,0.85,0.5,0.95,0.85,0.5];gi=[0,1,2,1,3,2]
T=[(f'glass t{k}',t) for k,t in enumerate(tris(glass,gi,tm(0,0,0)))]
for c,(deg,x,y) in {2:(225,0,-0.45),0:(0,-0.45,0.45),1:(90,0.45,0.40)}.items():
    T+=[(f'arrow c{c} t{k}',t) for k,t in enumerate(tris(arrow,ai,tm(deg,x,y)))]
report('115',T,[(13,17),(34,44),(34,41),(31,41),(46,23),(46,13),(58,8)])

# The two checks added on 11 November: what the transposed turn and a ray through the pixel's top-left corner hit there.
def tmT(deg,x,y):
    r=math.radians(deg); c,s=math.cos(r),math.sin(r)
    return lambda v:(c*v[0]+s*v[1]+x, -s*v[0]+c*v[1]+y)
W=[(f'arrow c{c} t{k}',t) for c,(deg,x,y) in {2:(225,0,-0.45),0:(0,-0.45,0.45),1:(90,0.45,0.40)}.items() for k,t in enumerate(tris(arrow,ai,tmT(deg,x,y)))]
print('== 115, the turn the other way (the matrix transposed), and the ray through the corner')
for px,py in [(34,41),(31,41)]:
    c=((px+.5)/64*2-1,-((py+.5)/64*2-1)); k=(px/64*2-1,-(py/64*2-1))
    tw=[n for n,t in W if inside(c,t)]; kc=[n for n,t in T if inside(k,t)]
    dk=min(segd(k,t[i],t[(i+1)%3]) for _,t in T for i in range(3))/(2/64)
    print(f'  ({px}, {py}): transposed, the centre in {tw}; the corner ({k[0]:.4f}, {k[1]:.4f}) in {kc}, {dk:.2f} px from the nearest edge')

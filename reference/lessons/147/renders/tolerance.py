"""tolerance.py: why Part 1's depth test needs a tolerance.  python3 tolerance.py > tolerance.out
Part 1's two cameras and its floor (the box left out), in double on the CPU, no 32-bit float anywhere: for every pixel
of frame 1 whose floor point falls on frame 0's image, the distance frame 0 holds at the nearest pixel (its centre's
ray to the floor) against the point's own distance from frame 0's eye."""
import numpy as np
E0=np.array([-0.3,1.6,2.2]); E1=np.array([0.3,1.6,2.2]); T=np.array([0,0.2,0.0])
F=T-0.5*(E0+E1); F/=np.linalg.norm(F); R=np.cross(F,[0,1,0]); R/=np.linalg.norm(R); U=np.cross(R,F)
t=np.tan(np.radians(25)); S=128
def ray(px,py):
    u=(2*(px+0.5)/S-1)*t; v=(1-2*(py+0.5)/S)*t; d=F+u*R+v*U; return d/np.linalg.norm(d)
def floorhit(e,d): return -e[1]/d[1] if d[1]<0 else -1
rel=[];absd=[]
for py in range(S):
    for px in range(S):
        d=ray(px,py); h=floorhit(E1,d)
        if h<0: continue
        p=E1+h*d; q=p-E0; z=q@F; u=q@R/z/t; v=q@U/z/t
        ox=(u+1)*0.5*S-0.5; oy=(1-v)*0.5*S-0.5
        ix,iy=int(np.floor(ox+0.5)),int(np.floor(oy+0.5))
        if not(0<=ix<S and 0<=iy<S): continue
        d0=ray(ix,iy); h0=floorhit(E0,d0)
        exp=np.linalg.norm(p-E0); absd.append(abs(h0-exp)); rel.append(abs(h0-exp)/exp)
rel=np.array(rel); absd=np.array(absd)
print("Part 1's floor, in double: frame 0's distance at the nearest pixel against the point's own")
print('    pixels on frame 0\'s image: %d' % len(rel))
print('    the two distances differ by: median %.6f, at most %.6f' % (np.median(absd), absd.max()))
print('    as a share of the distance: median %.3f%%, at most %.3f%%' % (100 * np.median(rel), 100 * rel.max()))
print('    within 0.000001 of each other: %d pixels' % int((absd <= 1e-6).sum()))

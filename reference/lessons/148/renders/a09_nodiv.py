# Lesson 148 a09 (no divide by w): which pixels of the 256 x 256 view still find an on-screen pixel and pass the 1% depth test?
#     python a09_nodiv.py > a09_nodiv.out      (Python 3 with numpy; no GPU and no course file is read)
# Camera of frame 15 (= frame 14's: it stopped after 6 turns), Common::Perspective (perspectiveRH_ZO, y flipped) x lookAtRH.
import numpy as np, math
S=256
def persp(fovy,aspect,n,f):
    t=math.tan(fovy/2); m=np.zeros((4,4))
    m[0,0]=1/(aspect*t); m[1,1]=-1/t; m[2,2]=f/(n-f); m[3,2]=-1; m[2,3]=-(f*n)/(f-n); return m
def lookat(eye,c,up):
    f=c-eye; f/=np.linalg.norm(f); s=np.cross(f,up); s/=np.linalg.norm(s); u=np.cross(s,f)
    m=np.eye(4); m[0,:3]=s; m[1,:3]=u; m[2,:3]=-f; m[0,3]=-s@eye; m[1,3]=-u@eye; m[2,3]=f@eye; return m
a=math.radians(min(15,6)*3); eye=np.array([4.6*math.sin(a),3.2,4.6*math.cos(a)])
VP=persp(math.radians(60),1,0.1,100)@lookat(eye,np.zeros(3),np.array([0,1.,0])); inv=np.linalg.inv(VP)
balls=[(-1.3,.45,.3,.45),(1.2,.35,-.5,.35),(.2,.3,1.4,.3),(-.1,.4,-1.5,.4)]
P=np.zeros((S,S,3)); hit=np.zeros((S,S),bool)
for y in range(S):
  for x in range(S):
    ndc=np.array([(x+.5)/S*2-1,(y+.5)/S*2-1,1,1]); far=inv@ndc; d=far[:3]/far[3]-eye; d/=np.linalg.norm(d)
    best=100.0
    if d[1]<0:
      t=-eye[1]/d[1]
      if t<best and abs(eye[0]+t*d[0])<=6 and abs(eye[2]+t*d[2])<=6: best=t
    for bx,by,bz,r in balls:
      oc=eye-np.array([bx,by,bz]); b=oc@d; c=oc@oc-r*r; h=b*b-c
      if h>=0:
        t=-b-math.sqrt(h)
        if 0<t<best: best=t
    if best<100: hit[y,x]=True; P[y,x]=eye+best*d
W=np.zeros((S,S))
for y in range(S):
  for x in range(S):
    if hit[y,x]: W[y,x]=(VP@np.append(P[y,x],1))[3]
keep=0; onscreen=0; pts=[]
for y in range(S):
  for x in range(S):
    if not hit[y,x]: continue
    last=VP@np.append(P[y,x],1)
    fx=math.floor((last[0]*.5+.5)*S); fy=math.floor((last[1]*.5+.5)*S)
    if 0<=fx<S and 0<=fy<S:
      onscreen+=1
      if abs(W[fy,fx]-last[3])<=0.01*last[3]: keep+=1; pts.append((x,y))
print("surface pixels",hit.sum(),"on screen without the divide",onscreen,"of which pass the 1% depth test",keep)
if pts: xs=[p[0] for p in pts]; ys=[p[1] for p in pts]; print("x",min(xs),max(xs),"y",min(ys),max(ys))

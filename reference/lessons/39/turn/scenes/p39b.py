"""Lesson 39: could a check catch the two mistakes that pass lesson39.spec (the whole diffuse, no 1 - F; and F of N.V)
in other scenes, on any GPU? For the sphere lit from five places and the low-poly sphere: the patch (box) and the pixel
where the mistake is furthest outside the answer's own spread when the sample moves by up to a quarter of a pixel
(to first order, with dFdxFine and dFdyFine: h.py's offset_src).
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, through the course's shadertool.bat (h.py); the last
lines count the runs and name the GPU. Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 p39b.py COURSE > p39b.out"""
import sys; from pathlib import Path; sys.path.insert(0, str(Path(__file__).resolve().parent))
from h import *
ref=(Path(__file__).resolve().parents[2] / 'shaders' / 'step-11.frag').read_text()
FF='    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(D * G * F / max(4.0 * cosL * cosV, 0.001));'
FL='    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);'
M={'no 1-F': sub(ref,[(FF,FF.replace('(1.0 - F) * kAlbedo','kAlbedo'))]), 'F of N.V': sub(ref,[(FL,FL.replace('dot(H, V)','dot(N, V)'))])}
def best(g,L,m,sizes=(4,6,8,12)):
    P=perturbed(ref,g,L); A=P[0]
    PB=[render(M[m],geometry=g,light=L)]+[render(offset_src(M[m],dx,dy),geometry=g,light=L) for dx,dy in ((0.25,0.25),(-0.25,-0.25))]
    out=[]
    for s in sizes:
        mA=[uniform_filter(p.mean(-1).astype(float), s) for p in P]; mB=[uniform_filter(p.mean(-1).astype(float), s) for p in PB]
        lo=np.min(mA,0)-0.5; hi=np.max(mA,0)+0.5
        gap=np.maximum(np.min(mB,0)-hi, lo-np.max(mB,0))
        lit=minimum_filter(A.max(-1), s)>0; gap[~lit]=-99
        y,x=np.unravel_index(np.argmax(gap),gap.shape)
        out.append((round(float(gap[y,x]),2), s, (int(x)-s//2,int(y)-s//2), round(float(mA[0][y,x]),2), round(float(mB[0][y,x]),2)))
    # robust pixel, tol 8: answer's perturbed values within +-? ; mistake differs by > 8 + answer spread + 1 in every perturbation
    Pa=np.array(P); Pb=np.array(PB)
    dev=np.abs(Pa-Pa[0]).max(0).max(-1)  # answer's own spread at each pixel
    dmis=np.abs(Pb-Pa[0][None]).min(0).max(-1)  # smallest (over mistake renders) of the channel furthest off
    ok=(dev<=3)&(Pa[0].max(-1)>0)
    score=np.where(ok, dmis, -1); y,x=np.unravel_index(np.argmax(score),score.shape)
    return max(out), (int(x),int(y),int(score[y,x]),tuple(int(c) for c in Pa[0][y,x]),tuple(int(c) for c in Pb[0][y,x]),int(dev[y,x]))
for g,L in (('sphere',(4,2,0)),('sphere',(3,1,-3)),('sphere',(4,0.5,-1)),('sphere',(1,0.5,-4)),('sphere',(-3,1,-3)),('sphere-low',(4,2,0))):
    for m in M:
        b,p=best(g,L,m)
        print(f'{g:10s} {str(L):13s} {m:8s}: best box (gap, size, corner, answer, mistake) {b}; best pixel (x, y, off, answer, mistake, answer spread) {p}', flush=True)
print(f'shadertool runs: {RUNS["strict"]}; without the validation layer: {RUNS["nolayer"]}')
print(f'  {RUNS["strict"]} renders with --strict (exit non-zero on any validation error), all exit 0, '
      f'{RUNS["moved"]} of them with the sample moved')
info = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--info'], cwd=W, capture_output=True, text=True,
                      encoding='utf-8', errors='replace', env=ENV).stdout.splitlines()
print('the GPU (shadertool --info): ' + next(l.strip() for l in info if l.startswith('device ')))

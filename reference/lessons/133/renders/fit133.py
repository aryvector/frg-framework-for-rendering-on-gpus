"""Lesson 133: the fit and the choices of each run in timing.out, recomputed from its printed medians, without the
answer code (least squares by hand, the same five options). python fit133.py > fit133.out"""
import re
from pathlib import Path
t=(Path(__file__).resolve().parent/'timing.out').read_text().split("a run on the course's GPU:")[1:]
for n,run in enumerate(t,1):
    pts=[(16384*int(r)/1e6,float(ms)) for r,ms in re.findall(r'trace,\s+(\d+) rays? +a pixel:\s+([\d.]+) ms',run)]
    filt=float(re.search(r'filter alone: ([\d.]+)',run).group(1))
    mx=sum(x for x,_ in pts)/5; my=sum(y for _,y in pts)/5
    sxx=sum((x-mx)**2 for x,_ in pts); sxy=sum((x-mx)*(y-my) for x,y in pts)
    b=sxy/sxx; a=my-b*mx
    r2=1-sum((y-(a+b*x))**2 for x,y in pts)/sum((y-my)**2 for _,y in pts)
    opts=[('off',0,0,0),('one ray',1,0,1-12.7/15),('four rays',4,0,1-5.1/15),('one ray, filtered',1,filt,1-2.7/15),('sixteen rays',16,0,1-1.9/15)]
    cost=lambda o:(max(0,a+b*16384*o[1]/1e6) if o[1] else 0)+o[2]
    print(f'run {n}: fixed {a:.3f} slope {b:.2f} R2 {r2:.4f}', [f'{cost(o):.3f}' for o in opts])
    for B in (0.2,0.4,0.8,1.2,2.0):
        fit=[o for o in opts if cost(o)<=B+1e-9]; best=max(fit,key=lambda o:o[3])
        print('  ',B,best[0])
    print('  per million rays actually traced (12,100 hit pixels):', f'{b*16384/12100:.2f}')

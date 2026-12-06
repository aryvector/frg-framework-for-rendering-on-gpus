"""Lesson 83, App A: how many houses of each kind the README's Hash and KindOf give for seed 83, by range of plots.
Lists are [cottages, barns, towers].   python3 kinds.py > kinds.out"""
M=0xFFFFFFFF
def Hash(x):
    state=(x*747796405+2891336453)&M
    word=(((state>>(((state>>28)+4)&M))^state)*277803737)&M
    return ((word>>22)^word)&M
def KindOf(plot,seed):
    ring=max(abs(float(plot%12)-5.5),abs(float(plot//12)-5.5))
    h=float(Hash((seed*4096+plot)&M)>>8)/16777216.0
    if ring<1: return 3
    if ring<2.5: return 2 if h<0.8 else 3
    if ring<4.5: return 0 if h<0.6 else (1 if h<0.8 else 3)
    return 1 if h<0.3 else (0 if h<0.45 else 3)
names='CBTN'
for seed in (83,):
    k=[KindOf(p,seed) for p in range(192)]
    c=lambda r,K: sum(1 for p in r if k[p]==K)
    print('0-143', [c(range(144),K) for K in range(3)])
    print('128-143', [c(range(128,144),K) for K in range(3)])
    print('144-191', [c(range(144,192),K) for K in range(3)])
    print('0-63', [c(range(64),K) for K in range(3)])
    print('a14 local id: 3x 0-63', [3*c(range(64),K) for K in range(3)])
    print('towers', [p for p in range(144) if k[p]==2])
    print('plot 3,52,100,132,144', [names[k[p]] for p in (3,52,100,132,144)])
    print('a12 0-127',[c(range(128),K) for K in range(3)])

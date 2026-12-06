# Lesson 92, Step 2: the grid cut again by Lesson 91's rule, in Python, to count the meshlets' shapes: python3 cutshape.py > cutshape.out
def grid(n, tiled):
    idx=[]
    def quad(x,y):
        a=y*(n+1)+x; b=a+1; c=a+n+1; d=c+1; idx.extend([a,c,b,b,c,d])
    if not tiled:
        for y in range(n):
            for x in range(n): quad(x,y)
    else:
        for ty in range(0,n,7):
            for tx in range(0,n,7):
                for y in range(ty,min(ty+7,n)):
                    for x in range(tx,min(tx+7,n)): quad(x,y)
    return idx
def cut(idx,mv,mt):
    ms=[];cur=None
    for t in range(0,len(idx),3):
        tri=idx[t:t+3]
        if cur is None: cur={'v':{},'t':[]}
        fresh=len(set(v for v in tri if v not in cur['v']))
        if len(cur['v'])+fresh>mv or len(cur['t'])+1>mt:
            ms.append(cur); cur={'v':{},'t':[]}
        for v in tri:
            if v not in cur['v']: cur['v'][v]=len(cur['v'])
        cur['t'].append(t//3)
    ms.append(cur); return ms
n=64
for tiled in (False,True):
    ms=cut(grid(n,tiled),64,124)
    em=sum(len(m['v']) for m in ms)
    print('tiled' if tiled else 'rows', len(ms), em, ms[0]['v'].__len__(), len(ms[0]['t']))
    if not tiled:
        # rows spanned by each meshlet (quad row = tri//128)
        span=[len(set(t//128 for t in m['t'])) for m in ms]
        print('  meshlets in one quad row:', sum(1 for s in span if s==1), 'spanning two rows:', sum(1 for s in span if s==2))
        print('  first meshlets triangle counts:', [len(m['t']) for m in ms[:5]])
        # vertices in exactly k meshlets
        from collections import Counter
        c=Counter(v for m in ms for v in m['v']); h=Counter(c.values()); print('  vertices by meshlets holding them:', sorted(h.items()))
    else:
        print('  tile sizes (quads):', sorted(set((min(7,n-tx))*(min(7,n-ty)) for ty in range(0,n,7) for tx in range(0,n,7))), 'tiles:', len(range(0,n,7))**2)
from collections import Counter
for tiled in (False,True):
    ms=cut(grid(64,tiled),64,124)
    print('tiled' if tiled else 'rows', 'vertex counts:', sorted(Counter(len(m['v']) for m in ms).items()))

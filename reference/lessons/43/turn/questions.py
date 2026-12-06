import numpy as np
f32=np.float32
n,f=0.1,1000.0
N,F=f32(n),f32(f)
A_STD,B_STD=F/(F-N),-(F*N)/(F-N); A_REV,B_REV=-N/(F-N),(F*N)/(F-N)
def depth(a,b,d): d=np.asarray(d,dtype=np.float32); return (a+(b/d).astype(np.float32)).astype(np.float32)
print('Q1 standard depth at d=2: exact', f/(f-n)-f*n/((f-n)*2), 'float32', depth(A_STD,B_STD,[2.0])[0])
print('   wrong: reversed', -n/(f-n)+f*n/((f-n)*2), 'linear (d-n)/(f-n)', (2-n)/(f-n), 'd/f', 2/f, '1-n/d', 1-n/2)
d=200.0
slope=f*n/((f-n)*d*d)
print('Q2 slope at 200', slope, 'step with gap 2^-24', 2**-24/slope, 'with 2^-23', 2**-23/slope, 'no square', 2**-24/(f*n/((f-n)*d)))
zrev=-n/(f-n)+f*n/((f-n)*d); zstd=f/(f-n)-f*n/((f-n)*d)
import math
print('   z std', zstd, 'z rev', zrev, 'rev exponent', math.floor(math.log2(zrev)), 'gap', 2.0**(math.floor(math.log2(zrev))-23))
gr=2.0**(math.floor(math.log2(zrev))-23)
print('   reversed step', gr/slope, 'ratio', (2**-24/slope)/(gr/slope), 'value ratio', zstd/zrev, 'distance own gap', 2.0**(math.floor(math.log2(d))-23))
# measured average step, float32 like Step 3
for d in (200.0,):
    ds=np.unique(np.linspace(d,d*1.01,2_000_001).astype(np.float32))
    for nm,(a,b) in (('std',(A_STD,B_STD)),('rev',(A_REV,B_REV))):
        z=depth(a,b,ds); print('   measured',nm,(d*0.01)/(len(np.unique(z))-1))
# Q4 floor rows
H=256
rows=[y for y in range(H) if 10**(-8+7*(1-(y+.5)/H))<2**-24]; print('Q4 rows eps<2^-24', len(rows), rows[0])
rows=[y for y in range(H) if 10**(-8+7*(1-(y+.5)/H))<2**-23]; print('   with 2^-23', len(rows), rows[0])
rows=[y for y in range(H) if 10**(-8+7*(1-(y)/H))<2**-24]; print('   no pixel centre', len(rows))
# Q5 distance at (244,216)
for lab,u in (('right',(244.5/512*2)%1),('no centre',(244/512*2)%1),('no doubling',244.5/512),('d linear',None)):
    if u is None: print('   linear axis d', 0.1+(1000-0.1)*((244.5/512*2)%1)); continue
    print('Q5',lab,u, 0.1*10000**u)

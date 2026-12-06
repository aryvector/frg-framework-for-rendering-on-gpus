# Fresnel at both sides of glass (n 1.5): the exact F inside at i equals the exact F from the air at t; Schlick's at t and at i.
# Step 13 quotes it.  python3 fresnel_sym.py > fresnel_sym.out
import math
def exact(cosi, eta):
    s = eta*eta*(1-cosi*cosi)
    if s >= 1: return 1.0, None
    c = math.sqrt(1-s)
    rs = (eta*cosi-c)/(eta*cosi+c); rp = (cosi-eta*c)/(cosi+eta*c)
    return 0.5*(rs*rs+rp*rp), c
sch = lambda c: 0.04 + 0.96*(1-c)**5
for deg in (10, 25, 35, 40):
    ci = math.cos(math.radians(deg)); Fin, ct = exact(ci, 1.5)
    Fout, _ = exact(ct, 1/1.5)   # the same pair seen from the air side
    print(f'inside i={deg}: exact {Fin:.4f}, exact from air at t {Fout:.4f}; Schlick at t {sch(ct):.4f}, at i {sch(ci):.4f}')

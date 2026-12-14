# gen.py MODE N : write vec.txt (inputs) and exp.txt (expected diff) for GREEN_BLEND
import random,sys
mode=int(sys.argv[1]); N=int(sys.argv[2]); MB=16
random.seed(4401)
def tdiv(a,b): q=abs(a)//abs(b); return q if (a>=0)==(b>0) else -q
def fl12(t): return t>>12   # python >> is floor for negatives, same as C floor emulation
def ref(W,D):
    den=[((w*w)>>12)+4096 for w in W]
    if mode==1: p=[(4096<<40)//x for x in den]
    else:
        sh=[x.bit_length()-1 for x in den]; smin=min(sh); p=[]
        for x,s in zip(den,sh):
            m= x>>(s-MB) if s>=MB else x<<(MB-s)
            r=(1<<(2*MB+1))//m; dd=s-smin
            p.append(0 if dd>MB+1 else r>>dd)
    sew=p[0]+p[1]; sns=p[2]+p[3]; ew=p[0]*D[0]+p[1]*D[1]; ns=p[2]*D[2]+p[3]*D[3]
    if sns>sew: A,B,NA,NB=sns,sew,ns,ew
    else: A,B,NA,NB=sew,sns,ew,ns
    if sew==sns: pt=A+B; nq=NA+NB
    else: pt=fl12(A*2048+B*2048); nq=fl12(NA*2048+NB*2048)
    return tdiv(nq,pt) if pt else 0
def rw():
    c=random.random()
    if c<0.1: return 0
    if c<0.2: return random.randint(0,64)
    if c<0.6: return int(2**random.uniform(6,25))
    if c<0.9: return int(2**random.uniform(25,27.2234))
    return random.randint(0,156672000)
def rd():
    c=random.random()
    if c<0.05: return random.choice([-3133440,3133440-1,0])
    if c<0.85: return random.randint(-3133440,3133440)
    return random.randint(-3133440,3133440-1)
with open('vec.txt','w') as f, open('exp.txt','w') as g:
    for i in range(N):
        if i%7==0: w=int(2**random.uniform(6,20)); W=[w,w,w,w] if i%14==0 else [w,w+random.randint(-3,3),w,w]
        else: W=[rw() for _ in range(4)]
        D=[rd() for _ in range(4)]
        # input order: We Ww Wn Ws de dw dn ds
        f.write(' '.join(f'{x & 0xffffffff:08x}' for x in W+D)+'\n'); g.write(f'{ref(W,D)}\n')

import numpy as np, glob, os
from PIL import Image
import sys; A=sys.argv[1]  # model output folder: <A>/{kodak,mcm}/Demosaic_Image/*.png
tot={}
for t in sorted(glob.glob("*.txt")):
    if t.startswith("list"): continue
    k=t[:-4]; s="kodak" if k.startswith("kodim") else "mcm"
    d=np.asarray(Image.open(f"{A}/{s}/Demosaic_Image/{k}.png").convert("RGB")).astype(int)
    img=np.zeros_like(d)
    for l in open(t):
        p=l.split()
        if len(p)!=5: continue
        v=[]
        for h in p[2:]:
            q=int(h,16); q=q-(1<<32) if q>=1<<31 else q
            v.append(min(255,max(0,(q+2048)>>12)))
        img[int(p[1]),int(p[0])]=v
    e=np.abs(img-d); fat=any("atal" in l for l in open(k+".log"))
    print(f"{k} diff {100*(e>0).mean():.4f}% max {e.max()} fatal {fat}")
    a=tot.setdefault(s,[0,0,0,0]); a[0]+=(e>0).sum(); a[1]+=e.size; a[2]=max(a[2],e.max()); a[3]+=fat
for s,a in tot.items(): print(s,"diff %.4f%% max %d fatal %d"%(100*a[0]/a[1],a[2],a[3]))

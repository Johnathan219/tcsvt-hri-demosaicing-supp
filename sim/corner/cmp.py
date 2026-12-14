import numpy as np
from PIL import Image
names={"kodim01":"all 0","kodim02":"all 255","kodim03":"G=255,R=B=0","kodim05":"G=0,R=B=255","kodim06":"col stripes","kodim07":"row stripes","kodim08":"binary noise","kodim11":"impulses"}
for k,lab in names.items():
    img=np.zeros((512,768,3),int)
    for l in open(k+".txt"):
        p=l.split()
        if len(p)!=5: continue
        v=[]
        for h in p[2:]:
            q=int(h,16); q=q-(1<<32) if q>=1<<31 else q
            v.append(min(255,max(0,(q+2048)>>12)))
        img[int(p[1]),int(p[0])]=v
    d=np.asarray(Image.open("dbl/Demosaic_Image/"+k+".png").convert("RGB")).astype(int)
    e=np.abs(img-d)
    print(f"{lab:14s} differing {int((e>0).sum()):7d} of {e.size} ({100*(e>0).mean():.4f}%), max |d| {e.max()}")

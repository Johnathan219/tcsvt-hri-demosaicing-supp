import numpy as np
W,H=768,512
y,x=np.mgrid[0:H,0:W]
green=((y+x)%2==0)            # GRBG: G at (even,even),(odd,odd)
rng=np.random.default_rng(7)
P={
 "kodim01":np.zeros((H,W)),
 "kodim02":np.full((H,W),255),
 "kodim03":np.where(green,255,0),
 "kodim05":np.where(green,0,255),
 "kodim06":np.where((x//1)%2==0,255,0),
 "kodim07":np.where((y//1)%2==0,255,0),
 "kodim08":rng.integers(0,2,(H,W))*255,
 "kodim11":np.where(((x%7)==3)&((y%7)==3),255,0),
}
for k,v in P.items(): v.astype(np.uint8).tofile(f"raw/{k}.raw")
print("ok",list(P))

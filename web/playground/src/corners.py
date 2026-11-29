import numpy as np
from PIL import Image
from scipy import ndimage as nd
def corners(path,thr):
    a=np.asarray(Image.open(path).convert('L')).astype(np.float32)
    s=4; small=a[::s,::s]
    m=nd.binary_opening(small<thr,iterations=2)
    lab,k=nd.label(m); sz=nd.sum(m,lab,range(1,k+1)); dev=lab==(1+int(np.argmax(sz)))
    dev=nd.binary_fill_holes(nd.binary_closing(dev,iterations=4))
    ys,xs=np.nonzero(dev); y0,y1,x0,x1=ys.min(),ys.max(),xs.min(),xs.max()
    def fit(pts):  # robust line fit v = a*u + b
        u,v=np.array(pts,float).T
        for _ in range(3):
            A=np.vstack([u,np.ones_like(u)]).T; p,*_=np.linalg.lstsq(A,v,rcond=None)
            r=np.abs(v-(p[0]*u+p[1])); keep=r<max(1.5,np.percentile(r,70)); u,v=u[keep],v[keep]
        return p
    H,W=dev.shape
    rows=range(int(y0+(y1-y0)*.25),int(y0+(y1-y0)*.75))
    L=[(y,np.argmax(dev[y])) for y in rows]; R=[(y,W-1-np.argmax(dev[y][::-1])) for y in rows]
    cols=range(int(x0+(x1-x0)*.08),int(x0+(x1-x0)*.92))
    T=[(x,np.argmax(dev[:,x])) for x in cols]; B=[(x,H-1-np.argmax(dev[::-1,x])) for x in cols]
    l,r,t,b=fit(L),fit(R),fit(T),fit(B)
    def inter(vl,hl):  # vertical x=a*y+b, horizontal y=c*x+d
        a,bb=vl; c,d=hl; y=(c*bb+d)/(1-c*a); x=a*y+bb; return (x*s,y*s)
    return [inter(l,t),inter(r,t),inter(l,b),inter(r,b)], (l[0],r[0],t[0],b[0])
for n,thr in [('mother',110),('sister',90)]:
    c,sl=corners(f'{n}_src.png',thr); print(n,[tuple(round(v) for v in p) for p in c],'slopes',[round(x,4) for x in sl])

import numpy as np, json
from PIL import Image, ImageEnhance, ImageDraw
S=2.576
def H(src,dst):
    A=[];b=[]
    for (x,y),(u,v) in zip(src,dst):
        A+=[[x,y,1,0,0,0,-u*x,-u*y],[0,0,0,x,y,1,-v*x,-v*y]];b+=[u,v]
    h=np.linalg.solve(np.array(A,float),np.array(b,float));return np.append(h,1).reshape(3,3)
def ap(Hm,p):
    x,y,w=Hm@np.array([p[0],p[1],1.0]);return (x/w,y/w)
cfg={
 'mother':dict(quad=[(88,230),(878,232),(80,800),(885,805)],size=(1600,1150),margin=(70,90,70,70),
   keys={'r0':[(200,335),(300,335),(400,335),(497,335)],'pads':[[(200,430),(300,430),(398,430),(497,430)],[(200,528),(300,528),(398,528),(497,528)],[(200,628),(300,628),(398,628),(497,628)],[(200,727),(300,727),(398,727),(497,727)]],
   'side':[(597,528),(597,628),(597,727)],'knob':(585,388)},keysize=92),
 'sister':dict(quad=[(255,290),(727,290),(265,855),(715,855)],size=(1000,1210),margin=(70,110,70,60),
   keys={'r0':[(343,489),(418,489),(490,489),(562,489)],'pads':[[(343,562),(418,562),(490,562),(562,562)],[(345,633),(418,633),(490,633),(563,633)],[(345,705),(418,705),(490,705),(563,705)],[(345,777),(418,777),(490,777),(563,777)]],
   'side':[(636,633),(636,705),(636,777)],'knob':(640,563)},keysize=38),
}
out={}
for name,c in cfg.items():
    im=Image.open(f'img/{name}_src.png')
    W,Hh=c['size'];ml,mt,mr,mb=c['margin']
    dst=[(ml,mt),(W-mr,mt),(ml,Hh-mb),(W-mr,Hh-mb)]
    src=[(x*S,y*S) for x,y in c['quad']]
    Hm=H(src,dst); Hi=np.linalg.inv(Hm); Hi=Hi/Hi[2,2]
    r=im.transform((W,Hh),Image.PERSPECTIVE,tuple(Hi.flatten()[:8]),Image.BICUBIC)
    r=ImageEnhance.Contrast(r).enhance(1.06); r=ImageEnhance.Brightness(r).enhance(1.03); r=ImageEnhance.Sharpness(r).enhance(1.15)
    r.save(f'img/{name}_rect.png')
    T=lambda p: tuple(round(v,1) for v in ap(Hm,(p[0]*S,p[1]*S)))
    k=c['keys']; m={}
    for i,p in enumerate(k['r0']): m[i]=T(p)            # KEY(0,0..3)
    for r_ in range(4):
        for col in range(4): m[(1+r_)*5+col]=T(k['pads'][r_][col])
    for j,p in enumerate(k['side']): m[(2+j)*5+4]=T(p)
    sc=abs(Hm[0,0]) # approx scale
    ks=c['keysize']*S*sc
    out[name]=dict(w=W,h=Hh,keys={str(a):b for a,b in m.items()},knob=T(k['knob']),keysize=round(ks,1))
    d=ImageDraw.Draw(r)
    for a,(x,y) in m.items(): d.rectangle([x-ks/2,y-ks/2,x+ks/2,y+ks/2],outline=(0,255,0),width=3);d.text((x-8,y-8),str(a),fill=(255,0,0))
    x,y=out[name]['knob'];d.ellipse([x-30,y-30,x+30,y+30],outline=(0,255,255),width=3)
    r.thumbnail((900,900)); r.save(f'img/{name}_check.png')
json.dump(out,open('img/map.json','w'),indent=1)
print(json.dumps({k:(v['keysize'],v['knob']) for k,v in out.items()}))

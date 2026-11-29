import numpy as np, json
from corners import corners
from PIL import Image, ImageEnhance, ImageDraw, ImageFilter
from scipy import ndimage as nd
S=2.576
def H(src,dst):
    A=[];b=[]
    for (x,y),(u,v) in zip(src,dst):
        A+=[[x,y,1,0,0,0,-u*x,-u*y],[0,0,0,x,y,1,-v*x,-v*y]];b+=[u,v]
    return np.append(np.linalg.solve(np.array(A,float),np.array(b,float)),1).reshape(3,3)
def ap(Hm,p):
    x,y,w=Hm@np.array([p[0],p[1],1.0]);return (x/w,y/w)
cfg={
 'mother':dict(quad=None,size=(1600,1150),margin=(70,90,70,70),thr=140,
   r0=[(195.7,323.5),(301.2,323.5),(407.3,323.5),(512.4,323.5)],
   pads=[[(198.2,427.0),(303.8,427.0),(408.9,427.0),(514.0,427.0)],[(198.2,532.1),(303.8,532.1),(408.9,532.1),(514.0,532.1)],[(198.2,636.6),(303.8,636.6),(408.9,636.6),(514.0,636.6)],[(198.2,742.8),(303.8,742.8),(408.9,742.8),(514.0,742.8)]],
   side=[(618.5,526.9),(618.5,634.1),(618.5,740.2)],knob=(613.4,385.6),ks=98.3),
 'sister':dict(quad=[(190,133),(800,133),(180,895),(800,898)],size=(1000,1210),margin=(70,110,70,60),thr=90,
   r0=[(292,390),(390,390),(487,390),(585,390)],
   pads=[[(292,487),(390,487),(487,487),(585,487)],[(292,583),(390,583),(487,583),(585,583)],[(292,683),(390,683),(487,683),(585,683)],[(292,780),(390,780),(487,780),(585,780)]],
   side=[(685,583),(685,683),(685,780)],knob=(688,487),ks=48,ledDy=-33),
}
out={}
import sys
only=sys.argv[1:] or list(cfg)
for n,c in cfg.items():
    if n not in only: continue
    im=Image.open(f'{n}_src.png')
    quad,_=corners(f'{n}_src.png',c['thr'])
    wq=(quad[1][0]-quad[0][0]+quad[3][0]-quad[2][0])/2; hq=(quad[2][1]-quad[0][1]+quad[3][1]-quad[1][1])/2
    W=c['size'][0];ml,mt,mr,mb=c['margin']; iw=W-ml-mr; ih=round(iw*hq/wq); Hh=ih+mt+mb
    dst=[(ml,mt),(W-mr,mt),(ml,Hh-mb),(W-mr,Hh-mb)]
    Hm=H(quad,dst); Hi=np.linalg.inv(Hm); Hi/=Hi[2,2]
    r=im.transform((W,Hh),Image.PERSPECTIVE,tuple(Hi.flatten()[:8]),Image.BICUBIC)
    a=np.asarray(r).astype(np.float32); L=a.mean(2)
    # dust and specks on the case: small bright dots on dark surroundings
    med=nd.median_filter(L,9); bright=(L-med>22)&(med<75)
    lab,k=nd.label(bright); sz=nd.sum(bright,lab,range(1,k+1))
    small=np.isin(lab,1+np.nonzero(sz<45)[0]); small=nd.binary_dilation(small,iterations=2)
    medrgb=np.stack([nd.median_filter(a[...,i],11) for i in range(3)],2)
    a=np.where(small[...,None],medrgb,a); print(n,'specks removed',int((sz<45).sum()))
    # cut out the device
    dark=nd.binary_opening(L<c['thr'],iterations=2)
    lab,k=nd.label(dark); sizes=nd.sum(dark,lab,range(1,k+1)); dev=lab==(1+int(np.argmax(sizes)))
    dev=nd.binary_fill_holes(nd.binary_closing(dev,iterations=6)); dev=nd.binary_opening(dev,iterations=3)
    m=Image.fromarray((dev*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.4))
    img=Image.fromarray(np.clip(a,0,255).astype(np.uint8))
    # open the shadows a little so the black case and its engraving read
    x=np.asarray(img).astype(np.float32)/255
    lift=np.power(x,0.78); w=np.clip((0.55-x)/0.55,0,1)
    x=x*(1-w)+lift*w
    img=Image.fromarray(np.clip(x*255,0,255).astype(np.uint8)); img=ImageEnhance.Sharpness(img).enhance(1.08)
    img=Image.composite(img,Image.new('RGB',img.size,(255,255,255)),m)
    img.save(f'{n}.jpg',quality=88,optimize=True,progressive=True)
    T=lambda p:[round(v,1) for v in ap(Hm,(p[0]*S,p[1]*S))]
    keys={}
    for i,p in enumerate(c['r0']): keys[str(i)]=T(p)
    for ri in range(4):
        for ci in range(4): keys[str((1+ri)*5+ci)]=T(c['pads'][ri][ci])
    for j,p in enumerate(c['side']): keys[str((2+j)*5+4)]=T(p)
    sc=iw/wq
    out[n]=dict(w=W,h=Hh,ks=round(c['ks']*S*sc,1),knob=T(c['knob']),led='cap' if n=='mother' else 'hole',ledDy=round(c.get('ledDy',0)*S*sc,1),keys=keys)
    chk=img.copy(); d=ImageDraw.Draw(chk); ks=out[n]['ks']
    for k,(x,y) in keys.items(): d.rectangle([x-ks/2,y-ks/2,x+ks/2,y+ks/2],outline=(0,200,0),width=3)
    x,y=out[n]['knob']; d.ellipse([x-25,y-25,x+25,y+25],outline=(0,200,255),width=3)
    chk.thumbnail((900,900)); chk.save(f'{n}_check.png')
old=json.load(open('map.json')); old.update(out); json.dump(old,open('map.json','w'),separators=(',',':'))
print(open('map.json').read()[:200])

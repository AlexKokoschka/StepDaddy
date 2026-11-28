import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as nd
for n,thr in [('mother',115),('sister',75)]:
    im=Image.open(f'img/{n}_rect.png').convert('RGB'); a=np.asarray(im).astype(np.float32)
    L=a.mean(2)
    dark=L<thr
    dark=nd.binary_opening(dark,iterations=2)
    lab,k=nd.label(dark); sizes=nd.sum(dark,lab,range(1,k+1)); dev=lab==(1+int(np.argmax(sizes)))
    dev=nd.binary_closing(dev,iterations=6)
    dev=nd.binary_fill_holes(dev)
    dev=nd.binary_opening(dev,iterations=3)
    if n=='sister': dev[1156:,:]=False   # the textile shadow under the case
    m=Image.fromarray((dev*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.6))
    white=Image.new('RGB',im.size,(255,255,255))
    out=Image.composite(im,white,m)
    out.save(f'img/{n}_white.png'); out.save(f'img/{n}.jpg',quality=88,optimize=True,progressive=True)
    t=out.copy(); t.thumbnail((800,800)); t.save(f'img/{n}_white_small.png')
    print(n, dev.mean())

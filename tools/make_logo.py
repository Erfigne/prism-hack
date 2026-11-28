import sys
from PIL import Image, ImageDraw, ImageFilter
S=336; SS=4; W=S*SS
img=Image.new('RGBA',(W,W),(0,0,0,0))
pad=14*SS; r=70*SS
grad=Image.new('RGBA',(W,W)); gd=ImageDraw.Draw(grad)
for y in range(W):
    t=y/W
    gd.line([(0,y),(W,y)],fill=(int(18-8*t),int(46-24*t),int(86-40*t),255))
mask=Image.new('L',(W,W),0); ImageDraw.Draw(mask).rounded_rectangle([pad,pad,W-pad,W-pad],r,fill=255)
img.paste(grad,(0,0),mask)
d=ImageDraw.Draw(img)
d.rounded_rectangle([pad,pad,W-pad,W-pad],r,outline=(90,160,255,210),width=5*SS)
cx=W//2
top=95*SS; mid=150*SS; bot=262*SS
L=cx-105*SS; R=cx+105*SS; tl=cx-62*SS; tr=cx+62*SS
glow=Image.new('RGBA',(W,W),(0,0,0,0)); ImageDraw.Draw(glow).polygon([(tl,top),(tr,top),(R,mid),(cx,bot),(L,mid)],fill=(70,170,255,170))
glow=glow.filter(ImageFilter.GaussianBlur(26*SS)); img=Image.alpha_composite(img,glow); d=ImageDraw.Draw(img)
facets=[
 ([(tl,top),(cx,top),(cx-28*SS,mid)],(150,215,255)),
 ([(cx,top),(tr,top),(cx+28*SS,mid)],(120,195,255)),
 ([(tl,top),(cx-28*SS,mid),(L,mid)],(95,175,250)),
 ([(cx,top),(cx-28*SS,mid),(cx+28*SS,mid)],(185,232,255)),
 ([(tr,top),(R,mid),(cx+28*SS,mid)],(70,150,240)),
 ([(L,mid),(cx-28*SS,mid),(cx,bot)],(60,140,235)),
 ([(cx-28*SS,mid),(cx+28*SS,mid),(cx,bot)],(110,190,255)),
 ([(cx+28*SS,mid),(R,mid),(cx,bot)],(40,110,215)),
]
for poly,c in facets: d.polygon(poly,fill=c+(255,))
edges=[[(tl,top),(tr,top),(R,mid),(cx,bot),(L,mid),(tl,top)],[(L,mid),(R,mid)],[(cx,top),(cx-28*SS,mid),(cx,bot)],[(cx,top),(cx+28*SS,mid),(cx,bot)],[(tl,top),(cx-28*SS,mid)],[(tr,top),(cx+28*SS,mid)]]
for e in edges: d.line(e,fill=(225,245,255,235),width=4*SS,joint='curve')
# sparkle
sx,sy=cx+92*SS,top-18*SS
d.polygon([(sx,sy-26*SS),(sx+6*SS,sy-6*SS),(sx+26*SS,sy),(sx+6*SS,sy+6*SS),(sx,sy+26*SS),(sx-6*SS,sy+6*SS),(sx-26*SS,sy),(sx-6*SS,sy-6*SS)],fill=(240,250,255,255))
img.resize((S,S),Image.LANCZOS).save(sys.argv[1])

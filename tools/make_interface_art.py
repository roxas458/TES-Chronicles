"""Build the original Resonance Index instrument and smoke; no reference images.
python tools/make_interface_art.py [path/to/dejavu/font/directory]
Uses Pillow and NumPy at authoring time only. See interface/TYPE-LICENSE.txt.
"""
from pathlib import Path
import math,sys,random
import numpy as np
from PIL import Image,ImageDraw,ImageFilter,ImageFont
root=Path(__file__).resolve().parents[1]
out=root/'games/lost-dwemer/assets/interface'; out.mkdir(parents=True,exist_ok=True)
fontdir=Path(sys.argv[1]) if len(sys.argv)>1 else Path('/usr/share/fonts/truetype/dejavu')
chars=''.join(chr(i) for i in range(32,127))+''.join(chr(i) for i in range(0x410,0x450))+'Ёё'
adv=[]
for kind in ['Serif','Sans']:
 f=ImageFont.truetype(str(fontdir/('DejaVu'+kind+'.ttf')),32)
 atlas=Image.new('L',(16*40,11*44));d=ImageDraw.Draw(atlas);width=[]
 for i,c in enumerate(chars):
  d.text((i%16*40+2,i//16*44+32),c,255,font=f,anchor='ls');width.append(round(f.getlength(c)*8))
 atlas.save(out/('type-'+kind.lower()+'.bmp'));adv.append(width)
(root/'games/lost-dwemer/interface/Advances.hpp').write_text('#pragma once\n#include <array>\nnamespace resonance { inline constexpr std::array<std::array<unsigned short,161>,2> advances{{\n'+',\n'.join('{{'+','.join(map(str,row))+'}}' for row in adv)+'\n}}; }\n')
# Mask-based bevels provide one continuous light across every raised, wired and
# engraved part. Tone is reflected environment, never a flat random recolor.
W,H=500,569; yy,xx=np.mgrid[:H,:W]; rng=np.random.default_rng(411)
def field(w,h):return np.array(Image.fromarray(rng.integers(0,255,(h,w),dtype='uint8')).resize((W,H),Image.Resampling.BICUBIC))/255
pat=field(13,17);mottle=field(47,51);grain=rng.normal(0,1.8,(H,W))
im=Image.new('RGB',(W,H),(4,6,6))
def material(shape,base=(153,116,73),bevel=2.2,brushed=1):
 mask=Image.new('L',(W,H));d=ImageDraw.Draw(mask);shape(d)
 a=np.array(mask)/255;edge=np.array(mask.filter(ImageFilter.GaussianBlur(bevel)),dtype=float)/255
 dy,dx=np.gradient(edge)
 light=.50+.24*np.cos((xx*.91+yy*.31)/68)+.17*np.sin((xx*.42-yy*.21)/21)+(dx*2.15+dy*1.6)*bevel
 light+=(pat-.5)*.24+(mottle-.5)*.15
 shine=35*np.maximum(0,np.cos((xx+yy*.38)/57))**13
 rgb=light[:,:,None]*np.array(base)+shine[:,:,None]+(grain*brushed)[:,:,None]
 dust=np.clip((.46-pat)*40,0,9);rgb[:,:,1]+=dust;rgb[:,:,2]+=dust*1.3
 layer=Image.fromarray(np.uint8(np.clip(rgb,0,255)));im.paste(layer,(0,0),mask)
def poly(p,metal=(167,131,84),bevel=2.2):material(lambda d:d.polygon(p,255),metal,bevel)
def ring(cx,cy,rx,ry,thick,c=(157,123,80),b=2):
 def f(d):
  d.ellipse((cx-rx,cy-ry,cx+rx,cy+ry),255);d.ellipse((cx-rx+thick,cy-ry+thick,cx+rx-thick,cy+ry-thick),0)
 material(f,c,b)
def line(p,wide=2,c=(164,143,105)):material(lambda d:d.line(p,255,width=wide,joint='curve'),c,.8)
C=(250,282);cx,cy=C
# rear eccentric and long calibrated staff, seen through the split fork.
ring(cx,cy,112,112,4,(90,94,83),1)
ring(cx,cy,104,104,10,(133,104,72))
ring(cx,cy,88,88,3,(181,152,105),1)
for angle in range(0,360,5):
 a=math.radians(angle); r=93 if angle%15 else 87
 p=[(cx+i*math.cos(a),cy+i*math.sin(a)) for i in (r,98)]
 ImageDraw.Draw(im).line(p,fill=(112,91,62) if angle%15 else (187,158,104),width=1 if angle%15 else 2)
for side in [-1,1]:
 def mirror(p):return [(cx+side*x,y) for x,y in p]
 poly(mirror([(30,258),(99,184),(109,50),(125,25),(136,60),(128,206),(55,303),(45,339),(27,357),(15,325)]),(157,124,80),3.7)
 poly(mirror([(111,53),(125,25),(121,198),(65,270),(54,275),(111,192)]),(202,177,127),2)
 poly(mirror([(126,37),(136,60),(128,206),(55,303),(67,271),(120,201)]),(95,93,76),2)
 poly(mirror([(122,76),(126,63),(121,160),(116,172)]),(65,72,65),.9)
 line(mirror([(104,189),(45,264),(35,300)]),2,(212,184,125))
 for x,y in [(115,175),(74,240),(46,288)]:
  ring(cx+side*x,y,4,4,2,(197,166,109),.9)
# narrow central precision rail and top needle. Main suspension between forks.
poly([(250,74),(259,95),(255,169),(247,183),(245,111)],(160,139,103),1.7)
poly([(249,91),(251,90),(250,172),(248,174)],(230,211,154),.7)
poly([(250,161),(262,178),(257,199),(243,199),(238,178)],(136,110,76),2)
line([(249,199),(249,238)],3,(193,164,108))
# Central suspended jewel in a gimbaled cut brass eye.
ring(cx,cy,42,42,8,(185,148,94),2.2)
ring(cx,cy,34,34,2,(220,182,117),.8)
poly([(250,243),(269,278),(250,322),(231,278)],(44,119,118),2)
poly([(250,243),(250,282),(231,278)],(108,192,168),1.2)
poly([(250,243),(269,278),(253,281)],(67,154,144),1.3)
poly([(231,278),(250,282),(250,322)],(45,133,126),1.5)
line([(246,255),(239,273)],2,(193,218,170))
# lower yoke and graduated plumb end. Distinct from a dragon-shaped sigil.
poly([(179,345),(210,357),(250,379),(290,357),(321,345),(302,368),(264,394),(257,434),(243,434),(236,394),(198,368)],(164,126,77),2.7)
line([(188,349),(246,380),(250,384),(255,380),(309,353)],3,(202,172,111))
for y,xr in [(392,14),(406,12),(420,11),(429,10)]:
 poly([(cx-xr,y),(cx+xr,y),(cx+xr-2,y+5),(cx-xr+2,y+5)],(169,137,92),1)
line([(250,434),(250,474)],3,(159,127,83))
poly([(250,462),(262,485),(250,530),(238,485)],(180,147,95),2)
poly([(250,462),(250,527),(238,485)],(201,176,123),1.4)
im.save(out/'instrument.bmp')
# Seamlessly loopable two-dimensional haze. Horizontal wrapping done on the
# source field, not by reversing a visible image edge at runtime.
xw,yh=512,160
noise=np.zeros((yh,xw))
for f,amp in ((4,36),(9,20),(19,11),(41,5),(100,2)):
 a=rng.integers(0,255,(max(3,f//3),f),dtype='uint8');tile=np.hstack([a,a,a])
 cloud=Image.fromarray(tile).resize((xw*3,yh),Image.Resampling.BICUBIC)
 noise+=amp*(np.array(cloud)[:,xw:2*xw]/255.)
v,u=np.mgrid[0:yh,0:xw];z=(v/yh)**1.85
density=np.clip(z*(noise-15)*1.7,0,95)
Image.fromarray(density.astype('uint8')).save(out/'mist.bmp')

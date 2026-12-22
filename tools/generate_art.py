"""Regenerate the original shared UI and legacy Lantern Isle sample art.
The intermediate 32px Lost Dwemer sheets are temporary; never overwrite the new HD pack.
Requires Pillow; the existing BMPs are shipped, so no Python is required to build."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import random, math, tempfile
root=Path(__file__).resolve().parents[1]
_legacy=tempfile.TemporaryDirectory(prefix='chronicles-legacy-art-')
p=Path(_legacy.name);shared=root/'shared/assets'
p.mkdir(parents=True,exist_ok=True);shared.mkdir(parents=True,exist_ok=True)
rng=random.Random(714)
def shade(c,v):return tuple(max(0,min(255,x+v)) for x in c)
def texture(base):
 im=Image.new('RGB',(32,32),base);d=ImageDraw.Draw(im)
 for _ in range(230):
  x,y=rng.randrange(32),rng.randrange(32);d.point((x,y),shade(base,rng.randrange(-7,8)))
 return im
atlas=Image.new('RGB',(32*6,32*3))
for j,(stone,metal,glow) in enumerate([((66,65,58),(160,117,60),(104,216,190)),((80,67,61),(133,92,55),(180,181,114)),((59,47,50),(141,87,56),(240,134,74))]):
 for i in range(6):
  im=texture(stone);d=ImageDraw.Draw(im)
  if i<3: # stone slabs with seams / alternate patterns
   for y in (0,16):
    d.line((0,y,31,y),fill=shade(stone,-29))
    d.line((0,y+1,31,y+1),fill=shade(stone,13))
    x=(i*8+9+(y//16)*16)%32
    d.line((x,y,x,y+15),fill=shade(stone,-22))
    if x<31:d.line((x+1,y+2,x+1,y+14),fill=shade(stone,9))
   if i==2:
    d.line((4,7,9,10,7,14),fill=shade(stone,-14))
    d.point((23,24),fill=shade(stone,25))
  elif i==3: # layered wall cap and engraved relief
   d.rectangle((0,0,31,31),fill=shade(stone,-24))
   d.rectangle((0,0,31,5),fill=shade(stone,20));d.line((0,5,31,5),fill=shade(metal,0))
   d.rectangle((1,7,30,27),fill=shade(stone,-7),outline=shade(stone,10))
   d.rectangle((4,9,27,25),outline=shade(metal,-20))
   d.polygon([(8,23),(8,15),(16,10),(24,15),(24,23)],fill=shade(stone,-18),outline=shade(metal,-6))
   d.line((16,12,16,24),fill=shade(metal,3));d.rectangle((0,28,31,31),fill=shade(stone,-32))
  elif i==4:
   d.rectangle((2,5,29,30),fill=shade(stone,-25));d.rectangle((5,2,26,27),fill=shade(metal,-35),outline=shade(metal,20))
   d.ellipse((6,3,25,22),fill=metal,outline=shade(metal,30))
   for angle in range(0,360,45):
    x=16+int(math.cos(math.radians(angle))*9);y=13+int(math.sin(math.radians(angle))*9)
    d.rectangle((x-1,y-1,x+1,y+1),fill=shade(metal,-31))
   d.ellipse((11,8,20,17),fill=shade(metal,-49));d.ellipse((13,10,18,15),fill=glow)
   d.line((8,25,24,25),fill=shade(metal,26))
  else:
   d.rectangle((2,2,29,29),outline=shade(metal,-16),width=2)
   d.polygon([(16,5),(26,16),(16,27),(5,16)],fill=shade(glow,-90),outline=glow)
   d.polygon([(16,11),(21,16),(16,21),(11,16)],fill=shade(glow,24));d.point((16,16),fill=(255,249,210))
  atlas.paste(im,(i*32,j*32))
atlas.save(p/'terrain.bmp')
# detailed sprite silhouettes, distinct animations, face and clothing palettes
for name,cloth,hair,skin,robot in [
 ('hero',(49,123,128),(65,42,30),(196,151,108),False),
 ('dwemer',(149,96,44),(72,45,29),(176,127,82),False),
 ('chimer',(118,80,145),(45,39,48),(202,168,103),False),
 ('artisan',(49,114,154),(84,57,38),(183,138,88),False),
 ('automaton',(180,127,63),(100,68,38),(155,111,58),True)]:
 im=Image.new('RGB',(96,128),(255,0,255));d=ImageDraw.Draw(im)
 for direction in range(4):
  for frame in range(3):
   ox=frame*32;oy=direction*32;shift=[0,2,-2][frame];bob=0 if frame==0 else 1
   def rect(box,c):d.rectangle(tuple(v+(ox if i%2==0 else oy) for i,v in enumerate(box)),fill=c)
   def poly(points,c):d.polygon([(x+ox,y+oy) for x,y in points],fill=c)
   dark=(35,32,31)
   rect((10,22,14,27+shift),dark);rect((17,22,21,27-shift),dark)
   rect((9,27+shift,14,29+shift),shade(hair,-12));rect((17,27-shift,22,29-shift),shade(hair,-12))
   poly([(10,11+bob),(21,11+bob),(24,22),(21,25),(10,25),(7,22)],dark)
   poly([(11,12+bob),(20,12+bob),(22,22),(10,23)],cloth)
   rect((11,15,12,21),shade(cloth,25));rect((20,15,21,22),shade(cloth,-25))
   rect((6,13+shift,9,20+shift),shade(cloth,-16));rect((22,13-shift,25,20-shift),shade(cloth,9))
   rect((6,20+shift,9,22+shift),skin);rect((22,20-shift,25,22-shift),skin)
   rect((9,21,22,22),shade(hair,-8));rect((15,21,17,23),(207,163,82))
   poly([(11,4+bob),(20,4+bob),(22,8+bob),(21,13+bob),(10,13+bob),(9,8+bob)],dark)
   rect((11,5+bob,20,12+bob),skin)
   rect((10,4+bob,21,6+bob),hair)
   if direction==0:rect((10,5+bob,21,12+bob),hair)
   else:
    eyes=[(18,19)] if direction==1 else [(12,13),(18,19)] if direction==2 else [(12,13)]
    for a,b in eyes:rect((a,9+bob,b,9+bob),(38,32,30))
    if direction==2 and name in ('dwemer','artisan'):rect((12,11+bob,19,13+bob),hair)
   if robot:
    rect((10,4+bob,21,13+bob),shade(cloth,-19));rect((11,5+bob,20,7+bob),shade(cloth,28));rect((11,9+bob,20,10+bob),(81,217,185));rect((14,16,17,18),(92,240,201))
    rect((6,13+shift,9,22+shift),shade(cloth,-4));rect((22,13-shift,25,22-shift),shade(cloth,-8))
 im.save(p/(name+'.bmp'))
# Font is rasterized into an atlas. Source font distributed under Bitstream Vera/DejaVu license.
font_path=Path('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf')
font=ImageFont.truetype(str(font_path),12)
font_im=Image.new('RGB',(16*8,12*16),(255,0,255));d=ImageDraw.Draw(font_im)
chars=list(range(32,127))+list(range(0x410,0x450))+[0x401,0x451]
for i,cp in enumerate(chars):
 x=i%16*8;y=i//16*16
 # 1-bit glyph mask keeps chroma-key edges clean.
 mask=Image.new('1',(8,16));md=ImageDraw.Draw(mask);md.text((0,0),chr(cp),font=font,fill=1)
 font_im.paste((255,255,255),(x,y,x+8,y+16),mask)
font_im.save(shared/'font.bmp')
# soft additive lamp texture, RGB black is neutral in additive SDL blending
im=Image.new('RGB',(64,64));pix=im.load()
for y in range(64):
 for x in range(64):
  t=max(0,1-math.hypot(x-31.5,y-31.5)/32)**2
  pix[x,y]=(int(150*t),int(175*t),int(160*t))
im.save(shared/'light.bmp')
# The sample game uses a distinct moss/teal palette and a gold-green traveler.
demo=root/'games/second-demo/assets'
demo.mkdir(parents=True,exist_ok=True)
im=Image.open(p/'terrain.bmp').convert('RGB');px=im.load()
for y in range(im.height):
 for x in range(im.width):
  r,g,b=px[x,y];px[x,y]=(int(r*.8),min(255,int(g*1.12)),min(255,int(b*1.18)))
im.save(demo/'terrain.bmp')
im=Image.open(p/'hero.bmp').convert('RGB');px=im.load()
for y in range(im.height):
 for x in range(im.width):
  r,g,b=px[x,y]
  if b>r+15 and g>r+25 and (r,g,b)!=(255,0,255):px[x,y]=(min(255,r+50),min(255,g+18),max(0,b-32))
im.save(demo/'traveler.bmp')

"""Original 64px terrain for Lost Dwemer. Each row is a material, not a tint swap."""
from math import cos, sin, tau
from random import Random
from PIL import Image, ImageDraw


def mix(a, b, t):
    def rgb(x): return bytes.fromhex(x.lstrip('#')) if isinstance(x,str) else x
    return tuple(round(x+(y-x)*t) for x,y in zip(rgb(a),rgb(b)))


DARK = '#111c23'
# Basalt, sandstone, clinker. Separate specular and shadow hues keep the rock alive.
ROCK = [
    ('#2d363a','#394548','#4a5554','#5a625b','#746e59'),
    ('#403637','#615156','#806b63','#98816b','#b29a7c'),
    ('#262430','#36323e','#494550','#62525a','#78655f')]
BRASS = ('#231e24','#48342f','#72503c','#a5774c','#ca975c','#e5bd7c','#f5dba0')
JADE = ('#17353b','#205354','#3f7a72','#82b5a2','#c0e0bb')


def noisecloth(im, rng, low, high, n, margin=0):
    """Sparse directional clusters; no independent RGB confetti."""
    d=ImageDraw.Draw(im)
    for _ in range(n):
        x=rng.randrange(margin,64-margin); y=rng.randrange(margin,64-margin)
        length=rng.choices([0,1,2,3], weights=[3,6,3,1])[0]
        d.line((x,y,min(63,x+length),y),fill=low if rng.randrange(3) else high)


def cutstone(d, bounds, mid, light, shade, rng, chip=True):
    x,y,r,b=bounds
    d.rectangle(bounds, fill=shade)
    d.polygon([(x+2,y),(r-2,y),(r,y+2),(r,b-2),(r-2,b),(x+1,b),(x,b-2),(x,y+2)],fill=mid)
    d.line([(x+1,y+2),(x+2,y+1),(r-3,y+1)],fill=light)
    d.line([(r-1,y+3),(r-1,b-2),(r-3,b-1),(x+3,b-1)],fill=shade)
    if chip and r-x>15:
        k=x+rng.randint(5,r-x-4)
        d.line([(k,y+1),(k+1,y+3),(k+3,y+4)],fill=shade)
        d.point((k+3,y+3),fill=light)


def floors(theme,k):
    rng=Random(8924+theme*263+k*61)
    p=ROCK[theme]; im=Image.new('RGB',(64,64),p[1]); d=ImageDraw.Draw(im)
    if theme==0:
        # Broad courses of worn slate with tiny grain veins and a sparse oxidised inlay.
        for j,y in enumerate(range(0,64,16)):
            offset=(j%2)*16
            for x in range(-offset,64,32):
                tint=mix(p[1],p[2],.30+rng.randrange(9)*.055)
                cutstone(d,(x,y,x+31,y+15),tint,mix(tint,p[3],.54),mix(tint,p[0],.83),rng)
                for _ in range(13):
                    xx=x+rng.randint(3,27); yy=y+rng.randint(3,12)
                    d.line((xx,yy,xx+rng.randint(1,4),yy),fill=mix(tint,rng.choice([p[0],p[3]]),rng.uniform(.12,.27)))
        ox,oy=[(16,45),(35,13),(45,47)][k]
        d.line([(ox-7,oy+1),(ox-2,oy+1),(ox,oy-1),(ox+5,oy-1)],fill='#525650')
        d.line([(ox+1,oy-1),(ox+5,oy-1)],fill='#74705b')
        for x,y in [(8+3*k,16),(55-2*k,48)]:
            d.line((x,y-1,x+2,y-1),fill='#304846')
    elif theme==1:
        # Ash beds: wind striae, compacted footprints of pumice and occasional sedge.
        im.paste('#75625c',(0,0,64,64)); d=ImageDraw.Draw(im)
        for y in range(-12,80,11):
            a=rng.randrange(-7,6)
            d.polygon([(-8,y+5),(9,y+3+a),(25,y+5),(47,y),(72,y+1),(72,y+4),(43,y+3),(20,y+8),(4,y+6)],fill=rng.choice(['#78665e','#79675e','#705f5b','#78655f']))
        noisecloth(im,rng,'#6a5a55','#887366',120)
        for _ in range(9):
            x=rng.randint(3,59);y=rng.randint(3,59);w=rng.randint(3,6)
            d.polygon([(x-1,y+1),(x+1,y-1),(x+w-1,y-2),(x+w+1,y),(x+w-2,y+2)],fill='#615451')
            d.line([(x,y),(x+2,y-1),(x+w-2,y-1)],fill='#947c69')
        x,y=[(40,23),(15,39),(48,42)][k]
        for dx,dy in [(-6,-4),(-2,-6),(1,-4),(5,-4)]:
            d.line([(x,y),(x+dx//2,y-2),(x+dx,y+dy)],fill='#5e5650')
            d.point((x+dx,y+dy),fill='#a18b6e')
    else:
        # Cool cooled-lava shards. No bright seams on traversable ground.
        im.paste('#3e3a44',(0,0,64,64));d=ImageDraw.Draw(im)
        for y in range(-16,76,15):
            offset=((y+16)//15%2)*13
            for x in range(-22-offset,79,24):
                h=rng.randint(9,13);w=rng.randint(19,24)
                col=rng.choice(['#47424b','#46404b','#44404a','#49434d'])
                pts=[(x+6,y),(x+w-5,y),(x+w,y+4),(x+w-2,y+h-3),(x+w-8,y+h),(x+3,y+h-1),(x,y+6)]
                d.polygon(pts,fill=col); d.line(pts[:3],fill='#544c53'); d.line(pts[3:6],fill='#36333e')
                d.line([(x+4,y+h-3),(x+10,y+h-1),(x+14,y+h-2)],fill='#403b46')
        noisecloth(im,rng,'#403a45','#524951',120)
        x,y=[(24,22),(49,39),(13,46)][k]
        d.line([(x-4,y),(x,y-1),(x+3,y-4),(x+8,y-5)],fill='#54464c')
        d.line((x+4,y-4,x+7,y-5),fill='#6b5451')
    return im


def rings(d,cx,cy,rx,ry,palette):
    for i,c in enumerate(palette):
        if rx-i>0 and ry-i>0:d.ellipse((cx-rx+i,cy-ry+i,cx+rx-i,cy+ry-i),outline=c)


def poly(d,points,fill,edge=None):
    d.polygon(points,fill=fill)
    if edge:d.line(points+[points[0]],fill=edge)


def rivet(d,x,y,large=False):
    if large:
        d.ellipse((x-2,y-2,x+2,y+2),fill=BRASS[1]);d.ellipse((x-1,y-1,x+1,y+1),fill=BRASS[4])
        d.point((x-1,y-1),fill=BRASS[6]);d.point((x+1,y+1),fill=BRASS[2])
    else:
        d.rectangle((x,y,x+2,y+2),fill=BRASS[1]);d.line((x,y,x+1,y),fill=BRASS[4])


def wall(theme):
    rng=Random(7154+theme);p=ROCK[theme];im=Image.new('RGB',(64,64),p[0]);d=ImageDraw.Draw(im)
    if theme==0:
        # Continuous battlement cap, recessed faceted blind arch, paired pilasters.
        for i,col in enumerate(['#344440','#445755','#63736a','#5b6961','#45564f','#384843','#293c3d','#916e49','#c39b69','#674f3e']):
            d.rectangle((0,i*1.6,63,i*1.6+2),fill=col)
        d.rectangle((0,17,63,56),fill='#243438')
        for x in (0,32):
            d.rectangle((x+2,18,x+29,49),fill='#344745')
            poly(d,[(x+5,46),(x+5,29),(x+15,20),(x+26,29),(x+26,46)],'#22363a','#56665b')
            d.line([(x+7,44),(x+7,30),(x+15,23),(x+24,30)],fill='#8a7959')
            d.line([(x+14,43),(x+14,32),(x+17,28)],fill='#435853')
            d.line([(x+18,42),(x+18,32)],fill='#314846')
        for x in (0,32,63):
            d.rectangle((x-2,17,x+2,53),fill='#59665a');d.line((x-2,18,x-2,52),fill='#8f876a');d.line((x+2,19,x+2,54),fill='#2b3937')
            d.rectangle((x-3,44,x+3,47),fill=BRASS[2]);d.line((x-3,44,x+3,44),fill=BRASS[4])
        for y,col in [(49,'#27383b'),(51,'#706d58'),(53,'#344542'),(56,'#243339'),(58,'#506056'),(60,'#2c393b'),(62,'#1d292f')]:d.rectangle((0,y,63,y+1),fill=col)
        for x in (7,55):rivet(d,x,6)
    elif theme==1:
        # Tuff terrace with light wind-cut upper face and stacked ash-brick foundations.
        d.rectangle((0,0,63,63),fill='#463e40')
        for j,(y,h) in enumerate([(0,14),(14,12),(26,16),(42,11),(53,8)]):
            ox=(j%2)*15
            for x in range(-ox,64,31):
                c=['#a18a70','#8d755f','#796358','#756056','#69574f'][j]
                cutstone(d,(x,y,x+30,y+h-1),c,mix(c,'#d9b78c',.48),mix(c,'#463c40',.64),rng)
                for k in range(5):
                    xx=x+3+rng.randrange(23); yy=y+2+rng.randrange(max(1,h-4));d.line((xx,yy,xx+3,yy),fill=mix(c,'#6a5551',.3))
        d.line([(0,8),(10,9),(20,6),(34,7),(48,5),(63,7)],fill='#b39a79')
        for x in (5,34):
            d.line([(x,29),(x+4,33),(x+9,29)],fill='#6d5a50');d.line([(x,28),(x+4,32),(x+9,28)],fill='#ac8d69')
    else:
        # An obsidian lip. Pillars of fractured lava expose a dull red glow in deep gaps.
        d.rectangle((0,0,63,63),fill='#251f2a')
        xs=[-3,10,22,36,49,65]
        for i,(l,r) in enumerate(zip(xs,xs[1:])):
            top=[13,9,15,12,10][i];end=[52,56,48,55,50][i]
            poly(d,[(l+1,top),(r-5,top-3),(r-1,top+1),(r-3,end-3),(l+5,end+2),(l+1,end)],'#48414b')
            poly(d,[(l+1,top),(l+4,top-2),(l+5,end-1),(l+2,end)],'#61545c')
            poly(d,[(r-5,top-3),(r-1,top+1),(r-3,end-3),(r-6,end)],'#332b38')
            d.line([(l+4,top+8),(l+6,top+16),(l+4,end-4)],fill='#4e454f')
            if i in (0,3):d.line([(r-1,33),(r-3,39),(r-4,46)],fill='#88563e')
        d.polygon([(0,0),(63,0),(63,9),(52,8),(42,13),(29,10),(19,14),(9,9),(0,12)],fill='#6e5f63')
        d.line([(0,9),(9,7),(20,12),(28,8),(42,11),(52,7),(63,8)],fill='#9a796e')
        d.line((0,2,63,2),fill='#75666c')
        d.polygon([(0,58),(14,55),(24,58),(43,53),(54,56),(63,54),(63,63),(0,63)],fill='#342a33')
        for x in (3,23,42,55):d.line((x,59,x+4,58),fill='#67514e')
    return im


def machine(theme):
    im=floors(theme,1);d=ImageDraw.Draw(im)
    dark,mid,lit=[('#293e40','#66857a','#a9b49b'),('#5c4740','#987b60','#ceb38a'),('#322e3a','#655563','#968283')][theme]
    emit=[('#1e696c','#59b8a9','#d5f1c9'),('#76502d','#d5a54f','#f4e3a7'),('#8d443a','#ec8547','#ffe1a0')][theme]
    # Cast shadow, hexagonal stone plinth, top-lit cut bevels.
    d.ellipse((7,42,61,60),fill=mix(dark,'#18232b',.65))
    shape=[(7,42),(17,34),(44,32),(55,39),(55,48),(42,55),(19,55),(7,49)]
    poly(d,shape,dark,'#22282f')
    poly(d,[(7,41),(18,33),(44,32),(55,38),(46,46),(19,50)],mid,lit)
    d.line([(9,45),(20,52),(43,49),(54,42)],fill=mix(mid,lit,.3))
    if theme==1:
        # Ashlander tuning frame. A beaten bronze gong hangs clear of the carved posts.
        for x in (11,43):
            poly(d,[(x,42),(x+1,19),(x+5,16),(x+8,19),(x+7,43),(x+3,45)],'#6a5246','#483d3b')
            d.line([(x+2,40),(x+3,21),(x+5,19)],fill='#ba9970',width=2)
            d.line([(x,27),(x+7,26)],fill='#b88d5d',width=2)
        poly(d,[(11,19),(14,12),(21,10),(33,11),(45,8),(52,12),(50,17),(39,16),(21,18)],'#88694f','#4c4140')
        d.line([(14,15),(21,12),(32,13),(45,10),(49,12)], fill='#d1b38b', width=2)
        for x in (25,37):d.line([(x,15),(x,22)],fill='#413c3a',width=2)
        d.ellipse((18,20,45,43),fill='#493e3a',outline='#332f33')
        d.ellipse((17,18,44,41),fill='#a1774d',outline='#433937')
        rings(d,30,29,12,10,['#ddb47d','#936943','#b08c5e','#966d4b'])
        d.ellipse((24,23,36,35),fill='#765743',outline='#dbb983')
        d.ellipse((27,25,33,32),fill='#ca9b60');d.line((28,26,30,25),fill='#f0d7a1')
        d.line([(22,39),(23,43),(21,45)],fill='#8f4839',width=2)
        d.line([(39,37),(41,42),(40,45)],fill='#af684b',width=2)
        return im
    if theme==2:
        # Volcanic pressure kiln. A raked chimney silhouette and red ceramic louvers.
        poly(d,[(17,43),(16,28),(22,18),(38,15),(47,22),(49,41),(43,46),(26,48)],'#403943','#26252e')
        poly(d,[(19,28),(22,20),(31,17),(36,17),(32,24),(26,27)],'#78635d')
        poly(d,[(36,22),(45,21),(49,28),(48,42),(39,44)],'#39313a')
        poly(d,[(24,27),(32,24),(40,27),(42,37),(37,42),(26,42),(22,38)],'#302a33','#ac7852')
        for x,h in [(25,6),(29,10),(33,12),(37,7)]:
            d.line([(x,38),(x,38-h)],fill='#a6513e',width=3)
            d.line([(x,37),(x,39-h)],fill='#ed8f51')
        d.line([(21,39),(26,43),(39,42),(45,38)],fill='#ad7c55',width=2)
        for x,y,h in [(18,25,13),(38,20,13),(43,23,9)]:
            d.rectangle((x,y-h,x+5,y),fill='#4c4248',outline='#302b34')
            d.line((x+1,y-h+1,x+1,y-2),fill='#986c55')
            d.ellipse((x-1,y-h-2,x+6,y-h+2),fill='#b87a52',outline='#423139')
            d.line((x+1,y-h,x+4,y-h),fill='#452e35')
        return im
    # Vertical flutes read as sculptural depth, even at half the resolution.
    d.ellipse((14,28,49,49),fill=BRASS[1])
    d.rectangle((14,23,49,39),fill=BRASS[2])
    for x,col in [(15,BRASS[4]),(18,BRASS[3]),(23,BRASS[1]),(26,JADE[1]),(33,BRASS[1]),(40,BRASS[3]),(45,BRASS[1])]:
        d.line((x,29,x,42-abs(x-32)//5),fill=col,width=2)
    d.ellipse((10,12,52,36),fill=BRASS[1]);d.ellipse((10,10,52,33),fill=BRASS[4],outline=BRASS[0])
    rings(d,31,21,19,10,[BRASS[6],BRASS[3],BRASS[2]])
    d.ellipse((17,13,45,29),fill=JADE[1] if theme==0 else dark)
    for i in range(10):
        a=tau*i/10
        x,y=31+int(14*cos(a)),21+int(8*sin(a))
        d.line((x,y,x+int(4*cos(a+.8)),y+int(2*sin(a+.8))),fill=BRASS[5],width=2)
    d.ellipse((23,13,39,26),fill=BRASS[1],outline=BRASS[4]);d.ellipse((26,14,36,23),fill=emit[0]);d.ellipse((27,15,34,20),fill=emit[1]);d.line((29,15,32,15),fill=emit[2])
    for x,y in [(16,32),(45,31),(11,44),(48,44)]:rivet(d,x,y,True)
    if theme==1:
        d.line([(12,26),(8,29),(8,35),(12,38)],fill='#d1b28a',width=2)
        d.line([(48,27),(53,30),(53,35)],fill='#9d7352',width=2)
    if theme==2:
        for x in (24,30,36):d.line((x,33,x,39),fill=emit[1]);d.point((x,35),fill=emit[2])
    return im


def beacon(theme):
    im=floors(theme,2);d=ImageDraw.Draw(im)
    gl=[['#153b42','#2c8985','#77d3b9','#d9f3c7'],['#594733','#ab8046','#e4c078','#fff0bc'],['#672f35','#c45233','#f7974b','#ffdf91']][theme]
    # Low plaque: small lantern reads as a light source, not a full wall.
    d.ellipse((11,38,53,50),fill=mix(ROCK[theme][0],'#151d24',.5));poly(d,[(11,39),(32,30),(50,37),(50,42),(29,49),(11,45)],BRASS[1])
    poly(d,[(11,38),(31,29),(50,36),(29,46)],BRASS[2],BRASS[4])
    poly(d,[(17,38),(31,32),(44,36),(29,42)],gl[0],BRASS[1])
    # Ribbed brass collar and a bevelled prism, different low-frequency silhouette per biome.
    if theme==0:
        d.line([(21,35),(19,23),(25,16)],fill=BRASS[1],width=4);d.line([(21,33),(20,23),(25,18)],fill=BRASS[4],width=2)
        d.line([(40,34),(43,22),(39,16)],fill=BRASS[1],width=4);d.line([(40,33),(43,22),(40,18)],fill=BRASS[3],width=2)
        poly(d,[(30,10),(38,19),(35,34),(30,38),(25,32),(24,20)],gl[0],BRASS[1])
        poly(d,[(30,12),(32,19),(30,34),(26,31),(26,20)],gl[2]);poly(d,[(32,19),(36,20),(34,32),(30,35)],gl[1]);d.line((28,20,29,15),fill=gl[3],width=2)
    elif theme==1:
        d.line([(20,37),(22,18),(28,12),(34,12),(38,17),(39,35)],fill=BRASS[2],width=3)
        d.line([(22,32),(24,18),(28,14)],fill=BRASS[5])
        poly(d,[(28,18),(34,18),(38,25),(36,31),(31,34),(26,31),(25,25)],gl[1],gl[0]);poly(d,[(29,19),(32,19),(31,30),(28,29),(27,25)],gl[2])
        d.rectangle((26,31,36,33),fill=BRASS[3]);d.point((29,22),fill=gl[3])
    else:
        poly(d,[(19,34),(43,33),(40,40),(23,41)],BRASS[2],BRASS[1])
        poly(d,[(23,33),(25,26),(29,22),(30,13),(35,20),(35,25),(40,21),(39,32),(34,37),(27,37)],gl[1],gl[0])
        poly(d,[(27,33),(30,25),(32,20),(33,28),(35,26),(35,33),(31,36)],gl[2]);d.line((30,33,32,27),fill=gl[3],width=2)
    return im


def atlas():
    out=Image.new('RGB',(384,192))
    for j in range(3):
        for i,cell in enumerate([floors(j,k) for k in range(3)]+[wall(j),machine(j),beacon(j)]):
            out.paste(cell,(64*i,64*j))
    return out

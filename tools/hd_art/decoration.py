"""Small wall furnishings, four original silhouettes per material.
Only the occupied tile carries art; magenta remains transparent."""
from PIL import Image,ImageDraw
from .terrain import poly,rivet,rings,BRASS,JADE

KEY=(255,0,255)


def bronze(d,k):
    if k==0:  # Junction box with two separate pipe runs, chipped verdigris and pressure dial.
        d.rectangle((15,18,44,48),fill='#25383b',outline='#17282f')
        d.rectangle((18,20,42,45),outline='#847957')
        for x,y,b in [(19,8,45),(34,22,55)]:
            d.line([(x,y),(x,y+11),(x+6,y+16),(x+6,b)],fill='#2d302f',width=8)
            d.line([(x-1,y),(x-1,y+11),(x+5,y+16),(x+5,b)],fill='#9a7951',width=5)
            d.line([(x-2,y),(x-2,y+11),(x+4,y+16),(x+4,b-1)],fill='#c19f6b')
            for yy in (y+3,b-3):
                xx=x if yy<b-4 else x+6;d.rectangle((xx-4,yy,xx+3,yy+2),fill='#5b6255',outline='#3e514d')
        d.ellipse((23,17,40,33),fill=BRASS[1],outline=BRASS[4]);d.ellipse((26,20,37,30),fill='#a1b29d',outline='#3b5250')
        d.line([(32,27),(34,22)],fill='#394445',width=2);d.point((29,22),fill='#e8cc8d')
    elif k==1:  # Patinated storage canister; little sealed vessel beside it.
        for x,y,w,h in [(27,23,20,26),(14,33,13,16)]:
            d.ellipse((x-2,y+h-5,x+w+3,y+h+3),fill='#253034')
            poly(d,[(x+2,y+3),(x+w-2,y+3),(x+w,y+8),(x+w-2,y+h-3),(x+w-5,y+h),(x+4,y+h),(x+1,y+h-3),(x,y+7)],'#46625a','#273b3c')
            d.line([(x+3,y+8),(x+4,y+h-4)],fill='#72907a',width=2)
            d.ellipse((x,y,x+w,y+9),fill='#96794e',outline='#3a423c')
            rings(d,x+w//2,y+4,w//2-2,3,[BRASS[5],BRASS[2]])
            d.line([(x+2,y+h-6),(x+6,y+h-4),(x+w-3,y+h-5)],fill=BRASS[3],width=2)
    elif k==2:  # A Guild pennant: original stepped key emblem.
        d.line((11,13,53,13),fill='#2b2b30',width=4);d.line((12,12,52,12),fill=BRASS[4],width=2)
        for x in (13,50):rivet(d,x,12,True)
        poly(d,[(20,14),(44,14),(44,45),(38,42),(32,52),(27,43),(20,47)],'#30545a','#213538')
        poly(d,[(23,15),(29,15),(25,40),(22,43)],'#46716d');poly(d,[(35,16),(40,16),(37,40),(34,45)],'#274749')
        d.line([(21,16),(21,43)],fill='#b29462');d.line([(43,15),(43,42)],fill='#83734f')
        d.line([(27,26),(31,20),(37,26),(31,32),(27,26),(31,26),(31,37)],fill='#d3b480',width=2)
    else:  # Salvager's discarded wheel, wrench fragment and a rolled plan.
        d.ellipse((9,39,49,53),fill='#2a3233')
        d.ellipse((10,33,33,49),fill='#775c46',outline='#373332');rings(d,21,40,9,6,[BRASS[4],BRASS[2]])
        d.ellipse((15,36,26,44),fill='#364744',outline='#b18b5f')
        for x,y in [(10,36),(22,31),(30,39),(19,47)]:d.rectangle((x,y,x+3,y+2),fill=BRASS[3])
        poly(d,[(32,40),(47,36),(50,40),(34,44)],'#b6a384','#584c43');d.line([(39,38),(40,42)],fill='#715441',width=2)
        d.line([(33,47),(45,45),(48,42)],fill='#71827a',width=2)


def ash(d,k):
    if k==0:  # Tarred wind post with cross ties.
        d.ellipse((10,48,50,54),fill='#534a47')
        for x,h in [(19,25),(29,14),(40,20)]:
            poly(d,[(x-3,49),(x-2,h),(x+1,h-3),(x+4,h+1),(x+2,49)],'#775d4b','#504542')
            d.line([(x-1,47),(x,h+2)],fill='#ad8965',width=2)
        d.line([(15,30),(44,23)],fill='#56463e',width=6);d.line([(15,28),(45,22)],fill='#b09773',width=2)
        for x,y in [(20,27),(30,24),(41,22)]:d.line([(x-2,y-2),(x+2,y+3),(x-1,y+2)],fill='#d5b883')
        poly(d,[(37,25),(44,23),(44,35),(40,33),(37,36)],'#8b504c')
    elif k==1:  # Two slip-painted earthenware jars with an open, dark mouth.
        for x,y,w,h,c in [(30,22,18,27,'#91705d'),(14,32,17,19,'#b17f5a')]:
            d.ellipse((x-2,y+h-2,x+w+4,y+h+3),fill='#574d4a')
            poly(d,[(x+5,y),(x+w-5,y),(x+w-5,y+5),(x+w-1,y+9),(x+w,y+h-7),(x+w-4,y+h-1),(x+5,y+h),(x+1,y+h-4),(x,y+10),(x+5,y+5)],c,'#644e46')
            d.line([(x+2,y+10),(x+3,y+h-6)],fill='#d2a27b',width=2)
            d.ellipse((x+3,y-1,x+w-3,y+4),fill='#4e4240',outline='#c6a381')
            d.line([(x+2,y+h-9),(x+6,y+h-7),(x+w-2,y+h-8)],fill='#704742',width=2)
            d.line([(x+4,y+h-5),(x+8,y+h-8),(x+12,y+h-5)],fill='#dfba8b')
    elif k==2:  # A dry wind tree with knots of scarlet and pale prayer ribbons.
        d.ellipse((13,48,47,54),fill='#574b47')
        branches=[[(27,50),(32,36),(32,24),(36,14),(41,5)],[(32,31),(24,25),(16,24),(11,19)],[(33,25),(41,21),(47,15),(50,12)],[(24,25),(22,16)],[(37,14),(34,9)]]
        for j,q in enumerate(branches):
            d.line(q,fill='#543e3a',width=4 if j==0 else 3);d.line([(x-1,y) for x,y in q],fill='#b09174')
        for x,y,dy,c in [(17,24,11,'#aa6959'),(40,20,12,'#ccb58d'),(45,17,7,'#935858')]:
            poly(d,[(x,y),(x+2,y),(x+3,y+dy-3),(x+1,y+dy),(x,y+dy-2)],c)
    else:  # Travel basket, woven lid and two small folded blankets.
        poly(d,[(14,41),(32,36),(47,41),(47,49),(31,54),(14,48)],'#725547','#4b4240')
        for x in range(18,44,4):d.line([(x,43),(x,48)],fill='#a27d5c')
        poly(d,[(12,39),(30,34),(46,39),(30,46)],'#b59773','#5d4c44')
        for off in (0,5,9):d.line([(17+off,39),(29+off,42)],fill='#8b6e52')
        poly(d,[(27,34),(39,30),(50,34),(49,39),(36,42),(27,39)],'#8a5957','#57474a');d.line([(30,36),(38,38),(48,35)],fill='#c09076')


def volcanic(d,k):
    if k==0:  # Slag vent, low and broken; glow is confined inside the cracks.
        poly(d,[(8,43),(15,37),(20,28),(27,26),(31,18),(43,20),(47,34),(54,42),(49,50),(29,53),(14,49)],'#3e3641','#2c2831')
        poly(d,[(14,42),(23,33),(25,27),(32,21),(39,22),(35,28),(29,34),(25,43)],'#736163')
        poly(d,[(26,32),(33,25),(40,24),(42,28),(33,31)],'#422d35','#a26a51')
        d.line([(32,30),(30,35),(33,37),(29,45),(26,48)],fill='#b76246',width=2);d.line([(30,35),(32,37),(30,40)],fill='#f19a5e')
        d.line([(38,32),(40,38),(38,46)],fill='#5a4951')
    elif k==1:  # Smoky quartz in a cold shadow; scarlet at the root, never full neon.
        d.ellipse((9,43,54,53),fill='#312c36')
        for x,y,sz,c1,c2,c3 in [(17,44,15,'#655065','#8f727d','#b69a94'),(32,44,28,'#665269','#a1858b','#ccb3a1'),(44,47,18,'#5d4e66','#877488','#ab9b9e')]:
            poly(d,[(x-4,y-4),(x-7,y-sz+4),(x-4,y-sz),(x,y-sz-2),(x+4,y-sz+3),(x+5,y-3),(x,y)],c1,'#3b3444')
            poly(d,[(x-5,y-sz+4),(x-1,y-sz),(x+1,y-4),(x-2,y-2)],c2)
            d.line([(x-4,y-sz+3),(x-1,y-sz+1),(x+1,y-sz+2)],fill=c3)
            d.line([(x-4,y-2),(x+2,y-1)],fill='#a06252')
    elif k==2:  # Jagged pillars, lean into the prevailing wind.
        for x,y,w,h in [(13,49,13,24),(26,48,15,37),(39,51,13,25)]:
            poly(d,[(x,y-2),(x+1,y-h+6),(x+6,y-h),(x+w,y-h+3),(x+w-1,y-2),(x+5,y+2)],'#4b4452','#292732')
            poly(d,[(x+1,y-3),(x+2,y-h+6),(x+6,y-h+1),(x+7,y-h+5),(x+5,y-1)],'#6b6069')
            d.line([(x+2,y-h+5),(x+6,y-h+1),(x+w-2,y-h+3)],fill='#9d8680')
            d.line([(x+8,y-h+10),(x+7,y-h+15),(x+9,y-7)],fill='#393440')
    else:  # Split basalt with dull copper inclusions.
        for x,y,w in [(9,42,16),(26,37,19),(38,46,16),(20,49,9)]:
            poly(d,[(x,y+3),(x+3,y-2),(x+w-4,y-4),(x+w,y),(x+w-3,y+6),(x+6,y+7)],'#514653','#332d38')
            d.line([(x+2,y+1),(x+5,y-2),(x+w-5,y-3)],fill='#7c676b')
            d.line([(x+6,y+4),(x+9,y+1),(x+w-4,y)],fill='#9d6754')


def atlas():
    out=Image.new('RGB',(256,192),KEY)
    for y,paint in enumerate((bronze,ash,volcanic)):
        for x in range(4):
            cell=Image.new('RGB',(64,64),KEY);paint(ImageDraw.Draw(cell),x)
            out.paste(cell,(64*x,64*y))
    return out

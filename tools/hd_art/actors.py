"""Original 64px actors. Distinct directional silhouettes on opaque magenta.
The sheets never depend on existing art or on system fonts."""
from PIL import Image,ImageDraw,ImageOps

KEY = (255,0,255)
INK='#202530'
BROWN=['#392e34','#59413b','#805847','#ac7853','#d5a267']
GOLD=['#3c3131','#72503c','#ab794f','#d7a665','#f0ce84']
TEAL=['#1b303a','#244953','#326269','#578686','#8ab0a0']
MAROON=['#352a38','#533541','#78424c','#a45a58','#c98a71']
BLUE=['#202c3d','#29445a','#3e6479','#638797','#a2b9ae']
COPPER=['#332e36','#5c4240','#855a47','#b67e53','#d8a366']
IVORY=['#4b4143','#76645b','#a39379','#c7b795','#e5d6ae']
ASH=['#34333d','#51515a','#787271','#aaa08c','#d2c1a8']
SKIN={'hero':['#69433c','#925a48','#bb8061','#dfaa80'],
      'dwemer':['#654239','#88593e','#b78153','#d5af80'],
      'chimer':['#765038','#9d713e','#c29a59','#e3bf7b'],
      'artisan':['#604141','#895b4f','#b48263','#d9af84']}
HAIR=['#2d2932','#41333a','#654942','#956954']


class Pixel:
    def __init__(self):
        self.im=Image.new('RGB',(64,64),KEY);self.d=ImageDraw.Draw(self.im);self.off=0
    def p(self,xy,c,edge=None):
        pts=[(x,y+self.off) for x,y in xy];self.d.polygon(pts,fill=c)
        if edge: self.d.line(pts+[pts[0]],fill=edge)
    def line(self,xy,c,w=1):
        self.d.line([(x,y+self.off) for x,y in xy],fill=c,width=w)
    def box(self,x,y,r,b,c):
        self.d.rectangle((x,y+self.off,r,b+self.off),fill=c)
    def oval(self,x,y,r,b,c,edge=None):
        self.d.ellipse((x,y+self.off,r,b+self.off),fill=c,outline=edge)
    def dot(self,x,y,c):self.d.point((x,y+self.off),fill=c)


def boot(p,x,y,w,front,light,back=False):
    """Chunky leather soles anchor walking feet at y=56."""
    foot=x+(1 if front else -1)
    p.p([(x,y-9),(x+w-1,y-9),(x+w-1,y-3),(foot+w+1,y-2),(foot+w+1,y),(x-1,y),(x-1,y-3)],BROWN[0],INK)
    p.box(x+1,y-8,x+w-2,y-4,BROWN[1])
    p.line([(x+1,y-7),(x+w-2,y-7)],light[2]);p.line([(x,y-2),(foot+w,y-2)],BROWN[2])
    if not back:p.line([(x+2,y-3),(x+w-1,y-3)],BROWN[3])


def baselegs(p,kind,side,back,stride):
    slim=kind=='chimer'; width=5 if slim else 7
    if side:legs=[(29-stride*3,53-stride),(32+stride*3,55+stride)]
    else:legs=[(22-stride,55+stride*2),(34+stride,55-stride*2)]
    for j,(x,bottom) in enumerate(legs):
        p.p([(x,36),(x+width+1,36),(x+width,bottom-5),(x+1,bottom-4)],ASH[1] if j else '#49454b',INK)
        p.line([(x+2,40),(x+2,bottom-8)],ASH[2] if j==0 else ASH[1])
        boot(p,x,bottom,width,side,BROWN,back)


def arm(p,x,y,side,step,cloth,skin,plate=False):
    shift=step if side else 0
    p.p([(x+1,y),(x+6,y),(x+7+shift,y+6),(x+5+shift,y+12),(x+shift,y+13),(x-1,y+7)],cloth[1],INK)
    p.p([(x+1,y+1),(x+4,y+1),(x+4+shift,y+5),(x+1+shift,y+8)],cloth[3])
    p.line([(x+1+shift,y+7),(x+5+shift,y+6)],cloth[2])
    p.p([(x+shift,y+9),(x+5+shift,y+8),(x+5+shift,y+14),(x+2+shift,y+16),(x+shift,y+15)],GOLD[2] if plate else BROWN[1],INK)
    p.line([(x+shift+1,y+10),(x+shift+4,y+9)],GOLD[3] if plate else BROWN[3])
    p.p([(x+1+shift,y+14),(x+4+shift,y+13),(x+5+shift,y+16),(x+3+shift,y+18),(x+1+shift,y+17)],skin[1],INK)
    p.line([(x+2+shift,y+14),(x+3+shift,y+15)],skin[3])


def face(p,kind,side,back):
    skin=SKIN[kind]
    # A neck profile and cheek plane, rather than a square with two dots.
    p.p([(27,18),(36,18),(36,25),(32,28),(27,24)],skin[1],INK)
    if side:
        p.p([(27,9),(35,8),(39,12),(39,15),(42,17),(39,18),(39,21),(36,24),(31,23),(26,18)],skin[2],INK)
        p.p([(26,11),(31,11),(31,16),(34,21),(36,22),(34,23),(28,21),(25,16)],skin[1])
        p.line([(35,14),(38,14)],HAIR[1]);p.dot(37,16,INK);p.dot(39,17,skin[3]);p.line([(35,20),(37,20)],skin[0])
    elif not back:
        p.p([(25,10),(30,7),(36,8),(39,12),(38,19),(35,23),(30,24),(26,21),(24,16)],skin[2],INK)
        p.p([(25,15),(28,16),(28,20),(32,23),(29,22),(25,20)],skin[1])
        p.line([(27,14),(30,15)],HAIR[1]);p.line([(34,15),(36,14)],HAIR[1])
        p.dot(29,16,INK);p.dot(35,16,INK);p.line([(32,15),(31,18),(33,18)],skin[3]);p.line([(30,21),(33,21)],skin[0])


def cloak(p,side,back,stride):
    # Long split outer cloak for hero, with asymmetric folds and a travelling satchel.
    if side:
        p.p([(27,21),(35,21),(39,28),(37,37),(39,44),(33,44),(30,42),(22,46),(17-stride,42),(22,32),(22,25)],TEAL[1],INK)
        p.p([(25,23),(30,25),(26,36),(22,42),(19,42),(23,31)],TEAL[3])
        p.p([(29,27),(34,24),(35,35),(32,43),(28,42)],TEAL[2])
        p.line([(25,28),(23,35),(20,40)],TEAL[4]);p.line([(34,29),(32,40)],TEAL[0])
    else:
        p.p([(24,22),(31,20),(38,22),(42,27),(42,35),(46+stride,43),(39,46),(34,43),(31,46),(24,44),(18-stride,46),(17,42),(21,33),(19,29)],TEAL[1],INK)
        p.p([(24,24),(30,23),(28,31),(23,41),(20,43),(22,33)],TEAL[3])
        p.p([(30,25),(36,22),(38,25),(36,34),(36,41),(31,44),(28,39)],TEAL[2])
        p.line([(25,26),(24,31),(21,38)],TEAL[4]);p.line([(40,30),(38,38),(40,42)],TEAL[0])
        if back:
            p.line([(28,26),(30,28),(28,38)],TEAL[1]);p.line([(25,41),(28,42)],TEAL[3])
    if not back:
        p.line([(36,24),(33,29),(24,39)],BROWN[0],3);p.line([(36,24),(28,34),(24,38)],BROWN[3])
    px=25 if side else 21
    p.p([(px,36),(px+6,35),(px+8,37),(px+7,42),(px+1,43),(px-1,41)],BROWN[2],INK);p.line([(px,37),(px+3,39),(px+7,37)],BROWN[3]);p.dot(px+3,40,GOLD[4])


def hero(p,side,back,stride):
    skin=SKIN['hero'];arm(p,32 if side else 17,26+stride,side,-stride,TEAL,skin)
    cloak(p,side,back,stride)
    arm(p,31 if side else 39,26-stride,side,stride*2,TEAL,skin)
    face(p,'hero',side,back)
    if back:
        p.p([(23,21),(22,13),(24,8),(29,5),(36,6),(40,10),(41,19),(37,23),(34,26),(26,24)],TEAL[1],INK)
        p.p([(24,16),(25,9),(30,6),(34,7),(29,11),(28,17),(26,20)],TEAL[3]);p.line([(29,7),(32,7)],TEAL[4]);p.line([(35,9),(38,14),(38,19)],TEAL[2])
        p.p([(23,22),(30,23),(37,21),(39,25),(33,27),(24,26)],MAROON[2],INK);p.line([(25,23),(30,25),(36,23)],'#c57b57')
        # A rolled chart lashed horizontally to the pack.
        p.p([(26,29),(34,27),(37,29),(36,33),(28,35),(25,33)],BROWN[2],INK);p.line([(27,30),(34,28)],IVORY[3]);p.line([(29,30),(30,34)],BROWN[0])
    elif side:
        p.p([(22,19),(21,13),(24,8),(29,5),(36,6),(40,10),(41,13),(35,12),(30,15),(30,20),(26,23)],TEAL[1],INK)
        p.p([(22,15),(24,9),(29,6),(35,7),(29,10),(26,16)],TEAL[3]);p.line([(29,7),(35,8),(39,11)],TEAL[4])
        p.p([(28,20),(35,22),(39,20),(38,24),(33,27),(27,25)],MAROON[2],INK);p.line([(30,22),(35,23),(38,21)],'#d49365')
    else:
        p.p([(22,20),(21,14),(24,8),(30,5),(36,6),(40,10),(41,17),(39,21),(36,21),(37,16),(35,11),(29,12),(26,15),(26,21)],TEAL[1],INK)
        p.line([(23,17),(23,13),(25,9),(30,7),(35,8),(39,12)],TEAL[3],2);p.line([(26,9),(30,7),(34,7)],TEAL[4])
        p.p([(24,21),(29,23),(34,23),(39,20),(39,24),(33,28),(27,26),(25,31),(23,30)],MAROON[2],INK);p.line([(25,22),(31,24),(36,23)],'#d69768')


def apron(p,kind,side,back,stride):
    smith=kind=='dwemer'; cloth=ASH if smith else BLUE;skin=SKIN[kind]
    arm(p,32 if side else 15,25+stride,side,-stride,cloth,skin,smith)
    p.p([(23,21),(33,20),(39,22),(43,27),(41,34),(42,43),(37,46),(28,44),(21,46),(19,42),(21,34),(18,28)],cloth[1],INK)
    p.p([(23,23),(30,22),(28,32),(25,42),(22,43),(22,33)],cloth[3])
    p.line([(25,25),(25,31)],cloth[4]);p.line([(36,25),(39,28),(37,38)],cloth[2],2)
    if smith:
        # Riveted brass gorget and the high collar give the Guild its distinctive mass.
        p.p([(21,24),(29,21),(38,23),(42,26),(40,30),(34,28),(27,30),(20,29)],COPPER[2],INK)
        p.line([(21,25),(28,23),(32,24),(37,23),(40,25)],GOLD[4])
        for x,y in [(23,27),(37,26)]:p.dot(x,y,GOLD[4])
    if not back:
        x=28 if side else 24
        p.p([(x+1,26),(x+8,24),(x+11,31),(x+10,38),(x+11,44),(x+6,46),(x,43),(x-1,36)],BROWN[2],INK)
        p.p([(x+1,28),(x+4,27),(x+3,40),(x+1,42)],BROWN[3]);p.line([(x+1,35),(x+9,34)],BROWN[0],2);p.dot(x+5,35,GOLD[4])
        if not smith:
            p.line([(x+6,29),(x+7,32)],'#bf9973');p.line([(x+3,39),(x+7,40)],'#ac8a66')
    else:
        p.line([(21,24),(38,37)],BROWN[1],3);p.line([(21,24),(38,36)],BROWN[3]);p.line([(37,23),(24,36)],BROWN[1],3);p.dot(30,30,GOLD[3])
    arm(p,32 if side else 40,25-stride,side,stride*2,cloth,skin,smith)
    if smith:
        sx=34 if side else 39
        p.p([(sx-3,24-stride),(sx+1,21-stride),(sx+6,22-stride),(sx+8,27-stride),(sx+4,30-stride),(sx-2,28-stride)],COPPER[2],INK)
        p.line([(sx-2,24-stride),(sx+1,22-stride),(sx+5,23-stride)],GOLD[3],2)
    face(p,kind,side,back)
    if smith:
        if back:
            p.p([(24,19),(23,11),(26,7),(34,5),(39,9),(40,15),(38,20),(36,23),(28,23)],HAIR[2],INK)
            for x in (26,30,34):p.line([(x,10),(x+1,15),(x,20)],HAIR[1])
            p.line([(24,12),(28,9),(36,8),(39,10)],GOLD[3],2)
        elif side:
            p.p([(24,18),(23,11),(26,7),(34,6),(39,10),(38,13),(31,12),(29,17),(29,21)],HAIR[2],INK)
            p.line([(25,11),(30,9),(37,9)],GOLD[3],2)
            p.p([(29,16),(33,18),(38,19),(40,18),(40,22),(36,27),(31,28),(30,23)],HAIR[2],INK);p.line([(33,20),(35,21),(33,25)],COPPER[4]);p.line([(37,20),(38,21),(35,25)],GOLD[2])
        else:
            p.p([(23,15),(23,11),(26,7),(33,5),(38,8),(40,13),(37,13),(34,10),(29,10),(26,14)],HAIR[2],INK)
            p.line([(25,10),(29,8),(35,8),(38,10)],GOLD[3],2)
            p.p([(24,17),(27,18),(31,20),(34,19),(38,17),(39,22),(36,25),(34,28),(31,29),(28,26),(25,25)],HAIR[2],INK)
            for x in [27,31,35]:
                y=20+int(x==31);p.line([(x,y),(x+1,y+3),(x,y+5)],COPPER[3]);p.dot(x,y+4,GOLD[3])
    else:
        # Sculpted cap and turquoise-glass goggles pushed onto the brow.
        p.p([(23,16),(23,10),(26,6),(33,5),(38,7),(40,12),(40,14),(34,12),(30,12),(26,16)],BROWN[2],INK);p.line([(25,10),(28,7),(34,7)],BROWN[3])
        p.line([(24,13),(30,10),(39,11)],BROWN[0],3)
        if back:
            p.p([(24,14),(38,12),(38,20),(35,23),(26,21)],HAIR[2],INK);p.line([(24,15),(37,13)],GOLD[2])
        else:
            for x in ([35] if side else [27,34]):
                p.oval(x-2,9,x+3,14,GOLD[3],INK);p.box(x-1,10,x+1,12,TEAL[2]);p.dot(x-1,10,'#c7e4c4')
            if not side:p.line([(28,20),(30,19),(32,20),(34,19),(36,19)],HAIR[1])


def envoy(p,side,back,stride):
    skin=SKIN['chimer'];arm(p,32 if side else 19,25+stride,side,-stride,MAROON,skin)
    # Sharply broken ivory hem, indigo-wine underdress and a red woven shoulder sash.
    p.p([(25,21),(33,20),(38,22),(40,28),(37,34),(40,45),(42,49),(37,50),(32,48),(28,51),(21,48),(24,38),(24,31),(22,26)],MAROON[1],INK)
    p.p([(25,23),(30,21),(33,25),(31,34),(29,43),(25,47),(22,46),(26,35)],IVORY[3],INK)
    p.p([(34,24),(37,23),(39,28),(36,35),(40,46),(36,48),(31,43),(33,35)],IVORY[2])
    p.line([(26,26),(28,26),(25,38)],IVORY[4]);p.line([(33,31),(32,38),(34,44)],MAROON[3]);p.line([(26,44),(24,47)],GOLD[3],2)
    if not back:p.line([(26,23),(35,28),(37,27)],MAROON[3],3);p.dot(34,28,GOLD[4])
    else:p.p([(26,21),(35,20),(38,24),(32,32),(26,27)],MAROON[2],INK);p.line([(27,24),(32,29),(35,25)],GOLD[3])
    arm(p,32 if side else 37,25-stride,side,stride*2,IVORY,skin)
    face(p,'chimer',side,back)
    # High bound hair, long swept ears, glass bead; no crown copied from any game.
    p.oval(27,2,35,10,HAIR[1],INK);p.line([(28,5),(30,3),(32,3)],HAIR[3]);p.box(27,8,35,9,GOLD[3])
    if back:
        p.p([(25,19),(24,13),(26,9),(32,7),(37,9),(39,14),(37,20),(35,25),(31,27),(28,22)],HAIR[1],INK)
        p.line([(27,12),(30,10),(31,12),(29,19)],HAIR[3]);p.line([(35,11),(37,15),(34,23)],HAIR[2]);p.dot(32,23,GOLD[3])
    elif side:
        p.p([(25,19),(24,12),(28,8),(35,8),(39,11),(38,13),(34,12),(29,15),(28,21)],HAIR[1],INK)
        p.p([(31,16),(21,12),(25,18),(29,19)],skin[1],INK);p.line([(24,14),(29,16)],skin[3]);p.dot(28,19,GOLD[3]);p.dot(28,20,'#78a59b')
        p.line([(28,10),(32,9),(37,10)],GOLD[3]);p.dot(37,11,GOLD[4])
    else:
        p.p([(24,18),(24,12),(27,9),(31,7),(36,8),(39,11),(40,17),(37,18),(36,12),(33,11),(30,13),(27,13),(27,18)],HAIR[1],INK)
        for sx,ex in [(26,17),(37,45)]:
            p.p([(sx,15),(ex,12),(ex+(1 if ex<25 else -1),16),(sx,19)],skin[1],INK);p.line([(ex+1 if ex<25 else ex-1,14),(sx,16)],skin[3]);p.dot(sx,19,GOLD[3])
        p.line([(25,12),(29,10),(35,10),(38,12)],GOLD[3]);p.dot(32,11,'#8ebab0')


def construct(p,side,back,stride):
    # Compact boiler on long articulated legs; a mechanical creature, not a robed humanoid.
    legs=[(25,21-stride*2,50+stride*2),(37,37+stride*2,50-stride*2)] if not side else [(28,26-stride*4,50-stride),(35,34+stride*4,51+stride)]
    for hip,knee,y in legs:
        p.line([(hip,34),(knee+2,44),(knee,y+3)],INK,6);p.line([(hip,35),(knee+2,44)],COPPER[3],3)
        p.oval(knee-1,41,knee+5,47,COPPER[2],INK);p.dot(knee+1,43,GOLD[4])
        p.p([(knee-1,y),(knee+3,y-1),(knee+5,y+3),(knee+7,y+5),(knee-4,y+5),(knee-4,y+3)],COPPER[2],INK);p.line([(knee-2,y+2),(knee,y+1),(knee+3,y+1)],GOLD[3])
    p.off=stride!=0
    p.oval(18,18,44,41,COPPER[1],INK);p.oval(20,18,42,37,COPPER[2],INK)
    p.p([(21,23),(26,19),(32,18),(30,22),(24,26),(22,32),(20,29)],GOLD[3]);p.line([(24,21),(28,19),(31,19)],GOLD[4])
    p.line([(21,33),(28,37),(36,36),(41,31)],GOLD[3],2)
    if back:
        p.oval(25,21,38,34,TEAL[0],GOLD[3])
        for y in [24,27,30]:p.line([(27,y),(35,y-1)],COPPER[3],2)
        p.line([(21,25),(17,19),(18,14),(21,13)],COPPER[1],4);p.line([(19,18),(19,15),(22,14)],GOLD[3],2)
    else:
        cx=37 if side else 31;p.oval(cx-8,20,cx+8,34,GOLD[2],INK);p.oval(cx-5,22,cx+5,32,TEAL[0],GOLD[4])
        p.oval(cx-3,24,cx+3,30,'#61b7a3','#305b60');p.dot(cx-1,25,'#e1f3bb')
        for x in (25,37):p.dot(x,35,GOLD[4])
    # Heavy shoulders and counter-swinging narrow forearms.
    for j in (0,1):
        x=[15,43][j] if not side else [22,37][j];delta=(-stride if j else stride)
        p.oval(x-4,17+delta,x+6,28+delta,COPPER[2],INK);p.line([(x-2,22+delta),(x,19+delta),(x+3,19+delta)],GOLD[4])
        p.line([(x,28+delta),(x+delta,33+delta),(x+2*delta,39+delta)],INK,5);p.line([(x,28+delta),(x+delta,32+delta)],GOLD[3],2)
        p.oval(x+delta-2,31+delta,x+delta+2,35+delta,'#50565a',INK)
        p.line([(x+2*delta-1,37+delta),(x+2*delta-3,41+delta),(x+2*delta-1,43+delta)],COPPER[3],2);p.line([(x+2*delta+1,37+delta),(x+2*delta+3,40+delta)],GOLD[3],2)
    p.oval(23,9,39,22,COPPER[2],INK);p.line([(25,13),(28,11),(34,10),(37,12)],GOLD[4],2)
    if back:p.line([(25,17),(31,19),(37,17)],COPPER[0],2)
    else:
        a,b=(32,39) if side else (25,37)
        p.line([(a,16),(b,15)],TEAL[0],3);p.line([(a+1,16),(b-1,15)],'#a5e3c2');p.dot(b-2,15,'#edffd2')
    p.off=0


def sheet(kind):
    im=Image.new('RGB',(192,256),KEY)
    for direction in range(4):
        for frame,stride in enumerate((0,1,-1)):
            p=Pixel();side=direction in (1,3);back=direction==0
            if kind=='automaton':construct(p,side,back,stride)
            else:
                baselegs(p,kind,side,back,stride);p.off=int(bool(stride))
                if kind=='hero':hero(p,side,back,stride)
                elif kind=='chimer':envoy(p,side,back,stride)
                else:apron(p,kind,side,back,stride)
            cell=ImageOps.mirror(p.im) if direction==3 else p.im
            im.paste(cell,(64*frame,64*direction))
    return im

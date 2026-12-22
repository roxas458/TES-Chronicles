from pathlib import Path
p=Path(__file__).resolve().parents[1]/'games/lost-dwemer/assets'
W,H=48,30
def start():
 return [['#' if x in (0,W-1) or y in (0,H-1) else '.' for x in range(W)] for y in range(H)]
def row(m,y,x0,x1,doors=()):
 for x in range(x0,x1+1):
  if x not in doors:m[y][x]='#'
def col(m,x,y0,y1,doors=()):
 for y in range(y0,y1+1):
  if y not in doors:m[y][x]='#'
def place(m,entries,ch):
 for x,y in entries:m[y][x]=ch
def write(name,m):
 (p/(name+'.map')).write_text('\n'.join(''.join(r) for r in m)+'\n')
m=start()
for x in (13,24,35):col(m,x,1,H-2,(4,5,14,15,24,25))
for y in (10,20):row(m,y,1,W-2,(5,6,18,19,29,30,41,42))
place(m,[(4,6),(9,6),(16,3),(20,7),(28,3),(31,8),(39,3),(43,7),(3,15),(10,15),(17,13),(20,17),(28,14),(32,17),(39,14),(43,17),(3,23),(10,26),(16,23),(22,26),(28,23),(32,26),(39,23),(44,26)],'m')
place(m,[(2,5),(11,5),(15,5),(22,5),(26,5),(33,5),(37,5),(45,5),(5,12),(18,12),(29,12),(41,12),(5,22),(18,22),(29,22),(41,22)],'+')
write('complex',m)
m=start()
for x0,y0 in [(3,6),(16,6),(29,6),(3,18),(16,18),(29,18)]:
 row(m,y0,x0,x0+9,(x0+4,x0+5));row(m,y0+7,x0,x0+9,(x0+4,x0+5));col(m,x0,y0,y0+7,(y0+3,));col(m,x0+9,y0,y0+7,(y0+3,));place(m,[(x0+2,y0+2),(x0+7,y0+5)],'m');place(m,[(x0+4,y0+3),(x0+5,y0+4)],'+')
place(m,[(42,y) for y in (5,10,15,20,25)],'m')
write('city',m)
m=start()
for x0,y0 in [(4,7),(17,4),(30,8),(7,19),(21,19),(35,18)]:
 row(m,y0,x0,x0+7,(x0+3,));row(m,y0+5,x0,x0+7,(x0+3,));col(m,x0,y0,y0+5,(y0+2,));col(m,x0+7,y0,y0+5,(y0+2,));place(m,[(x0+2,y0+2),(x0+5,y0+3)],'m')
place(m,[(12,5),(15,15),(23,11),(28,17),(40,12),(4,16),(15,26),(44,25)],'+')
write('settlement',m)
m=start()
for i in range(1,10):
 x0=7+i*3;y0=6+(i*7)%17
 for dx in range(3):
  for dy in range(4):
   if (dx==1 or dy==1) and x0+dx<W-1:m[y0+dy][x0+dx]='m'
place(m,[(4,9),(12,7),(21,4),(31,13),(41,22),(11,25),(24,26),(44,5)],'+')
write('mountain',m)

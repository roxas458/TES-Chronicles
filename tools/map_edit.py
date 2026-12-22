"""Small offline editor for the plain-text tilemap format.
Examples:
  python tools/map_edit.py games/lost-dwemer/assets/complex.map --inspect
  python tools/map_edit.py games/lost-dwemer/assets/complex.map --set 4 5 +
"""
import argparse
from pathlib import Path
from collections import deque
p=argparse.ArgumentParser()
p.add_argument('map',type=Path)
p.add_argument('--inspect',action='store_true')
p.add_argument('--set',nargs=3,metavar=('X','Y','TILE'),action='append')
a=p.parse_args()
rows=[list(s) for s in a.map.read_text(encoding='ascii').splitlines()]
if not rows or len(rows)>256 or not rows[0] or len(rows[0])>256 or any(len(row)!=len(rows[0]) or any(t not in '#.m+' for t in row) for row in rows):p.error('invalid rectangular tilemap')
for x,y,tile in a.set or []:
 x,y=int(x),int(y)
 if not (0<=x<len(rows[0]) and 0<=y<len(rows)) or tile not in ('#','.','m','+'):p.error('invalid cell or tile')
 rows[y][x]=tile
cells={(x,y) for y,row in enumerate(rows) for x,t in enumerate(row) if t in '.+'}
if not cells:p.error('map has no walkable cells')
seen=set();q=deque([next(iter(cells))])
while q:
 x,y=q.popleft()
 if (x,y) in seen:continue
 seen.add((x,y))
 for t in [(x+1,y),(x-1,y),(x,y+1),(x,y-1)]:
  if t in cells and t not in seen:q.append(t)
print(f'{len(rows[0])}x{len(rows)}; walkable {len(cells)}, connected component {len(seen)}')
if a.set:
 if len(seen)!=len(cells):p.error('edit would leave disconnected walkable areas')
 tmp=a.map.with_suffix('.map.tmp');tmp.write_text('\n'.join(''.join(row) for row in rows)+'\n',encoding='ascii');tmp.replace(a.map)
 print('Saved; run chronicles-pack-check to validate spawn and content.')
if a.inspect:
 print('\n'.join(''.join(row) for row in rows))

"""Authoring regression, run separately with Pillow: python tests/test_hd_atlases.py."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib,sys,unittest
from PIL import Image,ImageChops
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from generate_hd_art import generate
OUT=ROOT/'games/lost-dwemer/assets'
ACTORS=('hero','dwemer','chimer','artisan','automaton')
KEY=(255,0,255)
class AtlasContract(unittest.TestCase):
    def test_exact_grid_and_gait(self):
        silhouettes=set()
        for name in ACTORS:
            with Image.open(OUT/(name+'.bmp')) as a:
                self.assertEqual((a.mode,a.size),('RGB',(192,256)))
                for y in range(4):
                    poses=[]
                    for x in range(3):
                        cell=a.crop((x*64,y*64,(x+1)*64,(y+1)*64))
                        bounds=ImageChops.difference(cell,Image.new('RGB',(64,64),KEY)).getbbox()
                        self.assertIsNotNone(bounds);l,t,r,b=bounds
                        self.assertTrue(0<l<r<64 and 0<t<b<64)
                        self.assertTrue(20<=r-l<=47 and 43<=b-t<=59)
                        poses.append(hashlib.sha256(cell.tobytes()).digest())
                        if y==2 and x==0:
                            silhouettes.add(bytes(c!=KEY for c in (cell.get_flattened_data() if hasattr(cell,'get_flattened_data') else cell.getdata())))
                    self.assertEqual(len(set(poses)),3)
        self.assertEqual(len(silhouettes),len(ACTORS))
    def test_tiles_and_reproducibility(self):
        with Image.open(OUT/'terrain.bmp') as im:
            self.assertEqual((im.mode,im.size),('RGB',(384,192)))
            self.assertNotIn(KEY,set(im.get_flattened_data() if hasattr(im,'get_flattened_data') else im.getdata()))
            hashes={hashlib.sha256(im.crop((x*64,y*64,x*64+64,y*64+64)).tobytes()).digest() for y in range(3) for x in range(6)}
            self.assertEqual(len(hashes),18)
        with Image.open(OUT/'decor.bmp') as im:
            self.assertEqual((im.mode,im.size),('RGB',(256,192)))
            variants=set()
            for y in range(3):
                for x in range(4):
                    tile=im.crop((64*x,64*y,64*x+64,64*y+64))
                    box=ImageChops.difference(tile,Image.new('RGB',(64,64),KEY)).getbbox()
                    self.assertIsNotNone(box)
                    self.assertTrue(all(0<v<64 for v in box))
                    variants.add(tile.tobytes())
            self.assertEqual(len(variants),12)
        with TemporaryDirectory() as tmp:
            generate(tmp)
            for name in ('terrain','decor')+ACTORS:
                self.assertEqual((OUT/(name+'.bmp')).read_bytes(),(Path(tmp)/(name+'.bmp')).read_bytes())
if __name__=='__main__':unittest.main()

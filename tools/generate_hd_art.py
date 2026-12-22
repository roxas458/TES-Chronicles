"""Rebuild The Lost Dwemer's original Atmospheric HD Pixel Art.
Usage: python tools/generate_hd_art.py [--output DIRECTORY].
Pillow is an authoring dependency only: shipped RGB BMPs work offline and
the portable game requires no Python. Atlas order is part of the SDL contract.
"""
from pathlib import Path
from argparse import ArgumentParser
from hd_art import terrain, actors, decoration

def generate(directory):
    directory=Path(directory); directory.mkdir(parents=True,exist_ok=True)
    terrain.atlas().save(directory/'terrain.bmp',format='BMP')
    decoration.atlas().save(directory/'decor.bmp',format='BMP')
    for actor in ('hero','dwemer','chimer','artisan','automaton'):
        actors.sheet(actor).save(directory/(actor+'.bmp'),format='BMP')

if __name__=='__main__':
    parser=ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,default=Path(__file__).resolve().parents[1]/'games/lost-dwemer/assets')
    generate(parser.parse_args().output)

"""Portable manual compiler driver for headless tests and Windows x64 with local SDL3.
No downloads. Run from any directory. CMake is the primary official configuration."""
import argparse, concurrent.futures, pathlib, shutil, subprocess, sys
root=pathlib.Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--build',type=pathlib.Path,required=True)
parser.add_argument('--compiler',default='g++')
parser.add_argument('--debug',action='store_true')
parser.add_argument('--sdl-include',type=pathlib.Path)
parser.add_argument('--sdl-library',type=pathlib.Path)
parser.add_argument('--windows',action='store_true')
parser.add_argument('--jobs',type=int,default=3)
parser.add_argument('--sanitize',action='store_true')
args=parser.parse_args()
out=args.build.resolve();out.mkdir(parents=True,exist_ok=True)
objects=out/'objects';objects.mkdir(exist_ok=True)
flags=['-std=c++20','-O0' if args.debug else '-O2','-I'+str(root/'engine'),'-I'+str(root/'games/lost-dwemer'),'-Wall','-Wextra']
if args.debug:flags+=['-g']
if args.sanitize:flags+=['-fsanitize=undefined','-fno-sanitize-recover=all']
if args.sdl_include:flags+=['-I'+str(args.sdl_include.resolve())]
if args.windows and not(args.sdl_include and args.sdl_library):parser.error('Windows needs --sdl-include and --sdl-library')
def run(a):subprocess.run([str(x) for x in a],check=True)
def compile(src):
 obj=objects/(str(src.relative_to(root)).replace('/','_')+'.o')
 run([args.compiler,*flags,'-c',src,'-o',obj]);return obj
core=sorted(x for x in (root/'engine').rglob('*.cpp') if x.parent.name not in ('graphics','audio','platform'))
rules=[root/'games/lost-dwemer'/n for n in ('Technology.cpp','Session.cpp','CoopWorld.cpp','PartyNet.cpp')]
sources=core+rules
if args.sdl_include and args.sdl_library:sources+=sorted(x for x in (root/'engine').rglob('*.cpp') if x.parent.name in ('graphics','audio','platform'))+[root/'games/lost-dwemer/main.cpp',root/'games/second-demo/main.cpp']
with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool: 
 objs=dict(zip(sources,pool.map(compile,sources)))
base=[objs[x] for x in core+rules]
sockets=['-lws2_32'] if args.windows else []
ext='.exe' if args.windows else ''
def test(src):
 exe=out/(src.stem+ext);run([args.compiler,*flags,src,*base,*sockets,'-o',exe]);return exe
pack=out/('chronicles-pack-check'+ext)
run([args.compiler,*flags,root/'tools/pack_check.cpp',*base,*sockets,'-o',pack])
if not args.windows:
 tests=sorted((root/'tests').glob('*.cpp'))
 with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:exes=list(pool.map(test,tests))
 for exe in exes:
  run([exe,root/'games/lost-dwemer/assets',root/'games/second-demo/assets']);print('PASS',exe.name,flush=True)
 for name in ('lost-dwemer','second-demo'):run([pack,root/'games'/name/'assets'])
if args.sdl_library:
 exe=out/('lost_dwemer'+ext)
 demo=out/'lantern_isle';demo.mkdir(exist_ok=True)
 shared=[obj for src,obj in objs.items() if src.name!='main.cpp']
 run([args.compiler,*shared,objs[root/'games/lost-dwemer/main.cpp'],args.sdl_library,*sockets,'-o',exe])
 demo_shared=[obj for src,obj in objs.items() if src.name!='main.cpp' and src not in rules]
 run([args.compiler,*demo_shared,objs[root/'games/second-demo/main.cpp'],args.sdl_library,*sockets,'-o',demo/('lantern_isle'+ext)])
 shutil.copytree(root/'games/second-demo/assets',demo/'assets',dirs_exist_ok=True)
 shutil.copytree(root/'shared/assets',demo/'assets',dirs_exist_ok=True)
 shutil.copytree(root/'games/lost-dwemer/assets',out/'assets',dirs_exist_ok=True)
 shutil.copytree(root/'shared/assets',out/'assets',dirs_exist_ok=True)
 print('Built',exe)

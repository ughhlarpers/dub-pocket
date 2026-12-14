"""Build with devkitPro and the pinned CMU Flite source (see BUILD.md)."""
import argparse
import concurrent.futures
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
ap=argparse.ArgumentParser()
ap.add_argument('--sdk',default=os.environ.get('DEVKITPRO'))
ap.add_argument('--flite',required=True,type=Path)
ap.add_argument('--build',default='../build',type=Path)
arg=ap.parse_args()
sdk=Path(arg.sdk).resolve()
src=arg.flite.resolve()
out=arg.build.resolve()
out.mkdir(exist_ok=True,parents=True)
os.chdir(Path(__file__).resolve().parent)
cc=str(sdk/'devkitARM/bin/arm-none-eabi-gcc')
arch=['-march=armv6k','-mtune=mpcore','-mfloat-abi=hard','-mfpu=vfp','-mtp=soft']
flags=arch+['-O2','-std=gnu11','-ffunction-sections','-fdata-sections']
dirs=sorted(p for p in (src/'src').iterdir() if (p/'Makefile').exists())
dirs += [src/'lang'/n for n in ['cmu_us_kal16','cmu_us_awb','cmu_us_slt','usenglish','cmulex']]
inc=['-I'+str(src/'include')]+['-I'+str(p) for p in dirs]
tasks=[]
for folder in dirs:
    make=(folder/'Makefile').read_text().replace('\\\n',' ')
    m=re.search(r'^SRCS\s*=\s*(.*)$',make,re.M)
    if not m:continue
    names=m[1].replace("$(VOXNAME)",folder.name.split("_")[-1]).strip().split()
    if folder.name=='audio':names=['au_none.c','audio.c','au_streaming.c','auclient.c','auserver.c']
    if folder.name=='utils':names+=['cst_file_stdio.c','cst_mmap_none.c']
    for name in names:
        obj=out/(folder.name+'_'+Path(name).stem+'.o')
        tasks.append((folder/name,obj))
def compile_one(task):
    source,obj=task
    if not obj.exists() or obj.stat().st_mtime<source.stat().st_mtime:
        subprocess.run([cc]+flags+inc+['-DCST_NO_SOCKETS','-DCST_AUDIO_NONE','-c',source,'-o',obj],check=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(compile_one,tasks))
lib=out/'libspeech.a'
# Replacing an old archive in place preserves its previous member order.
# Build a fresh deterministic archive so clean and incremental links agree.
with tempfile.TemporaryDirectory(dir=out) as staging:
    fresh=Path(staging)/lib.name
    subprocess.run([str(sdk/'devkitARM/bin/arm-none-eabi-ar'),'rcsD',fresh]+[o for _,o in tasks],check=True)
    os.replace(fresh,lib)
subprocess.run([sys.executable,'kits.py'],check=True)
elf=out/'dub-pocket.elf'
subprocess.run([cc]+flags+['-Wall','-Wextra','-D__3DS__','-I'+str(sdk/'libctru/include'),'-I'+str(src/'include'),'-specs=3dsx.specs','audio.c','storage.c','rack.c','speech.c','micclip.c','clipview.c','recorder.c','songbook.c','album.c','pack.c','main.c',lib,'-L'+str(sdk/'libctru/lib'),'-lctru','-lm','-o',elf],check=True)
version=re.search(r'DUB_POCKET_VERSION "([^"]+)"',Path('version.h').read_text()).group(1)
subprocess.run([str(sdk/'tools/bin/smdhtool'),'--create','Dub Pocket',f'{version} / Offline performance groovebox','Dub Pocket','icon.png',out/'icon.smdh'],check=True)
subprocess.run([str(sdk/'tools/bin/3dsxtool'),elf,out/'dub-pocket.3dsx','--smdh='+str(out/'icon.smdh')],check=True)


"""Cross-build the opt-in wireless prototype and diagnostics for ARM Windows CE and generate a Homebrew package."""
from pathlib import Path
import os, sys, shutil, subprocess
from PySide6.QtCore import Qt, QPointF
from PySide6.QtGui import QImage, QPainter, QColor, QPen

here = Path(__file__).resolve().parent
root = here.parent
out = root / 'out' / 'wireless'
out.mkdir(parents=True, exist_ok=True)
os.environ.setdefault('ZIG_GLOBAL_CACHE_DIR', str(out / 'zig-cache'))
sys.path.insert(0, str(root / 'ihu'))
import toolchain
tc = toolchain.Ihu(str(root/'ihu'/'openihu'), str(out))
tc.imports('coredll', [root/'ihu'/'openihu'/'spec'/'coredll.spec'])
tc.cxx_imports('qt', root/'host'/'qt.imports')
obj = str(out/'main.o')
subprocess.check_call(tc.cxx + tc.cflags + tc.cxxflags + ['-I', str(root/'host'), '-Wall', '-Wframe-larger-than=3900', '-c', str(here/'main.cpp'), '-o', obj])
qr_obj = str(out/'qr.o')
subprocess.check_call(tc.cc + tc.cflags + ['-DQR_CE','-Wall','-c', str(here/'qr'/'qrcodegen.c'), '-o',qr_obj])
exe = tc.link('SensusWireless.exe',[obj,qr_obj],['coredll','qt'])
from concurrent.futures import ThreadPoolExecutor
br = root/'third_party/bearssl'
flags = ['-I',str(br/'inc'),'-I',str(br/'src'),'-I',str(root/'ihu/libc'),'-w','-DBR_USE_WIN32_RAND=0','-DBR_USE_WIN32_TIME=0','-DBR_USE_UNIX_TIME=0','-DBR_USE_URANDOM=0','-DBR_USE_GETENTROPY=0','-DBR_LE_UNALIGNED=0','-DBR_BE_UNALIGNED=0']
(out/'br').mkdir(exist_ok=True)
sources = [f for d in ('int','hash','kdf','mac','codec','symcipher','ec','rand') for f in sorted((br/'src'/d).glob('*.c'))]+[root/'src/crypto.c']
def compile_c(f):
    obj=out/'br'/(f.stem+'.o')
    if not obj.exists() or obj.stat().st_mtime<f.stat().st_mtime:
        subprocess.check_call(tc.cc+tc.cflags+flags+['-c',str(f),'-o',str(obj)])
    return str(obj)
with ThreadPoolExecutor(8) as pool: objects=list(pool.map(compile_c,sources))
helpers=[]
for src,name,extra in [('prototype_receiver.cpp','SensusWirelessReceiver.exe',objects),('prototype_bluetooth.cpp','SensusWirelessBluetooth.exe',[])]:
    obj=str(out/(src+'.o'))
    subprocess.check_call(tc.cxx+tc.cflags+tc.cxxflags+['-Wall','-Wframe-larger-than=3900','-c',str(here/src),'-o',obj])
    helpers.append(tc.link(name,[obj]+extra,['coredll']))
pkg = out/'package'
if pkg.exists(): shutil.rmtree(pkg)
pkg.mkdir()
shutil.copy(exe,pkg)
for helper in helpers: shutil.copy(helper,pkg)
shutil.copy(br/'LICENSE.txt',pkg/'LICENSE-bearssl.txt')
(pkg/'qml').mkdir()
shutil.copy(here/'qr'/'LICENSE.txt',pkg/'LICENSE-qrcodegen.txt')
for n in ('main.qml','problem.qml'): shutil.copy(here/n,pkg/'qml'/n)
for n in ('LICENSE','LICENSE-host.txt','LICENSE-sdk.txt','NOTICE.txt'):
    shutil.copy(root/n,pkg/(n if n.endswith('.txt') else n+'.txt'))
def icon(size,path):
    im=QImage(size,size,QImage.Format_ARGB32)
    im.fill(Qt.transparent)
    p=QPainter(im); p.setRenderHint(QPainter.Antialiasing); p.scale(size/100.0,size/100.0)
    p.setPen(Qt.NoPen); p.setBrush(QColor('#19394f')); p.drawRoundedRect(3,3,94,94,20,20)
    pen=QPen(QColor('#edf8ff'),6,Qt.SolidLine,Qt.RoundCap)
    p.setPen(pen); p.setBrush(Qt.NoBrush)
    for r in (27,20,12): p.drawArc(50-r,57-r,2*r,2*r,45*16,90*16)
    p.setPen(Qt.NoPen); p.setBrush(QColor('#a7e4c9')); p.drawEllipse(QPointF(50,58),4,4)
    p.end()
    if not im.save(str(path)): raise RuntimeError(path)
for n,size in [('icon',84),('app_pane',84),('mini',80),('tile',176)]: icon(size,pkg/(n+'.png'))
subprocess.check_call([sys.executable,str(root/'tools'/'ihu-manifest.py'),str(here/'app.conf'),str(pkg)])
print(pkg)


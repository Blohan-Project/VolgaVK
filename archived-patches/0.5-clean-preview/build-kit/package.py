from pathlib import Path as P
import subprocess as s,zipfile,json,re,shutil
m=P('mali-panvk-main')
x=m/'build-x'
t=x/'termux/data/data/com.termux/files/usr'
lib='libvulkan_panfrost.so'
dest=P('x-stage');dest.mkdir(exist_ok=True)
def run(*cmd):return s.check_output(cmd,text=True)
def needed(f):return set(re.findall(r'Shared library: \[(.*?)\]',run('readelf','-d',f)))
sys={'libc.so','libm.so','libdl.so','liblog.so','libnativewindow.so','libandroid.so','libz.so'}
run('llvm-strip','-o',dest/lib,x/'src/panfrost/vulkan'/lib)
pending=[lib];items={}
while pending:
 name=pending.pop()
 if name in items:continue
 f=dest/name
 if name!=lib:shutil.copyfile(t/'lib'/name,f)
 run('patchelf','--page-size','16384','--set-rpath','$ORIGIN',f)
 items[name]=f.read_bytes()
 pending.extend(needed(f)-sys)
print(list(items))
for n in items:
 assert 'AArch64' in run('readelf','-h',dest/n)
 assert not needed(dest/n)-sys-set(items)
 assert not needed(dest/n)&{'libc++.so','libhardware.so','libsync.so'}
 assert '$ORIGIN' in run('readelf','-d',dest/n)
sym=run('readelf','--dyn-syms','-W',dest/lib)
assert ' HMI' in sym and 'vk_icdGetInstanceProcAddr' in sym and ' UND xcb_' in sym
assert all(k not in items[lib] for k in (b'aetherProfileV1',b'AETHERVK_MODE',b'AETHERVK_ADAPTIVE',b'aether_reuse',b'aether_us'))
meta=dict(schemaVersion=1,name='AetherVK-0.5-clean',author='AetherVK / JimVulkan / Mesa',
 description='PanVK for Mali kbase. Android arm64 + XCB. Upstream queue synchronization.',
 vendor='Mesa',driverVersion='Mesa 27.0.0-devel f434375',packageVersion='5',minApi=31,libraryName=lib)
notice=(m/'android/NOTICE.txt').read_bytes()
for f in sorted((t/'share/doc').glob('*/*')):
 if f.is_file():notice+=b'\n\n'+str(f.relative_to(t)).encode()+b'\n'+f.read_bytes()
out='AetherVK-0.5-clean.zip'
with zipfile.ZipFile(out,'w',8) as z:
 z.writestr('meta.json',json.dumps(meta,indent=2))
 for name in sorted(items):z.writestr(name,items[name])
 z.writestr('NOTICE.txt',notice)
with zipfile.ZipFile(out) as z:assert z.testzip() is None
print(out)

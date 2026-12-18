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
base=json.loads(zipfile.ZipFile('AetherVK-0.4-Android.zip').read('meta.json'))
notice=(m/'android/NOTICE.txt').read_bytes()
def pack(tag,filename,stuff,extra=b''):
 meta=dict(base,name='AetherVK-0.4-'+tag,libraryName=filename,description='Experimental Mesa PanVK for Mali kbase, ARM64 '+tag)
 with zipfile.ZipFile('AetherVK-0.4-'+tag+'.zip','w',8) as z:
  z.writestr('meta.json',json.dumps(meta,indent=2))
  for n,v in stuff.items():z.writestr(n,v)
  z.writestr('NOTICE.txt',notice+extra)
lic=b''
for f in sorted((t/'share/doc').glob('*/*')):
 if f.is_file():lic+=b'\n\n'+str(f.relative_to(t)).encode()+b'\n'+f.read_bytes()
for k in ['libxcb','libx11','libxrandr','libxshmfence']:assert k.encode() in lic
items['aether_icd.json']=json.dumps({'file_format_version':'1.0.0','ICD':{'library_path':'./'+lib,'api_version':'1.3.0'}})
pack('X11',lib,items,lic)
gh='libvulkan_freedreno.so'
pack('GameHub',gh,{gh:(m/'build-android'/lib).read_bytes()})
for p in P('.').glob('AetherVK-0.4-*.zip'):
 with zipfile.ZipFile(p) as z:
  assert not z.testzip()
  meta=json.loads(z.read('meta.json'))
  for n in z.namelist():
   if not n.endswith('.so'):continue
   f=dest/'check';f.write_bytes(z.read(n))
   assert not needed(f)-sys-set(z.namelist()),(p,n,needed(f))
   assert 'AArch64' in run('readelf','-h',f)
   if n==meta['libraryName']:
    st=run('readelf','--dyn-syms','-W',f)
    assert all(k in st for k in ['HMI','vk_icdGetInstanceProcAddr','aetherProfileV1'])
    assert b'AetherVK 0.4' in f.read_bytes()
    print(p,'xcb',st.count(' UND xcb_'),'wl',st.count(' UND wl_'))
assert zipfile.ZipFile('AetherVK-Test-0.4.apk').read('lib/arm64-v8a/'+lib)==zipfile.ZipFile('AetherVK-0.4-Android.zip').read(lib)

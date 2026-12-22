import zipfile as z,tarfile,io,struct as st,zstandard as zs,hashlib
from pathlib import Path as P
assert hashlib.sha256(P('orig.apk').read_bytes()).hexdigest()=='7aea25dc144dc97a00e6b33b77fb9ce107a2841befd535d90343ce2ca8dab97f'
src=z.ZipFile('orig.apk')
def wrap(path,selected):
 if selected:path='assets/graphics_driver/wrapper.tzst'
 out=io.BytesIO()
 with tarfile.open(mode='w',fileobj=out,format=tarfile.GNU_FORMAT) as w,tarfile.open(fileobj=zs.ZstdDecompressor().stream_reader(src.open(path)),mode='r|') as f:
  for m in f:
   if not m.isfile():w.addfile(m);continue
   b=f.extractfile(m).read()
   if m.name.endswith('/libadrenotools.so'):b=P('libadrenotools.so').read_bytes()
   if selected and m.name.endswith('/libvulkan_wrapper.so'):
    old=b'/system/lib64/libvulkan.so'
    assert b.count(old)==1
    b=b.replace(old,b'libvolgapixel.so'.ljust(len(old),b'\0'))
   m.size=len(b);w.addfile(m,io.BytesIO(b))
  if selected:
   for name,file in [('libvolgapixel.so','libvolgapixel.so'),('libvolga072.so','libvulkan_panfrost.so')]:
    m=tarfile.TarInfo('usr/lib/'+name);m.mode=0o755;b=P(file).read_bytes();m.size=len(b);w.addfile(m,io.BytesIO(b))
 return zs.ZstdCompressor(level=5,write_content_size=True).compress(out.getvalue())
def res(data):
 b=bytearray(data)
 def put(i,v):st.pack_into('<I',b,i,v)
 _,_,size,count,_,flags,start,styles=st.unpack_from('<HHIIIIII',b,12)
 assert flags==256 and styles
 extra=bytearray()
 labels={b'Wrapper-v2':b'Wrapper-v2 (VolgaVK 072A)',b'Winlator Mali':b'VolgaVK Pixel'}
 for i in range(count):
  off=40+i*4
  j=12+start+st.unpack_from('<I',b,off)[0]
  for a,v in labels.items():
   if b[j:j+len(a)+3]==bytes([len(a)]*2)+a+b'\0':
    put(off,styles-start+len(extra));extra+=bytes([len(v)]*2)+v+b'\0'
 assert all(x in extra for x in labels.values())
 extra+=bytes(-len(extra)%4)
 b[12+styles:12+styles]=extra
 put(4,len(b));put(16,size+len(extra));put(36,styles+len(extra))
 return bytes(b)
def u(s):return s.encode('utf-16le')
with z.ZipFile('unsigned.apk','w',compresslevel=3) as apk:
 for inf in src.infolist():
  n=inf.filename
  if n.startswith('META-INF/') and n.endswith(('.RSA','.DSA','.EC','.SF','MANIFEST.MF')):continue
  if n.startswith('assets/graphics_driver/wrapper') and n.endswith('.tzst'):b=wrap(n,n.endswith('/wrapper-v2.tzst'))
  else:b=src.read(n)
  if n in ('AndroidManifest.xml','resources.arsc'):
   b=b.replace(u('com.winlator.mali'),u('com.volgavk.testx'))
   if n=='resources.arsc':b=res(b)
   else:b=b.replace(u('1.2.1 Bionic'),u('1.2.1 Pixel1'))
  if n=='lib/arm64-v8a/libwinlator.so':b=P('libwinlator.so').read_bytes()
  apk.writestr(n,b,compress_type=0 if n.endswith('.tzst') else inf.compress_type)
 apk.write('LICENSE','assets/Winlator-LICENSE.txt')
 apk.writestr('assets/VolgaVK-NOTICE.txt',z.ZipFile('VolgaVK072A.zip').read('NOTICE.txt'))
 apk.write('app/src/main/cpp/zerofg/LICENSE','assets/ZeroFG-LICENSE.txt')

import zipfile,struct,hashlib,io,zstandard as zs,tarfile
from pathlib import Path
old=zipfile.ZipFile('orig.apk')
path=Path('VolgaVK-Pixel-01.apk')
raw=path.read_bytes()
apk=zipfile.ZipFile(path)
assert not apk.testzip()
print(hashlib.sha256(raw).hexdigest())
assert b'Wrapper-v2 (VolgaVK 072A)' in apk.read('resources.arsc')
for name in apk.namelist():
 if name.startswith('assets/graphics_driver/wrapper') and name.endswith('.tzst'):
  t=tarfile.open(fileobj=io.BytesIO(zs.ZstdDecompressor().decompress(apk.read(name))))
  files={p.name.split('/')[-1]:t.extractfile(p).read() for p in t if p.isfile()}
  assert files['libadrenotools.so']==Path('libadrenotools.so').read_bytes()
  if name.endswith('wrapper-v2.tzst'):
   assert files['libvolga072.so']==Path('libvulkan_panfrost.so').read_bytes()
   assert b'libvolgapixel.so' in files['libvulkan_wrapper.so']
  else: assert b'/system/lib64/libvulkan.so' in files['libvulkan_wrapper.so']
  print(name,'OK')
pos=0
with open('lite/Pixel.bin','wb') as f:
 def add(end,name):
  n=name.encode()
  f.write(struct.pack('<ii',end-pos,len(n))+raw[pos:end]+n)
 for x in sorted(apk.infolist(),key=lambda x:x.header_offset):
  if x.compress_type or x.file_size<10000 or x.filename not in old.namelist() or old.getinfo(x.filename).CRC!=x.CRC:continue
  at=x.header_offset+30+sum(struct.unpack_from('<HH',raw,x.header_offset+26))
  add(at,x.filename);pos=at+x.file_size
 add(len(raw),'')
h=hashlib.sha256()
with open('lite/Pixel.bin','rb') as f:
 while b:=f.read(8):
  n,k=struct.unpack('<ii',b);h.update(f.read(n))
  if k:h.update(old.read(f.read(k).decode()))
assert h.digest()==hashlib.sha256(raw).digest()
Path("hash").write_text(h.hexdigest())
print('reconstructed',Path('lite/Pixel.bin').stat().st_size)

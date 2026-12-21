import hashlib,json,sys,struct as s
from pathlib import Path
from zipfile import ZipFile
with ZipFile(sys.argv[1]) as z:
 m=json.loads(z.read('meta.json'))
 d=bytearray(z.read(m['libraryName']))
 notice=z.read('NOTICE.txt')
if hashlib.sha256(d).hexdigest()!='288fc81c3364836b6ec269720737fa8e208b9e0b3be3fb45a8558eb3c6533fce':raise ValueError('requires exact 067 ELF')
code=Path('profile.bin').read_bytes()
assert 0<len(code)<0x3fe0
cut=0x13bc020
# Keep all existing virtual addresses. Insert one file alignment unit.
def get(i):return s.unpack_from('<Q',d,i)[0]
def add(i,x):s.pack_into('<Q',d,i,get(i)+x)
for i in range(11):
 p=64+i*56
 if get(p+8)>=cut:add(p+8,16384)
 if i==2:
  assert get(p+8)+get(p+32)==cut
  for k in (32,40):add(p+k,len(code))
for i in range(29):
 p=get(40)+64*i
 if get(p+24)>=cut:add(p+24,16384)
add(40,16384)
d[cut:cut]=code.ljust(16384,b'\0')
# BL profile(x0), retain ADRP x9, NOP, MOV x8,x0
s.pack_into('<I',d,0xba3c78,0x94000000+((0x13c0020-0xba7c78)//4))
s.pack_into('<II',d,0xba3c80,0xd503201f,0xaa0003e8)
assert d.count(b'0.6.7')==3
d=d.replace(b'0.6.7',b'0.7.0')
bid=d.index(bytes.fromhex('86dce63c38749d8c07d680defbbb942b00536cb9'))
d[bid:bid+20]=hashlib.sha256(d).digest()[:20]
m.update(name='AetherVK070-EXP',packageVersion='0.7.0-exp',driverVersion='Mesa 27.0.0-devel (AetherVK 0.7.0 EXP)',description='Vortek experiment based on 067, Pixel 8 / MT6897 profiles')
with ZipFile('AetherVK070-EXP.zip','w',8) as z:
 for name,b in [('meta.json',json.dumps(m,indent=2)),(m['libraryName'],d),('NOTICE.txt',notice)]:
  z.writestr(name,b)
Path('driver.so').write_bytes(d)

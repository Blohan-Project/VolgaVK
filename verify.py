import zipfile as z, hashlib, json, subprocess as sp, pathlib
apk=z.ZipFile("AetherVK-Test-0.3.apk")
driver=z.ZipFile("AetherVK-0.3-Mali.zip")
assert apk.testzip()==driver.testzip()==None
meta=json.loads(driver.read('meta.json'));print(meta)
lib=meta['libraryName']
assert driver.read(lib)==apk.read('lib/arm64-v8a/'+lib)
assert apk.read('assets/NOTICE.txt')==driver.read('NOTICE.txt')
for f in ['libprobe.so',lib]:
 p='probe/lib/arm64-v8a/'+f
 print(hashlib.sha256(open(p,'rb').read()).hexdigest(),f)
 elf=sp.check_output(['readelf','-h',p],text=True)
 assert 'AArch64' in elf
 syms=sp.check_output(['readelf','--dyn-syms','-W',p],text=True)
 for name in (['aetherProfileV1','HMI','vk_icdGetInstanceProcAddr'] if f==lib else ['Java_org_aethervk_probe_Main_runTest']):
  assert name in syms
 for l in sp.check_output(['readelf','-lW',p],text=True).splitlines():
  if l.strip().startswith('LOAD'): assert int(l.split()[-1],16)>=16384
print('OK')
fast=z.ZipFile("AetherVK-0.3-Mali-Fast.zip")
assert fast.testzip()==None and fast.read(lib)!=driver.read(lib)
assert json.loads(fast.read('meta.json'))['name'].endswith('Fast')
assert meta['name'].endswith('Balanced')
assert 'lib/arm64-v8a/libvulkan_panfrost.so' in apk.namelist()
print('Variants OK')

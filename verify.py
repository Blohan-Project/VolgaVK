import zipfile as z, hashlib, json, subprocess as sp, pathlib
apk=z.ZipFile("AetherVK-Test-0.1.apk")
driver=z.ZipFile("AetherVK-0.1-G720-MC8.zip")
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
 for name in (['HMI','vk_icdGetInstanceProcAddr'] if f==lib else ['Java_org_aethervk_probe_Main_runTest']):
  assert name in syms
 for l in sp.check_output(['readelf','-lW',p],text=True).splitlines():
  if l.strip().startswith('LOAD'): assert int(l.split()[-1],16)>=16384
print('OK')

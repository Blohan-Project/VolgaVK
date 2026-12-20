from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import subprocess as sp,re,sys,json,hashlib
lib='libvulkan_panfrost.so'
driver=Path(sys.argv[1])
out=Path(sys.argv[2])
run=lambda *cmd: sp.check_output(cmd,text=True)
data=driver.read_bytes()
assert 'AArch64' in run('readelf','-h',driver)
sym=run('readelf','--dyn-syms','-W',driver)
assert all(x in sym for x in [' HMI',' vk_icdGetInstanceProcAddr',' vk_icdNegotiateLoaderICDInterfaceVersion'])
assert all(x in data for x in [b'AetherVK 0.6.7', b'0.6.7 vkCreateDevice OK sync=%d no_crc=%d noafbc=%d linear=%d', b'ro.vendor.arm.gralloc.no_afbc_usage_flags', b'0.6.7 AHB import'])
assert b'aetherProfileV1' not in data
needed=set(re.findall(r'Shared library: \[(.*?)\]',run('readelf','-d',driver)))
assert needed <= {'liblog.so','libnativewindow.so','libdl.so','libm.so','libc.so'},needed
meta=dict(schemaVersion=1,name='AetherVK067',description='Diagnostic sync no_crc noafbc linear for Winlator Vortek, Android ARM64, MT6897',author='AetherVK',packageVersion='0.6.7',vendor='Mesa',driverVersion='Mesa 27.0.0-devel (AetherVK 0.6.7)',minApi=31,libraryName=lib)
with ZipFile(out,'w',ZIP_DEFLATED,compresslevel=9) as z:
 z.writestr('meta.json',json.dumps(meta,indent=2))
 z.writestr(lib,data)
 z.writestr('NOTICE.txt',Path('android/NOTICE.txt').read_bytes())
with ZipFile(out) as z:
 assert not z.testzip() and z.read(json.loads(z.read('meta.json'))['libraryName'])==data
print('Verified',out,needed,hashlib.sha256(out.read_bytes()).hexdigest())

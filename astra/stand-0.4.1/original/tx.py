import re,hashlib,subprocess as sp,os,concurrent.futures as cf
d={}
for block in open('termux-index').read().split('\n\n'):
 p=dict(re.findall('^(\\S+): (.*)$',block,re.M))
 if 'Package' in p:d[p['Package']]=p
def fetch(k):
 p=d[k]; f='tx/'+k+'.deb'
 if not os.path.exists(f):sp.run(['curl','-fsSL','--retry','2','https://packages-cf.termux.dev/apt/termux-main/'+p['Filename'],'-o',f],check=True)
 assert hashlib.sha256(open(f,'rb').read()).hexdigest()==p['SHA256']
 sp.run(['dpkg-deb','-x',f,'mali-panvk-main/build-x/termux'],check=True);print(k,p.get('Depends'),flush=True)
os.makedirs('mali-panvk-main/build-x/termux',exist_ok=True)
os.makedirs('tx',exist_ok=True)
list(cf.ThreadPoolExecutor(10).map(fetch,'libx11 libxcb libxau libxdmcp libxrandr libxext libxrender libxshmfence xorgproto xtrans libandroid-support libandroid-shmem'.split()))

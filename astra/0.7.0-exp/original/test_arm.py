from unicorn import *
from unicorn.arm64_const import *
from zipfile import ZipFile
import struct
with ZipFile('AetherVK070-EXP.zip') as z:
 assert z.testzip() is None
 d=z.read('libvulkan_panfrost.so')
u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
u.mem_map(0,0x1600000)
for i in range(11):
 t,f,o,v,_,n,m,a=struct.unpack_from('<II6Q',d,64+i*56)
 if t==1:
  assert o%a==v%a and n<=m
  u.mem_write(v,d[o:o+n])
def string(p):return bytes(u.mem_read(p,96)).split(b'\0')[0].decode()
def stub(u,addr,size,data):
 x=u.reg_read(UC_ARM64_REG_X0)
 if addr==0x13bf3e0:
  b={'ro.product.device':dev,'ro.board.platform':board}[string(x)].encode()
  u.mem_write(u.reg_read(UC_ARM64_REG_X1),b+b'\0')
  r=len(b)
 elif addr==0x13bf360:
  assert string(x)=='AETHERVK_PROFILE'
  u.mem_write(0x1500000,mode.encode()+b'\0')
  r=0x1500000 if mode else 0
 else:
  assert u.reg_read(UC_ARM64_REG_X7)==expected|0x100
  logs.append(string(u.reg_read(UC_ARM64_REG_X5)))
  r=1
 u.reg_write(UC_ARM64_REG_X0,r)
 u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
for addr in [0x13bf3e0,0x13bf360,0x13bf3c0]:u.hook_add(UC_HOOK_CODE,stub,begin=addr,end=addr)
for dev,board,auto in [('shiba','zuma',16),('husky','zuma',16),('TECNO-LJ9','',0x80010),('other','mt6897',0x80010),('','',0)]:
 for mode,expected in [('',auto),('invalid',auto),('diag',0x80038),('base',0),('noafbc',16)]:
  logs=[]
  u.reg_write(UC_ARM64_REG_SP,0x1580000)
  u.reg_write(UC_ARM64_REG_X0,0x100)
  u.emu_start(0xba7c78,0xba7c8c,count=5000)
  assert len(logs)==1 and int.from_bytes(u.mem_read(0x1448d78,8),'little')==expected|0x100
  print(dev,board,mode,logs[0],hex(expected))

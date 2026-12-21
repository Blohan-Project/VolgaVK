import re
lut=[int(x,16) for x in re.findall(r'0x[0-9a-f]{8}',open('mesa/src/amd/vulkan/meta/eac_lut.h').read())]
assert len(lut)==196608
mods=[(2,5,8,14),(2,6,9,12),(1,4,7,12),(1,3,5,12),(2,5,7,11),(2,6,8,10),(3,6,7,10),(2,4,7,10),(1,5,7,9),(1,4,7,9),(1,3,7,9),(1,4,6,9),(2,3,6,9),(0,1,2,9),(3,5,7,8),(2,4,6,8)]
def legacy(v):
 i=v*256
 cfg=lut[i]&65535
 j=lut[65536+2*i]&7
 m=mods[cfg&15][j&3]
 val=(cfg>>8)*8+4+(m if j>=4 else -m-1)*max(1,8*((cfg>>4)&15))
 return round(max(0,min(2047,val))*255/2047)
for x in [40,103,166,229,245,178,111,44]:print(x, legacy(x))

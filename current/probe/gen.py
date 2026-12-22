import re
s=open('src/gfx.cpp').read()
m=sorted(set(re.findall(r'\b(vk[A-Z]\w+)\(',s))-set(re.findall(r'INST\((vk\w+)\)',s)))
open('src/dispatch.h','w').writelines('PFN_'+x+' '+x+';\n' for x in m)
open('src/load.h','w').writelines('LOAD('+x+')\n' for x in m)

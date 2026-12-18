// SPDX-License-Identifier: MIT
#include "src/panfrost/lib/kmod/aethervk.h"
#include <assert.h>
int main(void) {
   assert(aether_mc8(0xc8000000, 0xff));
   assert(aether_mc8(0xc8301001, 0xf00000000000000full));
   assert(!aether_mc8(0xc8000000, 0x3ff));
   assert(!aether_mc8(0xc8000000, 0));
   assert(!aether_mc8(0xc8010000, 0xff));
   assert(!aether_mc8(0xd8000000, 0xff));
   assert(aether_mc6(0xb8021234,0x130013));
   assert(aether_mc6(0xb8230000,0x130013));
   assert(!aether_mc6(0xb8020000,0xff));
   assert(!aether_mc6(0xb8010000,0x130013));
   assert(!aether_mc6(0xc8000000,0x130013));
   for(unsigned mode=0;mode<3;mode++){
      unsigned prev=0;
      for(unsigned n=0;n<=100;n++){
         assert(aether_us(mode,false,true,n)==50000);
         assert(aether_us(mode,true,true,n)==(mode?0:2000));
         unsigned u=aether_us(mode,true,false,n);
         assert(u>=80 && u>=prev && u<=2000);
         if(!mode||n>=6)assert(u==2000);
         prev=u;
      }
   }
   for (unsigned m=0;m<3;m++)
      for (unsigned flags=0;flags<32;flags++)
         assert(aether_reuse(m,flags&1,flags&2,flags&4,flags&8?0:7,flags&16?3:7)
                == (m==2 && flags==1));
}

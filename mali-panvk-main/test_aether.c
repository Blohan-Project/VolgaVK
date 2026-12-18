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
   for (int n=0;n<=64;n++) {
      assert(aether_wait_ms(false,true,n,64)==2);
      assert(aether_wait_ms(true,false,n,64)==50);
      assert(aether_wait_ms(true,true,n,64)==(n==64?0:n?1:2));
   }
}

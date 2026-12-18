// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdbool.h>

static inline bool
aether_mc8(uint64_t gpu_id, uint64_t present)
{
   /* Match PAN_PROD_ID(12, 8, 0), including all revisions and sparse masks. */
   return (gpu_id & UINT64_C(0xff0f0000)) == UINT64_C(0xc8000000) &&
          __builtin_popcountll(present) == 8;
}

static inline int
aether_wait_ms(bool active, bool busy, unsigned completed, unsigned batch)
{
   if (!busy)
      return 50;
   if (!active)
      return 2;
   /* Check once without sleeping after a full batch. A partial batch
    * earns one shorter fallback wait. No progress restores normal polling. */
   if (completed == batch)
      return 0;
   return completed ? 1 : 2;
}

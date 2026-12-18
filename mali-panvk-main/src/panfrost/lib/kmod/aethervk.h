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


static inline bool
aether_mc6(uint64_t gpu_id, uint64_t present)
{
   uint32_t model = gpu_id & 0xff0f0000u;
   return (model == 0xb8020000u || model == 0xb8030000u) &&
          __builtin_popcountll(present) == 6;
}

/* Microseconds. An idle worker stays asleep. Only a full batch permits
 * a single zero-delay pass. Back off on long kernels / missing events. */
static inline unsigned
aether_us(unsigned mode, bool busy, bool full, unsigned misses)
{
   if (!busy) return 50000;
   if (!mode) return 2000;
   if (full) return 0;
   if (mode == 1) return misses >= 3 ? 2000 : (250u << misses);
   return misses >= 6 ? 2000 : (misses >= 3 ? 500 : (80u << misses));
}

#define AETHER_DEFAULT 1

static inline bool
aether_reuse(unsigned mode, bool marker, unsigned calls, uint64_t wait,
             unsigned mask, unsigned previous)
{
   return mode == 2 && marker && !calls && !wait && mask && mask == previous;
}
